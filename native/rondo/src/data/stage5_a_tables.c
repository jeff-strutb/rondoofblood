/*
 * stage5_a_tables.c: the readers of zStage 5's first piece of objects' tables (stage5_a_tables.h), over the tables as the game
 * holds them (stage5_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass; an index outside what tools/tablegen
 * gen_stage5.c gives the reason for is a fault (system/fault.h), and the reader reads the table's first entry.
 */
#include "data/stage5_a_tables.h"
#include "data/stage5_data.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

Stage5TileRecord stage5_tile_record(unsigned piece)
{
    return stage5_data.a_tile_records[fault_index("stage5_tile_record", "index", piece, STAGE5_TILE_RECORDS)];
}

Stage5Velocity stage5_tile_speed(unsigned piece, unsigned break_less_1)
{
    return stage5_data.a_tile_records[fault_index("stage5_tile_speed", "index", piece, STAGE5_TILE_RECORDS)].speeds[fault_index("stage5_tile_speed", "break", break_less_1, STAGE5_TILE_SPEEDS)];
}

uint8_t stage5_tile_entry(unsigned row, unsigned hit)
{
    return stage5_data.a_tile_entries[fault_index("stage5_tile_entry", "index", row * 16u + hit, STAGE5_TILE_ENTRIES)];
}

uint8_t stage5_wall_broken_frame(uint8_t arg)
{
    return stage5_data.a_wall_broken_frames[fault_index("stage5_wall_broken_frame", "index", arg, STAGE5_WALL_BROKEN_FRAMES)];
}

/* The text the word at $AFC3 + row names, by its number: the row is twice the number in a byte. */
uint8_t stage5_banner_text(uint8_t row)
{
    unsigned text = row >> 1;

    text = fault_index("stage5_banner_text", "banner text", text, STAGE5_BANNERS);
    return (uint8_t)text;
}

/* The code at glyph `glyph` of a text (two bytes a code, the high byte first), false where the original's end test (a high byte of
   0) ended the text. */
bool stage5_text_code(uint8_t text, unsigned glyph, uint16_t *code)
{
    const Stage5Text *t;

    text = fault_index("stage5_text_code", "banner text", text, STAGE5_BANNERS);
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

    glyph = fault_index("stage5_glyph_place", "glyph place", glyph, STAGE5_GLYPH_PLACES);
    return stage5_data.a_glyph_places[glyph];
}

/* A word an entry, at twice the entry. */
MapPlace stage5_column_place(uint8_t row)
{
    unsigned entry = row >> 1;

    entry = fault_index("stage5_column_place", "column place", entry, STAGE5_COLUMN_PLACES);
    return stage5_data.a_column_places[entry];
}

int8_t stage5_stone_x_offset(uint8_t stone)
{
    return stage5_data.a_stone_x_offsets[fault_index("stage5_stone_x_offset", "index", stone, STAGE5_STONES)];
}

uint8_t stage5_stone_y_offset(uint8_t stone)
{
    return stage5_data.a_stone_y_offsets[fault_index("stage5_stone_y_offset", "index", stone, STAGE5_STONES)];
}

int16_t stage5_stone_speed(uint8_t stone)
{
    return stage5_data.a_stone_speeds[fault_index("stage5_stone_speed", "index", stone, STAGE5_STONES)];
}

/* A word a run, at twice the run. */
TileWord stage5_wave_destination(uint8_t index)
{
    unsigned run = index >> 1;

    run = fault_index("stage5_wave_destination", "wave run", run, STAGE5_WAVE_RUNS);
    return stage5_data.a_wave_destinations[run];
}

/* The list the word at $B2D5 + twice the phase's three low bits names; its word number `run`. */
/* The original masks here: object/stage05_objects_a.c:705 (the phase is masked to its low three bits). */
TileWord stage5_wave_source(uint8_t phase, uint8_t run)
{
    run = fault_index("stage5_wave_source", "wave run", run, STAGE5_WAVE_RUNS);
    return stage5_data.a_wave_sources[phase & (STAGE5_WAVE_PHASES - 1u)][run];
}

uint8_t stage5_carry_time(uint8_t row)
{
    row = fault_index("stage5_carry_time", "carry time", row, STAGE5_CARRY_TIMES);
    return stage5_data.a_carry_times[row];
}

/* A word a spark row. */
int16_t stage5_spark_speed(unsigned spark)
{
    spark = fault_index("stage5_spark_speed", "spark row", spark, STAGE5_SPARK_ROWS);
    return stage5_data.a_spark_speeds[spark];
}

/* A word a pick. */
FrameList stage5_expire_list(unsigned pick)
{
    FrameList found = stage5_data.a_expire_lists[fault_index("stage5_expire_list", "index", pick, STAGE5_EXPIRE_PICKS)];

    if (!found) {
        fault("stage5_expire_list", "expire list", pick, STAGE5_EXPIRE_PICKS);
        found = no_list;
    }
    return found;
}

uint8_t stage5_face_frame(uint8_t index)
{
    index = fault_index("stage5_face_frame", "face frame", index, STAGE5_FACE_FRAMES);
    return stage5_data.a_face_frames[index];
}
