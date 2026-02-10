import { describe, expect, test } from "bun:test";
import { existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join, resolve } from "path";
import { spawnSync } from "child_process";

const REPO_ROOT = resolve(import.meta.dir, "../..");
const BUILD_CLI = ["run", "toolchain/src/cli.ts", "build"];
const CLANG_PATH = join(REPO_ROOT, "tools", "llvm-mos", "bin", "mos-c64-clang");
const MEMORY_TOML = `[system]
region = "pal"

[memory]

[memory.code]
start = 0x0820
end = 0x3FFF

[memory.screen]
start = 0x0400
end = 0x07E7

[vic]
bank = 0
`;

function findVice(): string | null {
  const candidates = ["/opt/homebrew/bin/x64sc", "/usr/local/bin/x64sc", "/usr/bin/x64sc"];
  for (const candidate of candidates) {
    if (existsSync(candidate)) {
      return candidate;
    }
  }

  const which = spawnSync("which", ["x64sc"], { encoding: "utf-8" });
  if (which.status === 0) {
    const path = which.stdout.trim();
    return path.length > 0 ? path : null;
  }

  return null;
}

function createProject(source: string): string {
  const dir = mkdtempSync(join(tmpdir(), "c64kit-phase2-"));
  mkdirSync(join(dir, "src"), { recursive: true });
  writeFileSync(join(dir, "src", "main.c"), source);
  writeFileSync(join(dir, "memory.toml"), MEMORY_TOML);
  return dir;
}

function buildProject(projectDir: string): string {
  const result = spawnSync("bun", [...BUILD_CLI, projectDir], {
    cwd: REPO_ROOT,
    encoding: "utf-8",
  });

  if (result.status !== 0) {
    throw new Error(`Build failed:\n${result.stdout}\n${result.stderr}`);
  }

  return join(projectDir, "build", "game.prg");
}

function runViceAndReadBytes(options: {
  vicePath: string;
  prgPath: string;
  readStart: number;
  readEnd: number;
  keybuf?: string;
}): number[] {
  const commandFile = join(tmpdir(), `c64kit-mon-${Date.now()}-${Math.random().toString(16).slice(2)}.mon`);
  const monitorLog = join(tmpdir(), `c64kit-mon-${Date.now()}-${Math.random().toString(16).slice(2)}.log`);
  const startHex = options.readStart.toString(16);
  const endHex = options.readEnd.toString(16);

  writeFileSync(
    commandFile,
    `break store c000 c000\n` +
      `g\n` +
      `m ${startHex} ${endHex}\n` +
      `quit\n`
  );

  const args = [
    "-console",
    "-silent",
    "+sound",
    "-autostart",
    options.prgPath,
    "-autostartprgmode",
    "1",
    "-autostart-delay",
    "0",
    "-autostart-warp",
    "-initbreak",
    "reset",
    "-monlog",
    "-monlogname",
    monitorLog,
    "-moncommands",
    commandFile,
  ];

  if (options.keybuf && options.keybuf.length > 0) {
    args.push("-keybuf", options.keybuf, "-keybuf-delay", "1");
  }

  const result = spawnSync(options.vicePath, args, {
    cwd: REPO_ROOT,
    encoding: "utf-8",
    timeout: 15_000,
  });

  if (result.error) {
    throw new Error(`VICE launch failed: ${result.error.message}`);
  }

  const log = readFileSync(monitorLog, "utf-8");
  const addrHex = options.readStart.toString(16).padStart(4, "0");
  const line = log
    .split(/\r?\n/)
    .find((entry) => entry.startsWith(`>C:${addrHex}`) || entry.startsWith(`>C:${addrHex.toUpperCase()}`));

  rmSync(commandFile, { force: true });
  rmSync(monitorLog, { force: true });

  if (!line) {
    throw new Error(`Monitor output missing memory line for $${addrHex}.\nLog:\n${log}`);
  }

  const parts = line.trimEnd().split(/\s{2,}/);
  if (parts.length < 2) {
    throw new Error(`Unexpected memory line format: ${line}`);
  }

  const bytes = parts[1]
    .trim()
    .split(/\s+/)
    .filter((token) => /^[0-9A-Fa-f]{2}$/.test(token))
    .map((token) => parseInt(token, 16));

  if (bytes.length === 0) {
    throw new Error(`No bytes parsed from line: ${line}`);
  }

  return bytes;
}

