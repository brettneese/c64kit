# Phase 7: c64bridge Hardware Integration

**Goal**: Deploy to and test on real Ultimate 64 hardware via c64bridge.

## Steps

### 1. c64bridge client
- `toolchain/src/hardware/c64bridge-client.ts`
- REST API client for c64bridge MCP server
- Upload .prg, trigger execution
- Read memory/registers from real hardware
- Screen capture for verification

### 2. Hardware deployment command
- Extend `c64kit run` with `--hardware` flag
- Build -> upload via c64bridge -> start execution
- Monitor execution status
- Retrieve screen state for verification

### 3. Hardware-in-the-loop testing
- Extend test runner Level 3
- Deploy .prg to real C64
- Read screen RAM via c64bridge, compare to expected
- SID audio verification via audio capture
- Latency-aware test timeouts

### 4. Real hardware screenshot comparison
- Capture video/screenshot from Ultimate 64
- Compare against VICE baselines
- Detect rendering differences between emulator and hardware
- Report discrepancies

## Deliverables
- `c64kit run --hardware` deploys to real C64
- Hardware-in-the-loop test execution
- VICE vs hardware comparison reporting

## Key Files Created
```
toolchain/src/
  hardware/
    c64bridge-client.ts
    hardware-runner.ts
    hardware-test.ts
```
