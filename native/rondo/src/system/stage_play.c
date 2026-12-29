/*
 * stage_play.c: the stage's play sub-step and the sub-steps that lead from it (src/rondo/system/stage_play.c, stage_flow.c):
 * the fade's countdown, the pause, the frame of the player, the camera and the objects, and the sub-steps asked for by
 * g.sub_step (death, the fade out, the clear, the tally).
 *
 * The sub-modes after the play are in stage_flow.c.
 */
#include "audio/audio.h"
#include "hud/hud.h"
#include "hud/hud_internal.h"
#include "object/object.h"
#include "player/player.h"
#include "player/player_camera.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/layers.h"
#include "system/pad.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"
#include "world/world.h"

#define PAUSED_ON 0x01                  /* g.paused: the stage is paused */
#define PAUSED_MENU 0x02                /* the pause screen is up */
#define PAUSED_LOCK 0x03
#define FIELD8E_SOUND 0x08              /* g.stage_flags: the fade's end sends the sound g.fade_sound */
#define FIELD8E_KEEP_CD 0x10
#define FIELD8E_NO_FADE 0x18
#define FIELD8E_CENTRE 0x80             /* the walk to the screen's middle */
#define FADE_RESTART 2
#define SUB_MODE_DEATH 2
#define SUB_MODE_CLEAR 3
#define SUB_MODE_FADE 4
#define SUB_MODE_TALLY 6
#define FADE_STEP_LATE 5
#define TALLY_WAIT 0x40
#define TALLY_WAIT_LEFT(o) (OBJECT_OWN(PlayerOwn, o)->tally_wait)     /* the player in the stage tally: the wait */
#define TALLY_STEP(o) (OBJECT_OWN(PlayerOwn, o)->tally_step)          /* and the tally's step */
#define SLOW_TIMER_SCRIPT 9
#define SLOW_TIMER_SLOT 7

/*
 * @routine 024E:6EA StagePausedStep
 * @routine 024E:6AE StagePausedIdle
 * WHAT IT DOES: The paused game's frame: nothing until the pause screen is up (g.paused bit 1), then its sequence.
 */
WaitRun stage_paused_step(void)
{
    if (!(g.paused & PAUSED_MENU))
        return WAIT_DONE;
    return stage_sequence_step();
}

/*
 * @routine 024E:236 StageScrollStep
 * @routine 050E:236 StageScrollStepB
 * @routine 05BE:236 StageScrollStepC
 * @routine 071E:236 StageScrollStepD
 * @routine 07CE:236 StageScrollStepE
 * @routine 087E:236 StageScrollStepF
 * @routine 092E:236 StageScrollStepG
 * @routine 09DE:236 StageScrollStepH
 * @routine 0A8E:236 StageScrollStepI
 * @routine 0B3E:236 StageScrollStepJ
 * @routine 0BEE:236 StageScrollStepK
 * @routine 0C9E:236 StageScrollStepL
 * @routine 0D4E:236 StageScrollStepM
 * @routine 0DFE:236 StageScrollStepN
 * @routine 0EAE:236 StageScrollStepO
 * @routine 0F5E:236 StageScrollStepP
 * @routine 100E:236 StageScrollStepQ
 * @routine 10BE:236 StageScrollStepR
 * @routine 116E:236 StageScrollStepS
 * @routine 12CE:236 StageScrollStepT
 * @routine 160E:236 StageScrollStepU
 * @routine 16BE:236 StageScrollStepV
 * @routine 18CE:236 StageScrollStepW
 * @routine 13EE:236 ScrollStepInBanks13EE
 * WHAT IT DOES: Steps the object stream with the scroll: the stream's banks mapped (the object core reads them through the
 * stage's banks) and its scroll step run.
 */
WaitRun stage_scroll_step(void)
{
    object_stream_scroll_step();
    return WAIT_DONE;
}

/*
 * @routine 024D:178 StageFadeTimer
 * WHAT IT DOES: The fade's countdown, two a frame. When the count reaches zero on the first step the fade is running and,
 * unless g.stage_flags's bits 3 or 4 are set, the CD fades out; when it reaches zero on the second the mark is cleared and,
 * unless bit 4 is set, the sound g.fade_sound goes out (bit 3 set) or the CD fade is cancelled.
 */
void stage_fade_timer(void)
{
    if (g.fade_count == 0)
        return;
    if (--g.fade_count == 0) {
        g.fade_active = 1;
        if ((g.stage_flags & FIELD8E_NO_FADE) == 0)
            music_fade(MUSIC_FADE_CD_SHORT);
        return;
    }
    if (--g.fade_count != 0)
        return;
    g.fade_active = 0;
    if (g.stage_flags & FIELD8E_KEEP_CD)
        return;
    if (g.stage_flags & FIELD8E_SOUND)
        sound_play(g.fade_sound);
    else
        music_fade(MUSIC_FADE_CANCEL);
}

