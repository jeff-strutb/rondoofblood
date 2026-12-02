/*
 * stage_flow.c: the stage overlay's other sub-modes (src/rondo/system/stage_flow.c, stage_flow_c.c, stage_steps.c,
 * stage_state_start.c): the entrance after a death or a section change (sub-mode 2), the cleared stage's ways out (3) and
 * the death (4). Sub-mode 6 is a return in this overlay. Written for the first stage's overlay: the tables it reads lie in
 * its overlay (bank 3) at the addresses below.
 */
#include <stdio.h>

#include "audio/audio.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define FORCED_WALK_PADS 0x833Eu        /* the forced pad of a forced walk, by the side the player faces: $80 then $20 */
#define SECTION_ORDER 0x9B90u           /* the section record by the step through the stage */
#define SOUND_FADE 0xFE
#define SOUND_STOP 0xFF
#define STAGE_BOSS 0x10
#define STAGE_SECRET_START 0x87
#define FALL_RIGHT_PAD 0x20
#define FALL_LEFT_PAD 0x80
#define FORCED_FRAMES 0x18
#define FALL_FRAMES 0x20
#define FALL_SPEED_LO 0x40
#define FALL_SPEED_HI 0x01
#define FLAG_BIT2 0x04
#define FLAG_BIT3 0x08
#define STOCK_WAIT 0x60
#define CLEAR_RESTART 0
#define CLEAR_WALK 1
#define CLEAR_FINISH 2
#define CLEAR_DOOR 3
#define CLEAR_LEAVE 4
#define SLOT_ANNOUNCER 0x22
#define SCROLL_END_SCREEN 7
#define START_FRAMES 0x8456u            /* the player's frame at a start, by character */
#define WALK_ON_X 0xF0
#define SOUND_LEAVE 0x8C

/* @routine 0255:067 ClearScrollSpeeds: every layer's scroll stopped. */
void stage_scroll_speeds_off(void)
{
    for (unsigned i = 0; i < SCROLL_ENTRIES; i++) {
        g.speed_x[i] = 0;
        g.speed_y[i] = 0;
    }
}

/* @routine 024D:66A StageSectionNext: the stage on to its next section: g.stage_field_82 counted on and g.stage_field_83 from the order. */
void stage_section_next(void)
{
    const uint8_t *order = stage_at(SECTION_ORDER);

    g.stage_field_82++;
    if (order)
        g.stage_field_83 = order[g.stage_field_82];
}

/* ---- the entrance: sub-mode 2 ---- */

/*
 * @routine 024D:31D StageForcedWalk
 * @routine 024D:340 StageForcedWalkB
 * WHAT IT DOES: A sub-mode 3 start (g.stage_field_87 0 and 1): the stage set up (InitStage), sub-mode 1, and the player walked by a
 * forced pad away from the side he faces: $18 frames when g.stage_field_8c is set (it is cleared).
 */
static WaitRun forced_walk(void)
{
    WaitRun run = stage_init();
    const uint8_t *pads;
    unsigned side;

    if (run == WAIT_ON)
        return run;
    g.game_sub_mode = 1;
    if (g.stage_field_8c != 0) {
        g.stage_field_8c = 0;
        g.objects[0].work_e = FORCED_FRAMES;
    }
    side = (g.objects[0].facing_left ^ 1u) & 1u;
    pads = stage_at(FORCED_WALK_PADS);
    if (pads)
        g.objects[0].work_f = pads[side];
    return WAIT_DONE;
}

/* The last step of a fall: the stage set up again and the player walked on by `pad`. */
static WaitRun fall_done(uint8_t pad)
{
    WaitRun run = stage_init();

    if (run == WAIT_ON)
        return run;
    g.game_sub_mode = 1;
    g.stage_field_8c = 0;
    g.objects[0].work_e = FALL_FRAMES;
    g.objects[0].work_f = pad;
    return WAIT_DONE;
}

/* @routine 024D:373 StageFallPose: the player's animation 0 and its sound, the fall's step counted on. */
static void fall_pose(void)
{
    stage_player_animation_set(0);
    stage_player_animation_sound();
    g.fall_step++;
}

/* The fall's middle step: the player idle, his animation sound, and until his X passes `limit` on a screen past the first the
   step counts on; else his landing. */
static void fall_land(bool right, uint8_t limit)
{
    stage_player_animation_tick();
    stage_player_animation_sound();
    if (g.objects[0].x_hi != 0 && (right ? g.objects[0].x_lo >= limit : g.objects[0].x_lo < limit)) {
        g.fall_step++;
        return;
    }
    stage_player_apply_velocity();
}

