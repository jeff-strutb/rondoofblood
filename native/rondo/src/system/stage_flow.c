/*
 * stage_flow.c: the stage overlay's other sub-modes (src/rondo/system/stage_flow.c, stage_flow_c.c, stage_steps.c,
 * stage_state_start.c): the entrance after a death or a section change (sub-mode 2), the cleared stage's ways out (3) and
 * the death (4). Sub-mode 6 is a return in this overlay. Written for the first stage's overlay: the tables it reads lie in
 * its overlay, which data/ reads (data/system_tables.h).
 */
#include "audio/audio.h"
#include "data/system_tables.h"
#include "object/object.h"
#include "player/player_camera.h"
#include "player/player_internal.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/layers.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"
#include "world/world.h"

#define SOUND_FADE 0xFE
#define SOUND_STOP 0xFF
#define FALL_RIGHT_PAD 0x20
#define FALL_LEFT_PAD 0x80
#define FORCED_FRAMES 0x18
#define FALL_FRAMES 0x20
#define FALL_SPEED 0x0140               /* 8.8 pixels a frame */
#define FLAG_BIT2 0x04
#define FLAG_BIT3 0x08
#define STOCK_WAIT 0x60
#define CLEAR_RESTART 0
#define CLEAR_WALK 1
#define CLEAR_FINISH 2
#define CLEAR_DOOR 3
#define CLEAR_LEAVE 4
#define ANNOUNCER_PLACE 0x22u           /* where the stage's stream starts the announcer, whose fall the exit waits on */
#define BLOCKER_PLACE 0x50u             /* and the stage's own object (kind $30) that can stand in the way of a fall to the left */
#define KIND_BLOCKER 0x30
#define SCROLL_END_SCREEN 7
#define WALK_ON_X 0xF0
#define SOUND_LEAVE 0x8C
#include "system/stage_flow_own.h"   /* its own state's view: AnnouncerFall */

static Object *announcer(void) { return &g.objects[ANNOUNCER_PLACE]; }

#define FALL_PULL_LOW(o) ((uint8_t)OBJECT_OWN(AnnouncerFall, o)->fall_pull)

/* @routine 024D:66A StageSectionNext: the stage on to its next section: g.section_index counted on and g.section_entry from the order.
   @routine 05BD:66A StageSectionNext05BD
   @routine 071D:66A StageSectionNext071D
   @routine 087D:66A StageSectionNext087D
   @routine 09DD:66A StageSectionNext09DD
   @routine 0B3D:66A StageSectionNext0B3D
   @routine 0C9D:66A StageSectionNext0C9D
   @routine 0DFD:66A StageSectionNext0DFD
   @routine 0EAD:66A StageSectionNext0EAD
   @routine 0F5D:66A StageSectionNext0F5D
   @routine 100D:66A StageSectionNext100D
   @routine 10BD:66A StageSectionNext10BD
   @routine 116D:66A StageSectionNext116D
   @routine 12CD:66A StageSectionNext12CD
   @routine 160D:66A StageSectionNext160D
   @routine 16BD:66A StageSectionNext16BD
   @routine 18CD:66A StageSectionNext18CD
   @routine 07CD:66A StageSectionNext07CD
   @routine 092D:66A StageSectionNext092D */
void stage_section_next(void)
{
    g.section_index++;
    g.section_entry = stage_section_order(g.stage, g.section_index);
}

/* ---- the entrance: sub-mode 2 ---- */

/*
 * @routine 024D:31D StageForcedWalk
 * @routine 024D:340 StageForcedWalkB
 * WHAT IT DOES: A sub-mode 3 start (g.entrance_kind 0 and 1): the stage set up (InitStage), sub-mode 1, and the player walked by a
 * forced pad away from the side he faces: $18 frames when g.exit_route is set (it is cleared).
 */
static WaitRun forced_walk(void)
{
    WaitRun run = stage_init();
    unsigned side;

    if (run == WAIT_ON)
        return run;
    g.game_sub_mode = 1;
    if (exit_route_asked(g.exit_route)) {
        g.exit_route = EXIT_ROUTE_NONE;
        PAD_FORCE_FRAMES(the_player()) = FORCED_FRAMES;
    }
    side = (the_player()->facing_left ^ 1u) & 1u;
    PAD_FORCED(the_player()) = stage_forced_walk_pad(side);
    return WAIT_DONE;
}

