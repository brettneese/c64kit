export interface DslSpritesheet {
  image: string;
  frames: number;
  fps: number;
}

export interface DslAnimationMap {
  [name: string]: DslSpritesheet;
}

export interface DslSprite {
  image: string;
  position: { x: number; y: number };
  multicolor?: boolean;
  animations?: DslAnimationMap;
}

export interface DslGame {
  name: string;
  sprites: DslSprite[];
  backgroundColor?: string;
}

export function sprite(definition: DslSprite): DslSprite {
  return definition;
}

export function spritesheet(image: string, options: { frames: number; fps: number }): DslSpritesheet {
  return {
    image,
    frames: options.frames,
    fps: options.fps,
  };
}

function colorEnum(name: string | undefined): string {
  const value = (name ?? "BLACK").toUpperCase().replace(/[^A-Z0-9_]/g, "_");
  return `C64_${value}`;
}

function validateGame(game: DslGame): string[] {
  const errors: string[] = [];

  if (!game.name || game.name.trim().length === 0) {
    errors.push("Game name is required");
  }

  if (game.sprites.length > 24) {
    errors.push("Sprite count exceeds practical multiplexer limit (24)");
  }

  for (const [index, spriteDef] of game.sprites.entries()) {
    if (spriteDef.position.x < 0 || spriteDef.position.x > 511) {
      errors.push(`Sprite ${index} x position out of range: ${spriteDef.position.x}`);
    }
    if (spriteDef.position.y < 0 || spriteDef.position.y > 255) {
      errors.push(`Sprite ${index} y position out of range: ${spriteDef.position.y}`);
    }
  }

  return errors;
}

export function compileGameDsl(game: DslGame): { cSource: string; errors: string[] } {
  const errors = validateGame(game);
  if (errors.length > 0) {
    return { cSource: "", errors };
  }

  const lines: string[] = [];
  lines.push("#include <c64kit/c64kit.h>");
  lines.push("");
  lines.push("int main(void) {");
  lines.push(`    vic_set_bg_color(${colorEnum(game.backgroundColor)});`);
  lines.push(`    text_clear_screen(32, ${colorEnum(game.backgroundColor)});`);
  lines.push(`    text_put_string(2, 1, \"${game.name.toUpperCase()}\", C64_WHITE);`);

  for (const [index, sp] of game.sprites.entries()) {
    lines.push(`    text_put_string(2, ${3 + index}, \"SPRITE ${index}: ${sp.image}\", C64_LIGHT_GREEN);`);
    lines.push(`    sprite_set_position(${Math.min(index, 7)}, ${sp.position.x}, ${sp.position.y});`);
    lines.push(`    sprite_set_multicolor(${Math.min(index, 7)}, ${sp.multicolor ? "true" : "false"});`);
  }

  lines.push("    for (;;) {};");
  lines.push("    return 0;");
  lines.push("}");

  return {
    cSource: lines.join("\n"),
    errors,
  };
}
