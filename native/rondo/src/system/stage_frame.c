/*
 * stage_frame.c: the frame of a stage (src/rondo/system/stage_main.c RunStageFrame, stage_frame.c StepScrollAndRunObjects):
 * the tick, the player and the camera, the objects, the ending effect.
 */
#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"
#include "player/player_internal.h"
#include "data/tally_tables.h"
#include "system/dev_state.h"
#include "system/overlay.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define DONE_BIT 0x01                   /* g.stage_flags: the stage's ending effect is done */
#define SUB_MODE_AFTER 1
#define TIMER_STAGE_ZERO 0x10
#define TIMER_OTHER 1

/* The pieces of the frame that are core's (stage_tick.c, camera, scroll): each a routine that can wait. */
WaitRun stage_tick(void);               /* @routine 024E:36D StepStageFrame */
WaitRun player_camera_frame(void);      /* @routine 0047:608 PlayerAndCameraFrame */
WaitRun stage_scroll_step(void);        /* @routine 024E:... the overlay's scroll step ($8A36) */
WaitRun stage_camera_step(void);        /* @routine 024D:0BF StageCameraStep */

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
    STATE_KEEP_LOCAL(at);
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
        run = stage_player_frame();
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
        run = stage_camera_step();                  /* $80BF StageCameraStep in every stage overlay (JSR MapOverlayBank7, JMP CameraStep) */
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
    case 6:
        run = stage_ending_step();
        if (run == WAIT_ON)
            return run;
        break;
    default:
        /* `at` is this function's own resume point (0 to 6, set above); the original has no table for it */
        fprintf(stderr, "rondo: run_stage_frame: resume point %u is past the last, 6\n", (unsigned)at);
        exit(1);
    }
    at = 0;
    if (g.stage_flags & DONE_BIT) {
        g.time_slow_mode = 0;
        g.game_sub_mode = SUB_MODE_AFTER;
        if (stage_equal(g.stage, STAGE_FIRST)) {
            PAD_FORCE_FRAMES(&g.objects[0]) = TIMER_STAGE_ZERO;
        } else {
            PAD_FORCE_FRAMES(&g.objects[0]) = TIMER_OTHER;
            g.start_pose = 0;
        }
    }
    return WAIT_DONE;
}

/*
 * The stage overlay's entry 0: the stage's frame, by the sub-mode (the overlay's own jump table at its start, by g.game_sub_mode:
 * 0 the stage start, 1 the play step, 2 the entrance, 3 the cleared stage, 4 the death, 5 the stage's frame, 6 the
 * tally after the boss, system/stage_tally.c). Each is a routine that can wait.
 */
WaitRun stage_sub_start(void);          /* @routine 024D:02D StageStart */
WaitRun stage_sub_play(void);           /* @routine 024D:1BA StageSubStepPlay */
WaitRun stage_sub_entrance(void);       /* @routine 024D:2E5 StageEntranceStep */
WaitRun stage_sub_cleared(void);        /* @routine 024D:400 StageClearedByKind */
WaitRun stage_sub_death(void);          /* @routine 024D:7A1 StageDeathByStep */

static WaitRun stage_dispatch(void)
{
    switch (g.game_sub_mode) {
    case 0:
        return stage_sub_start();
    case 1:
        return stage_sub_play();
    case 2:
        return stage_sub_entrance();
    case 3:
        return stage_sub_cleared();
    case 4:
        return stage_sub_death();
    case 5:
        return run_stage_frame();
    case 6:
        /* the table's seventh word, $933F: the tally in the long build (12CF:33F), SaveAndMapStageBanks in the first build (024F:33F);
           tally_present() says which stages have the tally */
        return tally_present() ? stage_sub_tally() : WAIT_DONE;
    default:
        /* the overlay's table at $801F (sector 0x24D offset 0x1F) has 7 words, $802D $81BA $82E5 $8400 $87A1 $8851 $933F; the words
           after it ($0620, $2040) are not routines */
        fprintf(stderr, "rondo: stage_dispatch: game sub-mode %u is past the table's 7 sub-modes\n", (unsigned)g.game_sub_mode);
        exit(1);
    }
}

static const Overlay overlay = {
    { stage_dispatch, 0, 0, 0, 0 },
    { stage_effects_frame, stage_channels_frame, 0 }
};
STATE_TARGET(overlay);

const Overlay *stage_overlay(void)
{
    return &overlay;
}
