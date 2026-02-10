import { existsSync, readFileSync } from "fs";
import { resolve } from "path";
import { spawnSync } from "child_process";

export interface CommandResult {
  ok: boolean;
  code: number;
  stdout: string;
  stderr: string;
}

export interface ExecutionContext {
  repoRoot: string;
  log: (message: string) => void;
  runCommand: (command: string, args: string[], cwd?: string) => CommandResult;
  readText: (path: string) => string;
  exists: (path: string) => boolean;
}

export function createExecutionContext(repoRoot = resolve(import.meta.dir, "../..")): ExecutionContext {
  return {
    repoRoot,
    log: (message: string) => {
      console.error(`[c64kit-mcp] ${message}`);
    },
    runCommand: (command: string, args: string[], cwd?: string): CommandResult => {
      const result = spawnSync(command, args, {
        cwd: cwd ?? repoRoot,
        encoding: "utf-8",
      });

      return {
        ok: (result.status ?? 1) === 0,
        code: result.status ?? 1,
        stdout: result.stdout ?? "",
        stderr: result.stderr ?? "",
      };
    },
    readText: (path: string): string => readFileSync(path, "utf-8"),
    exists: (path: string): boolean => existsSync(path),
  };
}
