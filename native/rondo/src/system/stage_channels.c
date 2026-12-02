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
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define CHANNELS 8
#define EFFECT_BANK 4
#define KIND_LISTS 1
#define KIND_COPIES 3
#define LIST_END 0xFF
#define LIST_RESTART 0xFE
#define COPY_HOLD 0                     /* the codes of a list of copies */
#define COPY_SHIFTED 1
#define COPY_RESTART 2
#define COPY_SHIFTED_BYTES 5            /* the bytes an entry takes */
#define COPY_PLAIN_BYTES 6
#define HOLD_BYTES 2

static const uint8_t *bank(void)
{
    return data_bank(EFFECT_BANK);
}

static void free_channel(ListChannel *c)
{
    c->kind = 0;
    c->list = 0;
    c->hold = 0;
    c->place = 0;
}

/* @routine 0251:133 AddToListWord: adds a byte to the channel's 16-bit word (its place in a list of copies), carrying into the high byte. */
static void add_to_list_word(ListChannel *c, unsigned amount)
{
    unsigned word = ((unsigned)c->word_hi << 8 | c->word_lo) + amount;

    c->word_lo = (uint8_t)word;
    c->word_hi = (uint8_t)(word >> 8);
}

static const uint8_t *word_bytes(const ListChannel *c)
{
    return stage_effect_blocks(bank(), (unsigned)c->word_hi << 8 | c->word_lo);
}

static void load_copy_list(ListChannel *c)
{
    unsigned address = stage_copy_list_address(bank(), c->list);

    c->word_lo = (uint8_t)address;
    c->word_hi = (uint8_t)(address >> 8);
}

/* `count` words (0 is 256) copied inside video memory, in order, from `from` to `to`. */
static void copy_words(unsigned from, unsigned to, unsigned count)
{
    if (count == 0)
        count = 256;
    for (unsigned i = 0; i < count; i++) {
        uint16_t word = vram_read((uint16_t)(from + i));

        vram_write((uint16_t)(to + i), &word, 1);
    }
}

/*
 * Kind 3: the list of copies at the channel's word, one entry after another until a hold or the end. An entry is a code and its
 * operands: 0 holds (its hold) and goes past it, 2 starts the list over, a code with the top bit set ends the list and frees the
 * channel, 1 copies from a shifted place (the read address's low nibble and the write address's high nibble are one byte), and any
 * other copies from a plain place.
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
        const uint8_t *entry = word_bytes(c);
        uint8_t op = entry[0];

        if (op & 0x80) {
            free_channel(c);
            return;
        }
        if (op == COPY_HOLD) {
            c->hold = entry[1];
            add_to_list_word(c, HOLD_BYTES);
            return;
        }
        if (op == COPY_RESTART) {
            load_copy_list(c);
            continue;
        }
        if (op == COPY_SHIFTED) {
            unsigned from = (entry[3] & 0xF0) | (unsigned)entry[1] << 8;
            unsigned to = ((entry[3] & 0x0F) << 4) | (unsigned)entry[2] << 8;

            copy_words(from, to, entry[4]);
            add_to_list_word(c, COPY_SHIFTED_BYTES);
        } else {
            unsigned from = entry[1] | (unsigned)entry[2] << 8;
            unsigned to = entry[3] | (unsigned)entry[4] << 8;

            copy_words(from, to, entry[5]);
            add_to_list_word(c, COPY_PLAIN_BYTES);
        }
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
    list = stage_channel_list(bank(), c->list);
    hold = list[2u * c->place];
    if (hold == LIST_END) {
        free_channel(c);
        return;
    }
    if (hold == LIST_RESTART) {
        c->hold = 0;
        c->place = 0;
        vram_list_run(stage_vram_list(bank(), c->list));
        free_channel(c);
        return;
    }
    c->hold = hold;
    c->place++;
    vram_list_run(stage_vram_list(bank(), list[2u * (c->place - 1u) + 1]));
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
        vram_list_run(stage_vram_list(bank(), c->list));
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
