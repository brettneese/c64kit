import { resolve } from "path";
import { spawnSync } from "child_process";

import { runHardwareProgram, type HardwareRunResult } from "./hardware-runner";

export interface HardwareTestOptions {
  repoRoot?: string;
  projectPath?: string;
  tolerance?: number;
}

export interface HardwareTestResult {
  passed: boolean;
  summary: string;
  detail?: HardwareRunResult;
}

export async function runHardwareInLoopTest(options: HardwareTestOptions = {}): Promise<HardwareTestResult> {
  const repoRoot = resolve(options.repoRoot ?? resolve(import.meta.dir, "../../.."));
  const projectPath = resolve(repoRoot, options.projectPath ?? "examples/hello_world");

  const build = spawnSync("bun", ["run", "toolchain/src/cli.ts", "build", projectPath], {
    cwd: repoRoot,
    encoding: "utf-8",
  });

  if ((build.status ?? 1) !== 0) {
    return {
      passed: false,
      summary: `Build failed:\n${build.stdout}\n${build.stderr}`,
    };
  }

  const run = await runHardwareProgram({
    projectPath,
    tolerance: options.tolerance,
  });

  return {
    passed: run.ok,
    summary: run.message,
    detail: run,
  };
}

if (import.meta.main) {
  const args = process.argv.slice(2);
  const project = args[0] || "examples/hello_world";

  runHardwareInLoopTest({ projectPath: project })
    .then((result) => {
      console.log(JSON.stringify(result, null, 2));
      process.exit(result.passed ? 0 : 1);
    })
    .catch((error) => {
      console.error((error as Error).message);
      process.exit(1);
    });
}
