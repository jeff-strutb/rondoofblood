/*
 * cutscene.h: the script engine of the cutscene overlays (the scenes between stages, the record's menu/scene_engine.c): a
 * scene runs a script of timed commands (a start of a list, a script slot, a sound, an object placed) and steps every
 * object that has a kind by the handler its scene gives that kind. Each scene's own file has its begin and its kinds.
 */
#ifndef RONDO_CUTSCENE_H
#define RONDO_CUTSCENE_H

#include <stdbool.h>
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "system/overlay.h"
#include "system/wait.h"

/* One object's step for a frame, for the kind the object has. */
typedef void (*CutsceneKind)(unsigned object);

typedef struct CutsceneScene {
    uint8_t scene;                      /* the scene whose overlay holds its tables (data/cutscene_tables.h) */
    const CutsceneKind *kinds;          /* the handler of each kind, by kind number; 0: none */
    unsigned kind_count;
    WaitRun (*begin)(void);             /* sub-mode 0: the scene's start */
    bool wait_for_run;                  /* the scenes after a stage: the end command waits for RUN (sub-mode 2) */
    /* A command past the shared seventeen (a scene's own): runs it and returns whether it did. */
    bool (*command)(unsigned command, const CutsceneStep *step);
} CutsceneScene;

/*
 * @routine 25D3:000 Scene5CStep (and the same in each cutscene overlay)
 * One call of the scene by the overlay's entry 0: the handler of the sub-mode (0 begins, 1 runs a frame).
 */
WaitRun cutscene_step(const CutsceneScene *scene);

/* A command that moves the script (a branch): the script goes on from the first command of script number `number` of the scene
   the script is of (the scene's tables, data/scene_after_tables.h: $58's branch is script 1). */
void cutscene_jump(unsigned number);

/* A begin's end: the script that the scene runs (script number `number` of the scene `scene`'s tables: the character's, for
   a scene with a script for each; 0 otherwise), the frame counter at $FFFF, and on to the next sub-mode. */
void cutscene_start(unsigned scene, unsigned number);

/* The handlers the overlays share. `scene` is the one whose tables hold the lists and speeds. */
/* @routine 25D3:293 Scene5CPlayListOnce: the object plays its frame list once, then goes on a state (unless the start
   argument is negative). */
void cutscene_play_list_once(unsigned scene, unsigned object);
/* @routine 25D3:2A9 Scene5CSlideForCount: the speeds the start argument names, then moved for SCENE_TIMER frames. */
void cutscene_slide_for_count(unsigned scene, unsigned object);

/* The overlay of the cutscene scene `scene` (the pairs $0A and $0B, $0C and $0D, ... share one); 0 for a scene that is not
   one of these or is not converted yet. */
const Overlay *cutscene_overlay(uint8_t scene);

/* Each overlay's one call of the scene (its entry 0). */
WaitRun scene_02_step(void);
WaitRun scene_0a_step(void);
WaitRun scene_0c_step(void);
WaitRun scene_0e_step(void);
WaitRun scene_5c_step(void);

#endif
