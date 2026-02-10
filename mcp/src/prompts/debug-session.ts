import type { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { z } from "zod";

export function registerDebugSessionPrompt(server: McpServer): void {
  server.prompt(
    "c64kit_debug_session",
    "Start an interactive C64 debugging workflow",
    {
      project_path: z.string(),
      issue: z.string(),
    },
    async (args) => ({
      messages: [
        {
          role: "user",
          content: {
            type: "text",
            text: `Debug ${args.project_path}. Issue: ${args.issue}. Start with build, run headless in VICE, read relevant registers/memory, and report the smallest fix.`,
          },
        },
      ],
    }),
  );
}
