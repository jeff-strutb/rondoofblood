/*
 * effects.c: the palette effects of the front end's overlay (the scene's per-frame entry 1, EffectStep). There are
 * twelve effect slots (the game's script slots); each holds a kind from 1 to 7 and a list number, and every frame the
 * slots are stepped from the last down:
 *
 *   kind 1  plays a list of packed palettes, one a step, a hold between them, a number of rounds;
 *   kind 2  darkens palettes in eight rounds, each colour's three components by one;
 *   kind 3  darkens palettes in eight rounds by an amount that shrinks with the round;
 *   kind 4  writes one colour and ends;
 *   kind 5  flashes: fills the palettes with a colour of a table, each round, for 16 rounds, then puts them back;
 *   kind 6  keeps the 512 colours; kind 7 puts them back.
 *
 * The colours are the palette's own copy (video/video.h), as nine-bit words: blue in bits 0 to 2, red in 3 to 5 and
 * green in 6 to 8. The lists are in the overlay (data/menu_tables.h).
 */
#include <stdint.h>

#include "data/menu_tables.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "menu/overlay_tables.h"
#include "system/state.h"
#include "video/video.h"

enum {
    SLOTS = 12,
    TOP_SLOT = 11,
    PAUSED_SLOT_A = 2,                  /* the slots a paused frame runs */
    PAUSED_SLOT_B = 11,
    FLASH_SLOT = 3,                     /* a flash in this slot runs alone */
    LIST_END = 0xFF,
    FADE_ROUNDS = 8,
    SHADE_ROUNDS = 8,
    FLASH_ROUNDS = 16,
    PALETTE_SIZE = 16,
    COLOURS = 512,
    BACKGROUND_COLOURS = 256,           /* a flash keeps the background palettes... */
    SPRITE_FIRST = 0x180,               /* ...and the last eight sprite palettes */
    SPRITE_COLOURS = 128,
    COMPONENT_MASK = 7
};

/* The slot's fields by what these effects keep in them (the record's columns 2 and 3). */
#define CURSOR(s) ((s)->field_18)
#define ROUNDS(s) ((s)->field_24)

static uint16_t saved_background[BACKGROUND_COLOURS];
static uint16_t saved_sprites[SPRITE_COLOURS];
static uint16_t saved_all[COLOURS];

/* The 512 colours kind 6 keeps (and kind 7 puts back); the file menu's leave page fades them. */
uint16_t *effect_saved_colours(void)
{
    return saved_all;
}

/* A slot given back: every one of its fields cleared. */
/* The set of tables the effects being run read: the title's, or the overlay's whose effects they are. */
static const OverlayTables *tables = &title_overlay_tables;

static void clear_slot(ScriptSlot *s)
{
    *s = (ScriptSlot){ 0 };
}

/* A colour's three components, each as 0 to 7. */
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
 * @routine 00C5:580 LoadPackedPaletteB
 * WHAT IT DOES: Loads a packed palette from a list entry: the colour to start at (two bytes), and a pointer to the
 * blocks (two bytes): a count less one, then for each block a byte of ninth bits (top first) and eight colours' low
 * bytes, nine bytes a block. The colours go to the palette in order.
 * WAITS: no.
 */