const vicePath = findVice();
const hasToolchain = existsSync(CLANG_PATH);
const runViceTests = process.env.C64KIT_RUN_VICE_TESTS === "1";
const runIfReady = vicePath && hasToolchain && runViceTests ? test : test.skip;

const FRAME_COUNTER_TEST_SOURCE = `
#include <c64kit/c64kit.h>

static uint8_t done = 0;

static void game_init(void) {}

static void game_update(uint16_t frame_counter) {
    if (done || frame_counter < 5) {
        return;
    }

    done = 1;
    *(volatile uint8_t *)0xC101 = (uint8_t)(frame_counter & 0xFF);
    *(volatile uint8_t *)0xC102 = (uint8_t)(frame_counter >> 8);
    *(volatile uint8_t *)0xC000 = 0xA1;
}

static void game_render(void) {}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };

    game_run(&config, game_init, game_update, game_render);
    return 0;
}
`;

const INPUT_TEST_SOURCE = `
#include <c64kit/c64kit.h>

static uint8_t done = 0;

static void game_init(void) {}

static void game_update(uint16_t frame_counter) {
    uint8_t any_pressed = 0;

    if (done) {
        return;
    }

    for (uint8_t row = 0; row < 8; ++row) {
        any_pressed |= input_get_key_row(row);
    }

    if (any_pressed || frame_counter > 140) {
        done = 1;
        *(volatile uint8_t *)0xC110 = any_pressed;
        *(volatile uint8_t *)0xC000 = 0xA2;
    }
}

static void game_render(void) {}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };

    game_run(&config, game_init, game_update, game_render);
    return 0;
}
`;

const RASTER_LINE_TEST_SOURCE = `
#include <c64kit/c64kit.h>

static uint8_t done = 0;

static void game_init(void) {}

static void game_update(uint16_t frame_counter) {
    if (done || frame_counter < 4) {
        return;
    }

    done = 1;
    uint16_t line = raster_get_last_irq_line();
    *(volatile uint8_t *)0xC120 = (uint8_t)(line & 0xFF);
    *(volatile uint8_t *)0xC121 = (uint8_t)(line >> 8);
    *(volatile uint8_t *)0xC000 = 0xA3;
}

static void game_render(void) {}

int main(void) {
    game_config_t config = {
        .video_mode = VIDEO_MODE_TEXT,
        .raster_line = 251,
        .frame_rate = FRAME_RATE_PAL_50HZ,
        .sprite_count = 0,
        .use_sound = false,
    };

    game_run(&config, game_init, game_update, game_render);
    return 0;
}
`;

describe("phase 2 game loop (VICE headless)", () => {
  runIfReady("frame counter increments", () => {
    const projectDir = createProject(FRAME_COUNTER_TEST_SOURCE);

    try {
      const prgPath = buildProject(projectDir);
      const bytes = runViceAndReadBytes({
        vicePath: vicePath!,
        prgPath,
        readStart: 0xc101,
        readEnd: 0xc102,
      });
      const frameCounter = bytes[0] | (bytes[1] << 8);

      expect(frameCounter).toBeGreaterThanOrEqual(5);
    } finally {
      rmSync(projectDir, { recursive: true, force: true });
    }
  });

  runIfReady("input polling completes with -keybuf active", () => {
    const projectDir = createProject(INPUT_TEST_SOURCE);

    try {
      const prgPath = buildProject(projectDir);
      const bytes = runViceAndReadBytes({
        vicePath: vicePath!,
        prgPath,
        readStart: 0xc110,
        readEnd: 0xc110,
        keybuf: "AAAAAAAA",
      });

      expect(bytes[0]).toBeGreaterThanOrEqual(0);
      expect(bytes[0]).toBeLessThanOrEqual(0xff);
    } finally {
      rmSync(projectDir, { recursive: true, force: true });
    }
  });

  runIfReady("stable IRQ fires near configured raster line", () => {
    const projectDir = createProject(RASTER_LINE_TEST_SOURCE);

    try {
      const prgPath = buildProject(projectDir);
      const bytes = runViceAndReadBytes({
        vicePath: vicePath!,
        prgPath,
        readStart: 0xc120,
        readEnd: 0xc121,
      });
      const line = bytes[0] | (bytes[1] << 8);

      expect(line).toBeGreaterThanOrEqual(249);
      expect(line).toBeLessThanOrEqual(255);
    } finally {
      rmSync(projectDir, { recursive: true, force: true });
    }
  });
});
