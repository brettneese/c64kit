import { existsSync, watch } from "fs";
import { join, resolve } from "path";
import { spawnSync } from "child_process";

import { ViceMonitorClient } from "./vice-monitor";

export interface HotReloadOptions {
  projectPath: string;
  debounceMs?: number;
  monitorHost?: string;
  monitorPort?: number;
}

export class HotReloader {
  private timer: ReturnType<typeof setTimeout> | null = null;
  private stopped = false;

  constructor(private readonly options: HotReloadOptions) {}

  async start(): Promise<() => void> {
    const projectPath = resolve(this.options.projectPath);
    const srcPath = join(projectPath, "src");

    if (!existsSync(srcPath)) {
      throw new Error(`Project source path not found: ${srcPath}`);
    }

    const watcher = watch(srcPath, { recursive: true }, () => {
      if (this.stopped) {
        return;
      }

      if (this.timer) {
        clearTimeout(this.timer);
      }

      this.timer = setTimeout(() => {
        void this.rebuildAndInject(projectPath);
      }, this.options.debounceMs ?? 120);
    });

    return () => {
      this.stopped = true;
      watcher.close();
      if (this.timer) {
        clearTimeout(this.timer);
      }
    };
  }

  private async rebuildAndInject(projectPath: string): Promise<void> {
    const build = spawnSync("bun", ["run", "toolchain/src/cli.ts", "build", projectPath], {
      encoding: "utf-8",
    });

    if ((build.status ?? 1) !== 0) {
      console.error("[hot-reload] build failed");
      console.error(build.stdout || build.stderr);
      return;
    }

    const prgPath = join(projectPath, "build", "game.prg");

    const monitor = new ViceMonitorClient({
      host: this.options.monitorHost,
      port: this.options.monitorPort,
      timeoutMs: 2000,
    });

    try {
      await monitor.connect();
      await monitor.command(`load \"${prgPath}\" 8 1`);
      await monitor.command("g");
      console.error(`[hot-reload] injected ${prgPath}`);
    } catch (error) {
      console.error(`[hot-reload] monitor inject failed: ${(error as Error).message}`);
    } finally {
      await monitor.disconnect();
    }
  }
}
