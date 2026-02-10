import { join, resolve } from "path";
import { z } from "zod";

import type { ExecutionContext } from "../context";
import type { ToolDescriptor, ToolModule } from "../registry";

function tail(text: string, lines = 12): string {
  const split = text.trim().split(/\r?\n/);
  return split.slice(-lines).join("\n");
}

function findVice(ctx: ExecutionContext): string | null {
  const candidates = ["/opt/homebrew/bin/x64sc", "/usr/local/bin/x64sc", "/usr/bin/x64sc"];
  for (const candidate of candidates) {
    if (ctx.exists(candidate)) {
      return candidate;
    }
  }

  const which = ctx.runCommand("which", ["x64sc"]);
  if (which.ok && which.stdout.trim().length > 0) {
    return which.stdout.trim();
  }

  return null;
}

async function invokeProject(args: Record<string, unknown>, ctx: ExecutionContext) {
  const action = (args.action as string) ?? "build";
  const projectPath = resolve(ctx.repoRoot, (args.path as string) ?? "examples/hello_world");

  if (action === "test") {
    const test = ctx.runCommand("bun", ["test", "toolchain/"], ctx.repoRoot);
    return {
      text: test.ok ? `Tests completed\n${tail(test.stdout + "\n" + test.stderr)}` : `Tests failed\n${tail(test.stdout + "\n" + test.stderr)}`,
      structuredContent: { action, exitCode: test.code },
      isError: !test.ok,
    };
  }

  if (action === "run") {
    const build = ctx.runCommand("bun", ["run", "toolchain/src/cli.ts", "build", projectPath], ctx.repoRoot);
    if (!build.ok) {
      return {
        text: `Build failed:\n${tail(build.stdout + "\n" + build.stderr)}`,
        isError: true,
      };
    }

    const vice = findVice(ctx);
    if (!vice) {
      return { text: "VICE not found in PATH", isError: true };
    }

    const cycles = typeof args.cycles === "number" ? Math.max(1, Math.floor(args.cycles)) : 1_500_000;
    const prgPath = join(projectPath, "build", "game.prg");
    const run = ctx.runCommand(
      vice,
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
        "-warp",
        "-limitcycles",
        String(cycles),
      ],
      ctx.repoRoot,
    );

    return {
      text: `Run completed (exit ${run.code}, cycle-limited headless run expected).\n${tail(run.stdout + "\n" + run.stderr)}`,
      structuredContent: { action, projectPath, exitCode: run.code, cycles },
      isError: false,
    };
  }

  const commandArgs = ["run", "toolchain/src/cli.ts", action, projectPath];
  const result = ctx.runCommand("bun", commandArgs, ctx.repoRoot);

  return {
    text: result.ok
      ? `${action} completed for ${projectPath}\n${tail(result.stdout + "\n" + result.stderr)}`
      : `${action} failed for ${projectPath}\n${tail(result.stdout + "\n" + result.stderr)}`,
    structuredContent: { action, projectPath, exitCode: result.code },
    isError: !result.ok,
  };
}

export class ProjectToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_project",
        description: "Create/manage projects (init, build, run, test)",
        inputSchema: {
          action: z.enum(["init", "build", "run", "test"]),
          path: z.string().optional(),
          cycles: z.number().optional(),
        },
        invoke: async (args, ctx) => invokeProject(args, ctx),
      },
    ];
  }
}
