/*
 * scene_call_data.h: the VRAM lists each scene's load runs (SceneCallOverlay, system/scene.c), as the game holds them: the schema
 * of gen/scene_call_data.c, which tools/tablegen writes (gen_scene_calls.c). A scene's calls are in the order its steps make them
 * (op $80 two, ops $82 and $83 one each); each list is decoded with the banks as the scene's load leaves them at the call. A
 * stage's third scene, loaded after the character's scenes, uploads what differs by character: its calls are by character (the
 * other scenes' two are the same).
 */
#ifndef RONDO_SCENE_CALL_DATA_H
#define RONDO_SCENE_CALL_DATA_H

#include <stdint.h>

#include "data/vram_list.h"

#define SCENE_CALL_SCENES 95u           /* data.h SCENES */

typedef struct SceneCalls {
    const VramPieceList *calls[2];      /* by character */
    uint8_t count;
} SceneCalls;

extern const SceneCalls scene_calls[SCENE_CALL_SCENES];

#endif
