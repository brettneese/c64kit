import { readFileSync, writeFileSync } from "fs";
import { PNG } from "pngjs";

export type BitmapMode = "hires" | "multicolor";

export interface BitmapConvertOptions {
  mode: BitmapMode;
  allowClash?: boolean;
  clashMapPath?: string;
}

export interface BitmapConvertResult {
  bitmap: Uint8Array;
  screen: Uint8Array;
  color: Uint8Array;
  clashes: Array<{ cellX: number; cellY: number; colors: number[] }>;
}

const C64_PALETTE: [number, number, number][] = [
  [0, 0, 0], [255, 255, 255], [136, 0, 0], [170, 255, 238],
  [204, 68, 204], [0, 204, 85], [0, 0, 170], [238, 238, 119],
  [221, 136, 85], [102, 68, 0], [255, 119, 119], [51, 51, 51],
  [119, 119, 119], [170, 255, 102], [0, 136, 255], [187, 187, 187],
];

function nearestColorIndex(r: number, g: number, b: number): number {
  let best = 0;
  let bestDist = Number.MAX_SAFE_INTEGER;
  for (let i = 0; i < C64_PALETTE.length; i++) {
    const [pr, pg, pb] = C64_PALETTE[i];
    const dr = r - pr;
    const dg = g - pg;
    const db = b - pb;
    const dist = dr * dr + dg * dg + db * db;
    if (dist < bestDist) {
      bestDist = dist;
      best = i;
    }
  }
  return best;
}

function pngToIndexed(png: PNG): Uint8Array {
  const out = new Uint8Array(png.width * png.height);
  for (let i = 0, p = 0; i < png.data.length; i += 4, p++) {
    if (png.data[i + 3] < 32) {
      out[p] = 0;
    } else {
      out[p] = nearestColorIndex(png.data[i], png.data[i + 1], png.data[i + 2]);
    }
  }
  return out;
}

function topColors(colors: number[], max: number): number[] {
  const freq = new Map<number, number>();
  for (const c of colors) freq.set(c, (freq.get(c) ?? 0) + 1);
  return [...freq.entries()]
    .sort((a, b) => b[1] - a[1])
    .slice(0, max)
    .map(([c]) => c);
}

function encodeHires(indexed: Uint8Array, width: number, height: number): BitmapConvertResult {
  const bitmap = new Uint8Array(8000);
  const screen = new Uint8Array(1000);
  const color = new Uint8Array(1000);
  const clashes: Array<{ cellX: number; cellY: number; colors: number[] }> = [];

  for (let cy = 0; cy < 25; cy++) {
    for (let cx = 0; cx < 40; cx++) {
      const cellColors: number[] = [];

      for (let py = 0; py < 8; py++) {
        for (let px = 0; px < 8; px++) {
          const x = cx * 8 + px;
          const y = cy * 8 + py;
          cellColors.push(indexed[y * width + x]);
        }
      }

      const colorsInCell = [...new Set(cellColors)];
      if (colorsInCell.length > 2) {
        clashes.push({ cellX: cx, cellY: cy, colors: colorsInCell });
      }

      const [bg = 0, fg = 1] = topColors(cellColors, 2);
      screen[cy * 40 + cx] = ((fg & 0x0f) << 4) | (bg & 0x0f);

      for (let py = 0; py < 8; py++) {
        let rowByte = 0;
        for (let px = 0; px < 8; px++) {
          const x = cx * 8 + px;
          const y = cy * 8 + py;
          const c = indexed[y * width + x];
          if (c === fg) rowByte |= 1 << (7 - px);
        }
        const bitmapOffset = (cy * 40 + cx) * 8 + py;
        bitmap[bitmapOffset] = rowByte;
      }
    }
  }

  return { bitmap, screen, color, clashes };
}

