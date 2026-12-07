#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "data/data_internal.h"
#include "data/system_data.h"
#include "data/system_lists_tables.h"
#include "data/system_tables.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "system/state.h"

uint8_t attract_stage(unsigned step)
{
    return system_attract_stages[data_index(step, ATTRACT_STAGES, __func__)];
}

/* The set of tables of the stage route g.stage holds (its index and secret bit, as StageLoad takes them), or of the route `stage` names. */
static const SystemStage *stage_data(uint8_t stage)
{
    unsigned index = stage & STAGE_INDEX_MASK;
    bool secret = (stage & STAGE_SECRET_BIT) != 0;

    for (unsigned i = 0; i < SYSTEM_STAGES; i++)
        if (system_stages[i].stage == index && system_stages[i].secret == secret)
            return &system_stages[i];
    fprintf(stderr, "rondo: the system tables have none for stage %u%s\n", index, secret ? " (secret)" : "");
    exit(1);
}

static const SystemStage *this_stage(void)
{
    return stage_data(g.stage);
}

/* An index a table has no entry for: one the game does not give (tools/tablegen/gen_system.c names the domain of each). */
static void in_table(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: the system tables have no %s %u\n", what, index);
        exit(1);
    }
}

/* The stage's spawn tables: eight rows. */
bool stage_spawn_row_values(unsigned row, uint8_t *slot, uint8_t *frame, uint8_t *sprite_set, uint8_t *x_in_screen, uint8_t *y_in_screen)
{
    const SystemSpawnRow *r;

    if (row >= SYSTEM_SPAWN_ROWS)
        return false;
    r = &this_stage()->spawn_rows[row];
    *slot = r->slot;
    *frame = r->frame;
    *sprite_set = r->sprite_set;
    *x_in_screen = r->x_in_screen;
    *y_in_screen = r->y_in_screen;
    return true;
}

/* ---- the stage ending (StepStageEnding, 024E:7C4): its tables in the stage overlay ---- */
uint8_t stage_ending_speed(unsigned step)
{
    in_table(step, SYSTEM_ENDING_STEPS, "ending step");
    return this_stage()->ending_speeds[step];
}

uint8_t stage_ending_timer(unsigned step)
{
    in_table(step, SYSTEM_ENDING_STEPS, "ending step");
    return this_stage()->ending_timers[step];
}

/* Four rows of four bytes, by the row's number. */
StageEndingFade stage_ending_fade(unsigned row)
{
    in_table(row, SYSTEM_FADE_ROWS, "ending fade row");
    return this_stage()->ending_fade[row];
}

uint8_t stage_mask_offset(unsigned index)
{
    in_table(index, SYSTEM_MASK_OFFSETS, "mask offset");
    return this_stage()->mask_offsets[index];
}

/* ---- the stage's screen-flash object (the four step routines of system/stage_flash.c): two tables of two bytes in the overlay ---- */
uint8_t stage_flash_first_frame(unsigned kind)
{
    return this_stage()->flash_frames[data_index(kind, 2u, __func__)];
}

uint8_t stage_flash_list_base(unsigned kind)
{
    return this_stage()->flash_lists[kind & 1u];
}

/* ---- the stage's palette effects (system/stage_effects.c): the lists are the generated tables' (data/system_lists_tables.h), picked by the
   stage in g.stage and the character whose scene is loaded. The flash's colours and palettes are this
   stage's own tables (the system data). ---- */
uint16_t stage_effect_flash_colour(unsigned index)
{
    in_table(index, SYSTEM_FLASH_COLOURS, "flash colour");
    return this_stage()->flash_colours[index];
}

StageFlashPalettes stage_effect_flash_palettes(void)
{
    const SystemStage *d = this_stage();
    StageFlashPalettes p = { d->flash_palettes, d->flash_palette_count };

    return p;
}

/* ---- the stage start's tables (system/stage_start.c, stage_flow.c): the section tables of the stage's own data, and its list buffer ---- */
#define STAGE_BUFFER_BYTES 0x300u       /* the stage's list buffer (the original kept it in the backup file's RAM) */
#define STAGE_PAGE_BYTES 256u
#define STAGE_PAGES 3u                  /* the buffer's three pages of attributes (the original's RAM ended there) */

static uint8_t stage_buffer[STAGE_BUFFER_BYTES];
STATE_KEEP(stage_buffer);

uint8_t stage_section_list(uint8_t stage, unsigned section)
{
    in_table(section, SYSTEM_SECTIONS, "section");
    return stage_data(stage)->section_lists[section];
}

uint8_t stage_section_script(uint8_t stage, unsigned section, unsigned character)
{
    in_table((section << 1) + character, SYSTEM_SECTION_SCRIPTS, "section script");
    return stage_data(stage)->section_scripts[(section << 1) + character];
}

uint8_t stage_section_order(uint8_t stage, unsigned section)
{
    in_table(section, SYSTEM_SECTIONS, "section");
    return stage_data(stage)->section_orders[section];
}

/* The record's first eight bytes go to the buffer, then runs of one value are stored (the stores the original's record made that land in the
   buffer, as tools/tablegen/gen_system_lists.c read them: the record's runs, in order); a record that is not there leaves it all zero. */
void stage_lists_expand(uint8_t stage, unsigned section)
{
    const StageListsRecord *r = system_lists_record(stage, section);

    memset(stage_buffer, 0, sizeof stage_buffer);
    if (!r->present)
        return;
    memcpy(stage_buffer, r->header, sizeof r->header);
    for (unsigned i = 0; i < r->run_count; i++)
        for (unsigned k = 0; k < r->runs[i].count; k++)
            stage_buffer[r->runs[i].at + k] = r->runs[i].value;
}

uint8_t stage_terrain_block_page(unsigned block)
{
    return stage_buffer[block & 7u];
}

uint8_t stage_terrain_attribute(uint8_t page, uint8_t index)
{
    if (page >= STAGE_PAGES)
        return 0;
    return stage_buffer[page * STAGE_PAGE_BYTES + index];
}

void stage_terrain_attribute_set(uint8_t page, uint8_t index, uint8_t value)
{
    if (page >= STAGE_PAGES) {
        fprintf(stderr, "rondo: stage_terrain_attribute_set: page %u, the buffer has %u\n", page, STAGE_PAGES);
        exit(1);
    }
    stage_buffer[page * STAGE_PAGE_BYTES + index] = value;
}

bool stage_raster_has_second_setup(uint8_t effect)
{
    in_table(effect, SYSTEM_RASTER_EFFECTS, "raster effect");
    return this_stage()->raster_second_setup[effect] != 0;
}

uint8_t stage_character_offset(unsigned kind)
{
    in_table(kind, SYSTEM_CHARACTER_OFFSETS, "character offset");
    return this_stage()->character_offsets[kind];
}

uint8_t stage_forced_walk_pad(unsigned side)
{
    in_table(side, 2, "forced walk side");
    return this_stage()->forced_walk_pads[side];
}

uint8_t stage_start_frame(unsigned character)
{
    in_table(character, 2, "start frame character");
    return this_stage()->start_frames[character];
}
