import { describe, expect, test } from "bun:test";

import { C64BridgeClient, decodeMemoryPayload } from "./hardware/c64bridge-client";
import { runHardwareProgram } from "./hardware/hardware-runner";

describe("phase 7 hardware tooling", () => {
  test("decodeMemoryPayload handles array and hex string formats", () => {
    const fromArray = decodeMemoryPayload({ bytes: [0, 16, 255] });
    const fromString = decodeMemoryPayload({ data: "00 10 ff" });

    expect([...fromArray]).toEqual([0, 16, 255]);
    expect([...fromString]).toEqual([0, 16, 255]);
  });

  test("client ping returns false on network failure", async () => {
    const client = new C64BridgeClient({
      baseUrl: "http://127.0.0.1:1",
      fetchImpl: async () => {
        throw new Error("connection refused");
      },
    });

    expect(await client.ping()).toBe(false);
  });

  test("hardware runner returns clear error when PRG is missing", async () => {
    const result = await runHardwareProgram({ prgPath: "/tmp/does-not-exist.prg" });
    expect(result.ok).toBe(false);
    expect(result.message).toContain("PRG not found");
  });
});
