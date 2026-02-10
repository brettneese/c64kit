import type { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { z } from "zod";

export function registerAddGraphicsPrompt(server: McpServer): void {
  server.prompt(
    "c64kit_add_graphics",
    "Add sprite/charset graphics to an existing project",
    {
      project_path: z.string(),
      style: z.string().optional(),
    },
    async (args) => ({
      messages: [
        {
          role: "user",
          content: {
            type: "text",
            text: `Add graphics to ${args.project_path}. Use c64kit sprite API, optional multiplexer, and charset loading. Style: ${args.style ?? "default"}.`,
          },
        },
      ],
    }),
  );
}
