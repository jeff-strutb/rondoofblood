/*
 * chain_tables.c: the chain's tables (chain_tables.h), over the tables as the game holds them (chain_data.h, written by
 * tools/tablegen), by the overlay the chain's look names. Each indexes as the original's code did: an index in a byte where it took
 * one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/chain_data.h"
#include "data/chain_tables.h"
#include "data/data_internal.h"

static const ChainTables *tables(ObjectTablesStage stage)
{
    if ((unsigned)stage >= OBJECT_TABLES_STAGES || !chain_tables[stage]) {
        fprintf(stderr, "rondo: %s has no chain tables\n", object_tables_stage_name(stage));
        exit(1);
    }
    return chain_tables[stage];
}

/* An index past the table's own entries: the original read code there. */
static void past(const char *reader, unsigned index, unsigned count)
{
    fprintf(stderr, "rondo: %s: index %u, the table has %u\n", reader, index, count);
    exit(1);
}

FrameList chain_shot_list(ObjectTablesStage stage)
{
    return tables(stage)->shot_list;
}

FrameList chain_firing_list(ObjectTablesStage stage)
{
    return tables(stage)->firing_list;
}

/* Four bytes a row. */
ChainSwayRow chain_sway_row(ObjectTablesStage stage, unsigned row)
{
    if (row >= CHAIN_SWAY_ROWS)
        past("chain_sway_row", row, CHAIN_SWAY_ROWS);
    return tables(stage)->sway_rows[row];
}

uint8_t chain_wait(ObjectTablesStage stage, unsigned pick)
{
    return tables(stage)->waits[pick & 3u];
}

uint8_t chain_next_state(ObjectTablesStage stage, unsigned step)
{
    return tables(stage)->next_states[step & 0x0Fu];
}

/* A byte, and a word, by ease. */
uint8_t chain_speed_target(ObjectTablesStage stage, unsigned ease)
{
    if (ease >= CHAIN_EASES)
        past("chain_speed_target", ease, CHAIN_EASES);
    return tables(stage)->speed_targets[ease];
}

uint16_t chain_speed_step(ObjectTablesStage stage, unsigned ease)
{
    if (ease >= CHAIN_EASES)
        past("chain_speed_step", ease, CHAIN_EASES);
    return tables(stage)->speed_steps[ease];
}

uint8_t chain_link_trail_place(ObjectTablesStage stage, unsigned link)
{
    if (link >= CHAIN_TRAIL_PLACES)
        past("chain_link_trail_place", link, CHAIN_TRAIL_PLACES);
    return tables(stage)->trail_places[link];
}

uint8_t chain_link_turn_frames(ObjectTablesStage stage, unsigned link)
{
    if (link >= CHAIN_TURNS)
        past("chain_link_turn_frames", link, CHAIN_TURNS);
    return tables(stage)->turn_frames[link];
}

uint8_t chain_link_turn_target(ObjectTablesStage stage, unsigned link)
{
    if (link >= CHAIN_TURNS)
        past("chain_link_turn_target", link, CHAIN_TURNS);
    return tables(stage)->turn_targets[link];
}

/* Four bytes a launch, by link. */
ChainLaunch chain_link_launch(ObjectTablesStage stage, unsigned link)
{
    if (link >= CHAIN_LAUNCHES)
        past("chain_link_launch", link, CHAIN_LAUNCHES);
    return tables(stage)->launches[link];
}

uint8_t chain_link_flicker_frame(ObjectTablesStage stage, unsigned bit)
{
    return tables(stage)->flicker_frames[bit & 1u];
}

uint8_t chain_piece_count(ObjectTablesStage stage, unsigned index)
{
    return tables(stage)->piece_counts[data_index(index, CHAIN_PIECE_COUNTS, __func__)];
}
