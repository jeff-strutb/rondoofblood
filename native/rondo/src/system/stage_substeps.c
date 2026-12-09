/*
 * stage_substeps.c: the cleared stage's walk and boss-door ways out (the record's stage_flow_c.c and stage_steps.c).
 *
 * A cleared stage leaves by the way g.clear_kind names; stage_flow.c has the restart, the finish and the leave, and calls
 * these two for the walk (1) and the door (3). Both run the scroll step and the stage tick first, then one of five steps
 * chosen by g.exit_step, which each step counts on when it is done. A piece of a step that can wait keeps where it
 * stopped in `at`, as FRAME.md says.
 */
#include <stdbool.h>

#include "audio/audio.h"
#include "data/hud_tables.h"
#include "hud/hud.h"
#include "object/object.h"
#include "player/player_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/layers.h"
#include "system/stage.h"
#include "system/state.h"

#define KIND_SLOTS_FIRST 1              /* the objects the walk waits to be gone: slots $50 down to 1 */
#define KIND_SLOTS_LAST 0x50
#define KIND_LIVE_BELOW 0x80            /* a kind under this is a live object; from it up the slot is a stage marker */
#define WALK_MARK 0xE0                  /* the walk's mark in the player's work byte while he walks back */
#define WALK_ROOMS_FROM 7               /* g.exit_route: from here the room is the stage's own, not a section */
#define WALK_OUT_SECTION_FROM 0x0F      /* the door: from here a section and entrance are chosen from the route */
#define DOOR_LIST_A 0x0B                /* the door's two other ends that start a list channel and change section */
#define DOOR_LIST_B 0x0C
#define DOOR_LIST_CHANNEL 5
#define DOOR_LIST 0x66
#define LIST_KIND LIST_KIND_ONCE
#define DISPLAY_DELAY 2
#define SOUND_FADE_STAGE 0x5B           /* the music a stage's room change plays */
#define STAGE_SECOND_ROOM_ADPCM 0x1C    /* the sound loaded for the second room by character */
#define STAGE_WITH_SECOND_ROOM STAGE_KEEPS_MUSIC                    /* $0C */
#define STAGE_WITH_SECOND_ROOM_SECRET STAGE_ID(6, false, true, false)   /* $8C */
#define STAGE_SECRET_NO_FADE_A STAGE_ID(1, true, true, false)           /* $83 */
#define STAGE_SECRET_NO_FADE_B STAGE_ID(4, true, true, false)           /* $89 */
#define STAGE_SECRET_KEEP STAGE_ID(7, false, true, false)               /* $8E */
#define FIELD92_KEEP_SOUND 0x04
#define FLAG_FADED 0x10                 /* g.stage_flags: the music was faded for this room change */
#define FLAG_ROOM_CHANGE 0x02
#define CAMERA_MODE_A 0x0D
#define CAMERA_MODE_B 0x11
#define EFFECT_A 0x0E
#define EFFECT_B 0x0F

#define PIECE(n, call)                                         \
    do {                                                       \
        if (at <= (n)) {                                       \
            if ((call) == WAIT_ON) {                           \
                at = (n);                                      \
                return WAIT_ON;                                \
            }                                                  \
            at = (n) + 1;                                      \
        }                                                      \
    } while (0)

/* ---- the pieces both ways share ---- */

/* @routine 024E:24F StepScrollAndRunObjects: the scroll step, then the objects' frame. */
static WaitRun scroll_and_objects(uint8_t *at_scroll, uint8_t first)
{
    uint8_t at = *at_scroll;

    PIECE(first, stage_scroll_step());
    PIECE(first + 1, objects_run());
    *at_scroll = at;
    return WAIT_DONE;
}

/* The route the walk goes by: the side of g.exit_route (its number less 1, bit 0). */
static unsigned route(void)
{
    return exit_route_side(g.exit_route);
}

/* After a walk: a two frame display delay, the walk cleared, the next section, back to play (StageNextSectionAfterWalk). */
static void next_section_after_walk(void)
{
    g.display_delay = DISPLAY_DELAY;
    PAD_FORCE_FRAMES(&g.objects[0]) = 0;
    g.hit_attack_flags = 0;
    PAD_FORCED(&g.objects[0]) = 0;
    stage_section_next();
    g.clear_kind = 0;
    g.objects[0].frame = 0;
}

