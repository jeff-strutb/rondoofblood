/*
 * scene_after_tables.c: the tables of the cutscene overlays after a stage, read from each overlay's bytes by their places in it
 * (scene_after_tables.h). This is the one file that knows where each lies.
 *
 * The overlay of a pair is the last four sectors of the pair's second scene's third read (twelve sectors, the overlay at
 * offset $4000: sectors $267B to $267E for scenes $58 and $59, $2703 to $2706 for $5A and $5B); a table lies at the offset its
 * run address gives from $8000. The patterns the scenes copy lie in the data bank of RAM the overlay mapped at $A000 (bank
 * $0A of the game's banks: the second half of the pair's fourth read).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/scene_after_tables.h"
#include "data/video_tables.h"
#include "data/data_internal.h"
#include "system/dev_state.h"

enum {
    READ_BYTES = 12 * 2048,
    OVERLAY_OFFSET = 0x4000,            /* where the overlay lies in its read */
    OVERLAY_BYTES = 4 * 2048,
    BASE = 0x8000,
    NONE = 0,
    COMMANDS = 19,
    PATTERN_BASE = 0xA000,
    AFTER_PATTERN_BANK = 0x0A,          /* the game's bank mapped at $A000 in these scenes: the patterns the text and LoadPatterns copy lie in it */
    PATTERN_PAGE = 0xB0,                /* the text patterns lie from here, $80 bytes a code */
    PATTERN_DESTINATION = 0x7000,
    BLANK_GLYPH_BYTES = 32
};

/* The rows the load-patterns object copies, as the addresses its code names (in the pattern bank). */
static const uint16_t PATTERN_ROWS[AFTER_PATTERN_ROWS] = { 0xB980, 0xB380, 0xB200, 0xB680, 0xB180 };

/* Where one overlay's tables lie, in its run addresses. */
typedef struct Layout {
    uint8_t scene;
    uint8_t load_scene;                 /* the scene whose read holds the overlay: the second of the pair */
    uint8_t read;                       /* which of that scene's reads */
    uint16_t lengths;                   /* the commands' lengths */
    uint16_t script;                    /* the script the begin starts */
    uint16_t branch;                    /* the script command 18 goes on at (NONE: the overlay has no such command) */
    uint16_t lists;                     /* the frame lists: a word each */
    uint16_t speeds[4];                 /* a slide's X low, X high, Y low and Y high speeds, by start argument */
    uint16_t shake[2];                  /* the screen shake's X high and Y high, by step */
    uint16_t cycle_slots[2];            /* each spawn cycle's six slots and its steps (NONE: no second cycle) */
    uint16_t cycle_steps[2];
    uint16_t sparkles;                  /* the sparkle slots, by random value */
    uint16_t layers[3];                 /* the scrolling layers' speeds: fraction, low and high, each a byte a layer */
    uint16_t lines;                     /* the text lines: a word each */
    uint16_t places;                    /* the text line places' video addresses (tile words: $7000 and on, and $0800 and $0C00): a word each */
    uint16_t frames;                    /* their sprite frames, and sprite sets: a byte each */
    uint16_t sprite_sets;
    uint16_t blank;                     /* the blank glyph */
    uint16_t quake;                     /* the quake's steps (NONE: the overlay has none) */
} Layout;

static const Layout LAYOUTS[] = {
    { AFTER_58, 0x59, 2, 0x8043, 0x8E8A, 0x9225, 0x8722, { 0x86E7, 0x86F2, 0x86FD, 0x8708 }, { 0x8686, 0x868A },
      { 0x82E8, 0x84D3 }, { 0x82EE, 0x84D9 }, 0x860F, { 0x85A6, 0x85AA, 0x85AE }, 0x89E2, 0x8E72, 0x8E7E, 0x8E84, 0x88C6,
      NONE },
    { AFTER_5A, 0x5B, 2, 0x8043, 0x8D9C, NONE, 0x863D, { 0x8602, 0x860D, 0x8618, 0x8623 }, { 0x85A1, 0x85A5 },
      { 0x83EE, NONE }, { 0x83F4, NONE }, 0x852A, { 0x84C1, 0x84C5, 0x84C9 }, 0x88F4, 0x8D84, 0x8D90, 0x8D96, 0x87D8,
      0x8294 }
};

static struct {
    uint8_t scene;
    uint8_t bytes[OVERLAY_BYTES];
} kept[2];
STATE_KEEP(kept);
static unsigned kept_count;
STATE_KEEP(kept_count);
static uint8_t scratch[READ_BYTES];

static const Layout *layout_of(unsigned scene)
{
    for (unsigned i = 0; i < sizeof LAYOUTS / sizeof LAYOUTS[0]; i++)
        if (LAYOUTS[i].scene == scene)
            return &LAYOUTS[i];
    fprintf(stderr, "scene after a stage: scene %02X has no overlay tables here\n", scene);
    exit(1);
}

