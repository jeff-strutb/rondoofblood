/*
 * stage_effects.c: the stage's palette effects (src/rondo/system/stage_script_slots.c RunScriptSlotsByPause and the effect kinds of
 * sector 0251, src/rondo/menu/effect_slots_b.c). The stage overlay's per-frame effect step: the script slots' kinds 1 to 7 stepped
 * from the last down, each playing lists of packed palettes, darkening palettes, writing a colour, flashing, or keeping and
 * restoring the colours. The same kinds as the front end's (menu/effects.c), with the tables of the stage's own copy of the code
 * (data/system_tables.h): the colours are the palette's nine-bit words, blue in bits 0 to 2, red 3 to 5, green 6 to 8.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "data/system_tables.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define SLOT_COUNT 12
#define TOP_SLOT 11
#define PAUSED_SLOT_A 2                 /* the slots a paused frame runs */
#define PAUSED_SLOT_B 11
#define FLASH_SLOT 3                    /* a flash in this slot runs alone */
#define KIND_FLASH 5
#define LIST_END 0xFF
#define FADE_ROUNDS 8
#define SHADE_ROUNDS 8
#define FLASH_ROUNDS 16
#define PALETTE_SIZE 16
#define COLOURS 512
#define BACKGROUND_COLOURS 256          /* a flash keeps the background palettes... */
#define SPRITE_FIRST 0x180              /* ...and the last eight sprite palettes */
#define SPRITE_COLOURS 128
#define COMPONENT_MASK 7
#define CURSOR(s) ((s)->field_18)
#define ROUNDS(s) ((s)->field_24)

static uint16_t saved_background[BACKGROUND_COLOURS];
static uint16_t saved_sprites[SPRITE_COLOURS];
static uint16_t saved_all[COLOURS];

static void clear_slot(ScriptSlot *s)
{
    *s = (ScriptSlot){ 0 };
}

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
 * @routine 0251:4BF LoadPackedPalette
 * WHAT IT DOES: Loads a packed palette from a list entry: the colour to start at (two bytes), and a pointer to the blocks (two bytes):
 * a count less one, then for each block a byte of ninth bits (top first) and eight colours' low bytes. The colours go to the palette in
 * order.
 */
static void load_packed_palette(const uint8_t *entry)
{
    unsigned first = (entry[0] | entry[1] << 8) & (COLOURS - 1);

    palette_load_packed((uint16_t)first, stage_effect_blocks(entry + 2));
}

/*
 * @routine 0251:2E9 EffectList0251
 * WHAT IT DOES: Kind 1: once its hold has run down it takes the list's palettes one a step (each loaded, the hold set from the list's
 * first byte); when the list ends it counts a round and starts the list again, and when the rounds the list names have been played it
 * gives the slot back.
 */
