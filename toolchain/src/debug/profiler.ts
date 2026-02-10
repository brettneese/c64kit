import { ViceMonitorClient } from "./vice-monitor";

export interface ProfileSection {
  name: string;
  startAddress: number;
  endAddress: number;
}

export interface ProfileSample {
  section: ProfileSection;
  cycles: number;
}

export interface ProfileResult {
  samples: ProfileSample[];
  totalCycles: number;
  overBudget: boolean;
  budgetCycles: number;
}

export async function profileSections(
  monitor: ViceMonitorClient,
  sections: ProfileSection[],
  budgetCycles = 19_656,
): Promise<ProfileResult> {
  const samples: ProfileSample[] = [];
  let totalCycles = 0;

  for (const section of sections) {
    const before = await monitor.readCycleCounter();
    if (before === null) {
      samples.push({ section, cycles: 0 });
      continue;
    }

    const bp = await monitor.setBreakpoint(section.endAddress);
    await monitor.command(`g ${section.startAddress.toString(16)}`);

    const after = await monitor.readCycleCounter();
    if (bp.id >= 0) {
      await monitor.clearBreakpoint(bp.id);
    }

    const cycles = after !== null ? Math.max(0, after - before) : 0;
    samples.push({ section, cycles });
    totalCycles += cycles;
  }

  return {
    samples,
    totalCycles,
    overBudget: totalCycles > budgetCycles,
    budgetCycles,
  };
}

export function formatProfile(result: ProfileResult): string {
  const lines = ["Raster Profile", "-------------"];
  for (const sample of result.samples) {
    lines.push(`${sample.section.name}: ${sample.cycles} cycles`);
  }
  lines.push(`Total: ${result.totalCycles} / ${result.budgetCycles}`);
  lines.push(result.overBudget ? "Status: OVER BUDGET" : "Status: OK");
  return lines.join("\n");
}
