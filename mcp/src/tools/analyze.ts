import { resolve } from "path";
import { z } from "zod";

import type { ToolDescriptor, ToolModule } from "../registry";

function estimateRasterCycles(source: string): number {
  const nonEmpty = source
    .split(/\r?\n/)
    .map((line) => line.trim())
    .filter((line) => line.length > 0 && !line.startsWith("//") && !line.startsWith("/*"));

  return nonEmpty.length * 8;
}

export class AnalyzeToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_analyze",
        description: "Run static analysis (memory layout, raster estimate)",
        inputSchema: {
          kind: z.enum(["memory", "raster"]),
          path: z.string().optional(),
        },
        invoke: async (args, ctx) => {
          const kind = args.kind as string;
          const projectPath = resolve(ctx.repoRoot, (args.path as string) ?? "examples/graphics_demo");

          if (kind === "memory") {
            const result = ctx.runCommand("bun", ["run", "toolchain/src/cli.ts", "analyze", projectPath], ctx.repoRoot);
            return {
              text: result.ok ? `Memory analysis complete\n${result.stdout}` : `Memory analysis failed\n${result.stdout}\n${result.stderr}`,
              structuredContent: { projectPath, exitCode: result.code },
              isError: !result.ok,
            };
          }

          const srcPath = resolve(projectPath, "src", "main.c");
          const source = ctx.exists(srcPath) ? ctx.readText(srcPath) : "";
          const estimatedCycles = estimateRasterCycles(source);

          return {
            text: `Estimated update/render cost: ~${estimatedCycles} cycles/frame`,
            structuredContent: {
              projectPath,
              estimatedCycles,
              palFrameBudget: 19656,
              ntscFrameBudget: 17095,
            },
          };
        },
      },
    ];
  }
}
