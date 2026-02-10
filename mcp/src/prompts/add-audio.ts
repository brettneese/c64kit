import type { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import { z } from "zod";

export function registerAddAudioPrompt(server: McpServer): void {
  server.prompt(
    "c64kit_add_audio",
    "Add music/SFX to an existing project",
    {
      project_path: z.string(),
      sid_file: z.string().optional(),
    },
    async (args) => ({
      messages: [
        {
          role: "user",
          content: {
            type: "text",
            text: `Add audio to ${args.project_path}. Integrate SID voice abstraction, SFX engine, and music player.${args.sid_file ? ` Import ${args.sid_file}.` : ""}`,
          },
        },
      ],
    }),
  );
}
