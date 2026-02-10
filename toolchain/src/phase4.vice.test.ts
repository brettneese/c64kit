import { describe, expect, test } from "bun:test";
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join, resolve } from "path";
import { spawnSync } from "child_process";

const REPO_ROOT = resolve(import.meta.dir, "../..");
const BUILD_CLI = ["run", "toolchain/src/cli.ts", "build", "examples/audio_demo"];
const CLANG_PATH = join(REPO_ROOT, "tools", "llvm-mos", "bin", "mos-c64-clang");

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

function buildDemo(): string {
  const result = spawnSync("bun", BUILD_CLI, {
    cwd: REPO_ROOT,
    encoding: "utf-8",
  });

  if (result.status !== 0) {
    throw new Error(`Build failed:\n${result.stdout}\n${result.stderr}`);
  }

  return join(REPO_ROOT, "examples", "audio_demo", "build", "game.prg");
}

function runMonitor(vicePath: string, prgPath: string): string {
  const tempDir = mkdtempSync(join(tmpdir(), "c64kit-phase4-"));
  const commandFile = join(tempDir, "commands.mon");
  const monitorLog = join(tempDir, "monitor.log");

  try {
    writeFileSync(
      commandFile,
      "break store c300 c300\n" +
        "g\n" +
        "m c300 c303\n" +
        "m d40e d412\n" +
        "quit\n"
    );

    const result = spawnSync(
      vicePath,
      [
        "-console",
        "-silent",
        "+sound",
        "-autostart",
        prgPath,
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
      ],
      {
        cwd: REPO_ROOT,
        encoding: "utf-8",
        timeout: 20_000,
      }
    );

    if (result.error) {
      throw new Error(`VICE launch failed: ${result.error.message}`);
    }

    return readFileSync(monitorLog, "utf-8");
  } finally {
    rmSync(tempDir, { recursive: true, force: true });
  }
}

function parseLine(log: string, addr: string): number[] {
  const key = `>c:${addr.toLowerCase()}`;
  const line = log
    .split(/\r?\n/)
    .find((entry) => entry.toLowerCase().startsWith(key));

  if (!line) {
    throw new Error(`Missing monitor line for ${addr}.\nLog:\n${log}`);
  }

  const tokens = line.match(/\b[0-9A-Fa-f]{2}\b/g) ?? [];
  if (tokens.length === 0) {
    throw new Error(`No byte tokens found in line: ${line}`);
  }
  return tokens.map((token) => parseInt(token, 16));
}

const vicePath = findVice();
const hasToolchain = existsSync(CLANG_PATH);
const runViceTests = process.env.C64KIT_RUN_VICE_TESTS === "1";
const runIfReady = vicePath && hasToolchain && runViceTests ? test : test.skip;

describe("phase 4 audio demo (VICE headless)", () => {
  runIfReady("voice + sfx writes expected SID state", () => {
    const prg = buildDemo();
    const log = runMonitor(vicePath!, prg);

    const marker = parseLine(log, "c300");
    const sidRegs = parseLine(log, "d40e");

    expect(marker[0]).toBe(0x44);
    expect(marker[1]).toBeGreaterThan(0);
    expect(marker[2]).toBeGreaterThan(0);
    expect(marker[3]).toBe(1);

    expect(sidRegs[0]).toBeGreaterThan(0);
    expect(sidRegs[4]).toBeGreaterThan(0);
  });
});