function encodeMulticolor(indexed: Uint8Array, width: number, height: number): BitmapConvertResult {
  const bitmap = new Uint8Array(8000);
  const screen = new Uint8Array(1000);
  const color = new Uint8Array(1000);
  const clashes: Array<{ cellX: number; cellY: number; colors: number[] }> = [];

  for (let cy = 0; cy < 25; cy++) {
    for (let cx = 0; cx < 40; cx++) {
      const colors: number[] = [];
      for (let py = 0; py < 8; py++) {
        for (let px = 0; px < 4; px++) {
          const x = cx * 4 + px;
          const y = cy * 8 + py;
          colors.push(indexed[y * width + x]);
        }
      }

      const colorsInCell = [...new Set(colors)];
      if (colorsInCell.length > 4) {
        clashes.push({ cellX: cx, cellY: cy, colors: colorsInCell });
      }

      const [bg = 0, c1 = 1, c2 = 2, c3 = 3] = topColors(colors, 4);
      screen[cy * 40 + cx] = ((c1 & 0x0f) << 4) | (c2 & 0x0f);
      color[cy * 40 + cx] = c3 & 0x0f;

      for (let py = 0; py < 8; py++) {
        let rowByte = 0;
        for (let px = 0; px < 4; px++) {
          const x = cx * 4 + px;
          const y = cy * 8 + py;
          const c = indexed[y * width + x];
          let code = 0;
          if (c === c1) code = 1;
          else if (c === c2) code = 2;
          else if (c === c3) code = 3;
          rowByte |= code << (6 - px * 2);
        }
        const bitmapOffset = (cy * 40 + cx) * 8 + py;
        bitmap[bitmapOffset] = rowByte;
      }

      if (cy === 0 && cx === 0) {
        screen[0] = ((c1 & 0x0f) << 4) | (c2 & 0x0f);
        color[0] = c3 & 0x0f;
        void bg;
      }
    }
  }

  return { bitmap, screen, color, clashes };
}

function writeClashMap(
  inputPngPath: string,
  outputPath: string,
  clashes: Array<{ cellX: number; cellY: number; colors: number[] }>,
  mode: BitmapMode
): void {
  const src = PNG.sync.read(readFileSync(inputPngPath));
  const map = new PNG({ width: src.width, height: src.height });

  for (let i = 0; i < src.data.length; i += 4) {
    map.data[i] = (src.data[i] * 35) >> 7;
    map.data[i + 1] = (src.data[i + 1] * 35) >> 7;
    map.data[i + 2] = (src.data[i + 2] * 35) >> 7;
    map.data[i + 3] = 255;
  }

  const cellW = mode === "hires" ? 8 : 4;
  const cellH = 8;

  for (const clash of clashes) {
    const ox = clash.cellX * cellW;
    const oy = clash.cellY * cellH;
    for (let y = 0; y < cellH; y++) {
      for (let x = 0; x < cellW; x++) {
        const px = ox + x;
        const py = oy + y;
        const idx = (map.width * py + px) << 2;
        const border = y === 0 || y === cellH - 1 || x === 0 || x === cellW - 1;
        map.data[idx] = 255;
        map.data[idx + 1] = border ? 255 : 0;
        map.data[idx + 2] = 0;
        map.data[idx + 3] = 255;
      }
    }
  }

  writeFileSync(outputPath, PNG.sync.write(map));
}

export function convertBitmapPng(
  inputPngPath: string,
  outputBitmapPath: string,
  outputScreenPath: string,
  outputColorPath: string,
  options: BitmapConvertOptions
): BitmapConvertResult {
  const png = PNG.sync.read(readFileSync(inputPngPath));
  const indexed = pngToIndexed(png);

  let result: BitmapConvertResult;
  if (options.mode === "hires") {
    if (png.width !== 320 || png.height !== 200) {
      throw new Error("Hires bitmap must be 320x200");
    }
    result = encodeHires(indexed, png.width, png.height);
  } else {
    if (png.width !== 160 || png.height !== 200) {
      throw new Error("Multicolor bitmap must be 160x200");
    }
    result = encodeMulticolor(indexed, png.width, png.height);
  }

  if (result.clashes.length > 0 && !options.allowClash) {
    if (options.clashMapPath) {
      writeClashMap(inputPngPath, options.clashMapPath, result.clashes, options.mode);
    }
    const preview = result.clashes.slice(0, 10).map((c) => `(${c.cellX},${c.cellY})`).join(", ");
    throw new Error(`Color clash detected in ${result.clashes.length} cells: ${preview}`);
  }

  if (options.clashMapPath) {
    writeClashMap(inputPngPath, options.clashMapPath, result.clashes, options.mode);
  }

  writeFileSync(outputBitmapPath, result.bitmap);
  writeFileSync(outputScreenPath, result.screen);
  writeFileSync(outputColorPath, result.color);

  return result;
}
