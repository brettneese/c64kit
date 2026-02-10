import { Socket } from "net";

export interface ViceMonitorConnectionOptions {
  host?: string;
  port?: number;
  timeoutMs?: number;
}

export interface ViceBreakpoint {
  id: number;
  address?: number;
  expression?: string;
}

export interface ViceRegisters {
  [name: string]: number;
}

function toHex16(value: number): string {
  return value.toString(16).padStart(4, "0");
}

function toHex8(value: number): string {
  return value.toString(16).padStart(2, "0");
}

export class ViceMonitorClient {
  private socket: Socket | null = null;
  private buffer = "";
  private readonly host: string;
  private readonly port: number;
  private readonly timeoutMs: number;

  constructor(options: ViceMonitorConnectionOptions = {}) {
    this.host = options.host ?? "127.0.0.1";
    this.port = options.port ?? 6510;
    this.timeoutMs = options.timeoutMs ?? 2000;
  }

  async connect(): Promise<void> {
    if (this.socket) {
      return;
    }

    this.socket = new Socket();
    this.socket.setEncoding("utf-8");

    await new Promise<void>((resolve, reject) => {
      const onError = (error: Error) => {
        cleanup();
        reject(error);
      };
      const onConnect = () => {
        cleanup();
        resolve();
      };
      const cleanup = () => {
        this.socket?.off("error", onError);
        this.socket?.off("connect", onConnect);
      };

      this.socket?.once("error", onError);
      this.socket?.once("connect", onConnect);
      this.socket?.connect(this.port, this.host);
    });

    this.socket.on("data", (chunk: string) => {
      this.buffer += chunk;
    });
  }

  async disconnect(): Promise<void> {
    if (!this.socket) {
      return;
    }

    const socket = this.socket;
    this.socket = null;

    await new Promise<void>((resolve) => {
      socket.once("close", () => resolve());
      socket.end();
    });
  }

  async command(cmd: string): Promise<string> {
    if (!this.socket) {
      throw new Error("VICE monitor is not connected");
    }

    this.buffer = "";
    this.socket.write(`${cmd.trim()}\n`);

    return await this.waitForPrompt();
  }

  async readMemory(address: number, length: number): Promise<Uint8Array> {
    const end = address + Math.max(0, length - 1);
    const raw = await this.command(`m ${toHex16(address)} ${toHex16(end)}`);

    const bytes = raw
      .match(/\b[0-9A-Fa-f]{2}\b/g)
      ?.map((hex) => parseInt(hex, 16)) ?? [];

    return new Uint8Array(bytes.slice(0, length));
  }

  async writeMemory(address: number, data: Uint8Array): Promise<void> {
    if (data.length === 0) {
      return;
    }

    const payload = [...data].map((v) => toHex8(v)).join(" ");
    await this.command(`> ${toHex16(address)} ${payload}`);
  }

  async readRegisters(): Promise<ViceRegisters> {
    const raw = await this.command("r");
    const registers: ViceRegisters = {};

    const regPattern = /\b([A-Za-z]{1,3}):([0-9A-Fa-f]{2,4})\b/g;
    let match: RegExpExecArray | null;
    while ((match = regPattern.exec(raw)) !== null) {
      registers[match[1].toUpperCase()] = parseInt(match[2], 16);
    }

    return registers;
  }

  async writeRegister(register: string, value: number): Promise<void> {
    await this.command(`r ${register.toLowerCase()}=${toHex16(value)}`);
  }

  async setBreakpoint(address: number): Promise<ViceBreakpoint> {
    const raw = await this.command(`break ${toHex16(address)}`);
    const idMatch = raw.match(/BREAK:\s*(\d+)/i);

    return {
      id: idMatch ? parseInt(idMatch[1], 10) : -1,
      address,
    };
  }

  async clearBreakpoint(id: number): Promise<void> {
    await this.command(`del ${id}`);
  }

  async listBreakpoints(): Promise<ViceBreakpoint[]> {
    const raw = await this.command("break");
    const breakpoints: ViceBreakpoint[] = [];

    for (const line of raw.split(/\r?\n/)) {
      const match = line.match(/BREAK:\s*(\d+).*\$([0-9A-Fa-f]{4})/);
      if (!match) {
        continue;
      }
      breakpoints.push({
        id: parseInt(match[1], 10),
        address: parseInt(match[2], 16),
      });
    }

    return breakpoints;
  }

  async continueExecution(): Promise<void> {
    await this.command("g");
  }

  async stepExecution(): Promise<void> {
    await this.command("z");
  }

  async readCycleCounter(): Promise<number | null> {
    const regs = await this.readRegisters();
    if (typeof regs.CLK === "number") {
      return regs.CLK;
    }
    return null;
  }

  async createCheckpoint(name: string): Promise<void> {
    await this.command(`save_snapshot "${name}"`);
  }

  async restoreCheckpoint(name: string): Promise<void> {
    await this.command(`load_snapshot "${name}"`);
  }

  private async waitForPrompt(): Promise<string> {
    const start = Date.now();

    while (Date.now() - start < this.timeoutMs) {
      if (this.buffer.includes("(C:$") || this.buffer.includes(".C:")) {
        return this.buffer;
      }
      await new Promise((resolve) => setTimeout(resolve, 10));
    }

    return this.buffer;
  }
}
