/*
 * stage4_s4_tables.h: the tables of stage 4's fourth slice of objects (the overlay at sectors 07DF and 07E0, $D0xx to $D9xx), held
 * in data/stage4_s4_data.h. A reader says which routine reads it. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE4_S4_TABLES_H
#define RONDO_STAGE4_S4_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

typedef enum Stage4S4List {
    S4S4_LIST_BAT,                      /* (BatSwoop07DF, FallBurstAtLine07DF) */
    S4S4_LIST_CANDLE,                   /* (CandleBox07DF) */
    S4S4_LIST_STAND_WITH_BOX,
    S4S4_LIST_RISE,                     /* (RiseThenBecomeByArgument07DF) */
    S4S4_LIST_TORCH,                    /* (FlickeringTorch07E0) */
    S4S4_LISTS
} Stage4S4List;
FrameList stage4_s4_list(Stage4S4List which);

/* A dive of the bat (BatSwoop07DF): its speeds (8.8), by a random number of eight. */
typedef struct Stage4Dive {
    int16_t vx, vy;
} Stage4Dive;
Stage4Dive stage4_dive_speed(unsigned dive);

/* The breakable's tables, by its start argument (a byte). */
uint8_t stage4_break_frame(uint8_t arg);                /* (StartBreakingByArgument07DF) */
uint8_t stage4_break_wait(uint8_t arg);
uint8_t stage4_break_load_wait(uint8_t arg);            /* (LoadBreakable07DF) */
uint8_t stage4_break_become_kind(uint8_t arg);          /* (RiseThenBecomeByArgument07DF) */
typedef struct Stage4BreakBox {
    uint8_t half_w, half_h;             /* half width and half height */
} Stage4BreakBox;
Stage4BreakBox stage4_break_size(unsigned arg);         /* the argument's low seven bits: the original doubled it in a byte */
typedef struct Stage4BreakOffset {
    uint8_t dx, dy;                     /* hit box X offset and Y offset */
} Stage4BreakOffset;
Stage4BreakOffset stage4_break_offset(unsigned arg);

uint8_t stage4_torch_script(uint8_t index);             /* (FlickeringTorch07E0): two scripts */

/* The chain (kind $39): byte G by slot number, for the eighteen slots $2D to $3E (SetUpSlotChain07DF), and the low tile bytes of
   the two strips, thirty-two (SwingSlotChain07DF). */
#define STAGE4_CHAIN_FIRST_SLOT 0x2Du
#define STAGE4_CHAIN_SLOTS 18u
uint8_t stage4_chain_slot_value(uint8_t slot);
uint8_t stage4_chain_tile(uint8_t index);
uint8_t stage4_chain_kind(uint8_t index);                /* the terrain kind of the tile `index` names */

#endif
