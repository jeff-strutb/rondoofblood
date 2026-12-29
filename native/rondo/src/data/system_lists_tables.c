/*
 * system_lists_tables.c: the stage's lists and section records (system_lists_tables.h), over the generated tables (system_lists_data.h).
 *
 * Which tables: the route of the stage in g.stage (its index and secret bit, as StageLoad takes them), or the boss rush's once
 * stage $0C's boss rush has loaded scene $5E (stage_boss_banks, SYSTEM_LISTS_BOSS_ROUTE), and for the lists the
 * character whose scene is loaded: the low-numbered lists are that scene's, the others the stage's own. The video-memory lists are
 * decoded under the scene that last wrote banks $10 and $11 (some lists upload what it left there), which is the common scene
 * whenever a stage's list runs; the tally's glyphs go by that scene as well (data/tally_tables.c).
 */
#include "data/system_lists_tables.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/stage.h"
#include "system/state.h"
#include "world/place.h"

#define NO_WRITER 0xFFu

static uint8_t writer = NO_WRITER;              /* the number of the last scene loaded that writes banks $10 and $11 */
STATE_KEEP(writer);

void system_lists_scene_loaded(uint8_t scene)
{
    for (unsigned i = 0; i < SYSTEM_LISTS_WRITERS; i++)
        if (system_writer_scenes[i] == scene)
            writer = scene;
}

/* The lists a reader gives for one the tables have none of: no entries, and a colour of 0 at colour 0. */
static const EffectPaletteList no_effect_list = { 0 };
static const EffectFadeList no_fade_list = { 0 };
static const EffectColour no_colour = { 0 };

static const SystemLists *lists_now(void)
{
    unsigned character = fault_index("lists_now", "character loaded", g.character_loaded, 2u);

    if (stage_boss_banks())
        return &system_lists[character][SYSTEM_LISTS_BOSS_ROUTE];
    for (unsigned i = 0; i < SYSTEM_LISTS_ROUTES; i++) {
        const SystemLists *l = &system_lists[character][i];

        if (stage_same_route(l->stage, g.stage))
            return l;
    }
    fault("lists_now", "level", g.stage.level, SYSTEM_LISTS_ROUTES);
    return &system_lists[character][0];
}

/* The original masks here: menu/ending.c:3208 (the list number is doubled in a byte, bit 7 picks the other table). */
const EffectPaletteList *system_effect_list(uint8_t list)
{
    const EffectPaletteList *l = lists_now()->effect[list >> 7][list & 0x7Fu];

    if (!l) {
        fault("system_effect_list", "palette effect list", list, 0x100u);
        l = &no_effect_list;
    }
    return l;
}

const EffectFadeList *system_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = lists_now()->fade[list >> 7][list & 0x7Fu];

    if (!l) {
        fault("system_effect_fade_list", "palette fade list", list, 0x100u);
        l = &no_fade_list;
    }
    return l;
}

const EffectColour *system_effect_colour(uint8_t list)
{
    const EffectColour *l = lists_now()->colour[list >> 7][list & 0x7Fu];

    if (!l) {
        fault("system_effect_colour", "palette colour", list, 0x100u);
        l = &no_colour;
    }
    return l;
}

VramPieceList system_vram_list(uint8_t number)
{
    const SystemVramList *l = &lists_now()->vram[number >> 7][number & 0x7Fu];

    if (!l->list) {
        VramPieceList none = { 0, 0 };          /* no pieces: vram_pieces_run puts nothing */

        fault("system_vram_list", "video-memory list", number, 0x100u);
        return none;
    }
    if (writer != SYSTEM_LISTS_COMMON_SCENE)    /* the list as decoded under the common scene */
        fault("system_vram_list", "scene in banks $10 and $11", writer, SYSTEM_LISTS_COMMON_SCENE);
    return *l->list;
}

#ifdef RONDO_DEV
bool system_copy_step_at(uint8_t list, uint16_t address, unsigned *index)
{
    const SystemCopyList *l;

    if (list >= SYSTEM_LISTS_NUMBERS)
        return false;
    l = &lists_now()->copy[list];
    for (unsigned i = 0; l->steps && i < l->count; i++)
        if (l->addresses[i] == address) {
            *index = i;
            return true;
        }
    return false;
}
#endif

CopyStep system_copy_step(uint8_t list, unsigned index)
{
    const SystemCopyList *l;
    const SystemCopyStep *s;
    CopyStep step = { 0 };

    /* A list or a step the tables have none of: a fault, and the end of the list (the channel is freed). */
    if (list >= SYSTEM_LISTS_NUMBERS) {
        fault("system_copy_step", "copy list", list, SYSTEM_LISTS_NUMBERS);
        step.kind = COPY_STEP_END;
        return step;
    }
    l = &lists_now()->copy[list];
    if (!l->steps || index >= l->count) {
        fault("system_copy_step", "step", index, l->count);
        step.kind = COPY_STEP_END;
        return step;
    }
    s = &l->steps[index];
    step.kind = s->kind;
    step.hold = s->hold;
    step.from_tiles = s->from_tiles;
    step.to_tiles = s->to_tiles;
    step.tile_from = s->tile_from;
    step.tile_to = s->tile_to;
    if (!s->from_tiles)
        step.map_from = s->map_from;
    if (!s->to_tiles)
        step.map_to = s->map_to;
    step.count = s->count;
    step.next = (uint16_t)(index + 1u);
    return step;
}

/* The route of the stage byte `stage` (the overlay's index and its secret bit, as the old tables took them). */
static const SystemSections *sections_of(StageId stage)
{
    for (unsigned i = 0; i < SYSTEM_LISTS_ROUTES; i++)
        if (stage_same_route(system_sections[i].stage, stage))
            return &system_sections[i];
    fault("sections_of", "level", stage.level, SYSTEM_LISTS_ROUTES);
    return &system_sections[0];
}

const StageListsRecord *system_lists_record(StageId stage, unsigned section)
{
    const SystemSections *s = sections_of(stage);

    section = fault_index("system_lists_record", "section", section, s->list_count);
    return &s->lists[section];
}

const StageVramRunsRecord *system_vram_runs_record(StageId stage, unsigned section)
{
    const SystemSections *s = sections_of(stage);

    section = fault_index("system_vram_runs_record", "section", section, s->vram_count);
    return &s->vram_runs[section];
}

const StageEntryRecord *system_entry_record(StageId stage, unsigned entry)
{
    const SystemSections *s = sections_of(stage);

    entry = fault_index("system_entry_record", "entry", entry, s->entry_count);
    return &s->entries[entry];
}

/* What of this is a room's own (world/place.h). */
void system_lists_place_parts(void)
{
    place_part(&writer, sizeof writer);
}
