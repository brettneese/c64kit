import { join, resolve } from "path";
import type { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";

import type { ExecutionContext } from "../context";

function resourceText(ctx: ExecutionContext, path: string, fallback: string): string {
  return ctx.exists(path) ? ctx.readText(path) : fallback;
}

export function registerProjectResources(server: McpServer, ctx: ExecutionContext): void {
  server.resource("project-memory-map", "c64kit://project/memory-map", async (uri) => {
    const projectPath = resolve(ctx.repoRoot, "examples/graphics_demo");
    const text = resourceText(
      ctx,
      join(projectPath, "build", "memory-report.txt"),
      "No memory report yet. Run: bun run toolchain/src/cli.ts analyze <project>",
    );

    return {
      contents: [{
        uri: uri.href,
        mimeType: "text/plain",
        text,
      }],
    };
  });

  server.resource("project-budget", "c64kit://project/budget", async (uri) => {
    const projectPath = resolve(ctx.repoRoot, "examples/graphics_demo");
    const text = resourceText(
      ctx,
      join(projectPath, "build", "memory-report.txt"),
      "Budget unavailable until analyze has run.",
    );

    return {
      contents: [{
        uri: uri.href,
        mimeType: "text/plain",
        text,
      }],
    };
  });
}
