/*
 * loaded.c: the VRAM lists each scene's load runs (SceneCallOverlay), from the generated table (data/scene_call_data.h).
 */
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "data/scene_call_data.h"
#include "system/dev_state.h"
#include "system/fault.h"

VramPieceList scene_call(unsigned scene, unsigned character, unsigned call)
{
    const SceneCalls *c = scene < SCENE_CALL_SCENES ? &scene_calls[scene] : NULL;

    if (!c || call >= c->count || character > 1u) {
        VramPieceList none = { 0, 0 };          /* no pieces: vram_pieces_run puts nothing */

        fault("scene_call", "call", call, c ? c->count : 0u);
        return none;
    }
    return c->calls[character][call];
}

unsigned scene_call_count(unsigned scene)
{
    return scene < SCENE_CALL_SCENES ? scene_calls[scene].count : 0u;
}
