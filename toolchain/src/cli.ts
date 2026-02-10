#!/usr/bin/env bun
/**
 * c64kit CLI - Build, run, and test C64 programs
 *
 * Usage:
 *   c64kit init [path]              Create a new project
 *   c64kit build [path]             Build a project
 *   c64kit run [path]               Build and run in VICE
 *   c64kit run --hardware [path]    Build and run via c64bridge hardware
 *   c64kit analyze [path]           Analyze memory usage
 *   c64kit asset ...                Convert sprite/charset/bitmap/music/tilemap assets
 *   c64kit dsl <in> <out>           Compile DSL JSON to C
 *   c64kit cartridge [path] [type]  Build CRT cartridge output
 */

import { existsSync, mkdirSync, writeFileSync, readFileSync, readdirSync } from "fs";
import { join, resolve, dirname, basename } from "path";
import { spawnSync } from "child_process";
import {
  parseMemoryConfig,
  validateMemoryConfig
} from "./linker/generator";
import { convertSpritePng } from "./assets/sprite";
import { convertCharsetPng } from "./assets/charset";
import { convertBitmapPng } from "./assets/bitmap";
import { convertTilemapTmx } from "./assets/tilemap";
import { importSidFile } from "./assets/music";
import { compileGameDsl } from "./dsl/compiler";
import { explainCompilerError } from "./errors/explain";
import { createCartridge } from "./cartridge/crt";
import { analyzeMemoryMap, renderAsciiMemoryMap, renderHtmlMemoryMap } from "./analysis/memory";

// Resolve paths relative to the c64kit installation
const CLI_DIR = dirname(new URL(import.meta.url).pathname);
const TOOLCHAIN_DIR = resolve(CLI_DIR, "..");
const C64KIT_ROOT = resolve(TOOLCHAIN_DIR, "..");
const LLVM_MOS_BIN = join(C64KIT_ROOT, "tools", "llvm-mos", "bin");
const SDK_INCLUDE = join(C64KIT_ROOT, "sdk", "include");
const SDK_SRC = join(C64KIT_ROOT, "sdk", "src");

const CLANG = join(LLVM_MOS_BIN, "mos-c64-clang");

function findVice(): string {
  // Check common locations
  const candidates = [
    "/opt/homebrew/bin/x64sc",
    "/usr/local/bin/x64sc",
    "/usr/bin/x64sc",
  ];
  for (const c of candidates) {
    if (existsSync(c)) return c;
  }
  // Try PATH
  const which = spawnSync("which", ["x64sc"], { encoding: "utf-8" });
  if (which.status === 0 && which.stdout.trim()) {
    return which.stdout.trim();
  }
  throw new Error(
    "VICE (x64sc) not found. Install via: brew install vice"
  );
}

function log(msg: string) {
  console.log(`\x1b[36m[c64kit]\x1b[0m ${msg}`);
}

function error(msg: string): never {
  console.error(`\x1b[31m[c64kit] ERROR:\x1b[0m ${msg}`);
  process.exit(1);
}

// ── INIT ──────────────────────────────────────────────────────

function cmdInit(projectPath: string) {
  const absPath = resolve(projectPath);
  log(`Creating new project at ${absPath}`);

  mkdirSync(join(absPath, "src"), { recursive: true });
  mkdirSync(join(absPath, "build"), { recursive: true });

  // memory.toml
  if (!existsSync(join(absPath, "memory.toml"))) {
    const defaultToml = readFileSync(join(C64KIT_ROOT, "memory.toml"), "utf-8");
    writeFileSync(join(absPath, "memory.toml"), defaultToml);
  }

  // src/main.c
  if (!existsSync(join(absPath, "src", "main.c"))) {
    writeFileSync(
      join(absPath, "src", "main.c"),
      `#include <c64kit/c64kit.h>

int main(void) {
    /* Clear screen */
    text_clear_screen(32, C64_LIGHT_BLUE);

    /* Set border and background colors */
    vic_set_border_color(C64_BLUE);
    vic_set_bg_color(C64_BLUE);

    /* Print a message */
    text_put_string(15, 12, "HELLO WORLD", C64_WHITE);

    /* Loop forever */
    for (;;) {}

    return 0;
}
`
    );
  }

  log("Project created! Run: c64kit build " + projectPath);
}

