/**
 * c64kit - Raster IRQ API
 *
 * Stable frame timing via VIC-II raster interrupts.
 */
#ifndef C64KIT_GAME_RASTER_H
#define C64KIT_GAME_RASTER_H

#include <stdint.h>

#ifdef C64KIT_NTSC
#define C64KIT_RASTER_CYCLES_PER_LINE 65u
#define C64KIT_RASTER_LINES 263u
#else
#define C64KIT_RASTER_CYCLES_PER_LINE 63u
#define C64KIT_RASTER_LINES 312u
#endif

typedef void (*raster_frame_fn_t)(void);
typedef void (*raster_line_fn_t)(uint16_t line);

/** Initialize and start the double-IRQ raster timing system. */
void raster_init(uint16_t raster_line, raster_frame_fn_t frame_fn);

/** Stop raster IRQ and restore previous IRQ vector. */
void raster_shutdown(void);

/** Update the target raster line (normalized to PAL/NTSC range). */
void raster_set_target_line(uint16_t raster_line);

/** Get the configured target raster line. */
uint16_t raster_get_target_line(void);

/** Returns 1 once per completed frame; clears the frame-ready latch. */
uint8_t raster_consume_frame_flag(void);

/** Get monotonically increasing frame counter. */
uint16_t raster_get_frame_counter(void);

/** Get the last raster line observed in the stable IRQ stage. */
uint16_t raster_get_last_irq_line(void);

/** Register a callback that receives observed raster line progression. */
void raster_set_line_callback(raster_line_fn_t line_fn);

#endif /* C64KIT_GAME_RASTER_H */
