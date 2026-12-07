/*
 * system_lists_tables.c: the stage's lists and section records (system_lists_tables.h), over the generated tables (system_lists_data.h).
 *
 * Which tables: the route of the stage in g.stage (its index and secret bit, as StageLoad takes them), and for the lists the
 * character whose scene is loaded: the low-numbered lists are that scene's, the others the stage's own. The video-memory lists are
 * also by the scene that last wrote banks $10 and $11 (some lists upload what it left there), as the tally's glyphs are
 * (data/tally_tables.c).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/system_lists_tables.h"
#include "system/dev_state.h"
#include "system/stage.h"
#include "system/state.h"

#define STAGE_BYTE_INDEX_MASK 0x3Fu             /* the stage byte less its restart bit: the overlay's index (data/system_tables.c stage_tables) */
#define NO_WRITER 0xFFu

static uint8_t writer = NO_WRITER;              /* the place in system_writer_scenes of the last writer scene loaded */
STATE_KEEP(writer);

void system_lists_scene_loaded(uint8_t scene)
{
    for (unsigned i = 0; i < SYSTEM_LISTS_WRITERS; i++)
        if (system_writer_scenes[i] == scene)
            writer = (uint8_t)i;
}

static void stop(const char *what, unsigned number) __attribute__((noreturn));
static void stop(const char *what, unsigned number)
{
    fprintf(stderr, "rondo: the stage's tables have no %s %02X for stage %02X (character %u)\n", what, number, g.stage, g.character_loaded);
    exit(1);
}

static const SystemLists *lists_now(void)
{
    unsigned stage = g.stage & STAGE_BYTE_INDEX_MASK;
    bool secret = (g.stage & STAGE_SECRET_BIT) != 0;

    if (g.character_loaded > 1) {
        fprintf(stderr, "rondo: the stage's lists are read with no character loaded\n");
        exit(1);
    }
    for (unsigned i = 0; i < SYSTEM_LISTS_ROUTES; i++) {
        const SystemLists *l = &system_lists[g.character_loaded][i];

        if (l->stage == stage && l->secret == secret)
            return l;
    }
    fprintf(stderr, "rondo: the stage's lists are read in stage %02X, which has none\n", g.stage);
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

    if (!l->by_writer[0])
        stop("video-memory list", number);
    if (writer == NO_WRITER) {
        fprintf(stderr, "rondo: a video-memory list of the stage is read before any scene that writes its banks was loaded\n");
        exit(1);
    }
    return *l->by_writer[writer];
}

/* A map side is the map entry's number (the list's counted along the rows): a place at the map's width now. */
static MapPlace map_place(unsigned entry, unsigned map_columns)
{
    MapPlace p = { entry % map_columns, entry / map_columns };

    return p;
}

CopyStep system_copy_step(uint8_t list, unsigned index, unsigned map_columns)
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
        step.map_from = map_place(s->map_from, map_columns);
    if (!s->to_tiles)
        step.map_to = map_place(s->map_to, map_columns);
    step.count = s->count;
    step.next = (uint16_t)(index + 1u);
    return step;
}

/* The route of the stage byte `stage` (the overlay's index and its secret bit, as the old tables took them). */
static const SystemSections *sections_of(uint8_t stage)
{
    unsigned index = stage & STAGE_BYTE_INDEX_MASK;
    bool secret = (stage & STAGE_SECRET_BIT) != 0;

    for (unsigned i = 0; i < SYSTEM_LISTS_ROUTES; i++)
        if (system_sections[i].stage == index && system_sections[i].secret == secret)
            return &system_sections[i];
    fprintf(stderr, "rondo: the section records are read in stage %02X, which has none\n", stage);
    exit(1);
}

const StageListsRecord *system_lists_record(uint8_t stage, unsigned section)
{
    const SystemSections *s = sections_of(stage);

    if (section >= s->list_count) {
        fprintf(stderr, "rondo: stage %02X has no record of stage lists for section %u\n", stage, section);
        exit(1);
    }
    return &s->lists[section];
}

const StageVramRunsRecord *system_vram_runs_record(uint8_t stage, unsigned section)
{
    const SystemSections *s = sections_of(stage);

    if (section >= s->vram_count) {
        fprintf(stderr, "rondo: stage %02X has no record of VRAM runs for section %u\n", stage, section);
        exit(1);
    }
    return &s->vram_runs[section];
}

const StageEntryRecord *system_entry_record(uint8_t stage, unsigned entry)
{
    const SystemSections *s = sections_of(stage);

    if (entry >= s->entry_count) {
        fprintf(stderr, "rondo: stage %02X has no entry record %u\n", stage, entry);
        exit(1);
    }
    return &s->entries[entry];
}
