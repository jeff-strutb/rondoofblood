/*
 * cutscene_tables.c: the readers of the cutscene overlays' tables (cutscene_tables.h), over the tables as the game holds them
 * (cutscene_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include "data/cutscene_data.h"
#include "data/cutscene_tables.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

/* A scene's place in the tables (cutscene_data.h): a scene that is not one of these is a fault of the caller, and the first scene's
   tables are read. */
static const CutsceneSceneData *scene_of(unsigned scene)
{
    switch (scene) {
    case CUTSCENE_02:
        return &cutscene_data.scenes[0];
    case CUTSCENE_0A:
        return &cutscene_data.scenes[1];
    case CUTSCENE_0C:
        return &cutscene_data.scenes[2];
    case CUTSCENE_0E:
        return &cutscene_data.scenes[3];
    case CUTSCENE_5C:
        return &cutscene_data.scenes[4];
    default:
        fault("cutscene_scene_of", "scene", scene, CUTSCENE_SCENES);
        return &cutscene_data.scenes[0];
    }
}

/* The scenes with one script ignore the index; the others have one for each character (0 or 1). */
const CutsceneStep *cutscene_script(unsigned scene, unsigned index)
{
    const CutsceneSceneData *s = scene_of(scene);

    if (s->scripts[1] == 0)
        return s->scripts[0];
    index = fault_index("cutscene_script", "character", index, CUTSCENE_CHARACTERS);
    return s->scripts[index];
}

/* The word at twice the list number in a byte: the lists the scripts play are the only ones there. */
FrameList cutscene_frame_list(unsigned scene, unsigned list)
{
    FrameList l;

    list = fault_index("cutscene_frame_list", "frame list", list, CUTSCENE_LISTS);
    l = scene_of(scene)->lists[list];
    if (!l) {
        fault("cutscene_frame_list", "frame list", list, CUTSCENE_LISTS);
        l = no_list;
    }
    return l;
}

int16_t cutscene_slide_speed(unsigned scene, unsigned axis, unsigned argument)
{
    argument = fault_index("cutscene_slide_speed", "start argument", argument, CUTSCENE_SLIDE_ARGUMENTS);
    return scene_of(scene)->slide_speeds[axis & 1u][argument];
}

uint8_t cutscene_5c_drifter(unsigned index)
{
    index = fault_index("cutscene_5c_drifter", "drifter", index, CUTSCENE_DRIFTERS);
    return cutscene_data.drifters_5c[index];
}