static void effect_list(ScriptSlot *s)
{
    for (;;) {
        const uint8_t *list;

        if (s->timer != 0) {
            s->timer--;
            return;
        }
        list = stage_effect_list(s->script);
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
 * @routine 0251:362 EffectFade0251
 * WHAT IT DOES: Kind 2: once its hold has run down it counts a round, gives the slot back after the eighth, and otherwise takes the
 * list's palettes (a colour address each) and darkens every colour of them by one step in each of its three components.
 */
static void effect_fade(ScriptSlot *s)
{
    const uint8_t *list;
    unsigned at;

    if (s->timer != 0) {
        s->timer--;
        return;
    }
    if (++ROUNDS(s) >= FADE_ROUNDS) {
        clear_slot(s);
        return;
    }
    list = stage_effect_fade_list(s->script);
    s->timer = list[0];
    for (at = 1; list[at] != LIST_END; at += 2) {
        unsigned first = (list[at] | list[at + 1] << 8) & (COLOURS - 1);
        uint16_t colours[PALETTE_SIZE];

        palette_read((uint16_t)first, PALETTE_SIZE, colours);
        for (unsigned i = 0; i < PALETTE_SIZE; i++)
            colours[i] = colour_of(down(blue(colours[i]), 1), down(red(colours[i]), 1), down(green(colours[i]), 1));
        palette_write((uint16_t)first, PALETTE_SIZE, colours);
    }
}

/*
 * @routine 0251:40B EffectShade0251
 * WHAT IT DOES: Kind 3: once its hold has run down it counts a round (the slot is given back after the eighth), and takes the list's
 * palettes (a colour address and a pointer to blocks of packed colours); each colour is written with each of its three components
 * taken down by 7 less the round, not below zero.
 */
static void effect_shade(ScriptSlot *s)
{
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
    list = stage_effect_shade_list(s->script);
    s->timer = list[0];
    for (at = 1; list[at] != LIST_END; at += 4) {
        unsigned first = (list[at] | list[at + 1] << 8) & (COLOURS - 1);
        const uint8_t *blocks = stage_effect_blocks(list + at + 2);
        unsigned count = blocks[0] + 1u;

        for (unsigned block = 0; block < count; block++) {
            const uint8_t *data = blocks + 9 * block + 1;
            uint16_t colours[8];

            for (unsigned i = 0; i < 8; i++) {
                uint16_t colour = (uint16_t)(data[1 + i] | (((data[0] >> (7 - i)) & 1) << 8));

                colours[i] = colour_of(down(blue(colour), step), down(red(colour), step), down(green(colour), step));
            }
            palette_write((uint16_t)((first + 8 * block) & (COLOURS - 1)), 8, colours);
        }
    }
}

/*
 * @routine 0251:4FF EffectColour0251
 * WHAT IT DOES: Kind 4: writes one colour of a table (the list number picks four bytes: a colour address, and the colour's two
 * bytes) and gives the slot back.
 */
static void effect_colour(ScriptSlot *s)
{
    const uint8_t *entry = stage_effect_colour(s->script);
    uint16_t colour = (uint16_t)((entry[2] | entry[3] << 8) & 0x1FF);

    palette_write((uint16_t)((entry[0] | entry[1] << 8) & (COLOURS - 1)), 1, &colour);
    clear_slot(s);
}

/*
 * @routine 0251:560 EffectFlash0251
 * WHAT IT DOES: Kind 5: the first time (round 0) keeps the 256 background and 128 sprite colours; each round after it fills a
 * 16-colour palette with one colour of its table (the list number times 16 colours, the round times one) and writes it over every
 * palette the table of palettes names; after the sixteenth round it puts the kept colours back and gives the slot up. The fade
 * flag is set while it runs.
 */
static void effect_flash(ScriptSlot *s)
{
    unsigned round, at;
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
        uint16_t colour = stage_effect_flash_colour(index);

        for (unsigned i = 0; i < PALETTE_SIZE; i++)
            fill[i] = colour;
    }
    palettes = stage_effect_flash_palettes();
    for (at = 0; palettes[at] != LIST_END; at += 2)
        palette_write((uint16_t)((palettes[at] | palettes[at + 1] << 8) & (COLOURS - 1)), PALETTE_SIZE, fill);
}

/* @routine 0251:539 EffectVceSave0251: Kind 6: keeps all 512 colours. */
static void effect_save(ScriptSlot *s)
{
    (void)s;
    palette_read(0, COLOURS, saved_all);
}

/* @routine 0251:543 EffectVceRestore0251: Kind 7: puts all 512 kept colours back. */
static void effect_restore(ScriptSlot *s)
{
    (void)s;
    palette_write(0, COLOURS, saved_all);
}

/*
 * @routine 0251:2CB RunScriptSlotByKind
 * WHAT IT DOES: Sends a slot to the effect its kind names, kind 1 first.
 */
static void effect_dispatch(unsigned slot)
{
    static void (*const effects[])(ScriptSlot *) = {
        effect_list, effect_fade, effect_shade, effect_colour, effect_flash, effect_save, effect_restore
    };
    ScriptSlot *s = &g.script_slots[slot];

    if (getenv("RONDO_DEV_TRACE")) {             /* a development aid: each slot's kind and list as they change */
        static uint8_t seen_kind[SCRIPT_SLOTS], seen_list[SCRIPT_SLOTS];

        if (seen_kind[slot] != s->kind || seen_list[slot] != s->script) {
            seen_kind[slot] = s->kind;
            seen_list[slot] = s->script;
            fprintf(stderr, "trace: effect slot %X kind %u list %02X timer %02X\n", slot, s->kind, s->script, s->timer);
        }
    }
    if (s->kind >= 1 && s->kind <= sizeof effects / sizeof effects[0])
        effects[s->kind - 1](s);
}

/*
 * @routine 0251:29F RunScriptSlotsByPause
 * @routine 0251:2B3 RunAllScriptSlots
 * WHAT IT DOES: One frame of the stage's palette effects: while the game is paused (bit 0 of g.paused) only slots 2 and $0B run;
 * otherwise, if slot 3 holds kind 5 only that runs; else every slot from $0B down to 0 that has a kind is run.
 */
WaitRun stage_effects_frame(void)
{
    if (g.paused & 1) {
        if (g.script_slots[PAUSED_SLOT_A].kind != 0)
            effect_dispatch(PAUSED_SLOT_A);
        if (g.script_slots[PAUSED_SLOT_B].kind != 0)
            effect_dispatch(PAUSED_SLOT_B);
        return WAIT_DONE;
    }
    if (g.script_slots[FLASH_SLOT].kind == KIND_FLASH) {
        effect_flash(&g.script_slots[FLASH_SLOT]);
        return WAIT_DONE;
    }
    for (int slot = TOP_SLOT; slot >= 0; slot--)
        if (g.script_slots[slot].kind != 0)
            effect_dispatch((unsigned)slot);
    return WAIT_DONE;
}
