import { describe, expect, test } from "bun:test";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { join } from "path";

import { convertTilemapTmx } from "./assets/tilemap";
import { compileGameDsl } from "./dsl/compiler";
import { explainCompilerError } from "./errors/explain";
import { createCartridge } from "./cartridge/crt";

describe("phase 8 advanced toolchain", () => {
  test("tilemap converter outputs tile/color/collision binaries", () => {
    const dir = mkdtempSync(join(tmpdir(), "c64kit-phase8-tmx-"));
    const tmxPath = join(dir, "map.tmx");
    const tilesOut = join(dir, "tiles.bin");
    const colorsOut = join(dir, "colors.bin");
    const collOut = join(dir, "collision.bin");
    const headerOut = join(dir, "map.h");

    try {
      writeFileSync(
        tmxPath,
        [
          '<map width="4" height="2" tilewidth="8" tileheight="8">',
          '  <layer name="Ground">',
          '    <data encoding="csv">1,2,3,4,5,6,7,8</data>',
          '  </layer>',
          '  <layer name="collision">',
          '    <data encoding="csv">0,1,0,1,0,0,1,0</data>',
          '  </layer>',
          '</map>',
        ].join("\n"),
      );

      const result = convertTilemapTmx(tmxPath, tilesOut, colorsOut, collOut, headerOut);
      expect(result.width).toBe(4);
      expect(result.height).toBe(2);
      expect(readFileSync(tilesOut).length).toBe(8);
      expect(readFileSync(collOut)[1]).toBe(1);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });

  test("dsl compiler produces C and validates sprite constraints", () => {
    const good = compileGameDsl({
      name: "dsl demo",
      sprites: [{ image: "hero.png", position: { x: 160, y: 100 }, multicolor: true }],
      backgroundColor: "blue",
    });

    const bad = compileGameDsl({
      name: "",
      sprites: [{ image: "bad.png", position: { x: -1, y: 999 } }],
      backgroundColor: "black",
    });

    expect(good.errors.length).toBe(0);
    expect(good.cSource).toContain("vic_set_bg_color");
    expect(bad.errors.length).toBeGreaterThan(0);
  });

  test("error explanation maps known diagnostics", () => {
    const mapped = explainCompilerError("Memory overlap: code overlaps with charset");
    expect(mapped.length).toBeGreaterThan(0);
    expect(mapped[0]).toContain("memory_overlap");
  });

  test("cartridge creator writes CRT image", () => {
    const dir = mkdtempSync(join(tmpdir(), "c64kit-phase8-crt-"));
    const prgPath = join(dir, "game.prg");
    const crtPath = join(dir, "game.crt");

    try {
      const prg = new Uint8Array(2 + 1024);
      prg[0] = 0x01;
      prg[1] = 0x08;
      for (let i = 2; i < prg.length; i++) {
        prg[i] = i & 0xff;
      }
      writeFileSync(prgPath, prg);

      createCartridge(prgPath, crtPath, "8k");
      const crt = readFileSync(crtPath);
      expect(crt.slice(0, 16).toString("ascii")).toContain("C64 CARTRIDGE");
      expect(crt.length).toBeGreaterThan(0x40);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });
});
