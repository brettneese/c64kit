import { mkdirSync, writeFileSync } from "fs";
import { join, resolve } from "path";
import { z } from "zod";

import type { ToolDescriptor, ToolModule } from "../registry";

function templateSource(kind: string): string {
  if (kind === "scrolling_text") {
    return `#include <c64kit/c64kit.h>\n\nint main(void) {\n    vic_set_border_color(C64_BLUE);\n    vic_set_bg_color(C64_BLUE);\n    text_clear_screen(32, C64_LIGHT_BLUE);\n    text_put_string(3, 12, \"SCROLLING TEXT TEMPLATE\", C64_WHITE);\n    for (;;) {}\n    return 0;\n}\n`;
  }

  if (kind === "sprite_scene") {
    return `#include <c64kit/c64kit.h>\n\nint main(void) {\n    vic_set_border_color(C64_BLACK);\n    vic_set_bg_color(C64_DARK_GRAY);\n    text_clear_screen(32, C64_LIGHT_GRAY);\n    text_put_string(2, 2, \"SPRITE SCENE TEMPLATE\", C64_WHITE);\n    for (;;) {}\n    return 0;\n}\n`;
  }

  return `#include <c64kit/c64kit.h>\n\nint main(void) {\n    text_clear_screen(32, C64_LIGHT_BLUE);\n    text_put_string(10, 12, \"NEW C64KIT GAME\", C64_WHITE);\n    for (;;) {}\n    return 0;\n}\n`;
}

export class TemplateToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_template",
        description: "Generate code templates from c64kit patterns",
        inputSchema: {
          kind: z.enum(["basic_game", "scrolling_text", "sprite_scene"]),
          path: z.string().optional(),
          filename: z.string().optional(),
        },
        invoke: async (args, ctx) => {
          const kind = args.kind as string;
          const projectPath = resolve(ctx.repoRoot, (args.path as string) ?? "examples/hello_world");
          const filename = (args.filename as string) ?? `generated_${kind}.c`;
          const outPath = join(projectPath, "src", filename);

          mkdirSync(join(projectPath, "src"), { recursive: true });
          writeFileSync(outPath, templateSource(kind));

          return {
            text: `Template ${kind} generated at ${outPath}`,
            structuredContent: { kind, outPath },
          };
        },
      },
    ];
  }
}