/*
 * @routine 024D:361 StageFallRight
 * @routine 024D:3B0 StageFallLeft
 * WHAT IT DOES: The fall to the right (g.stage_field_87 2) or left (3), a step a frame: the first sets the player's speed
 * +-$0140 and poses him, then runs into the landing; the second is the landing; the third is the fall's end.
 */
static WaitRun fall(bool right)
{
    if (g.fall_step == 1) {
        fall_land(right, right ? 0x10 : 0xF0);
        return WAIT_DONE;
    }
    if (g.fall_step == 2)
        return fall_done(right ? FALL_RIGHT_PAD : FALL_LEFT_PAD);
    if (right) {
        g.objects[0].vx_lo = FALL_SPEED_LO;
        g.objects[0].vx_hi = FALL_SPEED_HI;
    } else {
        if (g.objects[0x50].kind == 0x30) {
            g.fall_step += 2;                       /* the stage's own object stands in his way: the fall is over */
            return WAIT_DONE;
        }
        g.objects[0].vx_lo = 0xC0;
        g.objects[0].vx_hi = 0xFE;
    }
    fall_pose();
    fall_land(right, right ? 0x10 : 0xF0);
    return WAIT_DONE;
}

/*
 * @routine 024D:2E5 StageEntranceStep
 * WHAT IT DOES: A frame of the player's entrance: the music stopped (not in stage $10; faded for stage $87), the entrance run by
 * g.stage_field_87's kind, and once play has begun (sub-mode 1) the player moved, the other objects cleared and the stage's
 * objects set up.
 */
WaitRun stage_sub_entrance(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        if (g.stage != STAGE_BOSS) {
            if (g.stage == STAGE_SECRET_START)
                sound_fade_music();
            else
                sound_stop_all();
        }
        at = 1;
    }
    switch (g.stage_field_87) {
    case 0:
    case 1:
        run = forced_walk();
        break;
    case 2:
        run = fall(true);
        break;
    default:
        run = fall(false);
        break;
    }
    if (run == WAIT_ON)
        return run;
    at = 0;
    if (g.game_sub_mode != 1)
        return WAIT_DONE;
    run = stage_player_move();
    if (run == WAIT_ON)
        return run;
    stage_player_clear_others();
    stage_objects_set_up();
    return WAIT_DONE;
}

/* ---- the cleared stage: sub-mode 3 ---- */

/*
 * @routine 024D:413 StageRestartInPlace
 * WHAT IT DOES: Sets the stage up anew in place: the screen cleared, its lists, VRAM runs, set-up, objects and the player's start,
 * then sub-mode 1 with g.stage_field_86 from g.stage_field_83.
 */
static WaitRun restart_in_place(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        run = screen_clear();
        if (run == WAIT_ON)
            return run;
        stage_lists_start();
        stage_vram_runs_expand();
        at = 1;
    }
    if (at == 1) {
        run = stage_init();
        if (run == WAIT_ON)
            return run;
        stage_spawn_rows01();
        g.stage_start = 2;
        stage_player_start_character();
        stage_objects_set_up();
        g.fade_active = 0;
        g.paused = 0;
        g.game_sub_mode = 1;
        g.stage_field_86 = g.stage_field_83;
        at = 0;
    }
    return WAIT_DONE;
}

/* @routine 024D:448 StageShowStartFrame: the player's frame by character (the overlay's table), then his animation's sound. */
void stage_show_start_frame(void)
{
    const uint8_t *frames = stage_at(START_FRAMES);

    if (frames)
        g.objects[0].frame = frames[g.character & 1];
    stage_player_animation_sound();
}

/* The announcer's object, the camera and the scroll with the objects, as the cleared stage's steps run them. */
static WaitRun scroll_and_objects(void)
{
    WaitRun run = stage_scroll_step();

    if (run == WAIT_ON)
        return run;
    return objects_run();
}

/*
 * @routine 024D:5DB StageClearedFinishByStep
 * @routine 024D:5EE StageClearedScrollToEnd
 * @routine 024D:61E StageClearedWaitObject22
 * @routine 024D:638 StageClearedWalkOnScreen
 * @routine 024D:654 StageNextSectionAfterWalk
 * WHAT IT DOES: The third way out: the stage tick and fade timer run, then the step g.stage_field_85 names: 0 scrolls on a pixel a
 * frame with the player walking against it until screen 7, where it stops the scroll, plays sound $8C and goes on; 1 runs the
 * player and objects until the announcer's object (slot $22) reaches state 4 with its fall at zero, then starts the walk; 2 walks the
 * player on to X $F0 and changes section.
 */
