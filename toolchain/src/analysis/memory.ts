import { readFileSync, writeFileSync } from "fs";

export interface MemorySection {
  name: string;
  start: number;
  size: number;
}

export interface MemoryUsageReport {
  sections: MemorySection[];
  usedBytes: number;
  freeBytes: number;
  usagePercent: number;
}

function hexToNumber(raw: string): number {
  return parseInt(raw, 16);
}

function clampTo64K(value: number): number {
  if (value < 0) return 0;
  if (value > 0xffff) return 0xffff;
  return value;
}

export function parseLinkerMapSections(mapPath: string): MemorySection[] {
  const content = readFileSync(mapPath, "utf-8");
  const sections = new Map<string, MemorySection>();
  const excluded = new Set([
    ".comment",
    ".symtab",
    ".strtab",
    ".shstrtab",
    ".llvm_addrsig",
    ".debug_info",
    ".debug_line",
    ".debug_str",
    ".debug_abbrev",
    ".debug_loc",
    ".debug_ranges",
  ]);

  for (const line of content.split(/\r?\n/)) {
    const match = line.match(/^\s*([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+([0-9a-fA-F]+)\s+\d+\s+(\.[A-Za-z0-9_.$-]+)/);
    if (!match) continue;

    const start = hexToNumber(match[1]);
    const size = hexToNumber(match[2]);
    const name = match[3];

    if (size === 0) continue;
    if (excluded.has(name)) continue;
    if (start === 0 && !name.startsWith(".zp")) continue;

    const existing = sections.get(name);
    if (!existing) {
      sections.set(name, { name, start, size });
    } else {
      const minStart = Math.min(existing.start, start);
      const maxEnd = Math.max(existing.start + existing.size, start + size);
      sections.set(name, {
        name,
        start: minStart,
        size: maxEnd - minStart,
      });
    }
  }

  return [...sections.values()].sort((a, b) => a.start - b.start);
}

export function analyzeMemoryMap(mapPath: string): MemoryUsageReport {
  const sections = parseLinkerMapSections(mapPath);
  let usedBytes = 0;

  for (const section of sections) {
    usedBytes += section.size;
  }

  const totalBytes = 65536;
  const freeBytes = Math.max(0, totalBytes - usedBytes);
  const usagePercent = (usedBytes / totalBytes) * 100;

  return {
    sections,
    usedBytes,
    freeBytes,
    usagePercent,
  };
}

export function renderAsciiMemoryMap(report: MemoryUsageReport): string {
  const lines: string[] = [];
  const width = 64;
  const blocks = new Array<string>(width).fill(".");

  for (const section of report.sections) {
    const start = Math.floor((clampTo64K(section.start) / 65536) * width);
    const end = Math.max(start + 1, Math.floor((clampTo64K(section.start + section.size) / 65536) * width));
    for (let i = start; i < end && i < width; i++) {
      blocks[i] = "#";
    }
  }

  lines.push("C64 Memory Budget (64KB)");
  lines.push(`${"$0000".padEnd(8)}${blocks.join("")}${"$FFFF".padStart(8)}`);
  lines.push(`Used: ${report.usedBytes} bytes (${report.usagePercent.toFixed(2)}%)`);
  lines.push(`Free: ${report.freeBytes} bytes`);
  lines.push("");
  lines.push("Sections:");

  for (const section of report.sections) {
    const end = section.start + section.size - 1;
    lines.push(`  ${section.name.padEnd(12)} $${section.start.toString(16).padStart(4, "0")}-$${end.toString(16).padStart(4, "0")} (${section.size})`);
  }

  return lines.join("\n");
}

export function renderHtmlMemoryMap(report: MemoryUsageReport): string {
  const rows = report.sections
    .map((section) => {
      const end = section.start + section.size - 1;
      return `<tr><td>${section.name}</td><td>$${section.start.toString(16).padStart(4, "0")}</td><td>$${end.toString(16).padStart(4, "0")}</td><td>${section.size}</td></tr>`;
    })
    .join("\n");
  const segments = report.sections
    .map((section) => {
      const left = (clampTo64K(section.start) / 65536) * 100;
      const width = Math.max(0.2, (section.size / 65536) * 100);
      return `<div class="seg" style="left:${left.toFixed(2)}%;width:${width.toFixed(2)}%"></div>`;
    })
    .join("\n");

  return [
    "<!doctype html>",
    "<html><head><meta charset=\"utf-8\"/><title>c64kit Memory Map</title>",
    "<style>",
    "body{font-family:Menlo,Monaco,monospace;padding:24px;background:#f7f4ec;color:#222}",
    ".bar{position:relative;height:24px;border:1px solid #888;background:#fff;margin:12px 0 20px}",
    ".seg{position:absolute;top:0;height:100%;background:#2f6f9f;opacity:.75}",
    "table{border-collapse:collapse;width:100%}",
    "th,td{border:1px solid #999;padding:6px 8px;text-align:left}",
    "</style></head><body>",
    `<h1>c64kit Memory Budget</h1><p>Used ${report.usedBytes} bytes (${report.usagePercent.toFixed(2)}%), Free ${report.freeBytes} bytes</p>`,
    `<div class="bar">${segments}</div>`,
    "<table><thead><tr><th>Section</th><th>Start</th><th>End</th><th>Size</th></tr></thead><tbody>",
    rows,
    "</tbody></table>",
    "</body></html>",
  ].join("\n");
}

export function writeMemoryReports(mapPath: string, asciiOutPath: string, htmlOutPath: string): MemoryUsageReport {
  const report = analyzeMemoryMap(mapPath);
  writeFileSync(asciiOutPath, renderAsciiMemoryMap(report));
  writeFileSync(htmlOutPath, renderHtmlMemoryMap(report));
  return report;
}
