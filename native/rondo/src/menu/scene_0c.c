/*
 * scene_0c.c: the cutscene of scenes $0C and $0D (after the stage that the game's ninth stage number names): the script
 * engine (cutscene.c) with this overlay's begin and its own object kind, the three objects that drift left and up.
 */
#include <stdint.h>

#include "data/cutscene_tables.h"
#include "menu/cutscene.h"
#include "menu/menu_internal.h"
#include "system/reset.h"
#include "system/state.h"

enum {
    PROGRESS_BIT = 0x04,                /* bit 2 of the progress byte the slot keeps */
    PLAYER_HEALTH = 0x5C,
    KIND_DRIFT = 4,
    DRIFT_FRAMES = 0x20,                /* the drift lasts this many frames and one */
    DRIFT_SPEED_X = 2,
    DRIFT_OBJECT_A = 0x11,              /* the three pictures that drift */
    DRIFT_OBJECT_B = 2,
    DRIFT_OBJECT_C = 3,
    DRIFT_COUNT = 3
};

static const uint8_t DRIFTERS[DRIFT_COUNT] = { DRIFT_OBJECT_A, DRIFT_OBJECT_B, DRIFT_OBJECT_C };

/*
 * @routine 20BC:00B Scene0CBegin
 * WHAT IT DOES: Starts the scene of $0C and $0D: bit 2 of the progress byte, the player's health $5C, the script of the
 * character, the frame counter $FFFF, and on to the next sub-mode.
 * WAITS: yes, through the game's reset (the vertical blank).
 */
static WaitRun begin(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    g.progress_character |= PROGRESS_BIT;
    g.player_health = PLAYER_HEALTH;
    cutscene_start(CUTSCENE_0C, g.character);
    return WAIT_DONE;
}

/*
 * @routine 20BC:232 Scene0CDriftThree
 * WHAT IT DOES: Waits 33 frames, then moves objects $11, 2 and 3 left by two and up by one a frame.
 */
static void drift_three(unsigned object)
{
    Object *o = &g.objects[object];

    if (o->state == 0) {
        SCENE_TIMER(o) = DRIFT_FRAMES;
        o->state++;
        return;
    }
    if (o->state != 1)
        return;                         /* the reference Scene0CDriftThree: a state past 1 does nothing */
    /* the original counts the timer down in a byte and goes on a state when it passes 0 (bit 7 set) */
    if (SCENE_TIMER(o) == 0) {
        o->state++;
        return;
    }
    SCENE_TIMER(o)--;
    for (unsigned i = 0; i < DRIFT_COUNT; i++) {
        Object *mover = &g.objects[DRIFTERS[i]];

        object_set_px_x(mover, (uint16_t)(object_px_x(mover) - DRIFT_SPEED_X));     /* a 16-bit subtract: the borrow goes on */
        object_add_px_y_in_screen(mover, -1);   /* the original takes one off the Y low byte alone (no borrow) */
    }
}

/*
 * @routine 20BC:28F Scene0CPlayListOnce
 * @routine 20BC:2A5 Scene0CSlideForCount
 * WHAT IT DOES: The shared kinds with this overlay's lists and speeds.
 */
static void play_list_once(unsigned object)
{
    cutscene_play_list_once(CUTSCENE_0C, object);
}

static void slide_for_count(unsigned object)
{
    cutscene_slide_for_count(CUTSCENE_0C, object);
}

static const CutsceneKind KINDS[] = { 0, 0, play_list_once, slide_for_count, drift_three };

static const CutsceneScene SCENE = { CUTSCENE_0C, KINDS, sizeof KINDS / sizeof KINDS[0], begin, false, 0, 17 };

/*
 * @routine 20BC:000 Scene0CStep
 * WHAT IT DOES: One call of the scene (the overlay's entry 0).
 */
WaitRun scene_0c_step(void)
{
    return cutscene_step(&SCENE);
}
