# Phase 6: Testing + Debugging (VICE-only)

**Goal**: Full test suite, hot reload workflow, VICE debugging.

## Steps

### 1. VICE binary monitor client
- `toolchain/src/debug/vice-monitor.ts`
- TypeScript client for VICE's binary monitor protocol (port 6510)
- Commands: memory read/write, register read/write, breakpoint set/clear, continue/step
- Checkpoint management (break, watch, trace)
- Cycle counting for performance measurement
- State snapshots (save/restore machine state)

### 2. Three-level test runner
- `toolchain/src/test/runner.ts`

**Level 1: Host-side unit tests** (Bun test, no emulator)
- Asset pipeline converters
- Memory layout calculator
- Linker script generation
- Runs in milliseconds

**Level 2: VICE headless integration tests**
```typescript
test("player sprite at correct position", async () => {
    const prg = await build("test/fixtures/sprite-test.c");
    const result = await vice.run(prg, {
        cycles: 5_000_000,
        screenshot: true
    });
    const spriteX = await result.readMemory(0xD000);
    expect(spriteX).toBe(160);
    await expectScreenshot(result.screenshot).toMatchBaseline("sprite-test");
});
```

**Level 3: Hardware verification** (optional, via c64bridge)
- Deploy .prg to real C64 hardware
- Read screen RAM, compare to expected
- Capture video for visual comparison

### 3. Screenshot regression testing
- `toolchain/src/test/screenshot.ts`
- PNG comparison with configurable pixel tolerance
- Baseline management (create/update baselines)
- Diff visualization (highlight changed pixels)

### 4. Hot reload
- `toolchain/src/debug/hot-reload.ts`
- File watcher (Bun native) -> rebuild -> inject via VICE binary monitor `load` command
- Sub-second iteration cycle
- Preserve machine state where possible (sprites, SID state)

### 5. Memory inspector
- `toolchain/src/debug/inspector.ts`
- Real-time view of VIC-II, SID, CIA registers
- Sprite position/attribute display
- Screen RAM and color RAM dump
- Formatted output for LLM consumption

### 6. Raster time profiler
- `toolchain/src/debug/profiler.ts`
- Cycle counting via VICE monitor breakpoints
- Measure time spent in update/render callbacks
- Border coloring overlay for visual timing feedback
- Warn if frame exceeds raster budget

### 7. Breakpoint manager
- `toolchain/src/debug/breakpoints.ts`
- Set breakpoints by C function name (via DWARF debug info from llvm-mos)
- Source-level debugging through VICE monitor
- Conditional breakpoints on register/memory values

## Deliverables
- VICE binary monitor TypeScript client
- Three-level test runner (unit, integration, hardware)
- Screenshot regression testing
- Hot reload with sub-second rebuild
- Memory/register inspection tools
- Raster time profiling

## Key Files Created
```
toolchain/src/
  debug/
    vice-monitor.ts
    hot-reload.ts
    inspector.ts
    profiler.ts
    breakpoints.ts
  test/
    runner.ts
    screenshot.ts
    vice-runner.ts
```
