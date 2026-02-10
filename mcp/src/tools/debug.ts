import { z } from "zod";

import type { ToolDescriptor, ToolModule } from "../registry";

export class DebugToolModule implements ToolModule {
  describeTools(): ToolDescriptor[] {
    return [
      {
        name: "c64kit_debug",
        description: "Debugging helpers (VIC registers, breakpoint command, raster hints)",
        inputSchema: {
          action: z.enum(["read_vic_registers", "set_breakpoint", "show_raster_timing"]),
          address: z.string().optional(),
          functionName: z.string().optional(),
        },
        invoke: async (args) => {
          const action = args.action as string;

          if (action === "set_breakpoint") {
            const addr = (args.address as string) ?? "c000";
            return {
              text: `Use VICE monitor command: break ${addr}`,
              structuredContent: { command: `break ${addr}` },
            };
          }

          if (action === "show_raster_timing") {
            return {
              text: "Target raster line defaults to 251 in c64kit game loop. Keep update+render under one frame budget.",
              structuredContent: {
                targetRaster: 251,
                palLines: 312,
                ntscLines: 263,
              },
            };
          }

          return {
            text: "VIC register block: $D000-$D02E. Common: $D011 ctrl1, $D012 raster, $D015 sprite enable, $D016 ctrl2.",
            structuredContent: {
              vicRegisters: ["$D011", "$D012", "$D015", "$D016", "$D018", "$D019", "$D01A"],
            },
          };
        },
      },
    ];
  }
}
