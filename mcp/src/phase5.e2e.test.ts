import { describe, expect, test } from "bun:test";
import { mkdtempSync, rmSync } from "fs";
import { tmpdir } from "os";
import { join } from "path";

import { createMcpServer } from "./server";

const runE2E = process.env.C64KIT_RUN_MCP_E2E === "1" ? test : test.skip;

describe("phase 5 MCP tool e2e", () => {
  runE2E("project -> template -> build -> run -> introspect", async () => {
    const tempProject = mkdtempSync(join(tmpdir(), "c64kit-mcp-e2e-"));
    const { registry } = createMcpServer();

    try {
      const init = await registry.invoke("c64kit_project", { action: "init", path: tempProject }, {} as any);
      expect(init.isError).toBeFalsy();

      const template = await registry.invoke(
        "c64kit_template",
        { kind: "basic_game", path: tempProject, filename: "main.c" },
        {} as any,
      );
      expect(template.isError).toBeFalsy();

      const build = await registry.invoke("c64kit_project", { action: "build", path: tempProject }, {} as any);
      expect(build.isError).toBeFalsy();

      const run = await registry.invoke("c64kit_project", { action: "run", path: tempProject, cycles: 500000 }, {} as any);
      expect(run.text.length).toBeGreaterThan(0);

      const introspect = await registry.invoke(
        "c64kit_introspect",
        { query: "What can I do with sprites?", path: tempProject },
        {} as any,
      );
      expect(introspect.isError).toBeFalsy();
      expect(introspect.structuredContent?.response).toBeDefined();
    } finally {
      rmSync(tempProject, { recursive: true, force: true });
    }
  });
});