// ── BUILD ─────────────────────────────────────────────────────

function cmdBuild(projectPath: string): string {
  const absPath = resolve(projectPath);

  if (!existsSync(absPath)) {
    error(`Project path does not exist: ${absPath}`);
  }

  // Find source files
  const srcDir = join(absPath, "src");
  if (!existsSync(srcDir)) {
    error(`No src/ directory found in ${absPath}`);
  }

  const sourceFiles = readdirSync(srcDir)
    .filter((f) => f.endsWith(".c"))
    .map((f) => join(srcDir, f));

  if (sourceFiles.length === 0) {
    error("No .c files found in src/");
  }

  // Check for llvm-mos
  if (!existsSync(CLANG)) {
    error(
      `llvm-mos not found at ${CLANG}. Run: make setup`
    );
  }

  // Parse and validate memory config (if exists)
  const tomlPath = join(absPath, "memory.toml");
  if (existsSync(tomlPath)) {
    try {
      const config = parseMemoryConfig(tomlPath);
      const errors = validateMemoryConfig(config);
      if (errors.length > 0) {
        error("Memory layout errors:\n  " + errors.join("\n  "));
      }
    } catch (e: any) {
      log(`Warning: Could not parse memory.toml: ${e.message}`);
    }
  }

  // Create build directory
  const buildDir = join(absPath, "build");
  mkdirSync(buildDir, { recursive: true });

  // Collect SDK source files that need compilation
  const sdkSources: string[] = [];
  if (existsSync(SDK_SRC)) {
    const sdkFiles = readdirSync(SDK_SRC).filter((f) => f.endsWith(".c"));
    sdkSources.push(...sdkFiles.map((f) => join(SDK_SRC, f)));
  }

  // Build output path
  const outputPrg = join(buildDir, "game.prg");
  const outputMap = join(buildDir, "game.map");

  // Compile with mos-c64-clang
  const args = [
    "-Os",
    "-I", SDK_INCLUDE,
    ...sourceFiles,
    ...sdkSources,
    `-Wl,-Map,${outputMap}`,
    "-o", outputPrg,
  ];

  log(`Compiling ${sourceFiles.length} source file(s)...`);

  const result = spawnSync(CLANG, args, {
    encoding: "utf-8",
    cwd: absPath,
  });

  if (result.status !== 0) {
    const stderr = result.stderr || result.stdout || "";
    console.error(stderr);
    const hints = explainCompilerError(stderr);
    if (hints.length > 0) {
      console.error("\n[c64kit] Suggestions:");
      for (const hint of hints) {
        console.error(`  - ${hint}`);
      }
    }
    error("Compilation failed");
  }

  if (result.stderr) {
    // Show warnings but don't fail
    console.warn(result.stderr);
  }

  log(`Built: ${outputPrg}`);
  log(`Map: ${outputMap}`);
  return outputPrg;
}

// ── RUN ───────────────────────────────────────────────────────

function cmdRun(projectPath: string) {
  const prgPath = cmdBuild(projectPath);
  const vice = findVice();

  log(`Launching VICE: ${vice}`);

  const result = spawnSync(
    vice,
    ["-autostartprgmode", "1", "+confirmonexit", prgPath],
    {
      encoding: "utf-8",
      stdio: "inherit",
    }
  );

  if (result.status !== 0 && result.status !== null) {
    error(`VICE exited with code ${result.status}`);
  }
}