/* With the time-slowing mode set it is cleared and the fade runs again from 2. */
static void restart_fade_if_slowed(void)
{
    if (g.time_slow_mode == 0)
        return;
    g.time_slow_mode = 0;
    g.fade_count = FADE_RESTART;
    stage_fade_timer();
}

/* The sub-steps' start: the sub-mode and the step set, the scroll stopped. */
static void sub_step_start(uint8_t sub_mode, uint8_t step)
{
    g.game_sub_mode = sub_mode;
    g.mode_step = step;
    g.death_done = 0;
    scroll_speeds_clear();
}

/*
 * @routine 024E:6D4 StagePauseSet
 * WHAT IT DOES: Pauses the stage. While the opening sequence's toggle is set, or the stage is paused already, the pause is
 * held (g.paused bits 0 and 1 set); otherwise g.paused is 1 and the opening sequence's frame count is cleared.
 */
static void pause_set(void)
{
    if (!SEQUENCE_FLAG && !(g.paused & PAUSED_ON)) {
        STOCK_TIMER = 0;                        /* StageSequenceDelay */
        g.paused = 1;
    } else {
        g.paused |= PAUSED_LOCK;
    }
}

/*
 * @routine 024D:1A2 StagePauseToggle
 * WHAT IT DOES: Pauses the stage when RUN is pressed, unless the fade is running, the display is still off, or the pause is held.
 */
static void pause_toggle(void)
{
    if (!(g.fade_active ^ 1))
        return;
    if (!(pad_pressed(0) & PAD_RUN))
        return;
    if (g.display_delay != 0)
        return;
    if (g.paused & PAUSED_MENU)
        return;
    pause_set();
}

/*
 * @routine 024D:23D StageSubStepDeath
 * WHAT IT DOES: Sub-step for the player's death: sub-mode 2, the scroll stopped, the forced presses and the fall's step cleared;
 * with the time-slowing mode set it is cleared and the fade starts again from 2. Sub-mode 2 is the entrance at g.section_entry
 * by g.entrance_kind: a trigger's sub-step 2 and a door's walk out (StageClearedWalkOut, a route of $0F and up) come here too.
 */
void stage_sub_step_death(void)
{
    sub_step_start(SUB_MODE_DEATH, 0);
    g.forced_press = 0;
    g.forced_press_b = 0;
    g.fall_step = 0;
    restart_fade_if_slowed();
}

/* @routine 024D:2A2 StageSubStepFadeOut: sub-mode 4 from its first step, the scroll stopped. */
static void sub_step_fade_out(void)
{
    sub_step_start(SUB_MODE_FADE, 0);
}

/* @routine 024D:2AD StageSubStepFadeOutLate: sub-mode 4 at its step 5, the scroll stopped. */
static void sub_step_fade_out_late(void)
{
    sub_step_start(SUB_MODE_FADE, FADE_STEP_LATE);
}

/*
 * @routine 024D:2BA StageSubStepTally
 * WHAT IT DOES: Sub-step to the tally: sub-mode 6, the scroll stopped, the forced presses and the fall's step cleared, the
 * player's work bytes F cleared and E $40; with the time-slowing mode set it is cleared and the fade starts again.
 */
static void sub_step_tally(void)
{
    sub_step_start(SUB_MODE_TALLY, 0);
    g.forced_press = 0;
    g.forced_press_b = 0;
    g.fall_step = 0;
    TALLY_STEP(the_player()) = 0;
    TALLY_WAIT_LEFT(the_player()) = TALLY_WAIT;
    restart_fade_if_slowed();
}

/*
 * @routine 024D:260 StageChooseClearKind
 * WHAT IT DOES: Chooses how the cleared stage plays out (g.clear_kind) from g.exit_route: 0 gives 2, negative 4, else 1 for
 * 1, 2, $0D, $0E and 7 up to $0A but $0B and $0C, and 3 otherwise; then sub-mode 3 with the scroll stopped and the forced
 * presses and time-slowing cleared.
 */
static void sub_step_clear_kind(void)
{
    ExitRoute route = g.exit_route;
    uint8_t kind;

    if (!exit_route_asked(route)) {
        kind = 2;
    } else if (exit_route_arrived_test(route)) {
        kind = 4;
    } else {
        g.hit_attack_flags = 1;
        if (exit_route_below(route, 3))
            kind = 1;
        else if (exit_route_below(route, 7))
            kind = 3;
        else if (exit_route_is(route, 0x0B) || exit_route_is(route, 0x0C))
            kind = 3;
        else
            kind = exit_route_below(route, 0x0F) ? 1 : 3;
    }
    g.clear_kind = kind;
    g.game_sub_mode = SUB_MODE_CLEAR;
    g.exit_step = 0;
    scroll_speeds_clear();
    g.forced_press = 0;
    g.forced_press_b = 0;
    g.time_slow_mode = 0;
}

