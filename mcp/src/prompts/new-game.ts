import type { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { z } from "zod";

export function registerNewGamePrompt(server: McpServer): void {
  server.prompt(
    "c64kit_new_game",
    "Bootstrap a new game project with guided setup",
    {
      game_name: z.string(),
      path: z.string().optional(),
    },
    async (args) => ({
      messages: [
        {
          role: "user",
          content: {
            type: "text",
            text: `Create a new c64kit project named ${args.game_name} at ${args.path ?? "./"}. Include memory.toml and a starter main.c using typed APIs.`,
          },
        },
      ],
    }),
  );
}
