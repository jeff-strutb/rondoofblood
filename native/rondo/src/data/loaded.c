/*
 * loaded.c: the VRAM lists each scene's load runs (SceneCallOverlay), from the generated table (data/scene_call_data.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/scene_call_data.h"
#include "system/dev_state.h"

VramPieceList scene_call(unsigned scene, unsigned character, unsigned call)
{
    const SceneCalls *c = scene < SCENE_CALL_SCENES ? &scene_calls[scene] : NULL;

    if (!c || call >= c->count || character > 1u) {
        fprintf(stderr, "rondo: scene %u's load has no call %u for character %u\n", scene, call, character);
        exit(1);
    }
    return c->calls[character][call];
}

unsigned scene_call_count(unsigned scene)
{
    return scene < SCENE_CALL_SCENES ? scene_calls[scene].count : 0u;
}
