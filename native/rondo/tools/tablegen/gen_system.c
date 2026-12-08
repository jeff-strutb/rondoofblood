/*
 * gen_system.c: the tables of data/system_tables.c that are converted (src/data/system_data.h), read with the extraction readers
 * (read/data/system_tables.c).
 *
 * Context. Two kinds of table:
 *   - the resident kernel's (attract_stage's table of the demo's stages): the kernel's bytes do not depend on any bank, so any load
 *     gives them; the unit reads them after the first route's load.
 *   - the stage overlay's (bank 3, which StageLoad's stage scenes fill whole) tables the stage code of system/ reads at fixed
 *     addresses of the overlay: the spawn rows, the ending's tables, the screen flash's, the raster effect's second set-up, the second
 *     character's offsets, the forced walk's pads, the start frames, and the section tables of the stage start (stage_tables). These
 *     are per stage: one set for each route, the game picks the one of g.stage (index and secret bit, as StageLoad takes them). The
 *     routes are those object/loop.c objects_stage_bind binds objects for (the same as gen_camera.c): normal stages 0, 2, 4 to 12,
 *     14 and 16, secret stages 2 to 10, 12 and 14. (Secret stage 0 is not a route: StageLoad's redirect turns its request, $80, into
 *     stage 2.)
 *   - the flash effect's tables in the effect bank (bank 4, the first 5 KB of it, which the stage scene's tile copy writes): the
 *     flash's colours and palettes; also per route (each stage's own copy of the effect code).
 *   Every load is tg_load_stage of the route, then reads; nothing is loaded after it.
 *
 * Domains (rule 2):
 *   spawn rows: the reader gives false past row 7 (SPAWN_ROWS): 8.
 *   ending speeds and timers: the index is a step number, ENDING_STEP of system/stage_ending.c, 0 to 6 (LAST_STEP 6; at STEPS_DONE 7
 *     it ends before a read): 7 each.
 *   ending fade rows: the row is ((pick & $FF) >> 2) & $0C (stage_ending.c ending_fade): 0, 4, 8 or 12 as a byte offset, 4 rows.
 *   mask offsets: the loop of mask_row runs the step 7 down to 0 (MASK_STEPS): 8.
 *   flash tables: the index is the flash's start_arg & 1: 2 each.
 *   raster second set-up: the index is g.raster_effect, 0 to 30 (the effects video/raster*.c implements): 31.
 *   character offsets: the caller (stage_start.c load_stage_entry) passes kind - KIND_FIRST under kind - KIND_FIRST < KIND_SPAN: 4.
 *   forced walk pads: the side is (facing_left ^ 1) & 1: 2.
 *   start frames: the character is g.character & 1: 2.
 *   section lists, orders: the section is g.section_index, a byte: 256. Scripts: two a section, then the character (0 or 1, as the
 *     scene numbers base + g.character show): 512.
 *   flash colours: the index is (uint8_t)((script << 5) + 2 * round): an even byte offset, a word each, in the 128 bytes from $8612 to
 *     the palettes list at $8692: 64 words, held by offset / 2.
 *   flash palettes: a list of colour addresses that ends at the first pair whose low byte is $FF (system/stage_effects.c effect_flash).
 */
#include "data/system_tables.h"
#include "data/data_internal.h"
#include "tablegen.h"

#define ROUTES 24u
#define SPAWN_ROWS 8u
#define ENDING_STEPS 7u                 /* src/data/system_data.h SYSTEM_ENDING_STEPS */
#define FADE_ROWS 4u
#define MASK_OFFSETS 8u
#define RASTER_EFFECTS 30u              /* SYSTEM_RASTER_EFFECTS: $88CE up to InitStage at $88EC */
#define CHARACTER_OFFSETS 4u
#define SECTIONS 256u
#define SCRIPTS (2u * SECTIONS)
#define FLASH_COLOURS 64u               /* SYSTEM_FLASH_COLOURS: words, at the even byte offsets 0 to 126 */
#define FLASH_PALETTES_MAX 128u         /* a list that has not ended in this many pairs has no end */

typedef struct Route {
    unsigned stage;
    bool secret;
} Route;

static const Route routes[ROUTES] = {
    { 0, false }, { 2, false }, { 4, false }, { 5, false }, { 6, false }, { 7, false }, { 8, false }, { 9, false },
    { 10, false }, { 11, false }, { 12, false }, { 14, false }, { 16, false },
    { 2, true }, { 3, true }, { 4, true }, { 5, true }, { 6, true }, { 7, true }, { 8, true }, { 9, true }, { 10, true },
    { 12, true }, { 14, true },
};

static unsigned the_character;
static uint8_t the_fill;
static uint8_t the_stage;               /* the route being read: its stage as g.stage holds it */

static void load(unsigned character, uint8_t fill)
{
    the_character = character;
    the_fill = fill;
}

