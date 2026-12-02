/*
 * stage2_c_tables.h: the tables of stage 2's objects of slice C (the record's src/rondo/object/stage02_objects_e.c, _f.c
 * and _g.c, runs $C82A to $D845), read from the stage's object overlay as its scenes loaded it.
 *
 * The overlay's object code and tables run at $A000 to $DFFF: two banks, the first (game bank 8) at $A000 and the second
 * (game bank 9) at $C000. Every table below lies where the original's code read it, at the address it read it at; a
 * reader says which routine reads it. A frame list is given as a pointer (the pairs of a hold in frames and a frame,
 * ended by a hold of 0) for object_step_frames.
 */
#ifndef RONDO_STAGE2_C_TABLES_H
#define RONDO_STAGE2_C_TABLES_H

#include <stdbool.h>
#include <stdint.h>

/* Binds the readers to the two banks of the object overlay: `first` is the bank mapped at $A000, `second` at $C000. */
void stage2_c_tables_bind(const uint8_t *first, const uint8_t *second);

/* ---- the broken pieces (kind $42, PieceObjectInit051B and BreakPieceByHits051B) ---- */
/* The bytes of a piece record (PieceRecords051A, $B07F: sixteen bytes by the piece's place): `offset` is -1 for the hits it
   takes, then 0 and 1 the hit box's width and height, 2 its tile script, 3 its row of the hit table, 4 the kind it
   becomes, 5 on the speeds by hit. The address is $B07F + offset + place, as the original added them (16 bits). */
uint8_t stage2_piece_record_byte(int offset, uint8_t place);
/* BreakPieceByHits051B's table at $B0DE: whether the piece's row takes the hit (row = 16 times its row + the hit). */
bool stage2_piece_takes_hit(uint8_t row);

/* ---- the picture pieces (kind $4D, LoadPieceBySlot051B): by the slot less $10 ---- */
uint8_t stage2_piece_slot_frame(uint8_t index);         /* $C85E */
uint16_t stage2_piece_slot_speed_x(uint8_t index);      /* $C864: a word each */
uint16_t stage2_piece_slot_speed_y(uint8_t index);      /* $C870 */

/* ---- the bubbles (kind $2F, BubbleRiseAndSway051B) ---- */
uint8_t stage2_bubble_first_row(uint8_t start_arg);     /* $C97C */
/* $CAE4: four bytes a row (the Y speed word, the drift word), the row an 8-bit sum; `k` 0 to 3. */
uint8_t stage2_bubble_motion(uint8_t row, unsigned k);
uint8_t stage2_bubble_swing(uint8_t row, unsigned k);   /* $CB04: two bytes a row, k 0 or 1 */
const uint8_t *stage2_bubble_list(void);                /* $CAD9 */

/* ---- the segmented creature (kind $35, the chain of slots $10 to $17) ---- */
uint8_t stage2_chain_piece(uint8_t index);              /* $CE67: the angle's first value by segment (SetUpSegmentChain051B) */
uint8_t stage2_chain_frame(uint8_t index);              /* $CE6F: the frame by segment */
const uint8_t *stage2_head_list(uint8_t row);           /* StepHeadList051B: the list at the word $CEBB + row (the object's list number doubled, in a byte) */
uint8_t stage2_segment_wait(uint8_t index);             /* $D2A6 (SegmentDies051B): frames before a segment goes */
uint8_t stage2_segment_kind(uint8_t index);             /* $D2AE: the debris kind it becomes */
uint8_t stage2_segment_sound(uint8_t index);            /* $D2D6 */
uint8_t stage2_remains_place(uint8_t row, unsigned k);  /* $D2B6 (ThrowRemains051B): four bytes a row: X word, Y word; k 0 to 3 */

/* ---- the shots (kinds $3A and $3B) ---- */
const uint8_t *stage2_wobbling_list(void);              /* $CE9F */
uint8_t stage2_wobbling_drift(uint8_t row, unsigned k); /* $D386: two bytes a row (WobblingShot051B), k 0 or 1 */

/* ---- the flying head (kind $49, $4A and the body) ---- */
const uint8_t *stage2_flier_list(unsigned which);       /* $D4C4, $D4C9, $D4D0: the body's three lists (0 to 2) */
const uint8_t *stage2_bubble_picture_list(void);        /* $D4DB (StepBubbleList051B) */
uint8_t stage2_drip_offset(uint8_t row, unsigned k);    /* $D72C: X offset words (DripFromBody051B): two bytes a row, k 0 or 1 */

/* ---- the bubble emitter's points (kind $2E, SpawnPointFromTables) and two more kinds ---- */
uint8_t stage2_spawn_row(uint8_t start_arg);            /* $C97A: the row's first entry by the emitter's start argument */
uint8_t stage2_spawn_place(uint8_t index, unsigned k);  /* $CA99: four bytes a point: X low, X high, Y low, Y high (k 0 to 3) */
const uint8_t *stage2_sink_list(void);                  /* $C8D0 (kind $2D, LoadThenSinkAlongList) */
const uint8_t *stage2_wait_list(void);                  /* $D443 (kind $3C, WaitForPressThenAnimate) */

#endif
