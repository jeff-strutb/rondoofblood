/*
 * stage5_a_tables.h: the tables of zStage 5's first piece of objects (the record's stage05_objects_a.c and the kinds of
 * enemies_stage05_temp.c that lie with it: the overlay at sectors 093A to 093E, runs $A8xx to $CExx), held in data/stage5_data.h.
 * A reader says which routine reads it. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE5_A_TABLES_H
#define RONDO_STAGE5_A_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage5_record.h"

#include "data/frame_list.h"
#include "data/video_tables.h"

/* The tile piece (kind $17: records of 16 bytes from $B3A7, the entries table from $B3B7). */
Stage5TileRecord stage5_tile_record(unsigned piece);
Stage5Velocity stage5_tile_speed(unsigned piece, unsigned break_less_1);   /* the whole X and Y speeds a break gives */
uint8_t stage5_tile_entry(unsigned row, unsigned hit);                    /* the row of sixteen by the hit (a hit past sixteen reads on into the next row, as the disc's table does) */

uint8_t stage5_wall_broken_frame(uint8_t arg);          /* $AF3E (BreakableWallBroken093A) */
/* $AFC3 (BannerSpelledOut093A): the banner's text number by argument, row doubled (the argument is 0 or 1: two texts), which the object
   keeps; and the Shift-JIS code of glyph number `glyph` of that text, false when the text has ended there (the original's end: a code whose
   first byte is 0). */
uint8_t stage5_banner_text(uint8_t row);
bool stage5_text_code(uint8_t text, unsigned glyph, uint16_t *code);
TileWord stage5_glyph_place(uint8_t row);               /* $B0AF (WriteBannerGlyph093A): where the glyph goes by character, row doubled */
MapPlace stage5_column_place(uint8_t row);            /* $B19F (CrumbleColumnByTile093A): the entry looked at by argument, row doubled */
int8_t stage5_stone_x_offset(uint8_t stone);             /* $B208 (FallingStone093A) */
uint8_t stage5_stone_y_offset(uint8_t stone);           /* $B20E */
int16_t stage5_stone_speed(uint8_t stone);              /* $B214 */
TileWord stage5_wave_destination(uint8_t index);      /* $B2BD (CopyWaveColumns093A): where a run goes by run, index doubled */
TileWord stage5_wave_source(uint8_t phase, uint8_t run); /* the word list the word at $B2D5 + (phase doubled) names: its word number `run` */
uint8_t stage5_carry_time(uint8_t row);                 /* $B470 (FallCarryingThenBurst093A): eight counts */
int16_t stage5_spark_speed(unsigned spark);             /* $CE70 (SparkOfRow093E): the X speed high by the spark's row */
FrameList stage5_expire_list(unsigned pick);            /* the list the word at $BDF8 names by the pick (StartThenAnimateAndExpire; picks 0 and 1) */
uint8_t stage5_face_frame(uint8_t index);               /* $C787 (StartWithFrameAndFace) */

#endif