/*
 * @routine 024D:46F StageClearedWaitEmpty
 * WHAT IT DOES: Runs the player and objects until no slot from $50 down to 1 holds a kind below $80, then clears the attack
 * marks and goes to the next step.
 */
static WaitRun wait_empty(uint8_t *at_step)
{
    uint8_t at = *at_step;

    if (at <= 2) {
        stage_show_start_frame();
    }
    PIECE(3, stage_player_objects());
    PIECE(4, stage_camera_step());
    *at_step = at;
    if (scroll_and_objects(at_step, 5) == WAIT_ON)
        return WAIT_ON;
    for (unsigned slot = KIND_SLOTS_LAST; slot >= KIND_SLOTS_FIRST; slot--) {
        uint8_t kind = g.objects[slot].kind;

        if (kind != 0 && kind < KIND_LIVE_BELOW)
            return WAIT_DONE;
    }
    g.hit_attack_flags = 0;
    g.exit_step++;
    return WAIT_DONE;
}

/*
 * @routine 024D:4C7 StageClearedWaitScroll
 * WHAT IT DOES: The scroll and the objects run, and once g.exit_route's bit 7 is set the next step comes.
 */
static WaitRun wait_scroll(uint8_t *at_step)
{
    if (scroll_and_objects(at_step, 3) == WAIT_ON)
        return WAIT_ON;
    if (exit_route_arrived_test(g.exit_route))
        g.exit_step++;
    return WAIT_DONE;
}

/*
 * @routine 024D:48D StageWalkOutScroll
 * WHAT IT DOES: A frame of walking the player out of a cleared room: the scroll stepped by the route's direction, the player
 * moved with it, the camera and objects run; at the route's stop the scroll halts and the next step comes.
 */
static WaitRun walk_out_scroll(uint8_t *at_step)
{
    uint8_t at = *at_step;
    unsigned r = route();

    if (at <= 2) {
        g.step_x[0] = step_with_whole(0, (int8_t)hud_walk_scroll_step(r));
        g.scroll_x[0] = scroll_with_fraction(g.scroll_x[0], 0);
        object_add_px_x_in_screen(&g.objects[0], hud_walk_player_step(r));
    }
    PIECE(3, stage_camera_step());
    *at_step = at;
    if (scroll_and_objects(at_step, 4) == WAIT_ON)
        return WAIT_ON;
    if (object_px_x_in_screen(&g.objects[0]) != hud_walk_stop_x(route()))
        return WAIT_DONE;
    scroll_speeds_clear();
    g.step_x[0] = step_with_whole(g.step_x[0], 0);        /* reference StageWalkOutScrollAt: WR8(SCROLLE->step_x_hi[0], 0) after the scroll-off call */
    g.exit_step++;
    return WAIT_DONE;
}

/*
 * @routine 024D:4D1 StageClearedWalkToStop
 * @routine 024D:50A StageShowAndStep
 * WHAT IT DOES: Walks the player back to the route's mark; there, clears the walk, sets the stage's start to 2, starts the
 * player anew with his start frame and goes on.
 */
static WaitRun walk_to_stop(uint8_t *at_step)
{
    uint8_t at = *at_step;
    unsigned r;

    *at_step = at;
    if (scroll_and_objects(at_step, 3) == WAIT_ON)
        return WAIT_ON;
    at = *at_step;
    PAD_FORCE_FRAMES(&g.objects[0]) = WALK_MARK;
    PAD_FORCED(&g.objects[0]) = hud_walk_stop_x(4 + route());
    PIECE(5, stage_player_frame());
    *at_step = at;
    r = route();
    object_add_px_x_in_screen(&g.objects[0], -(int)hud_walk_player_step(r));
    if (object_px_x_in_screen(&g.objects[0]) != hud_walk_stop_x(2 + r))
        return WAIT_DONE;
    exit_route_arrived_clear(&g.exit_route);
    PAD_FORCE_FRAMES(&g.objects[0]) = 0;
    PAD_FORCED(&g.objects[0]) = 0;
    g.stage_start = 2;
    stage_player_start_character();
    stage_show_start_frame();
    g.exit_step++;
    return WAIT_DONE;
}