static WaitRun cleared_finish(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        run = stage_tick();
        if (run == WAIT_ON)
            return run;
        stage_fade_timer();                         /* StageClearedFinishByStep: the tick, then the fade timer ($8178) */
        at = 1;
    }
    switch (g.stage_field_85) {
    case 0:
        stage_show_start_frame();
        run = stage_player_objects();
        if (run == WAIT_ON)
            return run;
        g.step_x_hi[0] = 1;
        g.step_x_lo[0] = 0;
        run = stage_camera_step();
        if (run == WAIT_ON)
            return run;
        run = scroll_and_objects();
        if (run == WAIT_ON)
            return run;
        if (g.scroll_x_hi[0] == SCROLL_END_SCREEN) {
            stage_scroll_speeds_off();
            g.step_x_hi[0] = 0;
            g.step_x_lo[2] = 0;
            sound_play(SOUND_LEAVE);
            g.stage_field_85++;
        }
        break;
    case 1:
        run = stage_player_objects();
        if (run == WAIT_ON)
            return run;
        run = scroll_and_objects();
        if (run == WAIT_ON)
            return run;
        if (g.objects[SLOT_ANNOUNCER].state == 4 && g.objects[SLOT_ANNOUNCER].work_h == 0) {
            g.objects[0].work_f = 0x20;
            g.stage_field_85++;
        }
        break;
    case 2:
        g.objects[0].work_e = 0xB8;
        run = stage_player_frame();
        if (run == WAIT_ON)
            return run;
        run = player_camera_frame();                /* JSR VecPlayerAndCameraFrame (024D:640 to 649) */
        if (run == WAIT_ON)
            return run;
        run = stage_player_objects();
        if (run == WAIT_ON)
            return run;
        run = stage_camera_step();
        if (run == WAIT_ON)
            return run;
        run = scroll_and_objects();
        if (run == WAIT_ON)
            return run;
        if (g.objects[0].x_lo == WALK_ON_X) {
            g.display_delay = 2;                     /* the next section after the walk: the walk cleared, */
            g.objects[0].work_e = 0;
            g.hit_attack_flags = 0;
            g.objects[0].work_f = 0;
            stage_section_next();
            g.clear_kind = 0;                        /* and the stage restarted in place */
            g.objects[0].frame = 0;
        }
        break;
    default:
        break;
    }
    at = 0;
    return WAIT_DONE;
}

/*
 * @routine 024D:70A StageClearedLeaveScene
 * WHAT IT DOES: Stops the music, clears the objects; with g.stage_field_8c's low bits zero changes section, else leaves by route
 * (StageLeaveByRoute: keeps the route, ends the mode, holds the display two frames and hides the player).
 */
static WaitRun cleared_leave(void)
{
    WaitRun run;

    sound_stop_all();
    run = stage_player_move();
    if (run == WAIT_ON)
        return run;
    stage_player_clear_others();
    if (g.stage_field_8c & 0x7F) {
        g.stage_field_8c &= 0x7F;                    /* StageLeaveByRoute keeps the route (A, its low bits) in the byte */
        g.mode_done++;
        g.display_delay = 2;
        g.objects[0].frame = 0;
        return WAIT_DONE;
    }
    g.stage_field_8c = 0;
    g.display_delay = 2;                             /* StageNextSectionAfterWalk */
    g.objects[0].work_e = 0;
    g.hit_attack_flags = 0;
    g.objects[0].work_f = 0;
    stage_section_next();
    g.clear_kind = 0;
    g.objects[0].frame = 0;
    return WAIT_DONE;
}

/*
 * @routine 024D:400 StageClearedByKind
 * WHAT IT DOES: A frame of the cleared stage: the way out g.clear_kind names (0 restart in place, 1 walk, 2 finish, 3 door,
 * 4 leave the scene).
 */
WaitRun stage_sub_cleared(void)
{
    g.wave_counter++;                           /* the frame counted before the way out (INC zWaveCounter, 024D:400) */
    switch (g.clear_kind) {
    case CLEAR_RESTART:
        return restart_in_place();
    case CLEAR_FINISH:
        return cleared_finish();
    case CLEAR_LEAVE:
        return cleared_leave();
    case CLEAR_WALK:
        return stage_cleared_walk();
    default:
        return stage_cleared_door();
    }
}

