import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join } from "path";
import { spawnSync } from "child_process";

export interface ViceRunOptions {
  cycles?: number;
  screenshotPath?: string;
  monitorCommands?: string[];
  vicePath?: string;
  keybuf?: string;
  timeoutMs?: number;
}

export interface ViceRunResult {
  exitCode: number;
  stdout: string;
  stderr: string;
  monitorLog?: string;
  screenshotPath?: string;
}

function findVice(): string {
  const candidates = ["/opt/homebrew/bin/x64sc", "/usr/local/bin/x64sc", "/usr/bin/x64sc"];
  for (const candidate of candidates) {
    const result = spawnSync("test", ["-x", candidate]);
    if ((result.status ?? 1) === 0) {
      return candidate;
    }
  }

  const which = spawnSync("which", ["x64sc"], { encoding: "utf-8" });
  if ((which.status ?? 1) === 0 && which.stdout.trim()) {
    return which.stdout.trim();
  }

  throw new Error("VICE binary x64sc not found");
}

export function runViceHeadless(prgPath: string, options: ViceRunOptions = {}): ViceRunResult {
  const vice = options.vicePath ?? findVice();
  const cycles = options.cycles ?? 2_000_000;
  const timeoutMs = options.timeoutMs ?? 20_000;

  const tempDir = mkdtempSync(join(tmpdir(), "c64kit-vice-run-"));
  const monitorCommandsPath = join(tempDir, "commands.mon");
  const monitorLogPath = join(tempDir, "monitor.log");

  try {
    const args = [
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
      "-warp",
      "-limitcycles",
      String(cycles),
    ];

    if (options.keybuf && options.keybuf.length > 0) {
      args.push("-keybuf", options.keybuf, "-keybuf-delay", "1");
    }

    if (options.screenshotPath) {
      args.push("-quicksaveformat", "bmp", "-exitscreenshot", options.screenshotPath);
    }

    if (options.monitorCommands && options.monitorCommands.length > 0) {
      writeFileSync(monitorCommandsPath, `${options.monitorCommands.join("\n")}\n`);
      args.push("-initbreak", "reset", "-monlog", "-monlogname", monitorLogPath, "-moncommands", monitorCommandsPath);
    }

    const proc = spawnSync(vice, args, {
      encoding: "utf-8",
      timeout: timeoutMs,
    });

    const monitorLog = options.monitorCommands && options.monitorCommands.length > 0
      ? readFileSync(monitorLogPath, "utf-8")
      : undefined;

    return {
      exitCode: proc.status ?? 1,
      stdout: proc.stdout ?? "",
      stderr: proc.stderr ?? "",
      monitorLog,
      screenshotPath: options.screenshotPath,
    };
  } finally {
    rmSync(tempDir, { recursive: true, force: true });
  }
}
