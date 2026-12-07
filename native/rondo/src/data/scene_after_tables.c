/*
 * scene_after_tables.c: the readers of the after-stage cutscene overlays' tables (scene_after_tables.h), over the tables as the
 * game holds them (scene_after_data.h, written by tools/tablegen). Each indexes as the original's code did.
 *
 * The patterns differ by pair ($58 and $59, $5A and $5B): the readers that have no scene argument pick the pair by the scene the
 * game holds (system/scene.c scene_number()), which is the pair's second scene while the cutscene runs.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/scene_after_data.h"
#include "data/scene_after_tables.h"
#include "system/scene.h"
#include "data/data_internal.h"

enum {
    PAIR_58_SECOND = 0x59,
    PAIR_5A_SECOND = 0x5B,
    SHAKE_STEPS = 4,
    LISTS_MASK = 0x7F
};

static const AfterSceneData *scene_of(unsigned scene)
{
    switch (scene) {
    case AFTER_58:
        return &after_data.scenes[0];
    case AFTER_5A:
        return &after_data.scenes[1];
    default:
        fprintf(stderr, "scene after a stage: scene %02X has no overlay tables here\n", scene);
        exit(1);
    }
}

/* The pair the game holds, for the tables a scene's own code does not name. */
static const AfterSceneData *held_pair(void)
{
    switch (scene_number()) {
    case PAIR_58_SECOND:
        return &after_data.scenes[0];
    case PAIR_5A_SECOND:
        return &after_data.scenes[1];
    default:
        fprintf(stderr, "scene after a stage: the game holds scene %02X, not the second scene of a pair of them\n", scene_number());
        exit(1);
    }
}

const CutsceneStep *scene_after_script(unsigned scene)
{
    return scene_of(scene)->script;
}

const CutsceneStep *scene_after_branch_script(void)
{
    return scene_of(AFTER_58)->branch;
}

FrameList scene_after_frame_list(unsigned scene, unsigned list)
{
    FrameList l;

    if (list >= AFTER_LISTS) {
        fprintf(stderr, "scene after a stage: scene %02X has no frame list %u (past its %u)\n", scene, list, AFTER_LISTS);
        exit(1);
    }
    l = scene_of(scene)->lists[list];

    if (!l) {
        fprintf(stderr, "scene after a stage: scene %02X has no frame list %u\n", scene, list);
        exit(1);
    }
    return l;
}

int16_t scene_after_slide_speed(unsigned scene, unsigned axis, unsigned argument)
{
    if (argument >= AFTER_SLIDE_ARGUMENTS) {
        fprintf(stderr, "scene after a stage: scene %02X has no slide for start argument %u\n", scene, argument);
        exit(1);
    }
    return scene_of(scene)->slide_speeds[axis & 1u][argument];
}

uint8_t scene_after_shake(unsigned scene, unsigned axis, unsigned index)
{
    if (index >= SHAKE_STEPS) {
        fprintf(stderr, "scene after a stage: no shake step %u\n", index);
        exit(1);
    }
    return scene_of(scene)->shake[data_index(axis, 2u, __func__)][index];
}

static const AfterCycleData *cycle_of(unsigned scene, AfterCycle cycle)
{
    const AfterCycleData *c = &scene_of(scene)->cycles[cycle];

    if (c->count == 0) {
        fprintf(stderr, "scene after a stage: scene %02X has no spawn cycle %u\n", scene, (unsigned)cycle);
        exit(1);
    }
    return c;
}

uint8_t scene_after_cycle_slot(unsigned scene, AfterCycle cycle, unsigned phase)
{
    if (phase >= AFTER_CYCLE_SLOTS) {
        fprintf(stderr, "scene after a stage: no spawn slot for phase %u\n", phase);
        exit(1);
    }
    return cycle_of(scene, cycle)->slots[phase];
}

/* The step's wait and line: the steps are the cycle's own, from step 0 to the one whose wait ends it. */
uint8_t scene_after_cycle_step(unsigned scene, AfterCycle cycle, unsigned step, unsigned part)
{
    const AfterCycleData *c = cycle_of(scene, cycle);

    if (step >= c->count) {
        fprintf(stderr, "scene after a stage: scene %02X's spawn cycle %u has no step %u\n", scene, (unsigned)cycle, step);
        exit(1);
    }
    return (part & 1u) ? c->steps[step].line : c->steps[step].wait;
}

uint8_t scene_after_sparkle_slot(unsigned scene, unsigned index)
{
    return scene_of(scene)->sparkle_slots[data_index(index, 16u, __func__)];
}

uint32_t scene_after_layer_speed(unsigned scene, unsigned layer)
{
    if (layer >= AFTER_LAYERS) {
        fprintf(stderr, "scene after a stage: no scrolling layer %u\n", layer);
        exit(1);
    }
    return scene_of(scene)->layer_speeds[layer];
}

/* The original masks here: menu/scene_text_c.c:140 and :271 (the line number is doubled in a byte, so its bit 7 falls off). */
const AfterTextLine *scene_after_text_line(unsigned scene, unsigned line)
{
    const AfterTextLine *l;

    if ((line & LISTS_MASK) >= AFTER_TEXT_LINES) {
        fprintf(stderr, "scene after a stage: scene %02X has no text line %u (past its %u)\n", scene, line & LISTS_MASK, AFTER_TEXT_LINES);
        exit(1);
    }
    l = scene_of(scene)->lines[line & LISTS_MASK];

    if (!l) {
        fprintf(stderr, "scene after a stage: scene %02X has no text line %u\n", scene, line & LISTS_MASK);
        exit(1);
    }
    return l;
}

static unsigned place_checked(unsigned place)
{
    if (place >= AFTER_TEXT_PLACES) {
        fprintf(stderr, "scene after a stage: no text place %u\n", place);
        exit(1);
    }
    return place;
}

TileWord scene_after_text_place(unsigned scene, unsigned place)
{
    return scene_of(scene)->text_places[place_checked(place)];
}

uint8_t scene_after_text_frame(unsigned scene, unsigned place)
{
    return scene_of(scene)->text_frames[place_checked(place)];
}

uint8_t scene_after_text_sprite_set(unsigned scene, unsigned place)
{
    return scene_of(scene)->text_sprite_sets[place_checked(place)];
}

const uint8_t *scene_after_blank_glyph(unsigned scene)
{
    return scene_of(scene)->blank_glyph;
}

uint8_t scene_after_quake_step(unsigned index)
{
    return after_data.quake_5a[index & 0x0Fu];
}

const AfterPattern *scene_after_pattern_row(unsigned row)
{
    if (row >= AFTER_PATTERN_ROWS) {
        fprintf(stderr, "scene after a stage: no pattern row %u\n", row);
        exit(1);
    }
    return held_pair()->pattern_rows[row];
}

TileWord scene_after_pattern_destination(void)
{
    return after_data.pattern_destination;
}

const AfterPattern *scene_after_text_pattern(unsigned code)
{
    const AfterTextCode *t;

    if (code >= AFTER_TEXT_CODES) {
        fprintf(stderr, "scene after a stage: no text code %u\n", code);
        exit(1);
    }
    t = &held_pair()->text_patterns[code];
    if (!t->reached) {
        fprintf(stderr, "scene after a stage: no line holds the text code %02X\n", code);
        exit(1);
    }
    return t->pattern;
}
