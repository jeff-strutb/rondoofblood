/*
 * system_lists_tables.c: the stage's lists and section records (system_lists_tables.h), over the generated tables (system_lists_data.h).
 *
 * Which tables: the route of the stage in g.stage (its index and secret bit, as StageLoad takes them), and for the lists the
 * character whose scene is loaded: the low-numbered lists are that scene's, the others the stage's own. The video-memory lists are
 * decoded under the scene that last wrote banks $10 and $11 (some lists upload what it left there), which is the common scene
 * whenever a stage's list runs; the tally's glyphs go by that scene as well (data/tally_tables.c).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/system_lists_tables.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "system/state.h"

#define NO_WRITER 0xFFu

static uint8_t writer = NO_WRITER;              /* the number of the last scene loaded that writes banks $10 and $11 */
STATE_KEEP(writer);

void system_lists_scene_loaded(uint8_t scene)
{
    for (unsigned i = 0; i < SYSTEM_LISTS_WRITERS; i++)
        if (system_writer_scenes[i] == scene)
            writer = scene;
}

static void stop(const char *what, unsigned number) __attribute__((noreturn));
static void stop(const char *what, unsigned number)
{
    fprintf(stderr, "rondo: the stage's tables have no %s %02X for level %u%s%s (character %u)\n", what, number, (unsigned)g.stage.level, g.stage.route_second ? " second route" : "", g.stage.secret ? " (secret)" : "", g.character_loaded);
    exit(1);
}

static const SystemLists *lists_now(void)
{
    if (g.character_loaded > 1) {
        fprintf(stderr, "rondo: the stage's lists are read with no character loaded\n");
        exit(1);
    }
    for (unsigned i = 0; i < SYSTEM_LISTS_ROUTES; i++) {
        const SystemLists *l = &system_lists[g.character_loaded][i];

        if (stage_same_route(l->stage, g.stage))
            return l;
    }
    fprintf(stderr, "rondo: the stage's lists are read in level %u%s%s, which has none\n", (unsigned)g.stage.level, g.stage.route_second ? " second route" : "", g.stage.secret ? " (secret)" : "");
    exit(1);
}

/* The original masks here: menu/ending.c:3208 (the list number is doubled in a byte, bit 7 picks the other table). */
const EffectPaletteList *system_effect_list(uint8_t list)
{
    const EffectPaletteList *l = lists_now()->effect[list >> 7][list & 0x7Fu];

    if (!l)
        stop("palette effect list", list);
    return l;
}

const EffectFadeList *system_effect_fade_list(uint8_t list)
{
    const EffectFadeList *l = lists_now()->fade[list >> 7][list & 0x7Fu];

    if (!l)
        stop("palette fade list", list);
    return l;
}

const EffectColour *system_effect_colour(uint8_t list)
{
    const EffectColour *l = lists_now()->colour[list >> 7][list & 0x7Fu];

    if (!l)
        stop("palette colour", list);
    return l;
}

VramPieceList system_vram_list(uint8_t number)
{
    const SystemVramList *l = &lists_now()->vram[number >> 7][number & 0x7Fu];

    if (!l->list)
        stop("video-memory list", number);
    if (writer != SYSTEM_LISTS_COMMON_SCENE) {
        fprintf(stderr, "rondo: a video-memory list of the stage (%02X) is read with %s in banks $10 and $11: only scene %u's are decoded\n", number,
                writer == NO_WRITER ? "no scene's" : "another scene's", (unsigned)SYSTEM_LISTS_COMMON_SCENE);
        exit(1);
    }
    return *l->list;
}

CopyStep system_copy_step(uint8_t list, unsigned index)
{
    const SystemCopyList *l;
    const SystemCopyStep *s;
    CopyStep step = { 0 };

    if (list >= SYSTEM_LISTS_NUMBERS)
        stop("copy list", list);
    l = &lists_now()->copy[list];
    if (!l->steps)
        stop("copy list", list);
    if (index >= l->count) {
        fprintf(stderr, "rondo: copy list %02X has no step %u\n", list, index);
        exit(1);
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
    fprintf(stderr, "rondo: the section records are read in level %u%s%s, which has none\n", (unsigned)stage.level, stage.route_second ? " second route" : "", stage.secret ? " (secret)" : "");
    exit(1);
}

const StageListsRecord *system_lists_record(StageId stage, unsigned section)
{
    const SystemSections *s = sections_of(stage);

    if (section >= s->list_count) {
        fprintf(stderr, "rondo: level %u has no record of stage lists for section %u\n", (unsigned)stage.level, section);
        exit(1);
    }
    return &s->lists[section];
}

const StageVramRunsRecord *system_vram_runs_record(StageId stage, unsigned section)
{
    const SystemSections *s = sections_of(stage);

    if (section >= s->vram_count) {
        fprintf(stderr, "rondo: level %u has no record of VRAM runs for section %u\n", (unsigned)stage.level, section);
        exit(1);
    }
    return &s->vram_runs[section];
}

const StageEntryRecord *system_entry_record(StageId stage, unsigned entry)
{
    const SystemSections *s = sections_of(stage);

    if (entry >= s->entry_count) {
        fprintf(stderr, "rondo: level %u has no entry record %u\n", (unsigned)stage.level, entry);
        exit(1);
    }
    return &s->entries[entry];
}
