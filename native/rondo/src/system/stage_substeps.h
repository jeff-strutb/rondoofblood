/*
 * stage_substeps.h: the cleared stage's two remaining ways out (the record's stage_flow_c.c, stage_steps.c: the walk and
 * the boss door), which stage_sub_cleared (stage_flow.c) calls for g.clear_kind 1 and 3.
 */
#ifndef RONDO_STAGE_SUBSTEPS_H
#define RONDO_STAGE_SUBSTEPS_H

#include "system/wait.h"

/*
 * @routine 024D:458 StageClearedWalkByStep
 * A frame of the walk-out way out of a cleared stage (g.clear_kind 1): the scroll and the stage tick run, then the step
 * g.stage_field_85 names: 0 waits until the stage's objects are gone, 1 walks the scroll out, 2 waits for the scroll,
 * 3 walks the player back to the route's mark, 4 scrolls the next room in. WAIT_ON while a piece waits.
 */
WaitRun stage_cleared_walk(void);
/*
 * @routine 024D:675 StageClearedDoorByStep
 * A frame of the boss door way out (g.clear_kind 3): the scroll and the stage tick run, then the step g.stage_field_85
 * names: 0 waits until the stage's objects are gone, 1 stops the scroll, 2 waits for it, 3 scrolls on, 4 walks the player
 * out and ends the stage by g.stage_field_8c.
 */
WaitRun stage_cleared_door(void);

/* ---- wanted from core (stage_flow.c, stage_start.c, where they are static): weak copies in stage_substeps.c stand in ---- */
void stage_scroll_speeds_off(void);     /* @routine 0255:067 ClearScrollSpeeds */
void stage_show_start_frame(void);      /* @routine 024D:448 StageShowStartFrame */
void stage_section_next(void);          /* @routine 024D:66A StageSectionNext */
/* @routine 024E:02B EnterStageState (024D:823D): the stage's state entered again, as the death's step 4 does. */
void stage_state_enter(void);
/* The scroll state cleared and the section's entry record loaded again with the camera's set-up (the middle of the walk's next room:
   024E:152 LoadStageEntry and the overlay's set-ups, which keep g.stage_flags_8e's skip bit). */
void stage_entry_reload(void);

#endif
