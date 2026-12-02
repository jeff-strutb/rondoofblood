/*
 * list_channels.c: the list channels of the front end's overlay (the scene's per-frame entry 0, RunListChannels).
 * There are eight channels; each holds a kind and runs once a frame, from the last down:
 *
 *   kind 1  plays a list of video-memory lists with a hold between them (the channel's place counts along it);
 *   kind 3  steps a list of video-memory copies (the channel's word is its place in the list);
 *   any other kind runs one video-memory list and frees the channel.
 *
 * A video-memory list is run by the video area (vram_list_run); the copies are done here, word by word, through the
 * game's own copy of video memory.
 */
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
    LIST_RESTART = 0xFE,
    COPY_HOLD = 0,                      /* the codes of a list of copies */
    COPY_SHIFTED = 1,
    COPY_RESTART = 2,
    COPY_SHIFTED_BYTES = 5,             /* the bytes an entry takes */
    COPY_PLAIN_BYTES = 6,
    HOLD_BYTES = 2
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

/*
 * @routine 00C5:133 AddToListWord
 * WHAT IT DOES: Adds a byte to the channel's 16-bit word (its place in a list of copies), carrying into the high byte.
 * WAITS: no.
 */
static void add_to_list_word(ListChannel *c, unsigned amount)
{
    unsigned word = ((unsigned)c->word_hi << 8 | c->word_lo) + amount;

    c->word_lo = (uint8_t)word;
    c->word_hi = (uint8_t)(word >> 8);
}

/* The channel's word as the bytes of the list it points into. */
static const uint8_t *word_bytes(const ListChannel *c)
{
    return tables->effect_blocks((unsigned)c->word_hi << 8 | c->word_lo);
}

/* The channel's word, taken from the table of lists of copies by the channel's list number. */
static void load_copy_list(ListChannel *c)
{
    unsigned address;

    if (tables->copy_list_address == 0) {
        menu_unconverted("a list of copies of an overlay whose tables have none");
        free_channel(c);
        return;
    }
    address = tables->copy_list_address(c->list);

    c->word_lo = (uint8_t)address;
    c->word_hi = (uint8_t)(address >> 8);
}

/* `count` words (0 is 256) copied inside video memory, in order, from `from` to `to`. */
static void copy_words(unsigned from, unsigned to, unsigned count)
{
    unsigned i;

    if (count == 0)
        count = 256;
    for (i = 0; i < count; i++) {
        uint16_t word = vram_read(from + i);

        vram_write(to + i, &word, 1);
    }
}

/*
 * Kind 3: the list of copies at the channel's word, one entry after another until a hold or the end. An entry is a
 * code and its operands: 0 holds (its hold) and goes past it, 2 starts the list over, a code with the top bit set
 * ends the list and frees the channel, 1 copies from a shifted place (the read address's low nibble and the write
 * address's high nibble are one byte), and any other copies from a plain place.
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