function cmdRunHardware(projectPath: string) {
  const prgPath = cmdBuild(projectPath);
  const base = basename(resolve(projectPath));
  const baselinePath = join(C64KIT_ROOT, "test", "baselines", `${base}.png`);

  log(`Deploying to hardware via c64bridge: ${prgPath}`);

  const args = ["run", "toolchain/src/hardware/hardware-runner.ts", prgPath];
  if (existsSync(baselinePath)) {
    args.push(baselinePath);
  }

  const result = spawnSync("bun", args, {
    cwd: C64KIT_ROOT,
    encoding: "utf-8",
  });

  if (result.stdout) {
    console.log(result.stdout);
  }
  if (result.stderr) {
    console.error(result.stderr);
  }

  if (result.status !== 0) {
    error(`Hardware run failed with code ${result.status}`);
  }
}

function parseRunArgs(runArgs: string[]): { path: string; hardware: boolean } {
  let path = ".";
  let hardware = false;

  for (const arg of runArgs) {
    if (arg === "--hardware") {
      hardware = true;
    } else if (arg.startsWith("-")) {
      error(`Unknown run option: ${arg}`);
    } else {
      path = arg;
    }
  }

  return { path, hardware };
}

function cmdAnalyze(projectPath: string) {
  const absPath = resolve(projectPath);
  const buildDir = join(absPath, "build");
  const mapPath = join(buildDir, "game.map");

  if (!existsSync(mapPath)) {
    log("No linker map found, building project first...");
    cmdBuild(absPath);
  }

  if (!existsSync(mapPath)) {
    error(`Map file not found at ${mapPath}`);
  }

  const report = analyzeMemoryMap(mapPath);
  const asciiPath = join(buildDir, "memory-report.txt");
  const htmlPath = join(buildDir, "memory-report.html");

  writeFileSync(asciiPath, renderAsciiMemoryMap(report));
  writeFileSync(htmlPath, renderHtmlMemoryMap(report));

  log(`Memory used: ${report.usedBytes} bytes (${report.usagePercent.toFixed(2)}%)`);
  log(`Reports: ${asciiPath}, ${htmlPath}`);
}

function cmdAsset(args: string[]) {
  const sub = args[0];

  if (sub === "sprite") {
    const [input, outputBin, outputHeader, mode] = args.slice(1);
    if (!input || !outputBin || !outputHeader) {
      error("Usage: c64kit asset sprite <input.png> <output.bin> <output.h> [hires|multicolor]");
    }
    const multicolor = mode === "multicolor";
    const result = convertSpritePng(input, outputBin, outputHeader, {
      multicolor,
      frameWidth: multicolor ? 12 : 24,
    });
    log(`Sprite converted: ${result.frameCount} frame(s)`);
    return;
  }

  if (sub === "charset") {
    const [input, outputBin, outputHeader] = args.slice(1);
    if (!input || !outputBin || !outputHeader) {
      error("Usage: c64kit asset charset <input.png> <output.bin> <output.h>");
    }
    const result = convertCharsetPng(input, outputBin, outputHeader);
    log(`Charset converted: ${result.charCount} character(s)`);
    return;
  }

  if (sub === "bitmap") {
    const [input, outputBitmap, outputScreen, outputColor, modeRaw, clashMap] = args.slice(1);
    if (!input || !outputBitmap || !outputScreen || !outputColor || !modeRaw) {
      error("Usage: c64kit asset bitmap <input.png> <bitmap.bin> <screen.bin> <color.bin> <hires|multicolor> [clash-map.png]");
    }
    if (modeRaw !== "hires" && modeRaw !== "multicolor") {
      error(`Invalid bitmap mode: ${modeRaw}`);
    }

    const result = convertBitmapPng(input, outputBitmap, outputScreen, outputColor, {
      mode: modeRaw,
      clashMapPath: clashMap,
    });
    log(`Bitmap converted (${modeRaw}), clashes: ${result.clashes.length}`);
    if (clashMap) {
      log(`Clash map: ${clashMap}`);
    }
    return;
  }

  if (sub === "music") {
    const [input, outputBin, outputHeader] = args.slice(1);
    if (!input || !outputBin || !outputHeader) {
      error("Usage: c64kit asset music <input.sid> <output.bin> <output.h>");
    }
    const result = importSidFile(input, outputBin, outputHeader, { requireRelocatable: true });
    log(`SID imported: load=$${result.loadAddress.toString(16)}, songs=${result.songCount}`);
    return;
  }

  if (sub === "tilemap") {
    const [input, outTiles, outColors, outCollision, outHeader] = args.slice(1);
    if (!input || !outTiles || !outColors || !outCollision || !outHeader) {
      error("Usage: c64kit asset tilemap <input.tmx> <tiles.bin> <colors.bin> <collision.bin> <output.h>");
    }

    const result = convertTilemapTmx(input, outTiles, outColors, outCollision, outHeader);
    log(`Tilemap converted: ${result.width}x${result.height}`);
    return;
  }

  error("Usage: c64kit asset <sprite|charset|bitmap|music|tilemap> ...");
}

