/*
 * scene_after_tables.c: the readers of the after-stage cutscene overlays' tables (scene_after_tables.h), over the tables as the
 * game holds them (scene_after_data.h, written by tools/tablegen). Each indexes as the original's code did.
 *
 * The patterns differ by pair ($58 and $59, $5A and $5B): the readers that have no scene argument pick the pair by the scene the
 * game holds (system/scene.c scene_number()), which is the pair's second scene while the cutscene runs.
 */
#include "data/scene_after_data.h"
#include "data/scene_after_tables.h"
#include "system/scene.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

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
        fault("scene_after_scene_of", "scene", scene, AFTER_SCENES);
        return &after_data.scenes[0];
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
        fault("held_pair", "scene", scene_number(), AFTER_SCENES);
        return &after_data.scenes[0];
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

    list = fault_index("scene_after_frame_list", "frame list", list, AFTER_LISTS);
    l = scene_of(scene)->lists[list];

    if (!l) {
        fault("scene_after_frame_list", "frame list", list, AFTER_LISTS);
        l = no_list;
    }
    return l;
}

int16_t scene_after_slide_speed(unsigned scene, unsigned axis, unsigned argument)
{
    argument = fault_index("scene_after_slide_speed", "start argument", argument, AFTER_SLIDE_ARGUMENTS);
    return scene_of(scene)->slide_speeds[axis & 1u][argument];
}

uint8_t scene_after_shake(unsigned scene, unsigned axis, unsigned index)
{
    index = fault_index("scene_after_shake", "shake step", index, SHAKE_STEPS);
    return scene_of(scene)->shake[data_index(axis, 2u, __func__)][index];
}

static const AfterCycleData *cycle_of(unsigned scene, AfterCycle cycle)
{
    const AfterCycleData *c;

    if ((unsigned)cycle >= AFTER_CYCLES) {     /* no such cycle: the first */
        fault("cycle_of", "spawn cycle", (unsigned)cycle, AFTER_CYCLES);
        cycle = AFTER_CYCLE_FIRST;
    }
    c = &scene_of(scene)->cycles[cycle];
    if (c->count == 0) {                /* a cycle the scene does not have: its first */
        fault("cycle_of", "spawn cycle", (unsigned)cycle, AFTER_CYCLES);
        return &scene_of(scene)->cycles[0];
    }
    return c;
}

uint8_t scene_after_cycle_slot(unsigned scene, AfterCycle cycle, unsigned phase)
{
    phase = fault_index("scene_after_cycle_slot", "phase", phase, AFTER_CYCLE_SLOTS);
    return cycle_of(scene, cycle)->slots[phase];
}

/* The step's wait and line: the steps are the cycle's own, from step 0 to the one whose wait ends it. */
uint8_t scene_after_cycle_step(unsigned scene, AfterCycle cycle, unsigned step, unsigned part)
{
    const AfterCycleData *c = cycle_of(scene, cycle);

    step = fault_index("scene_after_cycle_step", "step", step, c->count);
    return (part & 1u) ? c->steps[step].line : c->steps[step].wait;
}

uint8_t scene_after_sparkle_slot(unsigned scene, unsigned index)
{
    return scene_of(scene)->sparkle_slots[data_index(index, 16u, __func__)];
}

uint32_t scene_after_layer_speed(unsigned scene, unsigned layer)
{
    layer = fault_index("scene_after_layer_speed", "scrolling layer", layer, AFTER_LAYERS);
    return scene_of(scene)->layer_speeds[layer];
}

/* The original masks here: menu/scene_text_c.c:140 and :271 (the line number is doubled in a byte, so its bit 7 falls off). */
const AfterTextLine *scene_after_text_line(unsigned scene, unsigned line)
{
    const AfterTextLine *l;

    line = fault_index("scene_after_text_line", "text line", line & LISTS_MASK, AFTER_TEXT_LINES);
    l = scene_of(scene)->lines[line];

    if (!l) {
        fault("scene_after_text_line", "text line", line, AFTER_TEXT_LINES);
        l = scene_of(scene)->lines[0];
    }
    return l;
}

TileWord scene_after_text_place(unsigned scene, unsigned place)
{
    return scene_of(scene)->text_places[fault_index("scene_after_text_place", "text place", place, AFTER_TEXT_PLACES)];
}

uint8_t scene_after_text_frame(unsigned scene, unsigned place)
{
    return scene_of(scene)->text_frames[fault_index("scene_after_text_frame", "text place", place, AFTER_TEXT_PLACES)];
}

uint8_t scene_after_text_sprite_set(unsigned scene, unsigned place)
{
    return scene_of(scene)->text_sprite_sets[fault_index("scene_after_text_sprite_set", "text place", place, AFTER_TEXT_PLACES)];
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
    row = fault_index("scene_after_pattern_row", "pattern row", row, AFTER_PATTERN_ROWS);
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
        fault("scene_after_text_pattern", "text code", code, AFTER_TEXT_CODES);
        return 0;                       /* no pattern: the caller draws nothing */
    }
    t = &held_pair()->text_patterns[code];
    if (!t->reached) {
        fault("scene_after_text_pattern", "text code no line holds", code, AFTER_TEXT_CODES);
        return 0;
    }
    return t->pattern;
}
