/*
 * stage5_a_tables.h: the tables of zStage 5's first piece of objects (the record's stage05_objects_a.c and the kinds of
 * enemies_stage05_temp.c that lie with it: the overlay at sectors 093A to 093E, runs $A8xx to $CExx), read from the objects'
 * overlay (data_internal.h overlay_bytes). Each lies at the address the original's code read it at; a reader says which routine
 * reads it. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE5_A_TABLES_H
#define RONDO_STAGE5_A_TABLES_H

#include <stdint.h>

#include "data/video_tables.h"

/* The tile piece (kind $17: records of 16 bytes from $B3A7, the entries table from $B3B7). */
uint8_t stage5_tile_record(uint8_t y, unsigned field);
uint8_t stage5_tile_entry(uint8_t index);

uint8_t stage5_wall_broken_frame(uint8_t arg);          /* $AF3E (BreakableWallBroken093A) */
/* $AFC3 (BannerSpelledOut093A): the banner's text by argument, row doubled, as a place in it the object keeps in two of its bytes (opaque
   outside data/); the Shift-JIS code at a place (its first byte high; a first byte of 0 ends the text) and the place of the next. */
uint16_t stage5_banner_text(uint8_t row);
uint16_t stage5_text_code(uint16_t place);
uint16_t stage5_text_next(uint16_t place);
TileWord stage5_glyph_place(uint8_t row);               /* $B0AF (WriteBannerGlyph093A): where the glyph goes by character, row doubled */
MapPlace stage5_column_place(uint8_t row);            /* $B19F (CrumbleColumnByTile093A): the entry looked at by argument, row doubled */
uint8_t stage5_stone_x_offset(uint8_t stone);           /* $B208 (FallingStone093A) */
uint8_t stage5_stone_y_offset(uint8_t stone);           /* $B20E */
uint8_t stage5_stone_speed(uint8_t stone);              /* $B214 */
TileWord stage5_wave_destination(uint8_t index);      /* $B2BD (CopyWaveColumns093A): where a run goes by run, index doubled */
TileWord stage5_wave_source(uint8_t phase, uint8_t run); /* the word list the word at $B2D5 + (phase doubled) names: its word number `run` */
uint8_t stage5_carry_time(uint8_t row);                 /* $B470 (FallCarryingThenBurst093A): eight counts */
uint8_t stage5_spark_speed(uint8_t row);                /* $CE70 (SparkOfRow093E): the X speed high by row, row doubled */
const uint8_t *stage5_expire_list(uint8_t row);         /* the list the word at $BDF8 + row names (StartThenAnimateAndExpire, row = life_timer doubled) */
uint8_t stage5_face_frame(uint8_t index);               /* $C787 (StartWithFrameAndFace) */

#endif
