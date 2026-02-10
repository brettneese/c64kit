/**
 * c64kit - Master Include
 *
 * Include this single header to get the entire c64kit API.
 * Alternatively, include individual headers for just what you need.
 */
#ifndef C64KIT_H
#define C64KIT_H

/* Hardware register access */
#include "hw/colors.h"
#include "hw/vic.h"
#include "hw/sid.h"
#include "hw/cia.h"

/* Memory management */
#include "mem/banking.h"
#include "mem/layout.h"
#include "mem/reu.h"
#include "mem/zeropage.h"

/* Graphics */
#include "gfx/bitmap.h"
#include "gfx/charset.h"
#include "gfx/scroll.h"
#include "gfx/text.h"
#include "gfx/tilemap.h"

/* Game framework */
#include "game/input.h"
#include "game/loop.h"
#include "game/raster.h"
#include "game/stack_guard.h"

/* Sprites */
#include "sprites/animation.h"
#include "sprites/multiplexer.h"
#include "sprites/sprite.h"

/* Audio */
#include "music/player.h"
#include "music/sfx.h"
#include "music/voice.h"

/* Math utilities */
#include "math/fixed.h"
#include "math/random.h"

#endif /* C64KIT_H */
