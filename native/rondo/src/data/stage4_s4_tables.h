/*
 * stage4_s4_tables.h: the tables of stage 4's fourth slice of objects (the overlay at sectors 07DF and 07E0, $D0xx to $D9xx), read
 * from the objects' overlay (data_internal.h overlay_bytes). Each lies at the address the original's code read it at; a reader
 * says which routine reads it. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE4_S4_TABLES_H
#define RONDO_STAGE4_S4_TABLES_H

#include <stdint.h>

typedef enum Stage4S4List {
    S4S4_LIST_BAT,                      /* $D08F (BatSwoop07DF, FallBurstAtLine07DF) */
    S4S4_LIST_CANDLE,                   /* $D344 (CandleBox07DF) */
    S4S4_LIST_STAND_WITH_BOX,           /* $D38E */
    S4S4_LIST_RISE,                     /* $D524 (RiseThenBecomeByArgument07DF) */
    S4S4_LIST_TORCH                     /* $D8DF (FlickeringTorch07E0) */
} Stage4S4List;
const uint8_t *stage4_s4_list(Stage4S4List which);

uint8_t stage4_dive_speed(uint8_t row, unsigned k);     /* $D098 (BatSwoop07DF): a speed word per dive, VX low, VX high, VY low, VY high; row is the dive times four */

/* The breakable's tables, by argument (0 or 1). */
uint8_t stage4_break_frame(uint8_t arg);                /* $D3EA (StartBreakingByArgument07DF) */
uint8_t stage4_break_wait(uint8_t arg);                 /* $D3EC */
uint8_t stage4_break_load_wait(uint8_t arg);            /* $D3EE (LoadBreakable07DF) */
uint8_t stage4_break_become_kind(uint8_t arg);          /* $D3F0 (RiseThenBecomeByArgument07DF) */
uint8_t stage4_break_size(uint8_t row, unsigned k);     /* $D3F2: half width (k 0) and half height (k 1), row the argument doubled */
uint8_t stage4_break_offset(uint8_t row, unsigned k);   /* $D3F6: hit box X offset (k 0) and Y offset (k 1) */

uint8_t stage4_torch_script(uint8_t index);             /* $D8EA (FlickeringTorch07E0): two scripts */

uint8_t stage4_chain_slot_value(uint8_t slot);          /* $D68D (SetUpSlotChain07DF): byte G by slot number */
uint8_t stage4_chain_tile(uint8_t index);               /* $D845 (SwingSlotChain07DF): the low tile bytes of the two strips, thirty-two */

#endif