/* The last step of a fall: the stage set up again and the player walked on by `pad`.
   @routine 024D:39C StageFallRightDone
   @routine 024D:3EC StageFallLeftDone */
static WaitRun fall_done(uint8_t pad)
{
    WaitRun run = stage_init();

    if (run == WAIT_ON)
        return run;
    g.game_sub_mode = 1;
    g.exit_route = EXIT_ROUTE_NONE;
    PAD_FORCE_FRAMES(the_player()) = FALL_FRAMES;
    PAD_FORCED(the_player()) = pad;
    return WAIT_DONE;
}

/* @routine 024D:373 StageFallPose: the player's animation 0 and its sound, the fall's step counted on.
   @routine 024D:3E9 StageFallStepNext */
static void fall_pose(void)
{
    stage_player_animation_set(0);
    stage_player_animation_sound();
    g.fall_step++;
}

/* The fall's middle step: the player idle, his animation sound, and until his X passes `limit` on a screen past the first the
   step counts on; else his landing.
   @routine 024D:380 StageFallRightLand
   @routine 024D:3D0 StageFallLeftLand */
static void fall_land(bool right, uint8_t limit)
{
    stage_player_animation_tick();
    stage_player_animation_sound();
    if (object_x_screen(the_player()) != 0
        && (right ? object_px_x_in_screen(the_player()) >= limit : object_px_x_in_screen(the_player()) < limit)) {
        g.fall_step++;
        return;
    }
    stage_player_apply_velocity();
}

/*
 * @routine 024D:361 StageFallRight
 * @routine 024D:3B0 StageFallLeft
 * WHAT IT DOES: The fall to the right (g.entrance_kind 2) or left (3), a step a frame: the first sets the player's speed
 * +-$0140 and poses him (to the left it then runs into the landing the same frame; to the right the frame ends there);
 * the second is the landing; the third is the fall's end.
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
        the_player()->vx = FALL_SPEED;
    } else {
        if (g.objects[BLOCKER_PLACE].kind == KIND_BLOCKER) {
            g.fall_step += 2;                       /* the stage's own object stands in his way: the fall is over */
            return WAIT_DONE;
        }
        the_player()->vx = -FALL_SPEED;
    }
    fall_pose();
    if (!right)
        fall_land(false, 0xF0);
    return WAIT_DONE;
}

/*
 * @routine 024D:2E5 StageEntranceStep
 * @routine 024D:30E StageEntranceByKind
 * WHAT IT DOES: A frame of the player's entrance: the music stopped (not in stage $10; faded for stage $87), the entrance run by
 * g.entrance_kind's kind, and once play has begun (sub-mode 1) the player moved, the other objects cleared and the stage's
 * objects set up.
 */
