import { resolve } from "path";
import { z } from "zod";

import { introspectProject } from "../introspection";
import type { ToolDescriptor, ToolModule } from "../registry";

export class IntrospectToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_introspect",
        description: "Query capabilities and current project state",
        inputSchema: {
          query: z.string(),
          path: z.string().optional(),
        },
        invoke: async (args, ctx) => {
          const path = resolve(ctx.repoRoot, (args.path as string) ?? "examples/graphics_demo");
          const response = introspectProject(path);

          return {
            text: `Introspection for: ${(args.query as string) ?? "state"}`,
            structuredContent: {
              query: (args.query as string) ?? "state",
              response,
            },
          };
        },
      },
    ];
  }
}
