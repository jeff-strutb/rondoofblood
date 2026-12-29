/*
 * stage_effects.c: the stage's palette effects (src/rondo/system/stage_script_slots.c RunScriptSlotsByPause and the effect kinds of
 * sector 0251, src/rondo/menu/effect_slots_b.c). The stage overlay's per-frame effect step: the script slots' kinds 1 to 7 stepped
 * from the last down, each playing lists of packed palettes, darkening palettes, writing a colour, flashing, or keeping and
 * restoring the colours. The same kinds as the front end's (menu/effects.c), with the tables of the stage's own copy of the code
 * (data/system_lists_tables.h): the colours are the palette's nine-bit words, blue in bits 0 to 2, red 3 to 5, green 6 to 8.
 */
#include <stdint.h>

#include "data/system_lists_tables.h"
#include "data/system_tables.h"
#include "menu/menu.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/glow.h"
#include "video/video.h"
#include "world/place.h"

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

static uint16_t saved_background[BACKGROUND_COLOURS];
STATE_KEEP(saved_background);
static uint16_t saved_sprites[SPRITE_COLOURS];
STATE_KEEP(saved_sprites);

static void clear_slot(ScriptSlot *s)
{
    *s = (ScriptSlot){ 0 };
}

/* A palette's first colour from a table: the VCE's colour address is nine bits, and every first colour of the stage's lists (the packed
   palettes, the fade lists, the colour entries and the flash palettes of the tables) is below 512 with its 8 or 16 colours inside the
   512 (checked over gen/system_lists_data.c and gen/system_data.c); one outside is a fault and gives colour 0. */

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
 * WHAT IT DOES: Loads a packed palette from a list entry: the colour to start at, and the blocks of eight colours (the original's
 * entry held a pointer to blocks of a ninth-bit byte, top first, and eight colours' low bytes; the tables hold the nine-bit words).
 * The colours go to the palette in order.
 */
static void load_packed_palette(const PackedPalette *p, GlowKind glow, unsigned frames)
{
    unsigned first = fault_index("load_packed_palette", "colour", p->first, COLOURS);

    glow_written(glow, first, 8u * p->blocks, p->colours, frames);
    for (unsigned block = 0; block < p->blocks; block++)
        palette_write((uint16_t)(first + 8 * block), 8, p->colours + 8 * block);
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
        const EffectPaletteList *list;

        if (s->timer != 0) {
            s->timer--;
            return;
        }
        list = system_effect_list(s->script);
        s->timer = (uint8_t)glow_hold(g.stage, s->script, list->hold);
        for (;;) {
            /* the original took the entry at (cursor << 2) + 2 in a byte: its lists have at most 63 entries (tools/tablegen/
               gen_system_lists.c stops on more), so the cursor is below the count, or at it, where the list's end mark was */
            if (s->cursor < list->count) {
                load_packed_palette(&list->palettes[s->cursor], glow_of_list(g.stage, s->script), s->timer + 1u);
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
 * @routine 0251:362 EffectFade0251
 * @routine 0511:362 EffectFade0511
 * @routine 0721:362 EffectFade0721
 * @routine 07D1:362 EffectFade07D1
 * @routine 0881:362 EffectFade0881
 * @routine 0931:362 EffectFade0931
 * @routine 0B41:362 EffectFade0B41
 * @routine 0BF1:362 EffectFade0BF1
 * @routine 0EB1:362 EffectFade0EB1
 * @routine 10C1:362 EffectFade10C1
 * @routine 12D1:362 EffectFade12D1
 * @routine 1611:362 EffectFade1611
 * @routine 16C1:362 EffectFade16C1
 * WHAT IT DOES: Kind 2: once its hold has run down it counts a round, gives the slot back after the eighth, and otherwise takes the
 * list's palettes (a colour address each) and darkens every colour of them by one step in each of its three components.
 */
static void effect_fade(ScriptSlot *s)
{
    const EffectFadeList *list;

    if (s->timer != 0) {
        s->timer--;
        return;
    }
    if (++s->rounds >= FADE_ROUNDS) {
        clear_slot(s);
        return;
    }
    list = system_effect_fade_list(s->script);
    s->timer = list->hold;
    for (unsigned at = 0; at < list->count; at++) {
        unsigned first = fault_index("effect_fade", "colour", list->firsts[at], COLOURS);
        uint16_t colours[PALETTE_SIZE];

        palette_read((uint16_t)first, PALETTE_SIZE, colours);
        for (unsigned i = 0; i < PALETTE_SIZE; i++)
            colours[i] = colour_of(down(blue(colours[i]), 1), down(red(colours[i]), 1), down(green(colours[i]), 1));
        palette_write((uint16_t)first, PALETTE_SIZE, colours);
    }
}

/*
 * @routine 0251:40B EffectShade0251
 * WHAT IT DOES: Kind 3: a slot of this kind plays a list of packed palettes darkening by a shrinking amount. No code of the stage
 * starts a slot of kind 3 (every script_slot_start and script_slot_set gives 1, 2, 4 or 5: tools/tablegen/gen_system_lists.c), so
 * its lists are not in the tables, and one found here is a start the tables do not know.
 */
static void effect_shade(ScriptSlot *s)
{
    fault("effect_shade", "script of a slot of kind 3", s->script, 0);
}

/*
 * @routine 0251:4FF EffectColour0251
 * @routine 0511:4FF EffectColour0511
 * @routine 05C1:4FF EffectColour05C1
 * @routine 0721:4FF EffectColour0721
 * @routine 07D1:4FF EffectColour07D1
 * @routine 0881:4FF EffectColour0881
 * @routine 0931:4FF EffectColour0931
 * @routine 0B41:4FF EffectColour0B41
 * @routine 0BF1:4FF EffectColour0BF1
 * @routine 0EB1:4FF EffectColour0EB1
 * @routine 10C1:4FF EffectColour10C1
 * @routine 12D1:4FF EffectColour12D1
 * @routine 1611:4FF EffectColour1611
 * @routine 16C1:4FF EffectColour16C1
 * WHAT IT DOES: Kind 4: writes one colour of a table (the list number picks four bytes: a colour address, and the colour's two
 * bytes) and gives the slot back.
 */
static void effect_colour(ScriptSlot *s)
{
    const EffectColour *entry = system_effect_colour(s->script);
    uint16_t colour = (uint16_t)(entry->colour & 0x1FF);

    palette_write((uint16_t)fault_index("effect_colour", "colour", entry->at, COLOURS), 1, &colour);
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
    StageFlashPalettes palettes;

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
        unsigned index = (unsigned)((uint8_t)(s->script << 5) >> 1) + round;   /* a word a colour: the original's offset is twice this, at most $FE, no byte wrap */
        uint16_t colour = stage_effect_flash_colour(index);

        for (unsigned i = 0; i < PALETTE_SIZE; i++)
            fill[i] = colour;
    }
    palettes = stage_effect_flash_palettes();
    for (at = 0; at < palettes.count; at++)
        palette_write((uint16_t)fault_index("effect_flash", "colour", palettes.at[at], COLOURS), PALETTE_SIZE, fill);
}

/* @routine 0251:539 EffectVceSave0251: Kind 6: keeps all 512 colours. */
static void effect_save(ScriptSlot *s)
{
    (void)s;
    palette_read(0, COLOURS, effect_saved_colours());
}

/* @routine 0251:543 EffectVceRestore0251: Kind 7: puts all 512 kept colours back. */
static void effect_restore(ScriptSlot *s)
{
    (void)s;
    palette_write(0, COLOURS, effect_saved_colours());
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

    /* RunScriptSlotByKind jumps through the table at $82DB by kind less one: 7 words ($82E9 $8362 $840B $84FF $8560 $8539 $8543, the seven
       effects), then $30BD and $F03C, which are not routines (sector 0x251 offset 0x2DB); callers run only a slot with a kind */
    if (s->kind < 1 || s->kind > sizeof effects / sizeof effects[0]) {
        fault("effect_dispatch", "script slot kind", s->kind, sizeof effects / sizeof effects[0] + 1);
        return;
    }
    effects[s->kind - 1](s);
}

/*
 * @routine 0251:29F RunScriptSlotsByPause
 * @routine 0251:2B3 RunAllScriptSlots
 * @routine 0251:2A8 RunScriptSlotIfUsed
 * @routine 0251:2AE RunScriptSlot3Flash
 * WHAT IT DOES: One frame of the stage's palette effects: while the game is paused (bit 0 of g.paused) only slots 2 and $0B run;
 * otherwise, if slot 3 holds kind 5 only that runs; else every slot from $0B down to 0 that has a kind is run.
 */
WaitRun stage_effects_frame(void)
{
    glow_frame();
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

/* What of this is a room's own (world/place.h). */
void effects_place_parts(void)
{
    place_part(&saved_background, sizeof saved_background);
    place_part(&saved_sprites, sizeof saved_sprites);
}