/* ---- the death: sub-mode 4 ---- */

/* @routine 024E:012 StageStockWait: $60 frames in the third wait, the next step. */
static void stock_wait(void)
{
    g.wait_timer[2] = STOCK_WAIT;
    g.stage_field_80++;
}

/*
 * @routine 024E:02B EnterStageState
 * WHAT IT DOES: The state a stage restarts in: the section (g.stage_field_86) becomes the one the stage loads (g.stage_field_83), two
 * stage bytes are cleared, bit 2 of g.stage_flags_8e is cleared and, for a secret stage, bit 3 set (the original waited for the card
 * to be ready first). Then, with the game running, the mode is counted done; otherwise the raster effect is cleared, the display
 * delay set to 2 and the sub-mode cleared (the stage starts again).
 */
void stage_state_enter(void)
{
    g.stage_field_83 = g.stage_field_86;
    g.stage_start = 0;
    g.stage_field_8f = 0;
    g.stage_flags_8e &= (uint8_t)~FLAG_BIT2;
    if (g.stage & STAGE_SECRET_BIT)
        g.stage_flags_8e |= FLAG_BIT3;
    if (g.game_running) {
        g.mode_done++;
        return;
    }
    g.raster_effect = 0;
    g.display_delay = 2;
    g.game_sub_mode = 0;
}

/*
 * @routine 024D:7A1 StageDeathByStep
 * WHAT IT DOES: A frame of the death: but for step 3 the camera and objects run slowed (time-slowing mode 3) with their hit
 * tests; then the player's move; then the step g.stage_field_80 names: the leap (0), the fall (1), the CD paused and a life taken
 * (2), the wait (3), the stage's state entered again (4), the stock check (5) and the wait to step 2 (6).
 */
WaitRun stage_sub_death(void)
{
    static uint8_t at;
    static uint8_t counted;
    WaitRun run;

    switch (at) {
    case 0:
        if (!counted) {
            g.wave_counter++;                       /* the frame counted first (INC zWaveCounter, 024D:7A1) */
            counted = 1;
        }
        run = stage_tick();
        if (run == WAIT_ON)
            return run;
        at = 1;
        /* fall through */
    case 1:
        if (g.stage_field_80 != 3) {
            g.time_slow_mode = 3;
            run = stage_camera_step();              /* $80BF; the player's objects are not run here: they would empty the death's pieces */
            if (run == WAIT_ON)
                return run;
            run = scroll_and_objects();             /* $8A4F StepScrollAndRunObjects */
            if (run == WAIT_ON)
                return run;
            run = objects_hit_tests();              /* $93F8 */
            if (run == WAIT_ON)
                return run;
            g.time_slow_mode = 0;
        }
        at = 2;
        /* fall through */
    default:
        run = stage_player_move();
        if (run == WAIT_ON)
            return run;
        break;
    }
    at = 0;
    counted = 0;
    switch (g.stage_field_80) {
    case 0:
        stage_player_death_leap();
        stage_player_animation_sound();
        g.stage_field_80++;
        break;
    case 1: {
        uint8_t frame = g.objects[0].frame;

        stage_player_death_objects();
        if (frame != g.objects[0].frame)
            stage_player_animation_sound();
        if (g.stage_field_89)
            g.stage_field_80++;
        break;
    }
    case 2:
        music_pause();
        if (g.stock != 0) {
            uint8_t stock = g.stock;                /* StageStockTake: one from the stock, in decimal */
            uint8_t low = (uint8_t)((stock & 0x0F) - 1);
            uint8_t high = (uint8_t)((stock >> 4) - ((low >> 4) & 1));

            stock = (uint8_t)((high << 4) | (low & 0x0F));
            if (low & 0x10)
                stock = (uint8_t)(stock - 0x06);
            if (high & 0x10)
                stock = (uint8_t)(stock - 0x60);
            g.stock = stock;
            stock_wait();
        } else {
            g.mode_done = 0x80;
        }
        break;
    case 3:
        if (--g.wait_timer[2] == 0)
            g.stage_field_80++;
        break;
    case 4:
        stage_state_enter();
        break;
    case 5:
        if (g.stock == 0)
            stock_wait();
        else
            g.stage_field_80 = 2;
        break;
    case 6:
        if (--g.wait_timer[2] == 0)
            g.stage_field_80 = 2;
        break;
    default:
        break;
    }
    return WAIT_DONE;
}
