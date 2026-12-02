/*
 * ending_effects.c: the palette effects of the ending's bank (the record's sector $0111, six hundred bytes of the overlay's
 * second bank): the twelve script slots, each a kind and a list number, stepped from the last down every frame (the kernel's
 * frame calls EndingEffectEntry before the mode).
 *
 *   kind 1  plays a list of packed palettes, one a step, a hold between them, a number of rounds;
 *   kind 2  darkens palettes in eight rounds, each colour's three components by one.
 *
 * The bank is the same code as the front end's effects (effects.c) with the ending's own lists (data/ending_tables.h); kinds 3
 * to 7 of its table (shade, colour, flash, keep and put back the colours) are copies the ending never starts: no command and
 * no handler of the ending's script starts a kind past 2.
 */
#include <stdint.h>

#include "data/ending_tables.h"
#include "menu/ending.h"
#include "menu/menu_internal.h"
#include "system/state.h"
#include "video/video.h"

enum {
    SLOTS = 12,
    TOP_SLOT = 11,
    PAUSED_SLOT_A = 2,                  /* the slots a paused frame runs */
    PAUSED_SLOT_B = 11,
    FLASH_SLOT = 3,                     /* a flash in this slot runs alone */
    KIND_LIST = 1,
    KIND_FADE = 2,
    KIND_FLASH = 5,
    LIST_END = 0xFF,
    FADE_ROUNDS = 8,
    PALETTE_SIZE = 16,
    COLOURS = 512,
    COMPONENT_MASK = 7
};

/* The slot's fields by what these effects keep in them. */
#define CURSOR(s) ((s)->field_18)
#define ROUNDS(s) ((s)->field_24)

/* A slot given back: every one of its fields cleared. */
static void clear_slot(ScriptSlot *s)
{
    *s = (ScriptSlot){ 0 };
}

/* A colour's three components, each as 0 to 7 (blue in bits 0 to 2, red in 3 to 5, green in 6 to 8). */
static unsigned blue(uint16_t colour) { return colour & COMPONENT_MASK; }
static unsigned red(uint16_t colour) { return (colour >> 3) & COMPONENT_MASK; }
static unsigned green(uint16_t colour) { return (colour >> 6) & COMPONENT_MASK; }

static uint16_t colour_of(unsigned b, unsigned r, unsigned gr)
{
    return (uint16_t)(b | r << 3 | gr << 6);
}

static unsigned down(unsigned component, unsigned amount)
{
    return component > amount ? component - amount : 0;
}

/*
 * @routine 0111:4CE LoadPackedPaletteC
 * WHAT IT DOES: Loads a packed palette from a list entry: the colour to start at (two bytes), and a pointer to the blocks (two
 * bytes): a count less one, then for each block a byte of ninth bits (top first) and eight colours' low bytes, nine bytes a
 * block. The colours go to the palette in order.
 */
static void load_packed_palette(const uint8_t *entry)
{
    unsigned first = (entry[0] | entry[1] << 8) & (COLOURS - 1);
    const uint8_t *blocks = ending_effect_blocks(entry[2] | entry[3] << 8);
    unsigned count = blocks[0] + 1u, block, i;

    for (block = 0; block < count; block++) {
        const uint8_t *at = blocks + 9 * block + 1;
        uint16_t colours[8];

        for (i = 0; i < 8; i++)
            colours[i] = (uint16_t)(at[1 + i] | (((at[0] >> (7 - i)) & 1) << 8));
        palette_write((first + 8 * block) & (COLOURS - 1), 8, colours);
    }
}

/*
 * @routine 0111:2F8 EndingEffectList
 * WHAT IT DOES: Kind 1: once its hold has run down it takes the list's palettes one a step (each loaded, the hold set from the
 * list's first byte); when the list ends it counts a round and starts the list again, and when the rounds the list names have
 * been played it gives the slot back.
 */
static void effect_list(ScriptSlot *s)
{
    for (;;) {
        const uint8_t *list;

        if (s->timer != 0) {
            s->timer--;
            return;
        }
        list = ending_effect_list(s->script);
        s->timer = list[0];
        for (;;) {
            uint8_t at = (uint8_t)((CURSOR(s) << 2) + 2);

            if (list[at] != LIST_END) {
                load_packed_palette(list + at);
                CURSOR(s)++;
                break;
            }
            ROUNDS(s)++;
            CURSOR(s) = 0;
            if (list[1] & 0x80)
                continue;
            if ((list[1] & 0x7F) >= ROUNDS(s))
                continue;
            clear_slot(s);
            return;
        }
    }
}

/*
 * @routine 0111:371 EndingEffectFade
 * WHAT IT DOES: Kind 2: once its hold has run down it counts a round, gives the slot back after the eighth, and otherwise
 * takes the list's palettes (a colour address each, ended by $FF) and darkens every colour of them by one step in each of its
 * three components.
 */
static void effect_fade(ScriptSlot *s)
{
    const uint8_t *list;
    unsigned at, i;

    if (s->timer != 0) {
        s->timer--;
        return;
    }
    if (++ROUNDS(s) >= FADE_ROUNDS) {
        clear_slot(s);
        return;
    }
    list = ending_effect_fade_list(s->script);
    s->timer = list[0];
    for (at = 1; list[at] != LIST_END; at += 2) {
        unsigned first = (list[at] | list[at + 1] << 8) & (COLOURS - 1);
        uint16_t colours[PALETTE_SIZE];

        palette_read(first, PALETTE_SIZE, colours);
        for (i = 0; i < PALETTE_SIZE; i++)
            colours[i] = colour_of(down(blue(colours[i]), 1), down(red(colours[i]), 1), down(green(colours[i]), 1));
        palette_write(first, PALETTE_SIZE, colours);
    }
}

/*
 * @routine 0111:2DA EndingEffectDispatch
 * WHAT IT DOES: Sends a slot to the effect its kind names (the bank's table of seven, kind 1 first). Kinds 3 to 7 are not
 * converted here: the ending never starts them.
 */
static void effect_dispatch(unsigned slot)
{
    ScriptSlot *s = &g.script_slots[slot];

    switch (s->kind) {
    case KIND_LIST:
        effect_list(s);
        break;
    case KIND_FADE:
        effect_fade(s);
        break;
    default:
        menu_unconverted("a palette effect of the ending's bank past the fade (kinds 3 to 7: the ending never starts them)");
        break;
    }
}

/*
 * @routine 0111:2AE EndingEffectStep
 * @routine 0111:003 EndingEffectEntry
 * WHAT IT DOES: One frame of the ending's palette effects: while the game is paused (bit 0 of g.paused) only slots 2 and $0B
 * run; otherwise, if slot 3 holds kind 5 only that runs; else every slot from $0B down to 0 that has a kind is run.
 */
WaitRun ending_effects_frame(void)
{
    int slot;

    if (g.paused & 1) {
        if (g.script_slots[PAUSED_SLOT_A].kind != 0)
            effect_dispatch(PAUSED_SLOT_A);
        if (g.script_slots[PAUSED_SLOT_B].kind != 0)
            effect_dispatch(PAUSED_SLOT_B);
        return WAIT_DONE;
    }
    if (g.script_slots[FLASH_SLOT].kind == KIND_FLASH) {
        effect_dispatch(FLASH_SLOT);
        return WAIT_DONE;
    }
    for (slot = TOP_SLOT; slot >= 0; slot--)
        if (g.script_slots[slot].kind != 0)
            effect_dispatch((unsigned)slot);
    return WAIT_DONE;
}
