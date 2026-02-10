import { join } from "path";
import type { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";

import type { ExecutionContext } from "../context";

function readOrFallback(ctx: ExecutionContext, path: string): string {
  return ctx.exists(path) ? ctx.readText(path) : `Missing resource: ${path}`;
}

export function registerSdkResources(server: McpServer, ctx: ExecutionContext): void {
  server.resource("sdk-sprites", "c64kit://sdk/sprites", async (uri) => ({
    contents: [{
      uri: uri.href,
      mimeType: "text/markdown",
      text: readOrFallback(ctx, join(ctx.repoRoot, "sdk", "include", "c64kit", "sprites", "sprite.h")),
    }],
  }));

  server.resource("sdk-sid", "c64kit://sdk/sid", async (uri) => ({
    contents: [{
      uri: uri.href,
      mimeType: "text/markdown",
      text: [
        readOrFallback(ctx, join(ctx.repoRoot, "sdk", "include", "c64kit", "hw", "sid.h")),
        "",
        readOrFallback(ctx, join(ctx.repoRoot, "sdk", "include", "c64kit", "music", "voice.h")),
      ].join("\n"),
    }],
  }));

  server.resource("sdk-vic", "c64kit://sdk/vic", async (uri) => ({
    contents: [{
      uri: uri.href,
      mimeType: "text/markdown",
      text: readOrFallback(ctx, join(ctx.repoRoot, "sdk", "include", "c64kit", "hw", "vic.h")),
    }],
  }));

  server.resource("sdk-game-loop", "c64kit://sdk/game-loop", async (uri) => ({
    contents: [{
      uri: uri.href,
      mimeType: "text/markdown",
      text: readOrFallback(ctx, join(ctx.repoRoot, "sdk", "include", "c64kit", "game", "loop.h")),
    }],
  }));
}
