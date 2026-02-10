import { McpServer, ResourceTemplate } from "@modelcontextprotocol/sdk/server/mcp.js";
import { StdioServerTransport } from "@modelcontextprotocol/sdk/server/stdio.js";

import { createExecutionContext } from "./context";
import { ToolRegistry } from "./registry";
import { ProjectToolModule } from "./tools/project";
import { IntrospectToolModule } from "./tools/introspect";
import { AssetToolModule } from "./tools/asset";
import { AnalyzeToolModule } from "./tools/analyze";
import { DebugToolModule } from "./tools/debug";
import { DocsToolModule } from "./tools/docs";
import { TemplateToolModule } from "./tools/template";
import { registerSdkResources } from "./resources/sdk-docs";
import { registerProjectResources } from "./resources/project-state";
import { registerErrorResources } from "./resources/error-catalog";
import { registerNewGamePrompt } from "./prompts/new-game";
import { registerAddGraphicsPrompt } from "./prompts/add-graphics";
import { registerAddAudioPrompt } from "./prompts/add-audio";
import { registerDebugSessionPrompt } from "./prompts/debug-session";

export function createMcpServer() {
  const ctx = createExecutionContext();
  const server = new McpServer({
    name: "c64kit-mcp",
    version: "0.1.0",
  });

  const registry = new ToolRegistry(
    [
      new ProjectToolModule(),
      new IntrospectToolModule(),
      new AssetToolModule(),
      new AnalyzeToolModule(),
      new DebugToolModule(),
      new DocsToolModule(),
      new TemplateToolModule(),
    ],
    ctx,
  );

  registry.register(server);

  registerSdkResources(server, ctx);
  registerProjectResources(server, ctx);
  registerErrorResources(server, ResourceTemplate);

  registerNewGamePrompt(server);
  registerAddGraphicsPrompt(server);
  registerAddAudioPrompt(server);
  registerDebugSessionPrompt(server);

  return { server, registry, ctx };
}

if (import.meta.main) {
  const { server } = createMcpServer();
  const transport = new StdioServerTransport();

  server.connect(transport).catch((error) => {
    console.error(`[c64kit-mcp] fatal: ${(error as Error).message}`);
    process.exit(1);
  });
}