static void load_packed_palette(const uint8_t *entry)
{
    unsigned first = (entry[0] | entry[1] << 8) & (COLOURS - 1);
    const uint8_t *blocks = tables->effect_blocks(entry[2] | entry[3] << 8);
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
 * @routine 00C5:3AA EffectList00C5
 * WHAT IT DOES: Kind 1: once its hold has run down it takes the list's palettes one a step (each loaded, the hold set
 * from the list's first byte); when the list ends it counts a round and starts the list again, and when the rounds
 * the list names have been played it gives the slot back.
 * WAITS: no.
 */
static void effect_list(ScriptSlot *s)
{
    for (;;) {
        const uint8_t *list;

        if (s->timer != 0) {
            s->timer--;
            return;
        }
        list = tables->effect_list(s->script);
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
 * @routine 00C5:423 EffectFade00C5
 * WHAT IT DOES: Kind 2: once its hold has run down it counts a round, gives the slot back after the eighth, and
 * otherwise takes the list's palettes (a colour address each) and darkens every colour of them by one step in each of
 * its three components.
 * WAITS: no.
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
    list = tables->effect_fade_list(s->script);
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
 * @routine 00C5:4CC EffectShade00C5
 * WHAT IT DOES: Kind 3: once its hold has run down it counts a round (the slot is given back after the eighth), and
 * takes the list's palettes (a colour address and a pointer to blocks of eight colours with their ninth bits in the
 * first byte each); each colour is written with each of its three components taken down by 7 less the round, not
 * below zero.
 * WAITS: no.
 */
static void effect_shade(ScriptSlot *s)
{
    if (tables->effect_shade_list == 0) {
        menu_unconverted("a shading palette effect of an overlay whose tables have none");
        clear_slot(s);
        return;
    }
    const uint8_t *list;
    unsigned at, step;

    if (s->timer != 0) {
        s->timer--;
        return;
    }
    if (++ROUNDS(s) >= SHADE_ROUNDS) {
        clear_slot(s);
        return;
    }
    step = ROUNDS(s) ^ 7;
    list = tables->effect_shade_list(s->script);
    s->timer = list[0];
    for (at = 1; list[at] != LIST_END; at += 4) {
        unsigned first = (list[at] | list[at + 1] << 8) & (COLOURS - 1);
        const uint8_t *blocks = tables->effect_blocks(list[at + 2] | list[at + 3] << 8);
        unsigned count = blocks[0] + 1u, block, i;

        for (block = 0; block < count; block++) {
            const uint8_t *data = blocks + 9 * block + 1;
            uint16_t colours[8];

            for (i = 0; i < 8; i++) {
                uint16_t colour = (uint16_t)(data[1 + i] | (((data[0] >> (7 - i)) & 1) << 8));

                colours[i] = colour_of(down(blue(colour), step), down(red(colour), step), down(green(colour), step));
            }
            palette_write((first + 8 * block) & (COLOURS - 1), 8, colours);
        }
    }
}

/*
 * @routine 00C5:5C0 EffectColour00C5
 * WHAT IT DOES: Kind 4: writes one colour of a table (the list number picks four bytes: a colour address, and the
 * colour's two bytes) and gives the slot back.
 * WAITS: no.
 */
static void effect_colour(ScriptSlot *s)
{
    if (tables->effect_colour == 0) {
        menu_unconverted("a colour palette effect of an overlay whose tables have none");
        clear_slot(s);
        return;
    }
    const uint8_t *entry = tables->effect_colour(s->script);
    uint16_t colour = (uint16_t)((entry[2] | entry[3] << 8) & 0x1FF);

    palette_write((entry[0] | entry[1] << 8) & (COLOURS - 1), 1, &colour);
    clear_slot(s);
}

/*
 * @routine 00C5:621 EffectFlash00C5
 * @routine 00C5:6AC EffectFlashEnd00C5
 * WHAT IT DOES: Kind 5: the first time (round 0) keeps the 256 background and 128 sprite colours; each round after it
 * fills a 16-colour palette with one colour of its table (the list number times 16 colours, the round times one) and
 * writes it over every palette the table of palettes names; after the sixteenth round it puts the kept colours back
 * and gives the slot up. The fade flag (g.fade_active) is set while it runs.
 * WAITS: no.
 */
static void effect_flash(ScriptSlot *s)
{
    if (tables->flash_palettes == 0) {
        menu_unconverted("a flashing palette effect of an overlay whose tables have none");
        clear_slot(s);
        return;
    }
    unsigned round, at, i;
    uint16_t fill[PALETTE_SIZE];
    const uint8_t *palettes;

    g.fade_active = 1;
    if (ROUNDS(s) == 0) {
        palette_read(0, BACKGROUND_COLOURS, saved_background);
        palette_read(SPRITE_FIRST, SPRITE_COLOURS, saved_sprites);
    }
    round = ++ROUNDS(s);
    if (round >= FLASH_ROUNDS) {
        g.fade_active = 0;
        palette_write(0, BACKGROUND_COLOURS, saved_background);
        palette_write(SPRITE_FIRST, SPRITE_COLOURS, saved_sprites);
        clear_slot(s);
        return;
    }
    {
        unsigned index = (uint8_t)((uint8_t)(s->script << 5) + 2 * round);
        uint16_t colour = tables->flash_colour(index);

        for (i = 0; i < PALETTE_SIZE; i++)
            fill[i] = colour;
    }
    palettes = tables->flash_palettes();
    for (at = 0; palettes[at] != LIST_END; at += 2)
        palette_write((palettes[at] | palettes[at + 1] << 8) & (COLOURS - 1), PALETTE_SIZE, fill);
}

/*
 * @routine 00C5:5FA EffectVceSave00C5
 * WHAT IT DOES: Kind 6: keeps all 512 colours.
 * WAITS: no.
 */
static void effect_save(ScriptSlot *s)
{
    (void)s;
    palette_read(0, COLOURS, saved_all);
}

/*
 * @routine 00C5:604 EffectVceRestore00C5
 * WHAT IT DOES: Kind 7: puts all 512 kept colours back.
 * WAITS: no.
 */
static void effect_restore(ScriptSlot *s)
{
    (void)s;
    palette_write(0, COLOURS, saved_all);
}

/*
 * @routine 00C5:38C EffectDispatch00C5
 * WHAT IT DOES: Sends a slot to the effect its kind names, kind 1 first.
 * WAITS: no.
 */
static void effect_dispatch(unsigned slot)
{
    static void (*const effects[])(ScriptSlot *) = {
        effect_list, effect_fade, effect_shade, effect_colour, effect_flash, effect_save, effect_restore
    };
    ScriptSlot *s = &g.script_slots[slot];

    if (s->kind <= sizeof effects / sizeof effects[0])
        effects[s->kind - 1](s);
    else
        menu_unconverted("a palette effect kind past the table");
}

/*
 * @routine 00C5:003 VecEffectStep00C5
 * @routine 00C5:360 EffectStep00C5
 * WHAT IT DOES: One frame of the palette effects: while the game is paused (bit 0 of g.paused) only slots 2 and $0B
 * run; otherwise, if slot 3 holds kind 5 only that runs; else every slot from $0B down to 0 that has a kind is run.
 * WAITS: no.
 */
static WaitRun effects_step(void)
{
    int slot;

    if (g.paused & 1) {
        if (g.script_slots[PAUSED_SLOT_A].kind != 0)
            effect_dispatch(PAUSED_SLOT_A);
        if (g.script_slots[PAUSED_SLOT_B].kind != 0)
            effect_dispatch(PAUSED_SLOT_B);
        return WAIT_DONE;
    }
    if (g.script_slots[FLASH_SLOT].kind == 5) {
        effect_flash(&g.script_slots[FLASH_SLOT]);
        return WAIT_DONE;
    }
    for (slot = TOP_SLOT; slot >= 0; slot--)
        if (g.script_slots[slot].kind != 0)
            effect_dispatch((unsigned)slot);
    return WAIT_DONE;
}

WaitRun effects_run(const OverlayTables *set)
{
    WaitRun run;

    tables = set;
    run = effects_step();
    tables = &title_overlay_tables;
    return run;
}

WaitRun effects_frame(void)
{
    return effects_run(&title_overlay_tables);
}