static uint8_t ending_speed(unsigned i) { return stage_ending_byte(ENDING_SPEEDS, i); }
static uint8_t ending_timer(unsigned i) { return stage_ending_byte(ENDING_TIMERS, i); }
static uint8_t mask_offset(unsigned i) { return stage_mask_offset(i); }
static uint8_t flash_frame(unsigned i) { return stage_flash_byte(FLASH_FRAMES, i); }
static uint8_t flash_list(unsigned i) { return stage_flash_byte(FLASH_LISTS, i); }
static uint8_t raster_second(unsigned i) { return stage_raster_has_second_setup((uint8_t)i) ? 1u : 0u; }
static uint8_t character_offset(unsigned i) { return stage_character_offset(i); }
static uint8_t forced_pad(unsigned i) { return stage_forced_walk_pad(i); }
static uint8_t start_frame(unsigned i) { return stage_start_frame(i); }
static uint8_t section_list(unsigned i) { return stage_section_list(the_stage, i); }
static uint8_t section_script(unsigned i) { return stage_section_script(the_stage, i >> 1, i & 1u); }
static uint8_t section_order(unsigned i) { return stage_section_order(the_stage, i); }
static uint16_t flash_colour(unsigned i) { return stage_effect_flash_colour(2u * i); }

static void spawn_rows(void)
{
    tg_print("    .spawn_rows = {");
    for (unsigned row = 0; row < SPAWN_ROWS; row++) {
        uint8_t slot, frame, sprite_set, x_low, y_low;

        if (!stage_spawn_row_values(row, &slot, &frame, &sprite_set, &x_low, &y_low))
            tg_fail("spawn row %u is past the rows", row);
        tg_print("\n        { 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X },", slot, frame, sprite_set, x_low, y_low);
    }
    tg_print("\n    },\n");
}

/* The fade table's rows: a byte offset of four, the VRAM word address (as a tile and a word of it), the columns and the step. */
static void fade_rows(void)
{
    tg_print("    .ending_fade = {");
    for (unsigned row = 0; row < FADE_ROWS; row++) {
        TileWord at = tile_word_of(stage_ending_fade_word(4u * row));

        tg_print("\n        { { %u, %u }, 0x%02X, 0x%02X },", at.tile, at.word, stage_ending_byte(ENDING_FADE, 4u * row + 2u),
                 stage_ending_byte(ENDING_FADE, 4u * row + 3u));
    }
    tg_print("\n    },\n");
}

static void flash_palettes(unsigned route)
{
    const uint8_t *bytes = stage_effect_flash_palettes();
    unsigned count = 0;

    while (count < FLASH_PALETTES_MAX && bytes[2u * count] != 0xFFu)
        count++;
    if (count == FLASH_PALETTES_MAX)
        tg_fail("the flash's list of palettes has no end within %u pairs", FLASH_PALETTES_MAX);
    tg_print("static const uint16_t flash_palettes_%u[] = {", route);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s0x%04X,", i % 8 == 0 ? "\n    " : " ", (unsigned)(bytes[2u * i] | bytes[2u * i + 1u] << 8));
    tg_print("\n};\n");
}

static void emit(void)
{
    /* The resident kernel's: the demo's stages (any load gives the kernel). */
    tg_load_stage(routes[0].stage, routes[0].secret, the_character, the_fill);
    tg_print("const StageId system_attract_stages[ATTRACT_STAGES] = {");
    for (unsigned step = 0; step < ATTRACT_STAGES; step++) {
        tg_print(" ");
        tg_stage_byte(attract_stage(step));
        tg_print(",");
    }
    tg_print(" };\n\n");

    for (unsigned n = 0; n < ROUTES; n++) {
        tg_load_stage(routes[n].stage, routes[n].secret, the_character, the_fill);
        stage_effect_select((uint8_t)(routes[n].stage | (routes[n].secret ? 0x80u : 0u)));
        flash_palettes(n);
    }
    tg_print("\nconst SystemStage system_stages[SYSTEM_STAGES] = {\n");
    for (unsigned n = 0; n < ROUTES; n++) {
        tg_load_stage(routes[n].stage, routes[n].secret, the_character, the_fill);
        stage_effect_select((uint8_t)(routes[n].stage | (routes[n].secret ? 0x80u : 0u)));
        the_stage = (uint8_t)(routes[n].stage | (routes[n].secret ? 0x80u : 0u));
        tg_print("  {\n    .stage = ");
        tg_stage_id(routes[n].stage, routes[n].secret, false);
        tg_print(",\n");
        spawn_rows();
        tg_u8_array("ending_speeds", ENDING_STEPS, ending_speed);
        tg_u8_array("ending_timers", ENDING_STEPS, ending_timer);
        fade_rows();
        tg_u8_array("mask_offsets", MASK_OFFSETS, mask_offset);
        tg_u8_array("flash_frames", 2, flash_frame);
        tg_u8_array("flash_lists", 2, flash_list);
        tg_u8_array("raster_second_setup", RASTER_EFFECTS, raster_second);
        tg_u8_array("character_offsets", CHARACTER_OFFSETS, character_offset);
        tg_u8_array("forced_walk_pads", 2, forced_pad);
        tg_u8_array("start_frames", 2, start_frame);
        tg_u8_array("section_lists", SECTIONS, section_list);
        tg_u8_array("section_scripts", SCRIPTS, section_script);
        tg_u8_array("section_orders", SECTIONS, section_order);
        tg_u16_array("flash_colours", FLASH_COLOURS, flash_colour);
        tg_print("    .flash_palettes = flash_palettes_%u,\n", n);
        {
            const uint8_t *bytes = stage_effect_flash_palettes();
            unsigned count = 0;

            while (bytes[2u * count] != 0xFFu)
                count++;
            tg_print("    .flash_palette_count = %u,\n", count);
        }
        tg_print("  },\n");
    }
    tg_print("};\n");
}

TG_UNIT(tg_system, "system_data", "data/system_data.h", load, emit, false);
