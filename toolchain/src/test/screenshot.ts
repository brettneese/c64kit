import { existsSync, mkdirSync, readFileSync, writeFileSync } from "fs";
import { dirname } from "path";
import { PNG } from "pngjs";

export interface ScreenshotCompareOptions {
  tolerance?: number;
  createBaseline?: boolean;
  updateBaseline?: boolean;
  diffPath?: string;
}

export interface ScreenshotCompareResult {
  matched: boolean;
  changedPixels: number;
  totalPixels: number;
  ratio: number;
}

function loadPng(path: string): PNG {
  return PNG.sync.read(readFileSync(path));
}

function ensureParent(path: string): void {
  mkdirSync(dirname(path), { recursive: true });
}

export function compareScreenshots(
  currentPath: string,
  baselinePath: string,
  options: ScreenshotCompareOptions = {},
): ScreenshotCompareResult {
  if (!existsSync(currentPath)) {
    throw new Error(`Screenshot not found: ${currentPath}`);
  }

  if (!existsSync(baselinePath)) {
    if (options.createBaseline || options.updateBaseline) {
      ensureParent(baselinePath);
      writeFileSync(baselinePath, readFileSync(currentPath));
      return { matched: true, changedPixels: 0, totalPixels: 0, ratio: 0 };
    }
    throw new Error(`Baseline does not exist: ${baselinePath}`);
  }

  const current = loadPng(currentPath);
  const baseline = loadPng(baselinePath);

  if (current.width !== baseline.width || current.height !== baseline.height) {
    throw new Error(
      `Screenshot dimensions differ. current=${current.width}x${current.height}, baseline=${baseline.width}x${baseline.height}`,
    );
  }

  const tolerance = options.tolerance ?? 0;
  const diff = new PNG({ width: current.width, height: current.height });
  let changed = 0;

  for (let i = 0; i < current.data.length; i += 4) {
    const dr = Math.abs(current.data[i] - baseline.data[i]);
    const dg = Math.abs(current.data[i + 1] - baseline.data[i + 1]);
    const db = Math.abs(current.data[i + 2] - baseline.data[i + 2]);
    const da = Math.abs(current.data[i + 3] - baseline.data[i + 3]);
    const different = dr > tolerance || dg > tolerance || db > tolerance || da > tolerance;

    if (different) {
      changed++;
      diff.data[i] = 255;
      diff.data[i + 1] = 0;
      diff.data[i + 2] = 0;
      diff.data[i + 3] = 255;
    } else {
      diff.data[i] = current.data[i];
      diff.data[i + 1] = current.data[i + 1];
      diff.data[i + 2] = current.data[i + 2];
      diff.data[i + 3] = 120;
    }
  }

  const total = current.width * current.height;
  const ratio = total === 0 ? 0 : changed / total;

  if (options.diffPath) {
    ensureParent(options.diffPath);
    writeFileSync(options.diffPath, PNG.sync.write(diff));
  }

  if ((options.updateBaseline || options.createBaseline) && changed > 0) {
    writeFileSync(baselinePath, readFileSync(currentPath));
  }

  return {
    matched: changed === 0,
    changedPixels: changed,
    totalPixels: total,
    ratio,
  };
}
