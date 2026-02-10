import { describe, expect, test } from "bun:test";
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join, resolve } from "path";
import { spawnSync } from "child_process";

const REPO_ROOT = resolve(import.meta.dir, "../..");
const BUILD_CLI = ["run", "toolchain/src/cli.ts", "build", "examples/advanced_demo"];
const CLANG_PATH = join(REPO_ROOT, "tools", "llvm-mos", "bin", "mos-c64-clang");

function findVice(): string | null {
  const candidates = ["/opt/homebrew/bin/x64sc", "/usr/local/bin/x64sc", "/usr/bin/x64sc"];
  for (const candidate of candidates) {
    if (existsSync(candidate)) return candidate;
  }

  const which = spawnSync("which", ["x64sc"], { encoding: "utf-8" });
  if (which.status === 0 && which.stdout.trim()) return which.stdout.trim();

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

  return join(REPO_ROOT, "examples", "advanced_demo", "build", "game.prg");
}

function runMonitor(vicePath: string, prgPath: string): string {
  const tempDir = mkdtempSync(join(tmpdir(), "c64kit-phase8-"));
  const commandFile = join(tempDir, "commands.mon");
  const monitorLog = join(tempDir, "monitor.log");

  try {
    writeFileSync(
      commandFile,
      "break store c400 c400\n" +
        "g\n" +
        "m c400 c404\n" +
        "m d016 d016\n" +
        "quit\n",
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
      },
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

  const parts = line.trimEnd().split(/\s{2,}/);
  if (parts.length < 2) {
    throw new Error(`Unexpected monitor line: ${line}`);
  }

  return parts[1]
    .trim()
    .split(/\s+/)
    .filter((token) => /^[0-9a-fA-F]{2}$/.test(token))
    .map((token) => parseInt(token, 16));
}

const vicePath = findVice();
const hasToolchain = existsSync(CLANG_PATH);
const runViceTests = process.env.C64KIT_RUN_VICE_TESTS === "1";
const runIfReady = vicePath && hasToolchain && runViceTests ? test : test.skip;

describe("phase 8 advanced demo (VICE headless)", () => {
  runIfReady("scroll + tilemap writes expected runtime marker", () => {
    const prg = buildDemo();
    const log = runMonitor(vicePath!, prg);

    const marker = parseLine(log, "c400");
    const ctrl2 = parseLine(log, "d016");

    expect(marker[0]).toBe(0x88);
    expect(marker[1]).toBeGreaterThan(0);
    expect(marker[2]).toBeGreaterThan(0);
    expect(ctrl2[0]).toBeGreaterThanOrEqual(0);
  });
});
