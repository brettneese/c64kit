export interface C64BridgeClientOptions {
  baseUrl?: string;
  apiKey?: string;
  timeoutMs?: number;
  fetchImpl?: (input: string, init?: RequestInit) => Promise<Response>;
}

export interface C64BridgeStatus {
  connected?: boolean;
  running?: boolean;
  state?: string;
  [key: string]: unknown;
}

export interface C64BridgeRunResult {
  ok: boolean;
  message?: string;
  executionId?: string;
  [key: string]: unknown;
}

export interface C64BridgeMemoryReadResult {
  start: number;
  end: number;
  bytes: Uint8Array;
}

function parseHexBytes(raw: string): Uint8Array {
  const tokens = raw.match(/[0-9A-Fa-f]{2}/g) ?? [];
  return new Uint8Array(tokens.map((token) => parseInt(token, 16)));
}

function normalizeBytes(data: unknown): Uint8Array {
  if (data instanceof Uint8Array) {
    return data;
  }
  if (Array.isArray(data)) {
    return new Uint8Array(data.map((v) => Number(v) & 0xff));
  }
  if (typeof data === "string") {
    return parseHexBytes(data);
  }
  if (data && typeof data === "object") {
    const maybe = data as Record<string, unknown>;
    if (Array.isArray(maybe.bytes)) {
      return new Uint8Array(maybe.bytes.map((v) => Number(v) & 0xff));
    }
    if (typeof maybe.bytes === "string") {
      return parseHexBytes(maybe.bytes);
    }
    if (Array.isArray(maybe.data)) {
      return new Uint8Array(maybe.data.map((v) => Number(v) & 0xff));
    }
    if (typeof maybe.data === "string") {
      return parseHexBytes(maybe.data);
    }
    if (Array.isArray(maybe.memory)) {
      return new Uint8Array(maybe.memory.map((v) => Number(v) & 0xff));
    }
    if (typeof maybe.memory === "string") {
      return parseHexBytes(maybe.memory);
    }
  }

  return new Uint8Array();
}

export function decodeMemoryPayload(payload: unknown): Uint8Array {
  return normalizeBytes(payload);
}

export class C64BridgeClient {
  private readonly baseUrl: string;
  private readonly apiKey?: string;
  private readonly timeoutMs: number;
  private readonly fetchImpl: (input: string, init?: RequestInit) => Promise<Response>;

  constructor(options: C64BridgeClientOptions = {}) {
    this.baseUrl = (options.baseUrl ?? process.env.C64BRIDGE_URL ?? "http://127.0.0.1:8080").replace(/\/$/, "");
    this.apiKey = options.apiKey ?? process.env.C64BRIDGE_API_KEY;
    this.timeoutMs = options.timeoutMs ?? 10_000;
    this.fetchImpl = options.fetchImpl ?? fetch;
  }

  async ping(): Promise<boolean> {
    try {
      await this.requestJson(["/health", "/status"], { method: "GET" });
      return true;
    } catch {
      return false;
    }
  }

  async getStatus(): Promise<C64BridgeStatus> {
    return await this.requestJson(["/status", "/api/status"], { method: "GET" });
  }

  async uploadPrg(prg: Uint8Array, filename = "game.prg"): Promise<Record<string, unknown>> {
    const bytes = new Uint8Array(prg);
    const form = new FormData();
    form.append("file", new Blob([bytes.buffer as ArrayBuffer], { type: "application/octet-stream" }), filename);

    return await this.requestJson([
      "/api/upload",
      "/upload",
      "/api/prg/upload",
      "/prg/upload",
    ], {
      method: "POST",
      body: form,
    });
  }

  async runUploaded(): Promise<C64BridgeRunResult> {
    return await this.requestJson([
      "/api/run",
      "/run",
      "/api/execute",
      "/execute",
    ], {
      method: "POST",
      body: JSON.stringify({ autostart: true }),
      headers: {
        "content-type": "application/json",
      },
    }) as C64BridgeRunResult;
  }

  async uploadAndRun(prg: Uint8Array, filename = "game.prg"): Promise<C64BridgeRunResult> {
    await this.uploadPrg(prg, filename);
    return await this.runUploaded();
  }

  async readMemory(start: number, end: number): Promise<C64BridgeMemoryReadResult> {
    const result = await this.requestJson([
      `/api/memory?start=${start}&end=${end}`,
      `/memory?start=${start}&end=${end}`,
      `/api/read-memory?start=${start}&end=${end}`,
    ], {
      method: "GET",
    });

    return {
      start,
      end,
      bytes: decodeMemoryPayload(result),
    };
  }

  async readRegisters(): Promise<Record<string, unknown>> {
    return await this.requestJson([
      "/api/registers",
      "/registers",
      "/api/cpu/registers",
    ], {
      method: "GET",
    });
  }

  async captureScreen(format: "png" | "bmp" = "png"): Promise<Uint8Array> {
    return await this.requestBinary([
      `/api/screen?format=${format}`,
      `/screen?format=${format}`,
      `/api/screenshot?format=${format}`,
    ], {
      method: "GET",
    });
  }

  private async requestJson(paths: string[], init: RequestInit): Promise<Record<string, unknown>> {
    let lastError: Error | null = null;

    for (const path of paths) {
      try {
        const response = await this.request(path, init);
        const text = await response.text();

        if (!text.trim()) {
          return {};
        }

        try {
          return JSON.parse(text) as Record<string, unknown>;
        } catch {
          return { raw: text };
        }
      } catch (error) {
        lastError = error as Error;
      }
    }

    throw lastError ?? new Error(`Request failed for: ${paths.join(", ")}`);
  }

  private async requestBinary(paths: string[], init: RequestInit): Promise<Uint8Array> {
    let lastError: Error | null = null;

    for (const path of paths) {
      try {
        const response = await this.request(path, init);
        const data = new Uint8Array(await response.arrayBuffer());
        if (data.length > 0) {
          return data;
        }
      } catch (error) {
        lastError = error as Error;
      }
    }

    throw lastError ?? new Error(`Binary request failed for: ${paths.join(", ")}`);
  }

  private async request(path: string, init: RequestInit): Promise<Response> {
    const url = `${this.baseUrl}${path}`;

    const headers = new Headers(init.headers ?? {});
    if (this.apiKey) {
      headers.set("authorization", `Bearer ${this.apiKey}`);
    }

    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), this.timeoutMs);

    try {
      const response = await this.fetchImpl(url, {
        ...init,
        headers,
        signal: controller.signal,
      });

      if (!response.ok) {
        throw new Error(`HTTP ${response.status} for ${url}`);
      }

      return response;
    } finally {
      clearTimeout(timer);
    }
  }
}
