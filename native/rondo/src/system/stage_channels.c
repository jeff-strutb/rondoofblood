/*
 * stage_channels.c: the stage's list channels (src/rondo/system/list_channels_stages.c RunListChannel0251, sector 0251's code in bank 4):
 * the stage overlay's per-frame list channel runner. As the front end's (menu/list_channels.c) but for the tables of the stage's own copy
 * of the code (data/system_lists_tables.h). There are eight channels; each holds a kind and runs once a frame, from the last down:
 *
 *   kind 3  steps a list of video-memory copies (the channel's word is its place in the list: the step's number);
 *   any other kind runs one video-memory list and frees the channel.
 *
 * The original's kind 1 (a list of video-memory lists with a hold between them) has no native form: a channel of that kind is a fault,
 * and the channel is freed.
 */
#include <stdint.h>

#include "data/system_lists_tables.h"
#include "data/video_tables.h"
#include "object/terrain_grid.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"
#include "world/place.h"

#define CHANNELS 8
#define KIND_LIST_OF_LISTS 1
#define KIND_COPIES 3

static void free_channel(ListChannel *c)
{
    c->kind = 0;
    c->list = 0;
    c->hold = 0;
    c->place = 0;
}

/*
 * @routine 0251:133 AddToListWord
 * The channel's word (c->word, one 16-bit number) is its place in a list of copies, the number of the step: set to the place of the
 * entry after the one just taken (data/ gives it), and to 0 at the list's start.
 */
static void load_copy_list(ListChannel *c)
{
    c->word = 0;
}

/* The world place of the object that started each channel's list (list_channel_anchor). */
static int list_anchor_x[LIST_CHANNELS], list_anchor_y[LIST_CHANNELS];
STATE_KEEP(list_anchor_x);
STATE_KEEP(list_anchor_y);

void list_channel_anchor(uint8_t channel, int x, int y)
{
    if (channel >= LIST_CHANNELS) {
        fault("list_channel_anchor", "channel", channel, LIST_CHANNELS);
        return;
    }
    list_anchor_x[channel] = x;
    list_anchor_y[channel] = y;
}

#define COPY_WORDS_MAX 256u             /* a step copies at most 256 words (a count of 0) */

/* `count` words (0 is 256) of a step copied, in order, from its source to its destination: each side tile words or map entries by its own address.
   No terrain is written: the only copy that ends in map entries is route 17's list 0, which puts tile words into the map's row 63, the row
   above the screen's top, where the original's terrain read found them as leftovers (the stage's terrain has no such row). */
static void copy_words(const CopyStep *step)
{
    unsigned count = step->count == 0 ? COPY_WORDS_MAX : step->count;

    copy_step_words(step, count);
}

/* A video-memory list run (vram_pieces_run), and the terrain cells of the map entries it wrote, for a list that draws the stage's own terrain
   (the generator gave its map pieces their kinds): from the same pieces. */
static void run_vram_list(unsigned channel, VramPieceList list)
{
    const VramPieces *pieces = (g.idle_flag & 1) ? list.idle : list.busy;

    vram_pieces_run(list);
    if (!pieces)
        return;
    for (unsigned i = 0; i < pieces->count; i++) {
        const VramPiece *p = &pieces->pieces[i];

        if (p->in_map && p->kinds) {
            terrain_anchor_world(list_anchor_x[channel], list_anchor_y[channel]);
            terrain_cells(p->map_place, p->kinds, p->count);
        }
    }
    terrain_anchor_clear();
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
        CopyStep step = system_copy_step(c->list, c->word);

        if (step.kind == COPY_STEP_END) {
            free_channel(c);
            return;
        }
        if (step.kind == COPY_STEP_HOLD) {
            c->hold = step.hold;
            c->word = step.next;
            return;
        }
        if (step.kind == COPY_STEP_RESTART) {
            load_copy_list(c);
            continue;
        }
        copy_words(&step);
        c->word = step.next;
    }
}

/*
 * @routine 0251:018 RunListChannel0251
 * @routine 05C1:018 RunListChannel05C1
 * @routine 0721:018 RunListChannel0721
 * @routine 0881:018 RunListChannel0881
 * @routine 0E01:018 RunListChannel0E01
 * @routine 0EB1:018 RunListChannel0EB1
 * @routine 0F61:018 RunListChannel0F61
 * @routine 1011:018 RunListChannel1011
 * @routine 10C1:018 RunListChannel10C1
 * @routine 1171:018 RunListChannel1171
 * @routine 16C1:018 RunListChannel16C1
 * @routine 18D1:018 RunListChannel18D1
 * @routine 07D1:018 RunListChannel07D1
 * @routine 0931:018 RunListChannel0931
 * @routine 09E1:018 RunListChannel09E1
 * @routine 0B41:018 RunListChannel0B41
 * @routine 12D1:018 RunListChannel12D1
 * @routine 1611:018 RunListChannel1611
 * @routine 0511:018 RunListChannel0511
 * @routine 0A91:018 RunListChannel0A91
 * @routine 0BF1:018 RunListChannel0BF1
 * @routine 0D51:018 RunListChannel0D51
 * @routine 0251:142 VramListFromTableC
 * @routine 0511:142 VramListFromTableD
 * @routine 05C1:142 VramListFromTableE
 * @routine 0721:142 VramListFromTableF
 * @routine 07D1:142 VramListFromTableG
 * @routine 0881:142 VramListFromTableH
 * @routine 0931:142 VramListFromTableI
 * @routine 09E1:142 VramListFromTableJ
 * @routine 0A91:142 VramListFromTableK
 * @routine 0B41:142 VramListFromTableL
 * @routine 0BF1:142 VramListFromTableM
 * @routine 0D51:142 VramListFromTableN
 * @routine 0E01:142 VramListFromTableO
 * @routine 0EB1:142 VramListFromTableP
 * @routine 0F61:142 VramListFromTableQ
 * @routine 1011:142 VramListFromTableR
 * @routine 10C1:142 VramListFromTableS
 * @routine 1171:142 VramListFromTableT
 * @routine 1611:142 VramListFromTableU
 * @routine 16C1:142 VramListFromTableV
 * @routine 18D1:142 VramListFromTableW
 * WHAT IT DOES: Runs one list channel by its kind: 3 steps a list of copies, any other runs one video-memory list (the original's
 * VramListFromTable) and frees the channel.
 */
static void run_channel(ListChannel *c)
{
    if (c->kind == KIND_LIST_OF_LISTS) {
        /* The original's kind 1 plays a list of VRAM lists with a hold between them, from the overlay's table of channel lists at $9800
           (menu/list_channels_census.c run_list_channel); the stage's data has no such lists, so there is nothing to play */
        fault("run_channel", "list channel kind 1 (a list of VRAM lists), list", c->list, 0);
        free_channel(c);
        return;
    }
    if (c->kind == KIND_COPIES) {
        run_copies(c);
    } else {
        run_vram_list((unsigned)(c - g.list_channels), system_vram_list(c->list));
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
        if (g.list_channels[slot].kind != 0) {
            video_shared_writing(place_channel_of_player((unsigned)slot));
            run_channel(&g.list_channels[slot]);
            video_shared_writing(false);
        }
    return WAIT_DONE;
}

/* What of this is a room's own (world/place.h). */
void channels_place_parts(void)
{
    place_part(&list_anchor_x, sizeof list_anchor_x);
    place_part(&list_anchor_y, sizeof list_anchor_y);
}
