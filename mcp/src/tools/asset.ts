import { resolve } from "path";
import { z } from "zod";

import type { ToolDescriptor, ToolModule } from "../registry";

function requiredString(args: Record<string, unknown>, key: string): string {
  const value = args[key];
  if (typeof value !== "string" || value.length === 0) {
    throw new Error(`Missing required argument: ${key}`);
  }
  return value;
}

function buildArgs(args: Record<string, unknown>, repoRoot: string): string[] {
  const kind = args.kind as string;
  const input = resolve(repoRoot, requiredString(args, "input"));

  if (kind === "sprite") {
    return [
      "run",
      "toolchain/src/cli.ts",
      "asset",
      "sprite",
      input,
      resolve(repoRoot, requiredString(args, "outputBin")),
      resolve(repoRoot, requiredString(args, "outputHeader")),
      (args.mode as string) ?? "hires",
    ];
  }

  if (kind === "charset") {
    return [
      "run",
      "toolchain/src/cli.ts",
      "asset",
      "charset",
      input,
      resolve(repoRoot, requiredString(args, "outputBin")),
      resolve(repoRoot, requiredString(args, "outputHeader")),
    ];
  }

  if (kind === "bitmap") {
    return [
      "run",
      "toolchain/src/cli.ts",
      "asset",
      "bitmap",
      input,
      resolve(repoRoot, requiredString(args, "outputBin")),
      resolve(repoRoot, requiredString(args, "outputScreen")),
      resolve(repoRoot, requiredString(args, "outputColor")),
      (args.mode as string) ?? "hires",
      ...(args.clashMap ? [resolve(repoRoot, args.clashMap as string)] : []),
    ];
  }

  if (kind === "tilemap") {
    return [
      "run",
      "toolchain/src/cli.ts",
      "asset",
      "tilemap",
      input,
      resolve(repoRoot, requiredString(args, "outputBin")),
      resolve(repoRoot, requiredString(args, "outputColor")),
      resolve(repoRoot, requiredString(args, "outputCollision")),
      resolve(repoRoot, requiredString(args, "outputHeader")),
    ];
  }

  return [
    "run",
    "toolchain/src/cli.ts",
    "asset",
    "music",
    input,
    resolve(repoRoot, requiredString(args, "outputBin")),
    resolve(repoRoot, requiredString(args, "outputHeader")),
  ];
}

export class AssetToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_asset",
        description: "Convert assets (sprite, charset, bitmap, music)",
        inputSchema: {
          kind: z.enum(["sprite", "charset", "bitmap", "music", "tilemap"]),
          input: z.string(),
          outputBin: z.string(),
          outputHeader: z.string().optional(),
          outputScreen: z.string().optional(),
          outputColor: z.string().optional(),
          outputCollision: z.string().optional(),
          mode: z.string().optional(),
          clashMap: z.string().optional(),
        },
        invoke: async (args, ctx) => {
          let commandArgs: string[];
          try {
            commandArgs = buildArgs(args, ctx.repoRoot);
          } catch (error) {
            return {
              text: (error as Error).message,
              isError: true,
            };
          }
          const result = ctx.runCommand("bun", commandArgs, ctx.repoRoot);
          return {
            text: result.ok ? `Asset conversion ok\n${result.stdout}` : `Asset conversion failed\n${result.stdout}\n${result.stderr}`,
            structuredContent: { kind: args.kind, exitCode: result.code },
            isError: !result.ok,
          };
        },
      },
    ];
  }
}
