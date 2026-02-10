import { readFileSync, writeFileSync } from "fs";
import { basename } from "path";
import { PNG } from "pngjs";

export interface CharsetConvertResult {
  charCount: number;
  bytes: Uint8Array;
}

function luminance(r: number, g: number, b: number): number {
  return (r * 299 + g * 587 + b * 114) / 1000;
}

export function convertCharsetPng(inputPngPath: string, outputBinPath: string, outputHeaderPath: string): CharsetConvertResult {
  const png = PNG.sync.read(readFileSync(inputPngPath));

  if (png.width % 8 !== 0 || png.height % 8 !== 0) {
    throw new Error("Charset PNG dimensions must be multiples of 8");
  }

  const cols = png.width / 8;
  const rows = png.height / 8;
  const charCount = cols * rows;

  if (charCount > 256) {
    throw new Error(`Charset has ${charCount} characters, max is 256`);
  }

  const bytes = new Uint8Array(charCount * 8);
  let out = 0;

  for (let tileY = 0; tileY < rows; tileY++) {
    for (let tileX = 0; tileX < cols; tileX++) {
      for (let y = 0; y < 8; y++) {
        let rowByte = 0;
        for (let x = 0; x < 8; x++) {
          const px = tileX * 8 + x;
          const py = tileY * 8 + y;
          const i = (png.width * py + px) << 2;
          const a = png.data[i + 3];
          const bit = a > 32 && luminance(png.data[i], png.data[i + 1], png.data[i + 2]) > 127 ? 1 : 0;
          rowByte |= bit << (7 - x);
        }
        bytes[out++] = rowByte;
      }
    }
  }

  writeFileSync(outputBinPath, bytes);

  const symbolBase = basename(outputHeaderPath).replace(/\W+/g, "_").replace(/_h$/i, "").toUpperCase();
  const guard = `${symbolBase}_H`;

  writeFileSync(
    outputHeaderPath,
    [
      `#ifndef ${guard}`,
      `#define ${guard}`,
      "#include <stdint.h>",
      "",
      `#define ${symbolBase}_CHAR_COUNT ${charCount}`,
      `#define ${symbolBase}_BYTE_COUNT ${bytes.length}`,
      `extern const uint8_t ${symbolBase}_DATA[${bytes.length}];`,
      "",
      `#endif /* ${guard} */`,
      "",
    ].join("\n")
  );

  return { charCount, bytes };
}
