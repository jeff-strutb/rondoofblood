/*
 * stage_frame.c: the frame of a stage (src/rondo/system/stage_main.c RunStageFrame, stage_frame.c StepScrollAndRunObjects):
 * the tick, the player and the camera, the objects, the ending effect.
 */
#include "menu/menu.h"
#include "system/overlay.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define DONE_BIT 0x01                   /* g.stage_flags_8e: the stage's ending effect is done */
#define SUB_MODE_AFTER 1
#define TIMER_STAGE_ZERO 0x10
#define TIMER_OTHER 1

/* The pieces of the frame that are core's (stage_tick.c, camera, scroll): each a routine that can wait. */
WaitRun stage_tick(void);               /* @routine 024E:36D StepStageFrame */
WaitRun player_camera_frame(void);      /* @routine 0047:608 PlayerAndCameraFrame */
WaitRun stage_scroll_step(void);        /* @routine 024E:... the overlay's scroll step ($8A36) */

/*
 * @routine 024E:051 RunStageFrame
 * @routine 024E:24F StepScrollAndRunObjects
 * WHAT IT DOES: One frame of a stage: counts the wave, ticks the stage, runs the player and the camera and the objects, and
 * steps the ending effect; when the ending is done it puts the game in sub-mode 1 and sets the object timer by the stage.
 * WAITS: where a piece waits; the frame goes on from that piece.
 */
static WaitRun run_stage_frame(void)
{
    static uint8_t at;
    WaitRun run;

    switch (at) {
    case 0:
        g.wave_counter++;
        run = stage_tick();
        if (run == WAIT_ON)
            return run;
        at = 1;
        /* fall through */
    case 1:
        run = player_frame();
        if (run == WAIT_ON)
            return run;
        at = 2;
        /* fall through */
    case 2:
        run = player_camera_frame();
        if (run == WAIT_ON)
            return run;
        at = 3;
        /* fall through */
    case 3:
        run = player_objects();
        if (run == WAIT_ON)
            return run;
        at = 4;
        /* fall through */
    case 4:
        run = stage_scroll_step();
        if (run == WAIT_ON)
            return run;
        at = 5;
        /* fall through */
    case 5:
        run = objects_run();
        if (run == WAIT_ON)
            return run;
        at = 6;
        /* fall through */
    default:
        run = stage_ending_step();
        if (run == WAIT_ON)
            return run;
        break;
    }
    at = 0;
    if (g.stage_flags_8e & DONE_BIT) {
        g.time_slow_mode = 0;
        g.game_sub_mode = SUB_MODE_AFTER;
        if (g.stage == 0) {
            g.objects[0].work_e = TIMER_STAGE_ZERO;
        } else {
            g.objects[0].work_e = TIMER_OTHER;
            g.start_pose = 0;
        }
    }
    return WAIT_DONE;
}

static const Overlay overlay = {
    { run_stage_frame, 0, 0, 0, 0 },
    { effects_frame, list_channels_frame, 0 }
};

const Overlay *stage_overlay(void)
{
    return &overlay;
}
