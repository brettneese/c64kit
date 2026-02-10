import { basename } from "path";
import { readFileSync, writeFileSync } from "fs";

export interface SidImportResult {
  loadAddress: number;
  initAddress: number;
  playAddress: number;
  songCount: number;
  startSong: number;
  data: Uint8Array;
}

export interface SidImportOptions {
  requireRelocatable?: boolean;
}

function readBE16(data: Uint8Array, offset: number): number {
  return (data[offset] << 8) | data[offset + 1];
}

export function importSidFile(
  inputSidPath: string,
  outputBinPath: string,
  outputHeaderPath: string,
  options: SidImportOptions = {}
): SidImportResult {
  const raw = new Uint8Array(readFileSync(inputSidPath));

  if (raw.length < 124) {
    throw new Error("SID file too small to contain a valid header");
  }

  const magic = String.fromCharCode(raw[0], raw[1], raw[2], raw[3]);
  if (magic !== "PSID" && magic !== "RSID") {
    throw new Error("SID file must begin with PSID or RSID");
  }

  if (options.requireRelocatable && magic === "RSID") {
    throw new Error("RSID files are not relocatable for this pipeline");
  }

  const dataOffset = readBE16(raw, 6);
  let loadAddress = readBE16(raw, 8);
  const initAddress = readBE16(raw, 10);
  const playAddress = readBE16(raw, 12);
  const songCount = readBE16(raw, 14);
  const startSong = readBE16(raw, 16);

  if (dataOffset <= 0 || dataOffset >= raw.length) {
    throw new Error(`Invalid SID data offset: ${dataOffset}`);
  }

  let payload = raw.slice(dataOffset);
  if (loadAddress === 0) {
    if (payload.length < 2) {
      throw new Error("SID payload missing embedded load address");
    }
    loadAddress = payload[0] | (payload[1] << 8);
    payload = payload.slice(2);
  }

  writeFileSync(outputBinPath, payload);

  const symbolBase = basename(outputHeaderPath).replace(/\W+/g, "_").replace(/_h$/i, "").toUpperCase();
  const guard = `${symbolBase}_H`;

  const header = [
    `#ifndef ${guard}`,
    `#define ${guard}`,
    "#include <stdint.h>",
    "",
    `#define ${symbolBase}_LOAD_ADDRESS 0x${loadAddress.toString(16).padStart(4, "0")}`,
    `#define ${symbolBase}_INIT_ADDRESS 0x${initAddress.toString(16).padStart(4, "0")}`,
    `#define ${symbolBase}_PLAY_ADDRESS 0x${playAddress.toString(16).padStart(4, "0")}`,
    `#define ${symbolBase}_SONG_COUNT ${songCount}`,
    `#define ${symbolBase}_START_SONG ${startSong}`,
    `#define ${symbolBase}_DATA_SIZE ${payload.length}`,
    `extern const uint8_t ${symbolBase}_DATA[${payload.length}];`,
    "",
    `#endif /* ${guard} */`,
    "",
  ].join("\n");

  writeFileSync(outputHeaderPath, header);

  return {
    loadAddress,
    initAddress,
    playAddress,
    songCount,
    startSong,
    data: payload,
  };
}
