import { basename, dirname, join, resolve } from "path";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "fs";

import { compareScreenshots, type ScreenshotCompareResult } from "../test/screenshot";
import { C64BridgeClient, type C64BridgeClientOptions } from "./c64bridge-client";

export interface HardwareRunOptions {
  projectPath?: string;
  prgPath?: string;
  clientOptions?: C64BridgeClientOptions;
  baselinePath?: string;
  screenshotOutPath?: string;
  tolerance?: number;
  pollMs?: number;
  startupTimeoutMs?: number;
}

export interface HardwareRunResult {
  ok: boolean;
  message: string;
  screenshotPath?: string;
  baselinePath?: string;
  screenshotComparison?: ScreenshotCompareResult;
  registers?: Record<string, unknown>;
  screenRamPreview?: string;
}

function formatScreenPreview(bytes: Uint8Array): string {
  return [...bytes.slice(0, 40)]
    .map((v) => v.toString(16).padStart(2, "0"))
    .join(" ");
}

async function waitForRunning(client: C64BridgeClient, timeoutMs: number, pollMs: number): Promise<boolean> {
  const started = Date.now();
  while (Date.now() - started < timeoutMs) {
    try {
      const status = await client.getStatus();
      const state = String(status.state ?? "").toLowerCase();
      if (status.running === true || state.includes("running") || state.includes("ready")) {
        return true;
      }
    } catch {
      // Ignore transient polling failures.
    }
    await new Promise((resolveWait) => setTimeout(resolveWait, pollMs));
  }

  return false;
}

export async function runHardwareProgram(options: HardwareRunOptions = {}): Promise<HardwareRunResult> {
  const projectPath = resolve(options.projectPath ?? "examples/hello_world");
  const prgPath = resolve(options.prgPath ?? join(projectPath, "build", "game.prg"));

  if (!existsSync(prgPath)) {
    return {
      ok: false,
      message: `PRG not found: ${prgPath}`,
    };
  }

  const client = new C64BridgeClient(options.clientOptions);
  const reachable = await client.ping();
  if (!reachable) {
    return {
      ok: false,
      message: "c64bridge is unreachable. Set C64BRIDGE_URL and ensure server is running.",
    };
  }

  const prg = new Uint8Array(readFileSync(prgPath));
  await client.uploadAndRun(prg, basename(prgPath));

  const running = await waitForRunning(
    client,
    options.startupTimeoutMs ?? 12_000,
    options.pollMs ?? 400,
  );

  if (!running) {
    return {
      ok: false,
      message: "Program did not reach running state on hardware in time.",
    };
  }

  const screenshot = await client.captureScreen("png");
  const outPath = resolve(options.screenshotOutPath ?? join(projectPath, "build", "hardware-screen.png"));
  mkdirSync(dirname(outPath), { recursive: true });
  writeFileSync(outPath, screenshot);

  const baselinePath = resolve(options.baselinePath ?? join("test", "baselines", `${basename(projectPath)}.png`));
  let compare: ScreenshotCompareResult | undefined;
  if (existsSync(baselinePath)) {
    compare = compareScreenshots(outPath, baselinePath, {
      tolerance: options.tolerance ?? 6,
      diffPath: join(projectPath, "build", "hardware-vs-vice-diff.png"),
    });
  }

  const registers = await client.readRegisters();
  const screenRam = await client.readMemory(0x0400, 0x0427);

  const ok = compare ? compare.matched : true;
  return {
    ok,
    message: compare
      ? `Hardware run complete. changedPixels=${compare.changedPixels}/${compare.totalPixels}`
      : "Hardware run complete. Baseline comparison skipped (missing baseline).",
    screenshotPath: outPath,
    baselinePath: existsSync(baselinePath) ? baselinePath : undefined,
    screenshotComparison: compare,
    registers,
    screenRamPreview: formatScreenPreview(screenRam.bytes),
  };
}

if (import.meta.main) {
  const args = process.argv.slice(2);
  const prgPath = args[0];
  const baselinePath = args[1];

  runHardwareProgram({ prgPath, baselinePath })
    .then((result) => {
      console.log(JSON.stringify(result, null, 2));
      process.exit(result.ok ? 0 : 1);
    })
    .catch((error) => {
      console.error((error as Error).message);
      process.exit(1);
    });
}
