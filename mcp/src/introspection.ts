import { readdirSync, readFileSync } from "fs";
import { join, resolve } from "path";

export interface IntrospectionResponse {
  available_sprites: number[];
  used_sprites: number[];
  api_functions: string[];
  constraints: {
    max_hardware: number;
    multiplexer_max: number;
    data_alignment: number;
  };
  current_memory: {
    sprite_data_at: string;
    bytes_used: number;
    bytes_free: number;
  };
}

function scanUsedSprites(srcDir: string): number[] {
  const used = new Set<number>();

  if (!srcDir) {
    return [];
  }

  const files = readdirSync(srcDir).filter((file) => file.endsWith(".c"));
  for (const file of files) {
    const content = readFileSync(join(srcDir, file), "utf-8");
    const regex = /sprite_(?:enable|set_position|set_color|set_data_address)\s*\(\s*(\d+)/g;
    let match: RegExpExecArray | null;
    while ((match = regex.exec(content)) !== null) {
      used.add(parseInt(match[1], 10));
    }
  }

  return [...used].sort((a, b) => a - b);
}

function parseMemoryUsage(reportPath: string): { used: number; free: number } {
  try {
    const content = readFileSync(reportPath, "utf-8");
    const usedMatch = content.match(/Used:\s+(\d+)\s+bytes/);
    const freeMatch = content.match(/Free:\s+(\d+)\s+bytes/);
    return {
      used: usedMatch ? parseInt(usedMatch[1], 10) : 0,
      free: freeMatch ? parseInt(freeMatch[1], 10) : 0,
    };
  } catch {
    return { used: 0, free: 0 };
  }
}

export function introspectProject(projectPath: string): IntrospectionResponse {
  const absProject = resolve(projectPath);
  const used = scanUsedSprites(join(absProject, "src"));
  const available = Array.from({ length: 8 }, (_, i) => i).filter((s) => !used.includes(s));
  const mem = parseMemoryUsage(join(absProject, "build", "memory-report.txt"));

  return {
    available_sprites: available,
    used_sprites: used,
    api_functions: [
      "sprite_enable()",
      "sprite_set_position()",
      "sprite_set_data_address()",
      "multiplexer_begin_frame()",
      "sprite_anim_tick()",
    ],
    constraints: {
      max_hardware: 8,
      multiplexer_max: 24,
      data_alignment: 64,
    },
    current_memory: {
      sprite_data_at: "0x2800",
      bytes_used: mem.used,
      bytes_free: mem.free,
    },
  };
}
