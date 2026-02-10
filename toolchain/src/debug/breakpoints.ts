import { existsSync, readFileSync } from "fs";
import { join, resolve } from "path";

import { ViceMonitorClient } from "./vice-monitor";

export interface SymbolBreakpoint {
  symbol: string;
  address: number;
}

export function loadSymbolsFromMap(mapPath: string): Record<string, number> {
  const symbols: Record<string, number> = {};

  if (!existsSync(mapPath)) {
    return symbols;
  }

  const text = readFileSync(mapPath, "utf-8");
  for (const line of text.split(/\r?\n/)) {
    const match = line.match(/^\s*([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+[0-9a-fA-F]+\s+\d+\s+.*\b([A-Za-z_][A-Za-z0-9_]*)$/);
    if (!match) {
      continue;
    }

    const addr = parseInt(match[1], 16);
    const symbol = match[2];
    if (!Number.isNaN(addr)) {
      symbols[symbol] = addr;
    }
  }

  return symbols;
}

export function resolveFunctionAddress(projectPath: string, functionName: string): number | null {
  const mapPath = resolve(projectPath, "build", "game.map");
  const symbols = loadSymbolsFromMap(mapPath);

  if (typeof symbols[functionName] === "number") {
    return symbols[functionName];
  }

  return null;
}

export async function setBreakpointByFunction(
  monitor: ViceMonitorClient,
  projectPath: string,
  functionName: string,
): Promise<SymbolBreakpoint> {
  const address = resolveFunctionAddress(projectPath, functionName);
  if (address === null) {
    throw new Error(`Function symbol not found in map: ${functionName}`);
  }

  await monitor.setBreakpoint(address);
  return { symbol: functionName, address };
}

export async function clearAllBreakpoints(monitor: ViceMonitorClient): Promise<void> {
  const list = await monitor.listBreakpoints();
  for (const bp of list) {
    if (bp.id >= 0) {
      await monitor.clearBreakpoint(bp.id);
    }
  }
}

export function findDwarfDebugFile(projectPath: string): string | null {
  const elfPath = join(projectPath, "build", "game.prg.elf");
  return existsSync(elfPath) ? elfPath : null;
}
