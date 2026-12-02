/*
 * stage4_s2_tables.h: the tables of stage 4's second slice of objects (the overlay at sectors 07DC and 07DD, $B9xx to $C7xx),
 * read from the objects' overlay (object_tables.h overlay_bytes). Each lies at the address the original's code read it at; a
 * reader says which routine reads it. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE4_S2_TABLES_H
#define RONDO_STAGE4_S2_TABLES_H

#include <stdint.h>

/* ---- the lob and the falling kind ($23, $24) ---- */
uint16_t stage4_lob_speed(uint8_t row);                 /* $BA21 (StartLobTowardPlayer): a word each, by the distance's 32-pixel steps, row doubled */
const uint8_t *stage4_lob_list(void);                   /* $B848 (StepLobArc) */
const uint8_t *stage4_fall_list(uint8_t row);           /* the list the word at $BA89 + row names (FallAnimatedThenBecomeKind9B) */

#endif