function cmdDsl(args: string[]) {
  const [inputJsonPath, outputCPath] = args;
  if (!inputJsonPath || !outputCPath) {
    error("Usage: c64kit dsl <input.json> <output.c>");
  }

  const json = JSON.parse(readFileSync(inputJsonPath, "utf-8"));
  const compiled = compileGameDsl(json);
  if (compiled.errors.length > 0) {
    error(`DSL validation failed:\n  ${compiled.errors.join("\n  ")}`);
  }

  writeFileSync(outputCPath, compiled.cSource);
  log(`DSL compiled to ${outputCPath}`);
}

function cmdCartridge(args: string[]) {
  const projectPath = args[0] || ".";
  const type = (args[1] as "8k" | "16k" | undefined) || "8k";
  if (type !== "8k" && type !== "16k") {
    error("Cartridge type must be 8k or 16k");
  }

  const prgPath = cmdBuild(projectPath);
  const crtPath = join(resolve(projectPath), "build", "game.crt");
  createCartridge(prgPath, crtPath, type);
  log(`Cartridge generated: ${crtPath}`);
}

// ── MAIN ──────────────────────────────────────────────────────

const args = process.argv.slice(2);
const command = args[0];

switch (command) {
  case "init":
    cmdInit(args[1] || ".");
    break;
  case "build":
    cmdBuild(args[1] || ".");
    break;
  case "run":
    {
      const run = parseRunArgs(args.slice(1));
      if (run.hardware) {
        cmdRunHardware(run.path);
      } else {
        cmdRun(run.path);
      }
    }
    break;
  case "analyze":
    cmdAnalyze(args[1] || ".");
    break;
  case "asset":
    cmdAsset(args.slice(1));
    break;
  case "dsl":
    cmdDsl(args.slice(1));
    break;
  case "cartridge":
    cmdCartridge(args.slice(1));
    break;
  case undefined:
  case "help":
  case "--help":
  case "-h":
    console.log(`
c64kit - LLM-friendly C64 game development toolchain

Usage:
  c64kit init [path]      Create a new project
  c64kit build [path]     Build a project to .prg
  c64kit run [path]       Build and run in VICE
  c64kit run --hardware [path]  Build and deploy via c64bridge
  c64kit analyze [path]   Analyze linker memory usage
  c64kit asset ...        Convert sprite/charset/bitmap/music/tilemap assets
  c64kit dsl <in> <out>   Compile JSON DSL into C source
  c64kit cartridge [path] [8k|16k]  Build .crt cartridge image

Examples:
  c64kit init my_game
  c64kit build examples/hello_world
  c64kit run examples/hello_world
  c64kit analyze examples/hello_world
`);
    break;
  default:
    error(`Unknown command: ${command}. Run 'c64kit help' for usage.`);
}