/*
 * @routine 024D:513 StageClearedNextRoom
 * @routine 12CD:513 StageSectionHandover12CD
 * @routine 10BD:513 NextSectionByRoute10BD (its copy: only the scroll set-up's address differs)
 * WHAT IT DOES: Scrolls the next room in with the player carried along; at the screen's edge changes section and music, loads
 * the section's lists, runs and entry, sets up the scroll again where the section needs it, and returns to play.
 */
static void next_room_change(void)
{
    if (exit_route_below(g.exit_route, WALK_ROOMS_FROM)) {
        stage_section_next();
        g.restart_entry = g.section_entry;
        return;
    }
    g.section_entry++;
    if (stage_equal(g.stage, STAGE_SECRET_NO_FADE_A) || stage_equal(g.stage, STAGE_SECRET_NO_FADE_B))
        return;
    {
        bool play = false;
        bool load = false;

        if (stage_equal(g.stage, STAGE_WITH_SECOND_ROOM)) {
            load = true;
        } else if (stage_equal(g.stage, STAGE_WITH_SECOND_ROOM_SECRET)) {
            play = true;
        } else if (!stage_equal(g.stage, STAGE_SECRET_KEEP)) {
            g.stage_flags |= FLAG_FADED;
            sound_fade_music();
        }
        if (load) {
            if (g.boss_beaten != FIELD92_KEEP_SOUND)
                adpcm_load((uint8_t)(STAGE_SECOND_ROOM_ADPCM + g.character));
            play = true;
        }
        if (play) {
            g.fade_sound = SOUND_FADE_STAGE;
            sound_play(SOUND_FADE_STAGE);
        }
    }
}

static WaitRun next_room(uint8_t *at_step)
{
    uint8_t at = *at_step;
    unsigned r = route();

    if (at <= 2) {
        g.step_x[0] = step_with_whole(0, (int8_t)hud_walk_scroll_step(r));
        object_add_px_x_in_screen(&g.objects[0], hud_walk_player_step(r));
    }
    PIECE(3, stage_camera_step());
    *at_step = at;
    if (scroll_and_objects(at_step, 4) == WAIT_ON)
        return WAIT_ON;
    if (scroll_px_in_screen(g.scroll_x[0]) != 0)
        return WAIT_DONE;
    next_room_change();
    g.stage_flags |= FLAG_ROOM_CHANGE;
    if (exit_route_below(g.exit_route, WALK_ROOMS_FROM))
        stage_lists_start();
    stage_vram_runs_expand();
    stage_entry_reload();
    g.stage_flags &= (uint8_t)~FLAG_ROOM_CHANGE;
    if (exit_route_below(g.exit_route, WALK_ROOMS_FROM) || exit_route_at_least(g.exit_route, 9))
        stage_objects_set_up();
    g.exit_route = EXIT_ROUTE_NONE;
    g.paused = 0;
    g.game_sub_mode = 1;
    return WAIT_DONE;
}

/*
 * @routine 024D:68C StageStopAndStep
 * WHAT IT DOES: The scroll stopped, a frame of the objects, the next step.
 */
static WaitRun stop_and_step(uint8_t *at_step)
{
    uint8_t at = *at_step;

    if (at <= 2)
        scroll_speeds_clear();
    if (scroll_and_objects(at_step, 3) == WAIT_ON)
        return WAIT_ON;
    g.exit_step++;
    return WAIT_DONE;
}

/*
 * @routine 024D:695 StageClearedScrollOn
 * WHAT IT DOES: The scroll and the objects run, g.exit_route's bit 7 is cleared and the next step comes.
 */
static WaitRun scroll_on(uint8_t *at_step)
{
    if (scroll_and_objects(at_step, 3) == WAIT_ON)
        return WAIT_ON;
    exit_route_arrived_clear(&g.exit_route);
    g.exit_step++;
    return WAIT_DONE;
}

