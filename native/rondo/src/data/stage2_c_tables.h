/*
 * stage2_c_tables.h: the tables of stage 2's objects of slice C (the record's src/rondo/object/stage02_objects_e.c, _f.c
 * and _g.c, runs $C82A to $D845), held in data/stage2_data.h (written by tools/tablegen/gen_stage2.c). A reader says which
 * routine reads it. Each indexes as the original's code did, in a byte where it took one, so a reader gives what the original read
 * for every index the game can pass. A frame list is given as a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE2_C_TABLES_H
#define RONDO_STAGE2_C_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"

/* A piece record (PieceRecords051A, sixteen bytes by the piece, which is its start argument): the
   hits it takes, the hit box's half width and height, its tile script, its row of the hit table, and the kind it becomes. */
typedef struct Stage2PieceRecord {
    uint8_t hits, half_w, half_h, script, row, kind;
} Stage2PieceRecord;
/* A bubble's rise and drift (8.8 words) and a point's place (words): as the tables hold them, by a byte offset. */
typedef struct Stage2BubbleMotion {
    uint16_t vy, drift;
} Stage2BubbleMotion;
typedef struct Stage2Point {
    uint16_t x, y;
} Stage2Point;
/* The speeds of a piece's hit (8.8, whole pixels with no fraction): X, then Y. */
typedef struct Stage2PieceSpeed {
    int16_t vx, vy;
} Stage2PieceSpeed;

/* ---- the broken pieces (kind $42, PieceObjectInit051B and BreakPieceByHits051B) ---- */
/* The piece record of the piece (its start argument). */
Stage2PieceRecord stage2_piece_record(unsigned piece);
/* The speeds the piece takes on a hit: the pair of the piece's record for the hit less one. */
Stage2PieceSpeed stage2_piece_speed(unsigned piece, unsigned hit_less_1);
/* BreakPieceByHits051B's table: whether the piece's row takes the hit (a row of sixteen by the hit; a hit past sixteen reads on into the
   next row, as the disc's table does). */
bool stage2_piece_takes_hit(unsigned row, unsigned hit);

/* ---- the picture pieces (kind $4D, LoadPieceBySlot051B): by the slot less $10, in a byte ---- */
uint8_t stage2_piece_slot_frame(uint8_t index);
uint16_t stage2_piece_slot_speed_x(uint8_t index);      /* a word each */
uint16_t stage2_piece_slot_speed_y(uint8_t index);

/* ---- the bubbles (kind $2F, BubbleRiseAndSway051B) ---- */
uint8_t stage2_bubble_first_row(uint8_t start_arg);      /* the entry of the first of its place's four motions, by the start argument (0 or 4) */
/* The motion of the entry (its place 0 to 3 plus the first row's): the Y speed word, the drift word. */
Stage2BubbleMotion stage2_bubble_motion(unsigned entry);
/* The swing's word of the place (0 to 3). */
uint16_t stage2_bubble_swing(unsigned place);
FrameList stage2_bubble_list(void);

/* ---- the segmented creature (kind $35, the chain of slots $10 to $17), by the slot less $10 in a byte ---- */
uint8_t stage2_chain_piece(uint8_t index);              /* the angle's first value by segment (SetUpSegmentChain051B) */
uint8_t stage2_chain_frame(uint8_t index);              /* the frame by segment */
/* StepHeadList051B: the list the head's list number picks. */
FrameList stage2_head_list(unsigned number);
uint8_t stage2_segment_wait(uint8_t index);             /* SegmentDies051B: frames before a segment goes */
uint8_t stage2_segment_kind(uint8_t index);             /* the debris kind it becomes */
uint8_t stage2_segment_sound(uint8_t index);
/* ThrowRemains051B: the place of a piece, X word then Y word, by the count of pieces thrown. */
Stage2Point stage2_remains_place(unsigned count);

/* ---- the shots (kinds $3A and $3B) ---- */
FrameList stage2_wobbling_list(void);
/* WobblingShot051B: the drift's word by the slot's low two bits (0 to 3). */
uint16_t stage2_wobbling_drift(unsigned low_bits);

/* ---- the flying head (kind $49, $4A and the body) ---- */
FrameList stage2_flier_list(unsigned which);            /* the body's three lists (0 to 2) */
FrameList stage2_bubble_picture_list(void);             /* StepBubbleList051B */
uint16_t stage2_drip_offset(unsigned pick);               /* DripFromBody051B: the X offset word of a random number's low three bits */

/* ---- the bubble emitter's points (kind $2E, SpawnPointFromTables) and two more kinds ---- */
uint8_t stage2_spawn_row(uint8_t start_arg);            /* the entry of the row's first point by the emitter's start argument (0 or 8) */
Stage2Point stage2_spawn_point(unsigned entry);          /* the point of the entry (the point's count 0 to 7 plus the row's first entry): X word, Y word */
FrameList stage2_sink_list(void);                       /* kind $2D, LoadThenSinkAlongList */
FrameList stage2_wait_list(void);                       /* kind $3C, WaitForPressThenAnimate */

#endif
