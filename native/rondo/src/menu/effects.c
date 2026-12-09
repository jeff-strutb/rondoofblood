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
 * green in 6 to 8. The lists are typed (data/effect_lists.h), by the set of tables the caller chooses (menu/overlay_tables.h).
 */
#include <stdint.h>

#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "menu/overlay_tables.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/video.h"

enum {
    SLOTS = 12,
    TOP_SLOT = 11,
    PAUSED_SLOT_A = 2,                  /* the slots a paused frame runs */
    PAUSED_SLOT_B = 11,
    FLASH_SLOT = 3,                     /* a flash in this slot runs alone */
    FADE_ROUNDS = 8,
    SHADE_ROUNDS = 8,
    FLASH_ROUNDS = 16,
    PALETTE_SIZE = 16,
    COLOURS = 512,
    BACKGROUND_COLOURS = 256,           /* a flash keeps the background palettes... */
    SPRITE_FIRST = 0x180,               /* ...and the last eight sprite palettes */
    SPRITE_COLOURS = 128,
    COLOURS_LIMIT = 0x200,              /* a colour is nine bits */
    COMPONENT_MASK = 7
};

/* The slot's fields by what these effects keep in them (the record's columns 2 and 3). */

static uint16_t saved_background[BACKGROUND_COLOURS];
STATE_KEEP(saved_background);
static uint16_t saved_sprites[SPRITE_COLOURS];
STATE_KEEP(saved_sprites);
static uint16_t saved_all[COLOURS];
STATE_KEEP(saved_all);

/* The 512 colours kind 6 keeps (and kind 7 puts back); the file menu's leave page fades them. */
uint16_t *effect_saved_colours(void)
{
    return saved_all;
}

/* The set of tables the effects being run read: the title's, or the overlay's whose effects they are. */
static const OverlayTables *tables = &title_overlay_tables;

/*
 * @routine 00C5:40A ClearEffectSlot00C5
 * WHAT IT DOES: A slot given back: every one of its fields cleared.
 */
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
 * WHAT IT DOES: Loads a packed palette from a list entry: the colour to start at, and the blocks of eight colours (the original's
 * entry held a pointer to blocks of a ninth-bit byte, top first, and eight colours' low bytes; the tables hold the nine-bit words).
 * The colours go to the palette in order.
 * WAITS: no.
 */
/* A colour address and the colours from it, which must lie in the palette's 512. The addresses of the lists the game holds are
   all inside it (every list of gen/menu_data.c, scene_bank_data.c and ending_data.c was checked: first + 8 * blocks and
   first + 16 are at most 512). A run past the end is a fault, and the run is moved back to end at the palette's last colour. */
static unsigned palette_place(const char *routine, unsigned first, unsigned count)
{
    if (first + count > COLOURS) {
        fault(routine, "palette colour run end", first + count, COLOURS);
        return COLOURS - count;
    }
    return first;
}

static void load_packed_palette(const PackedPalette *p)
{
    for (unsigned block = 0; block < p->blocks; block++)
        palette_write(palette_place("load_packed_palette", p->first + 8 * block, 8), 8, p->colours + 8 * block);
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
        const EffectPaletteList *list;

        if (s->timer != 0) {
            s->timer--;
            return;
        }
        list = tables->effect_list(s->script);
        s->timer = list->hold;
        for (;;) {
            /* the original took the entry at (cursor << 2) + 2 in a byte: its lists have at most 63 entries (tools/tablegen/
               gen_menu.c stops on more), so the cursor is below the count, or at it, where the list's end mark was */
            if (s->cursor < list->count) {
                load_packed_palette(&list->palettes[s->cursor]);
                s->cursor++;
                break;
            }
            s->rounds++;
            s->cursor = 0;
            if (list->forever)
                continue;
            if (list->rounds >= s->rounds)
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
    const EffectFadeList *list;
    unsigned at, i;

    if (s->timer != 0) {
        s->timer--;
        return;
    }
    if (++s->rounds >= FADE_ROUNDS) {
        clear_slot(s);
        return;
    }
    list = tables->effect_fade_list(s->script);
    s->timer = list->hold;
    for (at = 0; at < list->count; at++) {
        unsigned first = palette_place("effect_fade", list->firsts[at], PALETTE_SIZE);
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
    const EffectShadeList *list;
    unsigned at, step;

    if (tables->effect_shade_list == 0) {       /* the set holds no list for kind 3: the original's effect has nothing to read here */
        fault("effect_shade", "list (the set holds none)", s->script, 0);
        return;
    }
    if (s->timer != 0) {
        s->timer--;
        return;
    }
    if (++s->rounds >= SHADE_ROUNDS) {
        clear_slot(s);
        return;
    }
    step = s->rounds ^ 7;
    list = tables->effect_shade_list(s->script);
    s->timer = list->hold;
    for (at = 0; at < list->count; at++) {
        const PackedPalette *p = &list->palettes[at];

        for (unsigned block = 0; block < p->blocks; block++) {
            uint16_t colours[8];

            for (unsigned i = 0; i < 8; i++) {
                uint16_t colour = p->colours[8 * block + i];

                colours[i] = colour_of(down(blue(colour), step), down(red(colour), step), down(green(colour), step));
            }
            palette_write(palette_place("effect_shade", p->first + 8 * block, 8), 8, colours);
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
    const EffectColour *entry;
    uint16_t colour;

    if (tables->effect_colour == 0) {           /* the set holds no colour for kind 4 */
        fault("effect_colour", "colour list (the set holds none)", s->script, 0);
        return;
    }
    entry = tables->effect_colour(s->script);
    /* a colour is nine bits; every colour of the lists is under $200 (all of gen/), and palette_write keeps a colour's low nine */
    if (entry->colour >= COLOURS_LIMIT)
        fault("effect_colour", "colour", entry->colour, COLOURS_LIMIT);
    colour = entry->colour;
    palette_write(palette_place("effect_colour", entry->at, 1), 1, &colour);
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
    unsigned round, at;
    uint16_t fill[PALETTE_SIZE];
    OverlayFlashPalettes palettes;

    if (tables->flash_palettes == 0 || tables->flash_colour == 0) {     /* the set holds no tables for kind 5 */
        fault("effect_flash", "flash tables (the set holds none)", s->script, 0);
        return;
    }
    g.fade_active = 1;
    if (s->rounds == 0) {
        palette_read(0, BACKGROUND_COLOURS, saved_background);
        palette_read(SPRITE_FIRST, SPRITE_COLOURS, saved_sprites);
    }
    round = ++s->rounds;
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

        for (unsigned i = 0; i < PALETTE_SIZE; i++)
            fill[i] = colour;
    }
    palettes = tables->flash_palettes();
    for (at = 0; at < palettes.count; at++)
        palette_write(palette_place("effect_flash", palettes.at[at], PALETTE_SIZE), PALETTE_SIZE, fill);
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

    /* the original's table of handlers (the title overlay's, 00C5:839C) has 7 words, for kinds 1 to 7; the two words after them
       (0x30BD, 0xF03C) are the bytes of the first handler's code, and a kind of 0 reads the word before the table */
    if (s->kind < 1 || s->kind > sizeof effects / sizeof effects[0]) {
        fault("effect_dispatch", "kind", s->kind, sizeof effects / sizeof effects[0]);
        return;
    }
    effects[s->kind - 1](s);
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
