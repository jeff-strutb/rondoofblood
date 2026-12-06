/*
 * stage_channels.c: the stage's list channels (src/rondo/system/list_channels_stages.c RunListChannel0251, sector 0251's code in bank 4):
 * the stage overlay's per-frame list channel runner. As the front end's (menu/list_channels.c) but for the tables of the stage's own copy
 * of the code (data/system_lists_tables.h). There are eight channels; each holds a kind and runs once a frame, from the last down:
 *
 *   kind 3  steps a list of video-memory copies (the channel's word is its place in the list: the step's number);
 *   any other kind runs one video-memory list and frees the channel.
 *
 * The original's kind 1 (a list of video-memory lists with a hold between them) is started by no code of the stage (every
 * list_channel_start gives kind 2 or 3: tools/tablegen/gen_system_lists.c), so it is not here.
 */
#include <stdint.h>

#include "data/system_lists_tables.h"
#include "data/video_tables.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define CHANNELS 8
#define KIND_COPIES 3

static void free_channel(ListChannel *c)
{
    c->kind = 0;
    c->list = 0;
    c->hold = 0;
    c->place = 0;
}

/* The channel's word (its place in the list of copies: the number of the step). */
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
    place_set(c, 0);
}

/* `count` words (0 is 256) of a step copied, in order, from its source to its destination: each side tile words or map entries by its own address. */
static void copy_words(const CopyStep *step)
{
    copy_step_words(step, step->count == 0 ? 256u : step->count);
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
        CopyStep step = system_copy_step(c->list, place_of(c), map_columns());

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
    if (c->kind == KIND_COPIES) {
        run_copies(c);
    } else {
        vram_pieces_run(system_vram_list(c->list));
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
