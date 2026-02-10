import { McpServer } from "@modelcontextprotocol/sdk/server/mcp.js";
import type { RequestHandlerExtra } from "@modelcontextprotocol/sdk/shared/protocol.js";
import type { ServerNotification, ServerRequest } from "@modelcontextprotocol/sdk/types.js";
import type { ZodRawShape } from "zod";

import type { ExecutionContext } from "./context";

export interface ToolInvokeResult {
  text: string;
  structuredContent?: Record<string, unknown>;
  isError?: boolean;
}

export interface ToolDescriptor {
  name: string;
  description: string;
  inputSchema?: ZodRawShape;
  invoke: (args: Record<string, unknown>, ctx: ExecutionContext, extra: RequestHandlerExtra<ServerRequest, ServerNotification>) => Promise<ToolInvokeResult>;
}

export interface ToolModule {
  describeTools(): ToolDescriptor[];
}

export class ToolRegistry {
  private readonly descriptors = new Map<string, ToolDescriptor>();

  constructor(private readonly modules: ToolModule[], private readonly ctx: ExecutionContext) {
    for (const module of modules) {
      for (const tool of module.describeTools()) {
        if (this.descriptors.has(tool.name)) {
          throw new Error(`Duplicate tool name: ${tool.name}`);
        }
        this.descriptors.set(tool.name, tool);
      }
    }
  }

  register(server: McpServer): void {
    for (const tool of this.descriptors.values()) {
      if (tool.inputSchema) {
        server.tool(tool.name, tool.description, tool.inputSchema, async (args, extra) => {
          const result = await tool.invoke((args as Record<string, unknown>) ?? {}, this.ctx, extra);
          return {
            content: [{ type: "text", text: result.text }],
            structuredContent: result.structuredContent,
            isError: result.isError,
          };
        });
      } else {
        server.tool(tool.name, tool.description, async (extra) => {
          const result = await tool.invoke({}, this.ctx, extra);
          return {
            content: [{ type: "text", text: result.text }],
            structuredContent: result.structuredContent,
            isError: result.isError,
          };
        });
      }
    }
  }

  async invoke(name: string, args: Record<string, unknown>, extra: RequestHandlerExtra<ServerRequest, ServerNotification>): Promise<ToolInvokeResult> {
    const tool = this.descriptors.get(name);
    if (!tool) {
      return { text: `Unknown tool: ${name}`, isError: true };
    }
    return tool.invoke(args, this.ctx, extra);
  }

  names(): string[] {
    return [...this.descriptors.keys()];
  }
}
