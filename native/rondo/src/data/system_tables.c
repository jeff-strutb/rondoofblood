#include <stdbool.h>
#include <string.h>
#include "data/data_internal.h"
#include "data/system_data.h"
#include "data/system_lists_tables.h"
#include "data/system_tables.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "system/state.h"
#include "system/fault.h"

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
    fault("stage_data", "level", stage.level, SYSTEM_STAGES);
    return &system_stages[0];
}

static const SystemStage *this_stage(void)
{
    return stage_data(g.stage);
}

/* An index a table has no entry for (one the game does not give: tools/tablegen/gen_system.c names the domain of each) is a fault,
   and the reader reads the table's first entry. */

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
    step = fault_index("stage_ending_speed", "ending step", step, SYSTEM_ENDING_STEPS);
    return this_stage()->ending_speeds[step];
}

uint8_t stage_ending_timer(unsigned step)
{
    step = fault_index("stage_ending_timer", "ending step", step, SYSTEM_ENDING_STEPS);
    return this_stage()->ending_timers[step];
}

/* Four rows of four bytes, by the row's number. */
StageEndingFade stage_ending_fade(unsigned row)
{
    row = fault_index("stage_ending_fade", "ending fade row", row, SYSTEM_FADE_ROWS);
    return this_stage()->ending_fade[row];
}

uint8_t stage_mask_offset(unsigned index)
{
    index = fault_index("stage_mask_offset", "mask offset", index, SYSTEM_MASK_OFFSETS);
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
    index = fault_index("stage_effect_flash_colour", "flash colour", index, SYSTEM_FLASH_COLOURS);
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
    section = fault_index("stage_section_list", "section", section, SYSTEM_SECTIONS);
    return stage_data(stage)->section_lists[section];
}

uint8_t stage_section_script(StageId stage, unsigned section, unsigned character)
{
    unsigned index = fault_index("stage_section_script", "section script", (section << 1) + character, SYSTEM_SECTION_SCRIPTS);

    return stage_data(stage)->section_scripts[index];
}

uint8_t stage_section_order(StageId stage, unsigned section)
{
    section = fault_index("stage_section_order", "section", section, SYSTEM_SECTIONS);
    return stage_data(stage)->section_orders[section];
}

bool stage_raster_has_second_setup(uint8_t effect)
{
    effect = fault_index("stage_raster_has_second_setup", "raster effect", effect, SYSTEM_RASTER_EFFECTS);
    return this_stage()->raster_second_setup[effect] != 0;
}

uint8_t stage_character_offset(unsigned kind)
{
    kind = fault_index("stage_character_offset", "character offset", kind, SYSTEM_CHARACTER_OFFSETS);
    return this_stage()->character_offsets[kind];
}

uint8_t stage_forced_walk_pad(unsigned side)
{
    side = fault_index("stage_forced_walk_pad", "forced walk side", side, 2);
    return this_stage()->forced_walk_pads[side];
}

uint8_t stage_start_frame(unsigned character)
{
    character = fault_index("stage_start_frame", "start frame character", character, 2);
    return this_stage()->start_frames[character];
}