/* The overlay's bytes, read at the first use: the third read of the pair's second scene, from its offset. */
static const uint8_t *overlay_of(unsigned scene)
{
    const Layout *l = layout_of(scene);
    SceneStep steps[32];
    unsigned count, reads = 0;

    for (unsigned i = 0; i < kept_count; i++)
        if (kept[i].scene == scene)
            return kept[i].bytes;
    count = scene_steps(l->load_scene, steps, sizeof steps / sizeof steps[0]);
    for (unsigned i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (reads++ != l->read)
            continue;
        if (scene_read(&steps[i], scratch, READ_BYTES) < OVERLAY_OFFSET + OVERLAY_BYTES)
            break;
        memcpy(kept[kept_count].bytes, scratch + OVERLAY_OFFSET, OVERLAY_BYTES);
        kept[kept_count].scene = (uint8_t)scene;
        return kept[kept_count++].bytes;
    }
    fprintf(stderr, "scene after a stage: the overlay of scene %02X is not in the assets: run tools/extract_assets.py again\n",
            scene);
    exit(1);
}

static const uint8_t *place_at(unsigned scene, unsigned address)
{
    if (address < BASE || address - BASE >= OVERLAY_BYTES) {
        fprintf(stderr, "scene after a stage: a table of scene %02X reaches outside its overlay\n", scene);
        exit(1);
    }
    return overlay_of(scene) + (address - BASE);
}

static uint8_t byte_at(unsigned scene, unsigned address)
{
    return *place_at(scene, address);
}

static unsigned word_at(unsigned scene, unsigned address)
{
    return byte_at(scene, address) | byte_at(scene, address + 1) << 8;
}

unsigned scene_after_command_length(unsigned scene, unsigned command)
{
    if (command >= COMMANDS) {
        fprintf(stderr, "scene after a stage: scene %02X has no command %u\n", scene, command);
        exit(1);
    }
    return byte_at(scene, layout_of(scene)->lengths + command);
}

const uint8_t *scene_after_script(unsigned scene)
{
    return place_at(scene, layout_of(scene)->script);
}

const uint8_t *scene_after_branch_script(void)
{
    return place_at(AFTER_58, layout_of(AFTER_58)->branch);
}

const uint8_t *scene_after_frame_list(unsigned scene, unsigned list)
{
    return place_at(scene, word_at(scene, layout_of(scene)->lists + (uint8_t)(list << 1)));
}

uint8_t scene_after_slide_speed(unsigned scene, unsigned part, unsigned argument)
{
    return byte_at(scene, layout_of(scene)->speeds[part & 3] + argument);
}

uint8_t scene_after_shake(unsigned scene, unsigned axis, unsigned index)
{
    return byte_at(scene, layout_of(scene)->shake[axis & 1] + index);
}

uint8_t scene_after_cycle_slot(unsigned scene, AfterCycle cycle, unsigned phase)
{
    return byte_at(scene, layout_of(scene)->cycle_slots[cycle] + phase);
}

uint8_t scene_after_cycle_step(unsigned scene, AfterCycle cycle, unsigned step, unsigned part)
{
    return byte_at(scene, layout_of(scene)->cycle_steps[cycle] + (uint8_t)(step << 1) + (part & 1));
}

uint8_t scene_after_sparkle_slot(unsigned scene, unsigned index)
{
    return byte_at(scene, layout_of(scene)->sparkles + (index & 0x0F));
}

uint8_t scene_after_layer_speed(unsigned scene, unsigned part, unsigned layer)
{
    return byte_at(scene, layout_of(scene)->layers[part % 3] + layer);
}

const uint8_t *scene_after_text_line(unsigned scene, unsigned line)
{
    const Layout *l = layout_of(scene);

    return place_at(scene, word_at(scene, l->lines + (uint8_t)(line << 1)));
}

TileWord scene_after_text_place(unsigned scene, unsigned place)
{
    return tile_word_of(word_at(scene, layout_of(scene)->places + (uint8_t)(place << 1)));
}

uint8_t scene_after_text_frame(unsigned scene, unsigned place)
{
    return byte_at(scene, layout_of(scene)->frames + place);
}

uint8_t scene_after_text_sprite_set(unsigned scene, unsigned place)
{
    return byte_at(scene, layout_of(scene)->sprite_sets + place);
}

const uint8_t *scene_after_blank_glyph(unsigned scene)
{
    (void)place_at(scene, layout_of(scene)->blank + BLANK_GLYPH_BYTES - 1);       /* the whole glyph lies in the overlay */
    return place_at(scene, layout_of(scene)->blank);
}

uint8_t scene_after_quake_step(unsigned index)
{
    return byte_at(AFTER_5A, layout_of(AFTER_5A)->quake + (index & 0x0F));
}

/* A place in the pattern bank (the scene loader's bank $0A, mapped at $A000 in these scenes) by the address the original's code names. */
static const uint8_t *pattern_at(unsigned address)
{
    if (address < PATTERN_BASE || address - PATTERN_BASE + AFTER_PATTERN_BYTES > BANK_BYTES)
        return 0;
    return loaded_bank(AFTER_PATTERN_BANK) + (address - PATTERN_BASE);
}

const uint8_t *scene_after_pattern_row(unsigned row)
{
    return row < AFTER_PATTERN_ROWS ? pattern_at(PATTERN_ROWS[row]) : 0;
}

TileWord scene_after_pattern_destination(void)
{
    return tile_word_of(PATTERN_DESTINATION);
}

const uint8_t *scene_after_text_pattern(unsigned code)
{
    unsigned high = (code >> 1) | PATTERN_PAGE;
    unsigned low = (code & 1) << 7;

    return pattern_at(high << 8 | low);
}
