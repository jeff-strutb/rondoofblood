/*
 * list_channels.c: the list channels of the front end's overlay (the scene's per-frame entry 0, RunListChannels).
 * There are eight channels; each holds a kind and runs once a frame, from the last down:
 *
 *   kind 1  plays a list of video-memory lists with a hold between them (the channel's place counts along it);
 *   kind 3  steps a list of video-memory copies (the channel's word is its place in the list);
 *   any other kind runs one video-memory list and frees the channel.
 *
 * A video-memory list is run by the video area (vram_list_run); the copies are done here, word by word, in the
 * game's own map and tiles.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/menu_tables.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "menu/overlay_tables.h"
#include "system/state.h"
#include "video/video.h"

enum {
    CHANNELS = 8,
    KIND_LISTS = 1,
    KIND_COPIES = 3,
    LIST_END = 0xFF,
    LIST_RESTART = 0xFE
};

/* The set of tables the channels being run read: the title's, or the overlay's whose channels they are. */
static const OverlayTables *tables = &title_overlay_tables;

/* The channel given back: its four bytes cleared. */
static void free_channel(ListChannel *c)
{
    c->kind = 0;
    c->list = 0;
    c->hold = 0;
    c->place = 0;
}

/* The channel's word (its place in the list of copies). */
static uint16_t place_of(const ListChannel *c)
{
    return c->word;
}

/*
 * @routine 00C5:133 AddToListWord
 * WHAT IT DOES: Moves the channel's 16-bit word (its place in a list of copies) on to `place`, the place of the entry after the one just
 * taken (the overlay's tables give it), carrying into the high byte.
 * WAITS: no.
 */
static void place_set(ListChannel *c, uint16_t place)
{
    c->word = place;
}

/* The channel's word, taken from the table of lists of copies by the channel's list number; false (the channel freed) where the
   overlay's tables have none. */
static bool load_copy_list(ListChannel *c)
{
    if (tables->copy_list_start == 0) {
        menu_unconverted("a list of copies of an overlay whose tables have none");
        free_channel(c);
        return false;
    }
    place_set(c, tables->copy_list_start(c->list));
    return true;
}

/* `count` words (0 is 256) of a step copied, in order, from its source to its destination: tile words or map entries. */
static void copy_words(const CopyStep *step)
{
    unsigned count = step->count == 0 ? 256u : step->count;

    if (step->tiles)
        tile_words_copy(step->tile_from, step->tile_to, count);
    else
        map_copy(step->map_from, step->map_to, count);
}

/*
 * Kind 3: the list of copies at the channel's word, one entry after another until a hold or the end. An entry is a step: a hold goes past
 * its entry and waits, a restart starts the list over, the end frees the channel, and a copy moves words and goes
 * on to the next entry.
 */
static void run_copies(ListChannel *c)
{
    if (g.paused & 1)
        return;
    if (c->place == 0) {
        c->place++;
        if (!load_copy_list(c))
            return;
    } else if (c->hold != 0) {
        c->hold--;
        return;
    }
    for (;;) {
        CopyStep step = tables->copy_step(place_of(c), map_columns());

        if (step.kind == COPY_STEP_END) {
            free_channel(c);
            return;
        }
        if (step.kind == COPY_STEP_HOLD) {
            c->hold = step.hold;
            place_set(c, step.next);
            return;
        }
        if (step.kind == COPY_STEP_RESTART) {
            if (!load_copy_list(c))
                return;
            continue;
        }
        copy_words(&step);
        place_set(c, step.next);
    }
}

/*
 * Kind 1: while the hold lasts it counts down; else it takes the next entry of the channel's list: a hold and a
 * video-memory list to run. $FF ends the list and frees the channel; $FE runs the channel's own list number as one
 * video-memory list and frees the channel.
 */
static void run_lists(ListChannel *c)
{
    const uint8_t *list;
    uint8_t hold;

    if (c->hold != 0) {
        c->hold--;
        return;
    }
    list = tables->channel_list(c->list);
    hold = list[2u * c->place];
    if (hold == LIST_END) {
        free_channel(c);
        return;
    }
    if (hold == LIST_RESTART) {
        c->hold = 0;
        c->place = 0;
        vram_list_run(tables->vram_list(c->list));
        free_channel(c);
        return;
    }
    c->hold = hold;
    c->place++;
    vram_list_run(tables->vram_list(list[2u * (c->place - 1u) + 1]));
}

/*
 * @routine 00C5:018 RunListChannel00C5
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of video-memory lists with a hold between them, 3
 * steps a list of copies, any other runs one video-memory list and frees the channel.
 * WAITS: no.
 */
static void run_channel(ListChannel *c)
{
    if (c->kind == KIND_LISTS) {
        run_lists(c);
    } else if (c->kind == KIND_COPIES) {
        run_copies(c);
    } else {
        vram_list_run(tables->vram_list(c->list));
        free_channel(c);
    }
}

/*
 * @routine 00C5:000 VecRunListChannels00C5
 * @routine 00C5:009 RunListChannels00C5
 * WHAT IT DOES: Runs every list channel that has a kind, from channel 7 down to 0.
 * WAITS: no.
 */
WaitRun list_channels_run(const OverlayTables *set)
{
    int slot;

    tables = set;
    for (slot = CHANNELS - 1; slot >= 0; slot--)
        if (g.list_channels[slot].kind != 0)
            run_channel(&g.list_channels[slot]);
    tables = &title_overlay_tables;
    return WAIT_DONE;
}

WaitRun list_channels_frame(void)
{
    return list_channels_run(&title_overlay_tables);
}
