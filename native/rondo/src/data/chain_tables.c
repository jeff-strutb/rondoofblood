/*
 * chain_tables.c: the chain's tables (chain_tables.h), over the tables as the game holds them (chain_data.h, written by
 * tools/tablegen), by the overlay the chain's look names. Each indexes as the original's code did: an index in a byte where it took
 * one.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/chain_data.h"
#include "data/chain_tables.h"

static const ChainTables *tables(ObjectOverlay overlay)
{
    if ((unsigned)overlay >= OBJECT_OVERLAYS || !chain_tables[overlay]) {
        fprintf(stderr, "rondo: overlay %u has no chain tables\n", (unsigned)overlay);
        exit(1);
    }
    return chain_tables[overlay];
}

FrameList chain_shot_list(ObjectOverlay overlay)
{
    return tables(overlay)->shot_list;
}

FrameList chain_firing_list(ObjectOverlay overlay)
{
    return tables(overlay)->firing_list;
}

/* Four bytes a row, at four times the row in a byte. */
ChainSwayRow chain_sway_row(ObjectOverlay overlay, unsigned row)
{
    return tables(overlay)->sway_rows[row & 0x3Fu];
}

uint8_t chain_wait(ObjectOverlay overlay, unsigned pick)
{
    return tables(overlay)->waits[pick & 3u];
}

uint8_t chain_next_state(ObjectOverlay overlay, unsigned step)
{
    return tables(overlay)->next_states[step & 0x0Fu];
}

/* A byte, and a word, at twice the ease in a byte. */
uint8_t chain_speed_target(ObjectOverlay overlay, unsigned ease)
{
    return tables(overlay)->speed_targets[ease & 0x7Fu];
}

uint16_t chain_speed_step(ObjectOverlay overlay, unsigned ease)
{
    return tables(overlay)->speed_steps[ease & 0x7Fu];
}

uint8_t chain_link_trail_place(ObjectOverlay overlay, unsigned link)
{
    return tables(overlay)->trail_places[link & 0xFFu];
}

uint8_t chain_link_turn_frames(ObjectOverlay overlay, unsigned link)
{
    return tables(overlay)->turn_frames[link & 0xFFu];
}

uint8_t chain_link_turn_target(ObjectOverlay overlay, unsigned link)
{
    return tables(overlay)->turn_targets[link & 0xFFu];
}

/* Four bytes a link, at four times the link in a byte. */
ChainLaunch chain_link_launch(ObjectOverlay overlay, unsigned link)
{
    return tables(overlay)->launches[link & 0x3Fu];
}

uint8_t chain_link_flicker_frame(ObjectOverlay overlay, unsigned bit)
{
    return tables(overlay)->flicker_frames[bit & 1u];
}

uint8_t chain_piece_count(ObjectOverlay overlay, unsigned index)
{
    return tables(overlay)->piece_counts[index % CHAIN_PIECE_COUNTS];
}
