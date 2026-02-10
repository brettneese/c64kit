import { ViceMonitorClient } from "./vice-monitor";

export interface RegisterSnapshot {
  vic: Record<string, number>;
  sid: Record<string, number>;
  cia1: Record<string, number>;
  cia2: Record<string, number>;
}

function bytesToObject(bytes: Uint8Array, base: number): Record<string, number> {
  const out: Record<string, number> = {};
  for (let i = 0; i < bytes.length; i++) {
    out[`$${(base + i).toString(16).padStart(4, "0")}`] = bytes[i];
  }
  return out;
}

export async function snapshotRegisters(monitor: ViceMonitorClient): Promise<RegisterSnapshot> {
  const [vic, sid, cia1, cia2] = await Promise.all([
    monitor.readMemory(0xd000, 0x30),
    monitor.readMemory(0xd400, 0x20),
    monitor.readMemory(0xdc00, 0x10),
    monitor.readMemory(0xdd00, 0x10),
  ]);

  return {
    vic: bytesToObject(vic, 0xd000),
    sid: bytesToObject(sid, 0xd400),
    cia1: bytesToObject(cia1, 0xdc00),
    cia2: bytesToObject(cia2, 0xdd00),
  };
}

export async function inspectSprites(monitor: ViceMonitorClient): Promise<Array<{ index: number; x: number; y: number; enabled: boolean }>> {
  const pos = await monitor.readMemory(0xd000, 16);
  const highX = (await monitor.readMemory(0xd010, 1))[0] ?? 0;
  const enabled = (await monitor.readMemory(0xd015, 1))[0] ?? 0;

  const sprites: Array<{ index: number; x: number; y: number; enabled: boolean }> = [];
  for (let i = 0; i < 8; i++) {
    const x = pos[i * 2] | (((highX >> i) & 1) << 8);
    const y = pos[i * 2 + 1];
    sprites.push({
      index: i,
      x,
      y,
      enabled: ((enabled >> i) & 1) === 1,
    });
  }

  return sprites;
}

export function formatSnapshot(snapshot: RegisterSnapshot): string {
  return [
    "VIC-II Registers:",
    ...Object.entries(snapshot.vic).map(([k, v]) => `${k}: ${v.toString(16).padStart(2, "0")}`),
    "",
    "SID Registers:",
    ...Object.entries(snapshot.sid).map(([k, v]) => `${k}: ${v.toString(16).padStart(2, "0")}`),
    "",
    "CIA1 Registers:",
    ...Object.entries(snapshot.cia1).map(([k, v]) => `${k}: ${v.toString(16).padStart(2, "0")}`),
    "",
    "CIA2 Registers:",
    ...Object.entries(snapshot.cia2).map(([k, v]) => `${k}: ${v.toString(16).padStart(2, "0")}`),
  ].join("\n");
}