/*
 * @routine 024D:69D StageClearedWalkOut
 * WHAT IT DOES: Walks the player out of the stage to the route's mark; there ends the stage: from g.exit_route $0F up it
 * chooses the next section (the route less one, its high digit) and entrance (its bit 0, with 2: a fall in) and goes to the
 * entrance's sub-mode 2 (StageSubStepDeath); at $0B or $0C it starts a list channel and changes section; else ends the mode.
 */
static WaitRun door_walk_out(uint8_t *at_step)
{
    uint8_t at = *at_step;
    unsigned r;

    *at_step = at;
    if (scroll_and_objects(at_step, 3) == WAIT_ON)
        return WAIT_ON;
    at = *at_step;
    PAD_FORCED(&g.objects[0]) = hud_walk_stop_x(4 + route());
    PAD_FORCE_FRAMES(&g.objects[0]) = PAD_FORCED(&g.objects[0]);
    PIECE(5, stage_player_frame());
    *at_step = at;
    r = route();
    /* reference StageClearedWalkOut (stage_flow_c.c): x_lo += step; only when that byte sum is 0 does x_hi += step (a byte add, wrapping) */
    object_add_px_x_in_screen(&g.objects[0], hud_walk_scroll_step(r));
    if (object_px_x_in_screen(&g.objects[0]) == 0)
        object_set_x_screen(&g.objects[0], (uint8_t)(object_x_screen(&g.objects[0]) + hud_walk_scroll_step(r)));
    if (object_px_x_in_screen(&g.objects[0]) != hud_walk_stop_x(6 + route()))
        return WAIT_DONE;
    if (exit_route_below(g.exit_route, WALK_OUT_SECTION_FROM)) {
        if (!exit_route_is(g.exit_route, DOOR_LIST_A) && !exit_route_is(g.exit_route, DOOR_LIST_B)) {
            g.mode_done++;
            return WAIT_DONE;
        }
        list_channel_start(DOOR_LIST_CHANNEL, LIST_KIND, DOOR_LIST);
        next_section_after_walk();
        return WAIT_DONE;
    }
    g.section_entry = exit_route_section_entry(g.exit_route);
    g.entrance_kind = (uint8_t)(exit_route_side(g.exit_route) | 2u);
    stage_sub_step_death();                         /* JMP StageSubStepDeath ($823D): the entrance at that section */
    return WAIT_DONE;
}

/* ---- the two ways ---- */

typedef WaitRun (*Step)(uint8_t *at_step);

static WaitRun cleared_way(const Step *steps, uint8_t *at)
{
    WaitRun run;
    uint8_t position = *at;
    uint8_t before;

    if (position == 0) {
        run = stage_scroll_step();
        if (run == WAIT_ON)
            return run;
        position = 1;
    }
    if (position == 1) {
        *at = 1;
        run = stage_tick();
        if (run == WAIT_ON)
            return run;
        position = 2;
    }
    /* the step tables $8465 (walk) and $8682 (door) each hold 5 words, then code (disc sector 0x24D): a step of 5 or more has no
       entry, and is a fault that ends the way's frame */
    if (g.exit_step >= 5) {
        fault("cleared_way", "exit step", g.exit_step, 5);
        *at = 0;
        return WAIT_DONE;
    }
    before = g.exit_step;
    *at = position;
    run = steps[before](at);
    if (run == WAIT_ON)
        return WAIT_ON;
    *at = 0;
    return WAIT_DONE;
}

WaitRun stage_cleared_walk(void)
{
    static const Step steps[] = { wait_empty, walk_out_scroll, wait_scroll, walk_to_stop, next_room };
    static uint8_t at;
    STATE_KEEP_LOCAL(at);

    return cleared_way(steps, &at);
}

WaitRun stage_cleared_door(void)
{
    static const Step steps[] = { wait_empty, stop_and_step, wait_scroll, scroll_on, door_walk_out };
    static uint8_t at;
    STATE_KEEP_LOCAL(at);

    return cleared_way(steps, &at);
}
