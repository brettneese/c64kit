import { describe, expect, test } from "bun:test";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join } from "path";
import { PNG } from "pngjs";

import { compareScreenshots } from "./test/screenshot";
import { loadSymbolsFromMap } from "./debug/breakpoints";

function writePng(path: string, color: [number, number, number, number]): void {
  const png = new PNG({ width: 4, height: 4 });
  for (let i = 0; i < png.data.length; i += 4) {
    png.data[i] = color[0];
    png.data[i + 1] = color[1];
    png.data[i + 2] = color[2];
    png.data[i + 3] = color[3];
  }
  writeFileSync(path, PNG.sync.write(png));
}

describe("phase 6 tooling", () => {
  test("screenshot compare detects changed pixels", () => {
    const dir = mkdtempSync(join(tmpdir(), "c64kit-phase6-shot-"));
    const baseline = join(dir, "baseline.png");
    const current = join(dir, "current.png");
    const diff = join(dir, "diff.png");

    try {
      writePng(baseline, [0, 0, 0, 255]);
      writePng(current, [255, 0, 0, 255]);

      const result = compareScreenshots(current, baseline, { diffPath: diff, tolerance: 0 });
      expect(result.matched).toBe(false);
      expect(result.changedPixels).toBeGreaterThan(0);
      expect(readFileSync(diff).length).toBeGreaterThan(0);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test("map symbol loader extracts function symbols", () => {
    const dir = mkdtempSync(join(tmpdir(), "c64kit-phase6-map-"));
    const mapPath = join(dir, "game.map");

    try {
      writeFileSync(
        mapPath,
        [
          "     80d      80d       c8     1         /tmp/game.o:(.text.main)",
          "     80d      80d       c8     1                 main",
          "     9d7      9d7        6     1                 exit",
        ].join("\n"),
      );

      const symbols = loadSymbolsFromMap(mapPath);
      expect(symbols.main).toBe(0x80d);
      expect(symbols.exit).toBe(0x9d7);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });
});