WaitRun stage_sub_entrance(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        if (!stage_equal(g.stage, STAGE_BOSS)) {
            if (stage_equal(g.stage, STAGE_SECRET_START))
                sound_fade_music();
            else
                sound_command_stop();
        }
        at = 1;
    }
    switch (g.entrance_kind) {
    case 0:
    case 1:
        run = forced_walk();
        break;
    case 2:
        run = fall(true);
        break;
    case 3:
        run = fall(false);
        break;
    default:
        /* StageEntranceByKind's table at $8315 (sector 0x24D offset 0x315) has 4 words, $831D $8340 $8361 $83B0; then $EC20 $A988 are not routines */
        fault("stage_sub_entrance", "entrance kind", g.entrance_kind, 4);
        return WAIT_DONE;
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
 * then sub-mode 1 with g.restart_entry from g.section_entry.
 */
static WaitRun restart_in_place(void)
{
    static uint8_t at;
    WaitRun run;

    if (at == 0) {
        world_stage_starting();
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
        g.restart_entry = g.section_entry;
        world_stage_started();          /* the joined map's other rooms start again with it */
        at = 0;
    }
    return WAIT_DONE;
}

/* @routine 024D:448 StageShowStartFrame: the player's frame by character (the overlay's table), then his animation's sound. */
void stage_show_start_frame(void)
{
    the_player()->frame = stage_start_frame(g.character & 1);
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
 * WHAT IT DOES: The third way out: the stage tick and fade timer run, then the step g.exit_step names: 0 scrolls on a pixel a
 * frame with the player walking against it (his X low byte a pixel less each frame) until screen 7, where it stops the scroll, plays sound $8C and goes on; 1 runs the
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
    switch (g.exit_step) {
    case 0:
        stage_show_start_frame();
        run = stage_player_objects();
        if (run == WAIT_ON)
            return run;
        g.step_x[0] = 0x0100;
        /* DEC8(OBJ->x_lo[0]) (StageClearedScrollToEnd, 024D:5EE): the player is walked back a pixel against the scroll's pixel, so he
           stays where he stands on the map while the camera moves on; the byte alone, as the original's DEC: it wraps at 0 and no borrow
           reaches the screen byte */
        object_set_px_x_in_screen(the_player(), (uint8_t)(object_px_x_in_screen(the_player()) - 1u));
        run = stage_camera_step();
        if (run == WAIT_ON)
            return run;
        run = scroll_and_objects();
        if (run == WAIT_ON)
            return run;
        if (scroll_screen(g.scroll_x[0]) == SCROLL_END_SCREEN) {
            scroll_speeds_clear();
            /* StageClearedScrollToEnd (024D:5EE) clears step 0's whole part (step_x_hi[0]) and step 2's fraction (step_x_lo[2]) only */
            g.step_x[0] = step_with_whole(g.step_x[0], 0);
            g.step_x[2] = step_with_fraction(g.step_x[2], 0);
            sound_play(SOUND_LEAVE);
            g.exit_step++;
        }
        break;
    case 1:
        run = stage_player_objects();
        if (run == WAIT_ON)
            return run;
        run = scroll_and_objects();
        if (run == WAIT_ON)
            return run;
        if (announcer()->state == 4 && FALL_PULL_LOW(announcer()) == 0) {
            PAD_FORCED(the_player()) = 0x20;
            g.exit_step++;
        }
        break;
    case 2:
        PAD_FORCE_FRAMES(the_player()) = 0xB8;
        run = stage_player_frame();
        if (run == WAIT_ON)
            return run;
        run = player_camera_frame();                /* the player and the camera (VecPlayerAndCameraFrame, 024D:640 to 649) */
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
        if (object_px_x_in_screen(the_player()) == WALK_ON_X) {
            g.display_delay = 2;                     /* the next section after the walk: the walk cleared, */
            PAD_FORCE_FRAMES(the_player()) = 0;
            g.hit_attack_flags = 0;
            PAD_FORCED(the_player()) = 0;
            stage_section_next();
            g.clear_kind = 0;                        /* and the stage restarted in place */
            the_player()->frame = 0;
        }
        break;
    default:
        /* StageClearedFinishByStep's table at $85E8 (sector 0x24D offset 0x5E8) has 3 words, $85EE $861E $8638; then $4820 $2084 are code bytes */
        fault("cleared_finish", "exit step", g.exit_step, 3);
        break;
    }
    at = 0;
    return WAIT_DONE;
}

/*
 * @routine 024D:70A StageClearedLeaveScene
 * @routine 024D:720 StageLeaveByRoute
 * WHAT IT DOES: Stops the music, clears the objects; with g.exit_route's low bits zero changes section, else leaves by route
 * (StageLeaveByRoute: keeps the route, ends the mode, holds the display two frames and hides the player).
 */
static WaitRun cleared_leave(void)
{
    WaitRun run;

    sound_command_stop();
    run = stage_player_move();
    if (run == WAIT_ON)
        return run;
    stage_player_clear_others();
    if (exit_route_has_number(g.exit_route)) {
        exit_route_arrived_clear(&g.exit_route);                    /* StageLeaveByRoute keeps the route (A, its low bits) in the byte */
        g.mode_done++;
        g.display_delay = 2;
        the_player()->frame = 0;
        return WAIT_DONE;
    }
    g.exit_route = EXIT_ROUTE_NONE;
    g.display_delay = 2;                             /* StageNextSectionAfterWalk */
    PAD_FORCE_FRAMES(the_player()) = 0;
    g.hit_attack_flags = 0;
    PAD_FORCED(the_player()) = 0;
    stage_section_next();
    g.clear_kind = 0;
    the_player()->frame = 0;
    return WAIT_DONE;
}

/*
 * @routine 024D:400 StageClearedByKind
 * WHAT IT DOES: A frame of the cleared stage: the way out g.clear_kind names (0 restart in place, 1 walk, 2 finish, 3 door,
 * 4 leave the scene).
 */
WaitRun stage_sub_cleared(void)
{
    /* the frame counted once before the way out (INC zWaveCounter, 024D:400): a way that waits (the restart's screen clear, a
       step's objects) is entered again on the frames it waits, which are the same logic frame */
    static uint8_t counted;
    STATE_KEEP_LOCAL(counted);
    WaitRun run;

    if (!counted) {
        g.wave_counter++;
        counted = 1;
    }
    switch (g.clear_kind) {
    case CLEAR_RESTART:
        run = restart_in_place();
        break;
    case CLEAR_FINISH:
        run = cleared_finish();
        break;
    case CLEAR_LEAVE:
        run = cleared_leave();
        break;
    case CLEAR_WALK:
        run = stage_cleared_walk();
        break;
    case CLEAR_DOOR:
        run = stage_cleared_door();
        break;
    default:
        /* StageClearedByKind's table at $8409 (sector 0x24D offset 0x409) has 5 words, $8413 $8458 $85DB $8675 $870A; then $0920 $2040 are not routines */
        fault("stage_sub_cleared", "clear kind", g.clear_kind, 5);
        run = WAIT_DONE;
        break;
    }
    if (run != WAIT_ON)
        counted = 0;
    return run;
}

/* ---- the death: sub-mode 4 ---- */

/* @routine 024E:012 StageStockWait: $60 frames in the third wait, the next step. */
static void stock_wait(void)
{
    g.wait_timer[2] = STOCK_WAIT;
    g.mode_step++;
}

/*
 * @routine 024E:02B EnterStageState
 * WHAT IT DOES: The state a stage restarts in: the section (g.restart_entry) becomes the one the stage loads (g.section_entry), two
 * stage bytes are cleared, bit 2 of g.stage_flags is cleared and, for a secret stage, bit 3 set (the original waited for the card
 * to be ready first). Then, with the game running, the mode is counted done; otherwise the raster effect is cleared, the display
 * delay set to 2 and the sub-mode cleared (the stage starts again).
 */
void stage_state_enter(void)
{
    g.section_entry = g.restart_entry;
    g.stage_start = 0;
    g.pieces_broken = 0;
    g.stage_flags &= (uint8_t)~FLAG_BIT2;
    if (g.stage.secret)
        g.stage_flags |= FLAG_BIT3;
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
 * @routine 024D:7D5 StageDeathLeapStart
 * @routine 024D:7DB StageNextDeathStep
 * @routine 12CD:7A1 StageDeathByStep12CD
 * @routine 024D:7F3 StagePauseCdThenStock
 * @routine 024E:00B StageStockTake
 * @routine 024E:023 StageWaitTimerStep
 * @routine 024E:002 StageStockCheck
 * @routine 024E:019 StageWaitThenStepTwo
 * @routine 050E:019 StageWaitTimerToStep2
 * WHAT IT DOES: A frame of the death: but for step 3 the camera and objects run slowed (time-slowing mode 3) with their hit
 * tests; then the player's move; then the step g.mode_step names: the leap (0), the fall (1), the CD paused and a life taken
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
        if (g.mode_step != 3) {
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
    case 2:
        run = stage_player_move();
        if (run == WAIT_ON)
            return run;
        break;
    default:
        fault("stage_sub_death", "resume point", at, 3);
        break;
    }
    at = 0;
    counted = 0;
    switch (g.mode_step) {
    case 0:
        stage_player_death_leap();
        stage_player_animation_sound();
        g.mode_step++;
        break;
    case 1: {
        uint8_t frame = the_player()->frame;

        stage_player_death_objects();
        if (frame != the_player()->frame)
            stage_player_animation_sound();
        if (g.death_done)
            g.mode_step++;
        break;
    }
    case 2:
        music_pause();
        if (g.stock != 0) {
            g.stock--;                              /* StageStockTake: one from the stock (it is not 0 here) */
            stock_wait();
        } else {
            g.mode_done = 0x80;
        }
        break;
    case 3:
        if (--g.wait_timer[2] == 0)
            g.mode_step++;
        break;
    case 4:
        stage_state_enter();
        break;
    case 5:
        if (g.stock == 0)
            stock_wait();
        else
            g.mode_step = 2;
        break;
    case 6:
        if (--g.wait_timer[2] == 0)
            g.mode_step = 2;
        break;
    default:
        /* StageDeathByStep's table at $87C7 (sector 0x24D offset 0x7C7) has 7 words, $87D5 $87DE $87F3 $8823 $882B $8802 $8819; then $0C20 $20A0 are code bytes */
        fault("stage_sub_death", "step", g.mode_step, 7);
        break;
    }
    return WAIT_DONE;
}
