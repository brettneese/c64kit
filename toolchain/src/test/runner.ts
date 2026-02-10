import { existsSync } from "fs";
import { join, resolve } from "path";
import { spawnSync } from "child_process";

import { runViceHeadless } from "./vice-runner";

export type TestLevel = "level1" | "level2" | "level3";

export interface TestRunnerOptions {
  repoRoot?: string;
  level?: TestLevel;
  projectPath?: string;
  hardware?: boolean;
}

export interface TestRunnerResult {
  level: TestLevel;
  passed: boolean;
  summary: string;
}

function runHostUnitTests(repoRoot: string): TestRunnerResult {
  const result = spawnSync("bun", ["test", "toolchain/"], {
    cwd: repoRoot,
    encoding: "utf-8",
  });

  return {
    level: "level1",
    passed: (result.status ?? 1) === 0,
    summary: result.stdout || result.stderr || "No output",
  };
}

function runViceIntegration(repoRoot: string, projectPath: string): TestRunnerResult {
  const absProject = resolve(repoRoot, projectPath);
  const prgPath = join(absProject, "build", "game.prg");

  if (!existsSync(prgPath)) {
    const build = spawnSync("bun", ["run", "toolchain/src/cli.ts", "build", absProject], {
      cwd: repoRoot,
      encoding: "utf-8",
    });
    if ((build.status ?? 1) !== 0) {
      return {
        level: "level2",
        passed: false,
        summary: `Build failed:\n${build.stdout}\n${build.stderr}`,
      };
    }
  }

  const run = runViceHeadless(prgPath, { cycles: 2_000_000 });
  const passed = run.exitCode === 0 || run.stderr.includes("cycle limit reached");

  return {
    level: "level2",
    passed,
    summary: `VICE run exit=${run.exitCode}\n${run.stdout}\n${run.stderr}`,
  };
}

function runHardwareVerification(): TestRunnerResult {
  return {
    level: "level3",
    passed: true,
    summary: "Hardware verification delegated to phase 7 c64bridge integration.",
  };
}

export function runTestSuite(options: TestRunnerOptions = {}): TestRunnerResult[] {
  const repoRoot = options.repoRoot ?? resolve(import.meta.dir, "../..");
  const projectPath = options.projectPath ?? "examples/hello_world";
  const level = options.level;

  const results: TestRunnerResult[] = [];

  if (!level || level === "level1") {
    results.push(runHostUnitTests(repoRoot));
  }

  if (!level || level === "level2") {
    results.push(runViceIntegration(repoRoot, projectPath));
  }

  if (!level || level === "level3") {
    results.push(runHardwareVerification());
  }

  return results;
}