/* The sub-step the play step's callees asked for in g.sub_step: the overlay's table by its number. */
static void run_asked_step(void)
{
    unsigned step;

    if (world_takes_way_out())          /* to another room of the joined map */
        return;
    step = g.sub_step;

    g.sub_step = 0;
    switch (step) {
    case 2:
        stage_sub_step_death();
        break;
    case 3:
        sub_step_clear_kind();
        break;
    case 4:
        sub_step_fade_out();
        break;
    case 5:
        sub_step_fade_out_late();
        break;
    case 6:
        sub_step_tally();
        break;
    case 0:
    case 1:
        break;                                  /* the overlay's table: a return */
    default:
        /* StageSubStepPlay's table at $822D (sector 0x24D offset 0x22D) has 7 words, $823B $823C $823D $8260 $82A2 $82AD $82BA (0 and 1 a return, then
           sub-steps 2 to 6); the words after it, $6060 and $02A9, are not routines */
        fault("run_asked_step", "sub-step", step, 7);
        break;
    }
}

/* One frame of the slow timer, as the original counts the two bytes (reference system/stage_play.c:529-531): the low byte counts down
   (DEC8, so 0 goes to $FF with nothing taken from the high byte) and, when that leaves it 0, the high byte counts down (DEC8 as well).
   True when the high byte is then 0 too (the end of the slowing). No whole-number subtract gives this: the high byte is taken from when
   the low byte reaches 0, not when it wraps, so the two bytes are counted through their own parts. */
static bool slow_timer_count_down(void)
{
    uint8_t low = (uint8_t)(g.slow_timer % 0x100u);
    uint8_t high = (uint8_t)(g.slow_timer / 0x100u);

    low = (uint8_t)(low - 1u);
    if (low == 0)
        high = (uint8_t)(high - 1u);
    g.slow_timer = (uint16_t)(high * 0x100u + low);
    return low == 0 && high == 0;
}

/*
 * @routine 024D:1BA StageSubStepPlay
 * @routine 12CD:1BA StageSubStepPlay12CD
 * WHAT IT DOES: The stage's play sub-step, one frame: the demo's pad, the fade's countdown and the pause. Paused, the paused frame
 * runs instead. Else: the wave counter steps; the player's slow timer counts down (script 9 in slot 7 at its end) and while it runs
 * the layers' scroll steps are cleared and the player runs on even counts only; the player's frame, and unless a sub-step is asked
 * for, the player and the camera, the camera step and the player's objects (or the walk to the middle while bit 7 of
 * g.stage_flags is set), the scroll and the objects, the hit tests, the stage's frame and the player's move. Last, the sub-step
 * asked for in g.sub_step (cleared) runs.
 */
WaitRun stage_sub_play(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    static bool player_runs;
    STATE_KEEP_LOCAL(player_runs);
    WaitRun run;

    switch (at) {
    case 0:
        if (g.game_running)
            stage_demo_pad_step();
        stage_fade_timer();
        pause_toggle();
        if (g.paused & PAUSED_ON)
            return stage_paused_step();
        g.wave_counter++;
        player_runs = true;
        if (g.slow_timer != 0) {
            if (slow_timer_count_down())
                script_slot_start(SLOW_TIMER_SLOT, 1, SLOW_TIMER_SCRIPT);
            g.step_x[0] = 0;
            g.step_y[0] = 0;
            player_runs = (g.slow_timer & 1) == 0;          /* the player runs on even counts only */
        }
        at = 1;
        /* fall through */
    case 1:
        if (player_runs) {
            run = stage_player_frame();
            if (run == WAIT_ON)
                return run;
            if (g.sub_step != 0) {                          /* a sub-step was asked for: it runs at once */
                run_asked_step();
                at = 0;
                return WAIT_DONE;
            }
        }
        at = 2;
        /* fall through */
    case 2:
        if (player_runs) {
            run = player_camera_frame();
            if (run == WAIT_ON)
                return run;
            world_camera_settles();
        }
        at = 3;
        /* fall through */
    case 3:
        if (g.stage_flags & FIELD8E_CENTRE) {
            run = stage_player_to_centre();
        } else {
            run = stage_camera_step();
            if (run == WAIT_DONE && (g.slow_timer & 1) == 0)
                run = stage_player_objects();
        }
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
        run = objects_hit_tests();
        if (run == WAIT_ON)
            return run;
        at = 7;
        /* fall through */
    case 7:
        run = stage_tick();
        if (run == WAIT_ON)
            return run;
        at = 8;
        /* fall through */
    case 8:
        run = stage_player_move();
        if (run == WAIT_ON)
            return run;
        break;
    default:
        /* `at` is this function's own resume point (0 to 8, set above); the original has no table for it. Past 8 the frame goes
           on as after the player's move. */
        fault("stage_sub_play", "resume point", at, 9);
        break;
    }
    run_asked_step();
    world_play_frame_ends();
    at = 0;
    return WAIT_DONE;
}
