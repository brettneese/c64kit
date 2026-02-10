import { basename } from "path";
import { readFileSync, writeFileSync } from "fs";

export type CartridgeType = "8k" | "16k";

function be16(value: number): Uint8Array {
  return new Uint8Array([(value >> 8) & 0xff, value & 0xff]);
}

function be32(value: number): Uint8Array {
  return new Uint8Array([
    (value >> 24) & 0xff,
    (value >> 16) & 0xff,
    (value >> 8) & 0xff,
    value & 0xff,
  ]);
}

function buildCrtHeader(name: string): Uint8Array {
  const header = new Uint8Array(0x40);
  const magic = "C64 CARTRIDGE   ";
  for (let i = 0; i < magic.length; i++) {
    header[i] = magic.charCodeAt(i);
  }

  header.set(be32(0x40), 0x10);
  header.set(be16(0x0100), 0x14);
  header.set(be16(0x0000), 0x16);

  const title = name.slice(0, 32).padEnd(32, " ");
  for (let i = 0; i < 32; i++) {
    header[0x20 + i] = title.charCodeAt(i);
  }

  return header;
}

function buildChip(bank: number, loadAddress: number, data: Uint8Array): Uint8Array {
  const header = new Uint8Array(0x10);
  header[0] = 0x43; // C
  header[1] = 0x48; // H
  header[2] = 0x49; // I
  header[3] = 0x50; // P

  header.set(be32(0x10 + data.length), 0x04);
  header.set(be16(0x0000), 0x08);
  header.set(be16(bank), 0x0A);
  header.set(be16(loadAddress), 0x0C);
  header.set(be16(data.length), 0x0E);

  const packet = new Uint8Array(header.length + data.length);
  packet.set(header, 0);
  packet.set(data, header.length);
  return packet;
}

function readPrgPayload(prgPath: string): Uint8Array {
  const file = new Uint8Array(readFileSync(prgPath));
  if (file.length < 2) {
    throw new Error("PRG file too small");
  }
  return file.slice(2);
}

export function createCartridge(prgPath: string, outputCrtPath: string, type: CartridgeType = "8k"): void {
  const payload = readPrgPayload(prgPath);
  const name = basename(outputCrtPath).replace(/\.crt$/i, "");

  const chunks: Uint8Array[] = [];
  chunks.push(buildCrtHeader(name));

  if (type === "8k") {
    const bank = new Uint8Array(0x2000);
    bank.fill(0xff);
    bank.set(payload.slice(0, Math.min(payload.length, bank.length)), 0);
    chunks.push(buildChip(0, 0x8000, bank));
  } else {
    const bank0 = new Uint8Array(0x2000);
    const bank1 = new Uint8Array(0x2000);
    bank0.fill(0xff);
    bank1.fill(0xff);

    bank0.set(payload.slice(0, Math.min(payload.length, 0x2000)), 0);
    if (payload.length > 0x2000) {
      bank1.set(payload.slice(0x2000, Math.min(payload.length, 0x4000)), 0);
    }

    chunks.push(buildChip(0, 0x8000, bank0));
    chunks.push(buildChip(0, 0xA000, bank1));
  }

  const size = chunks.reduce((sum, chunk) => sum + chunk.length, 0);
  const out = new Uint8Array(size);
  let offset = 0;
  for (const chunk of chunks) {
    out.set(chunk, offset);
    offset += chunk.length;
  }

  writeFileSync(outputCrtPath, out);
}
