import type { McpServer, ResourceTemplate } from "@modelcontextprotocol/sdk/server/mcp.js";

const ERRORS: Record<string, string> = {
  memory_overlap: "Memory overlap detected. Fix memory.toml regions so code/screen/charset/sprites do not overlap.",
  vic_bank_violation: "VIC bank violation. Screen/charset/sprite data must sit inside selected 16KB VIC bank.",
  sprite_alignment: "Sprite data must be 64-byte aligned. Use C64KIT_SPRITE_ALIGNED and addresses divisible by 64.",
  color_clash: "Bitmap color clash detected. Reduce per-cell colors or allow clashes with override flag.",
};

export function registerErrorResources(server: McpServer, template: typeof ResourceTemplate): void {
  const errorTemplate = new template("c64kit://errors/{code}", {
    list: async () => ({
      resources: Object.keys(ERRORS).map((code) => ({
        name: `Error ${code}`,
        uri: `c64kit://errors/${code}`,
        mimeType: "text/plain",
      })),
    }),
  });

  server.resource("errors", errorTemplate, async (uri, variables) => {
    const code = String(variables.code ?? "");
    const text = ERRORS[code] ?? `Unknown error code: ${code}`;

    return {
      contents: [{
        uri: uri.href,
        mimeType: "text/plain",
        text,
      }],
    };
  });
}
