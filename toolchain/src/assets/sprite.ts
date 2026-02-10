import { readFileSync, writeFileSync } from "fs";
import { basename } from "path";
import { PNG } from "pngjs";

export interface SpriteConvertOptions {
  multicolor?: boolean;
  frameWidth?: 24 | 12;
  frameHeight?: 21;
  colorMap?: [number, number, number, number];
}

function parsePng(path: string): PNG {
  return PNG.sync.read(readFileSync(path));
}

function colorDistanceSq(r: number, g: number, b: number, palette: readonly [number, number, number][]): number[] {
  return palette.map(([pr, pg, pb]) => {
    const dr = r - pr;
    const dg = g - pg;
    const db = b - pb;
    return dr * dr + dg * dg + db * db;
  });
}

const C64_PALETTE: [number, number, number][] = [
  [0, 0, 0], [255, 255, 255], [136, 0, 0], [170, 255, 238],
  [204, 68, 204], [0, 204, 85], [0, 0, 170], [238, 238, 119],
  [221, 136, 85], [102, 68, 0], [255, 119, 119], [51, 51, 51],
  [119, 119, 119], [170, 255, 102], [0, 136, 255], [187, 187, 187],
];

function nearestC64ColorIndex(r: number, g: number, b: number): number {
  const distances = colorDistanceSq(r, g, b, C64_PALETTE);
  let best = 0;
  for (let i = 1; i < distances.length; i++) {
    if (distances[i] < distances[best]) best = i;
  }
  return best;
}

function getPixelIndex(png: PNG, x: number, y: number): number {
  const i = (png.width * y + x) << 2;
  const a = png.data[i + 3];
  if (a < 32) return 0;
  return nearestC64ColorIndex(png.data[i], png.data[i + 1], png.data[i + 2]);
}

function encodeHiresFrame(png: PNG, offsetX: number, offsetY: number): Uint8Array {
  const out = new Uint8Array(64);
  let outIdx = 0;

  for (let y = 0; y < 21; y++) {
    for (let byte = 0; byte < 3; byte++) {
      let v = 0;
      for (let bit = 0; bit < 8; bit++) {
        const x = byte * 8 + bit;
        const c = getPixelIndex(png, offsetX + x, offsetY + y);
        if (c !== 0) v |= 1 << (7 - bit);
      }
      out[outIdx++] = v;
    }
  }

  out[63] = 0;
  return out;
}

function encodeMulticolorFrame(png: PNG, offsetX: number, offsetY: number, sourceWidth: 12 | 24, colorMap: [number, number, number, number]): Uint8Array {
  const out = new Uint8Array(64);
  let outIdx = 0;

  for (let y = 0; y < 21; y++) {
    for (let byte = 0; byte < 3; byte++) {
      let v = 0;
      for (let p = 0; p < 4; p++) {
        const logicalX = byte * 4 + p;
        const px = sourceWidth === 12 ? logicalX : logicalX * 2;
        const c = getPixelIndex(png, offsetX + px, offsetY + y);

        let code = 0;
        if (c === colorMap[1]) code = 1;
        else if (c === colorMap[2]) code = 2;
        else if (c === colorMap[3]) code = 3;

        v |= code << (6 - p * 2);
      }
      out[outIdx++] = v;
    }
  }

  out[63] = 0;
  return out;
}

export function convertSpritePng(
  inputPngPath: string,
  outputBinPath: string,
  outputHeaderPath: string,
  options: SpriteConvertOptions = {}
): { frameCount: number; frameSize: number } {
  const png = parsePng(inputPngPath);
  const multicolor = options.multicolor ?? false;
  const frameWidth = options.frameWidth ?? 24;
  const frameHeight = options.frameHeight ?? 21;
  const colorMap: [number, number, number, number] = options.colorMap ?? [0, 1, 2, 3];

  if (frameHeight !== 21) throw new Error("Sprite frameHeight must be 21");
  if (frameWidth !== 12 && frameWidth !== 24) throw new Error("frameWidth must be 12 or 24");
  if (png.height % frameHeight !== 0 || png.width % frameWidth !== 0) {
    throw new Error(`Image ${png.width}x${png.height} is not divisible by frame ${frameWidth}x${frameHeight}`);
  }

  const cols = png.width / frameWidth;
  const rows = png.height / frameHeight;
  const frameCount = cols * rows;
  const frames: Uint8Array[] = [];

  for (let row = 0; row < rows; row++) {
    for (let col = 0; col < cols; col++) {
      const ox = col * frameWidth;
      const oy = row * frameHeight;
      frames.push(
        multicolor
          ? encodeMulticolorFrame(png, ox, oy, frameWidth, colorMap)
          : encodeHiresFrame(png, ox, oy)
      );
    }
  }

  const bin = new Uint8Array(frameCount * 64);
  frames.forEach((frame, i) => bin.set(frame, i * 64));
  writeFileSync(outputBinPath, bin);

  const symbolBase = basename(outputHeaderPath).replace(/\W+/g, "_").replace(/_h$/i, "").toUpperCase();
  const dataName = `${symbolBase}_DATA`;
  const headerGuard = `${symbolBase}_H`;

  const header = [
    `#ifndef ${headerGuard}`,
    `#define ${headerGuard}`,
    "#include <stdint.h>",
    "",
    `#define ${symbolBase}_FRAME_COUNT ${frameCount}`,
    `#define ${symbolBase}_FRAME_SIZE 64`,
    `extern const uint8_t ${dataName}[${bin.length}];`,
    "",
    `#endif /* ${headerGuard} */`,
    "",
  ].join("\n");

  writeFileSync(outputHeaderPath, header);

  return { frameCount, frameSize: 64 };
}
