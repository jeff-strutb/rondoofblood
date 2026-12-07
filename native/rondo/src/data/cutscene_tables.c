/*
 * cutscene_tables.c: the readers of the cutscene overlays' tables (cutscene_tables.h), over the tables as the game holds them
 * (cutscene_data.h, written by tools/tablegen). Each indexes as the original's code did.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/cutscene_data.h"
#include "data/cutscene_tables.h"

/* A scene's place in the tables (cutscene_data.h): a scene that is not one of these is a fault of the caller. */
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
        fprintf(stderr, "cutscene: scene %02X has no overlay tables here\n", scene);
        exit(1);
    }
}

/* The scenes with one script ignore the index; the others have one for each character (0 or 1). */
const CutsceneStep *cutscene_script(unsigned scene, unsigned index)
{
    const CutsceneSceneData *s = scene_of(scene);

    if (s->scripts[1] == 0)
        return s->scripts[0];
    if (index >= CUTSCENE_CHARACTERS) {
        fprintf(stderr, "cutscene: scene %02X has no script for character %u\n", scene, index);
        exit(1);
    }
    return s->scripts[index];
}

/* The word at twice the list number in a byte: the lists the scripts play are the only ones there. */
FrameList cutscene_frame_list(unsigned scene, unsigned list)
{
    FrameList l;

    if (list >= CUTSCENE_LISTS) {
        fprintf(stderr, "rondo: scene %02X has no frame list %u (past its %u)\n", scene, list, CUTSCENE_LISTS);
        exit(1);
    }
    l = scene_of(scene)->lists[list];
    if (!l) {
        fprintf(stderr, "rondo: scene %02X has no frame list %u\n", scene, list);
        exit(1);
    }
    return l;
}

int16_t cutscene_slide_speed(unsigned scene, unsigned axis, unsigned argument)
{
    if (argument >= CUTSCENE_SLIDE_ARGUMENTS) {
        fprintf(stderr, "rondo: scene %02X has no slide for start argument %u\n", scene, argument);
        exit(1);
    }
    return scene_of(scene)->slide_speeds[axis & 1u][argument];
}

uint8_t cutscene_5c_drifter(unsigned index)
{
    if (index >= CUTSCENE_DRIFTERS) {
        fprintf(stderr, "rondo: scene $5C has no drifter %u\n", index);
        exit(1);
    }
    return cutscene_data.drifters_5c[index];
}
