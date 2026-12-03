/*
 * stage_channels.c: the stage's list channels (src/rondo/system/list_channels_stages.c RunListChannel0251, sector 0251's code in bank 4):
 * the stage overlay's per-frame list channel runner. As the front end's (menu/list_channels.c) but for the tables of the stage's own copy
 * of the code (data/system_tables.h). There are eight channels; each holds a kind and runs once a frame, from the last down:
 *
 *   kind 1  plays a list of video-memory lists with a hold between them (the channel's place counts along it);
 *   kind 3  steps a list of video-memory copies (the channel's word is its place in the list);
 *   any other kind runs one video-memory list and frees the channel.
 */
#include <stdint.h>

#include "data/system_tables.h"
#include "data/video_tables.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define CHANNELS 8
#define KIND_LISTS 1
#define KIND_COPIES 3
#define LIST_END 0xFF
#define LIST_RESTART 0xFE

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
 * @routine 0251:133 AddToListWord
 * WHAT IT DOES: Moves the channel's 16-bit word (its place in a list of copies) on to `place`, the place of the entry after the one just
 * taken (data/ gives it), carrying into the high byte.
 */
static void place_set(ListChannel *c, uint16_t place)
{
    c->word = place;
}

static void load_copy_list(ListChannel *c)
{
    place_set(c, stage_copy_list_start(c->list));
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
        load_copy_list(c);
    } else if (c->hold != 0) {
        c->hold--;
        return;
    }
    for (;;) {
        CopyStep step = stage_copy_step(place_of(c), map_columns());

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
            load_copy_list(c);
            continue;
        }
        copy_words(&step);
        place_set(c, step.next);
    }
}

/*
 * Kind 1: while the hold lasts it counts down; else it takes the next entry of the channel's list: a hold and a video-memory list to
 * run. $FF ends the list and frees the channel; $FE runs the channel's own list number as one video-memory list and frees the channel.
 */
static void run_lists(ListChannel *c)
{
    const uint8_t *list;
    uint8_t hold;

    if (c->hold != 0) {
        c->hold--;
        return;
    }
    list = stage_channel_list(c->list);
    hold = list[2u * c->place];
    if (hold == LIST_END) {
        free_channel(c);
        return;
    }
    if (hold == LIST_RESTART) {
        c->hold = 0;
        c->place = 0;
        vram_list_run(stage_vram_list(c->list));
        free_channel(c);
        return;
    }
    c->hold = hold;
    c->place++;
    vram_list_run(stage_vram_list(list[2u * (c->place - 1u) + 1]));
}

/*
 * @routine 0251:018 RunListChannel0251
 * WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of video-memory lists with a hold between them, 3 steps a list of
 * copies, any other runs one video-memory list and frees the channel.
 */
static void run_channel(ListChannel *c)
{
    if (c->kind == KIND_LISTS) {
        run_lists(c);
    } else if (c->kind == KIND_COPIES) {
        run_copies(c);
    } else {
        vram_list_run(stage_vram_list(c->list));
        free_channel(c);
    }
}

/*
 * @routine 0251:000 VecRunListChannels0251
 * @routine 0251:009 RunListChannels0251
 * WHAT IT DOES: Runs every list channel that has a kind, from channel 7 down to 0.
 */
WaitRun stage_channels_frame(void)
{
    for (int slot = CHANNELS - 1; slot >= 0; slot--)
        if (g.list_channels[slot].kind != 0)
            run_channel(&g.list_channels[slot]);
    return WAIT_DONE;
}
