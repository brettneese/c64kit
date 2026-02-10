# Phase 4: Audio

**Goal**: Game demo from Phase 3 with music and SFX.

## Steps

### 1. SID voice abstraction
- `sdk/include/c64kit/music/voice.h` + `sdk/src/sid_voice.c`
- Typed `sid_voice_t` config struct:
  ```c
  sid_voice_t voice = {
      .waveform = SID_WAVE_TRIANGLE,
      .attack = SID_ATTACK_2MS,
      .decay = SID_DECAY_6MS,
      .sustain = 12,
      .release = SID_RELEASE_300MS,
      .frequency = sid_note_freq(NOTE_C4)
  };
  sid_play_voice(0, &voice);
  ```
- Named enums for all waveforms, ADSR values
- Note frequency lookup table (no runtime division)
- Filter configuration API

### 2. SFX engine
- `sdk/include/c64kit/music/sfx.h` + `sdk/src/sfx.c`
- Priority-based one-shot sound effects
- Temporarily overrides music on voice 3 (configurable)
- SFX definition structs with frame-by-frame register changes
- Queue system with priority (higher priority interrupts lower)

### 3. Music player integration
- `sdk/include/c64kit/music/player.h` + `sdk/src/music_player.c`
- Relocatable SID player wrapper
- Per-frame tick called from game loop's raster IRQ
- Init with load address, play by calling player's play routine
- Pause/resume, song selection for multi-song SIDs
- Coexists with SFX engine (SFX temporarily takes voice 3)

### 4. Asset pipeline: SID import
- `toolchain/src/assets/music.ts`
- Import .sid files, extract load address and init/play vectors
- Generate C header with addresses and metadata
- Validate relocatability
- Optional: GoatTracker integration for .sng -> .sid conversion

## Deliverables
- Typed SID voice API with named constants
- Priority-based SFX engine
- Music player with per-frame tick
- Game demo with music and sound effects

## Key Files Created
```
sdk/
  include/c64kit/music/voice.h
  include/c64kit/music/sfx.h
  include/c64kit/music/player.h
  src/sid_voice.c
  src/sfx.c
  src/music_player.c
toolchain/src/assets/
  music.ts
```
