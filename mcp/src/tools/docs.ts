import { z } from "zod";

import type { ToolDescriptor, ToolModule } from "../registry";

function tailLines(text: string, max = 16): string {
  return text.trim().split(/\r?\n/).slice(0, max).join("\n");
}

export class DocsToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_docs",
        description: "Query SDK docs/source snippets",
        inputSchema: {
          query: z.string(),
        },
        invoke: async (args, ctx) => {
          const query = args.query as string;
          const result = ctx.runCommand(
            "rg",
            ["-n", "--max-count", "12", query, "sdk/include", "docs/plan", "README.md"],
            ctx.repoRoot,
          );

          return {
            text: result.ok ? tailLines(result.stdout, 20) : `No docs found for query: ${query}`,
            structuredContent: { query, found: result.ok },
            isError: !result.ok,
          };
        },
      },
    ];
  }
}
