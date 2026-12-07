/*
 * stage5_a_tables.c: the readers of zStage 5's first piece of objects' tables (stage5_a_tables.h), over the tables as the game
 * holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass; an index outside what tools/tablegen
 * gen_stage5.c gives the reason for stops the game with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_a_tables.h"
#include "data/stage5_data.h"

/* An index the tables have no entry for: one no caller of the game passes (tools/tablegen gen_stage5.c). */
static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: stage 5 has no %s %u\n", what, index);
    exit(1);
}

/* An index past the end of the table the reader reads: the original read the bytes after the table, which are another table's or
   code; no object of the game does (the limit is the table's own extent in the original's overlay, STAGE5_* in stage5_data.h). */
static unsigned inside(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list)
        outside(what, index);
    return list;
}

Stage5TileRecord stage5_tile_record(unsigned piece)
{
    return stage5_data.a_tile_records[inside(piece, STAGE5_TILE_RECORDS, __func__)];
}

Stage5Velocity stage5_tile_speed(unsigned piece, unsigned break_less_1)
{
    return stage5_data.a_tile_records[inside(piece, STAGE5_TILE_RECORDS, __func__)].speeds[inside(break_less_1, STAGE5_TILE_SPEEDS, "stage5_tile_speed (break)")];
}

uint8_t stage5_tile_entry(unsigned row, unsigned hit)
{
    return stage5_data.a_tile_entries[inside(row * 16u + hit, STAGE5_TILE_ENTRIES, __func__)];
}

uint8_t stage5_wall_broken_frame(uint8_t arg)
{
    return stage5_data.a_wall_broken_frames[inside(arg, STAGE5_WALL_BROKEN_FRAMES, __func__)];
}

/* The text the word at $AFC3 + row names, by its number: the row is twice the number in a byte. */
uint8_t stage5_banner_text(uint8_t row)
{
    unsigned text = row >> 1;

    if (text >= STAGE5_BANNERS)
        outside("banner text", text);
    return (uint8_t)text;
}

/* The code at glyph `glyph` of a text (two bytes a code, the high byte first), false where the original's end test (a high byte of
   0) ended the text. */
bool stage5_text_code(uint8_t text, unsigned glyph, uint16_t *code)
{
    const Stage5Text *t;

    if (text >= STAGE5_BANNERS)
        outside("banner text", text);
    t = &stage5_data.a_banners[text];
    if (glyph >= t->count)
        return false;
    *code = t->codes[glyph];
    return true;
}

/* A word a glyph at twice the glyphs written, in a byte. */
TileWord stage5_glyph_place(uint8_t row)
{
    unsigned glyph = row >> 1;

    if (glyph >= STAGE5_GLYPH_PLACES)
        outside("glyph place", glyph);
    return stage5_data.a_glyph_places[glyph];
}

/* A word an entry, at twice the entry. */
MapPlace stage5_column_place(uint8_t row)
{
    unsigned entry = row >> 1;

    if (entry >= STAGE5_COLUMN_PLACES)
        outside("column place", entry);
    return stage5_data.a_column_places[entry];
}

int8_t stage5_stone_x_offset(uint8_t stone)
{
    return stage5_data.a_stone_x_offsets[inside(stone, STAGE5_STONES, __func__)];
}

uint8_t stage5_stone_y_offset(uint8_t stone)
{
    return stage5_data.a_stone_y_offsets[inside(stone, STAGE5_STONES, __func__)];
}

int16_t stage5_stone_speed(uint8_t stone)
{
    return stage5_data.a_stone_speeds[inside(stone, STAGE5_STONES, __func__)];
}

/* A word a run, at twice the run. */
TileWord stage5_wave_destination(uint8_t index)
{
    unsigned run = index >> 1;

    if (run >= STAGE5_WAVE_RUNS)
        outside("wave run", run);
    return stage5_data.a_wave_destinations[run];
}

/* The list the word at $B2D5 + twice the phase's three low bits names; its word number `run`. */
/* The original masks here: object/stage05_objects_a.c:705 (the phase is masked to its low three bits). */
TileWord stage5_wave_source(uint8_t phase, uint8_t run)
{
    if (run >= STAGE5_WAVE_RUNS)
        outside("wave run", run);
    return stage5_data.a_wave_sources[phase & (STAGE5_WAVE_PHASES - 1u)][run];
}

uint8_t stage5_carry_time(uint8_t row)
{
    if (row >= STAGE5_CARRY_TIMES)
        outside("carry time", row);
    return stage5_data.a_carry_times[row];
}

/* A word a spark row. */
int16_t stage5_spark_speed(unsigned spark)
{
    if (spark >= STAGE5_SPARK_ROWS)
        outside("spark row", spark);
    return stage5_data.a_spark_speeds[spark];
}

/* A word a pick. */
FrameList stage5_expire_list(unsigned pick)
{
    return present(stage5_data.a_expire_lists[inside(pick, STAGE5_EXPIRE_PICKS, __func__)], "expire list", pick);
}

uint8_t stage5_face_frame(uint8_t index)
{
    if (index >= STAGE5_FACE_FRAMES)
        outside("face frame", index);
    return stage5_data.a_face_frames[index];
}
