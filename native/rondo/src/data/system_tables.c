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

StageId attract_stage(unsigned step)
{
    return system_attract_stages[data_index(step, ATTRACT_STAGES, __func__)];
}

/* The set of tables of the stage route g.stage holds (its level, route and secret flag, as StageLoad takes them), or of the route `stage` names. */
static const SystemStage *stage_data(StageId stage)
{
    for (unsigned i = 0; i < SYSTEM_STAGES; i++)
        if (stage_same_route(system_stages[i].stage, stage))
            return &system_stages[i];
    fprintf(stderr, "rondo: the system tables have none for level %u%s%s\n", (unsigned)stage.level, stage.route_second ? " second route" : "", stage.secret ? " (secret)" : "");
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

/* ---- the stage start's tables (system/stage_start.c, stage_flow.c): the section tables of the stage's own data ---- */
uint8_t stage_section_list(StageId stage, unsigned section)
{
    in_table(section, SYSTEM_SECTIONS, "section");
    return stage_data(stage)->section_lists[section];
}

uint8_t stage_section_script(StageId stage, unsigned section, unsigned character)
{
    in_table((section << 1) + character, SYSTEM_SECTION_SCRIPTS, "section script");
    return stage_data(stage)->section_scripts[(section << 1) + character];
}

uint8_t stage_section_order(StageId stage, unsigned section)
{
    in_table(section, SYSTEM_SECTIONS, "section");
    return stage_data(stage)->section_orders[section];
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
