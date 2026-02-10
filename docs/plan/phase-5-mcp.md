# Phase 5: MCP Server + Introspection

**Goal**: LLM can create a simple game through MCP tools alone.

## Steps

### 1. MCP server skeleton
- `mcp/src/server.ts` using `@modelcontextprotocol/sdk`
- stdio transport (consistent with c64bridge pattern)
- Capabilities: tools, resources, prompts
- Request handlers for all MCP schemas

### 2. Tools

| Tool | Description |
|------|-------------|
| `c64kit_project` | Create/manage projects (init, build, run, test) |
| `c64kit_introspect` | Query capabilities ("what sprites are free?", "how much RAM left?", "show memory map") |
| `c64kit_asset` | Convert assets ("convert this PNG to a sprite") |
| `c64kit_analyze` | Run static analysis ("check memory layout", "estimate raster time") |
| `c64kit_debug` | Debugging ops ("read VIC registers", "set breakpoint", "show raster timing") |
| `c64kit_docs` | Query SDK documentation ("how do multicolor sprites work?") |
| `c64kit_template` | Generate code from patterns ("create a scrolling text screen") |

Architecture:
- Tool module system (following c64bridge pattern)
- Each module: `describeTools()` + `invoke()` methods
- Central registry with no duplicate names
- Execution context with logger, project state

### 3. Resources

| URI | Description |
|-----|-------------|
| `c64kit://sdk/sprites` | Sprite API reference |
| `c64kit://sdk/sid` | SID audio API reference |
| `c64kit://sdk/vic` | VIC-II graphics API reference |
| `c64kit://sdk/game-loop` | Game loop API reference |
| `c64kit://project/memory-map` | Current project's memory layout |
| `c64kit://project/budget` | Current resource budget |
| `c64kit://errors/{code}` | Detailed error explanations with fix suggestions |

### 4. Prompts

| Prompt | Description |
|--------|-------------|
| `c64kit_new_game` | Bootstrap a new game project with guided setup |
| `c64kit_add_graphics` | Add sprite/charset graphics to existing project |
| `c64kit_add_audio` | Add music/SFX to existing project |
| `c64kit_debug_session` | Start interactive debugging workflow |

### 5. Introspection engine
Answers structured queries about project state and SDK capabilities:
```json
{
  "query": "What can I do with sprites?",
  "response": {
    "available_sprites": [2, 3, 4, 5, 6, 7],
    "used_sprites": [0, 1],
    "api_functions": ["sprite_enable()", "sprite_set_position()", "..."],
    "constraints": { "max_hardware": 8, "multiplexer_max": 24, "data_alignment": 64 },
    "current_memory": { "sprite_data_at": "0x2800", "bytes_used": 512, "bytes_free": 1536 }
  }
}
```

### 6. End-to-end test
- Automated MCP tool call sequence:
  1. `c64kit_project` init
  2. `c64kit_template` generate game code
  3. `c64kit_project` build
  4. `c64kit_project` run (VICE headless)
  5. `c64kit_introspect` verify state
- Validates the LLM workflow end-to-end

## Deliverables
- MCP server with 7 tool categories
- SDK documentation as MCP resources
- Session bootstrapping prompts
- LLM can create, build, and run a game via MCP

## Key Files Created
```
mcp/
  src/
    server.ts
    tools/
      project.ts
      introspect.ts
      asset.ts
      analyze.ts
      debug.ts
      docs.ts
      template.ts
    resources/
      sdk-docs.ts
      project-state.ts
      error-catalog.ts
    prompts/
      new-game.ts
      add-graphics.ts
      add-audio.ts
      debug-session.ts
  package.json
  tsconfig.json
```
