import { basename } from "path";
import { readFileSync, writeFileSync } from "fs";

export interface TilemapConvertOptions {
  layerName?: string;
  defaultColor?: number;
}

export interface TilemapConvertResult {
  width: number;
  height: number;
  tiles: Uint8Array;
  colors: Uint8Array;
  collision: Uint8Array;
}

function parseAttribute(tag: string, attr: string): string | null {
  const match = tag.match(new RegExp(`${attr}="([^"]+)"`));
  return match ? match[1] : null;
}

function parseCsvData(csv: string): number[] {
  return csv
    .replace(/\r/g, "")
    .split(/[\n,]/)
    .map((token) => token.trim())
    .filter((token) => token.length > 0)
    .map((token) => parseInt(token, 10));
}

export function convertTilemapTmx(
  inputTmxPath: string,
  outputScreenPath: string,
  outputColorPath: string,
  outputCollisionPath: string,
  outputHeaderPath: string,
  options: TilemapConvertOptions = {},
): TilemapConvertResult {
  const tmx = readFileSync(inputTmxPath, "utf-8");

  const mapTag = tmx.match(/<map\s+[^>]+>/)?.[0];
  if (!mapTag) {
    throw new Error("Invalid TMX: missing <map> tag");
  }

  const width = parseInt(parseAttribute(mapTag, "width") ?? "0", 10);
  const height = parseInt(parseAttribute(mapTag, "height") ?? "0", 10);
  if (!width || !height) {
    throw new Error("Invalid TMX: width/height missing");
  }

  const layerRegex = /<layer\s+[^>]*name="([^"]+)"[^>]*>([\s\S]*?)<\/layer>/g;
  const layers: Record<string, number[]> = {};
  let layerMatch: RegExpExecArray | null;
  while ((layerMatch = layerRegex.exec(tmx)) !== null) {
    const name = layerMatch[1];
    const body = layerMatch[2];
    const csv = body.match(/<data[^>]*encoding="csv"[^>]*>([\s\S]*?)<\/data>/)?.[1];
    if (csv) {
      layers[name] = parseCsvData(csv);
    }
  }

  const tileLayerName = options.layerName ?? Object.keys(layers)[0] ?? "";
  const tileValues = layers[tileLayerName];
  if (!tileValues) {
    throw new Error(`TMX layer not found: ${tileLayerName}`);
  }

  const total = width * height;
  if (tileValues.length < total) {
    throw new Error(`TMX layer ${tileLayerName} has ${tileValues.length} values, expected ${total}`);
  }

  const colorValues = layers.colors ?? layers.Colors;
  const collisionValues = layers.collision ?? layers.Collision;

  const tiles = new Uint8Array(total);
  const colors = new Uint8Array(total);
  const collision = new Uint8Array(total);

  for (let i = 0; i < total; i++) {
    const gid = tileValues[i] || 0;
    tiles[i] = (gid > 0 ? gid - 1 : 0) & 0xff;

    if (colorValues && i < colorValues.length) {
      const cg = colorValues[i] || 0;
      colors[i] = (cg > 0 ? cg - 1 : 0) & 0x0f;
    } else {
      colors[i] = (options.defaultColor ?? 1) & 0x0f;
    }

    if (collisionValues && i < collisionValues.length) {
      collision[i] = collisionValues[i] > 0 ? 1 : 0;
    }
  }

  writeFileSync(outputScreenPath, tiles);
  writeFileSync(outputColorPath, colors);
  writeFileSync(outputCollisionPath, collision);

  const base = basename(outputHeaderPath).replace(/\W+/g, "_").replace(/_h$/i, "").toUpperCase();
  const guard = `${base}_H`;

  const header = [
    `#ifndef ${guard}`,
    `#define ${guard}`,
    "#include <stdint.h>",
    "",
    `#define ${base}_WIDTH ${width}`,
    `#define ${base}_HEIGHT ${height}`,
    `#define ${base}_SIZE ${total}`,
    `extern const uint8_t ${base}_TILES[${total}];`,
    `extern const uint8_t ${base}_COLORS[${total}];`,
    `extern const uint8_t ${base}_COLLISION[${total}];`,
    "",
    `#endif /* ${guard} */`,
    "",
  ].join("\n");

  writeFileSync(outputHeaderPath, header);

  return {
    width,
    height,
    tiles,
    colors,
    collision,
  };
}
