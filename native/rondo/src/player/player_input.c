/*
 * player_input.c: Richter's pad and animation helpers, from his overlay: what the pad holds and what was newly pressed,
 * which way he faces, and stepping through an animation's frames. The item routines (what the item button does) are in
 * player_items.c.
 *
 * An animation is a list of steps (frames to show, frame); a step of $FF stops it and one of $FE starts it over. The object
 * keeps the animation in play, its step, and the frames left on the step (player_internal.h).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "player/player_internal.h"
#include "system/pad.h"

enum {
    PAD_ORDINARY_BITS = 0xFE,
    PAD_STEADIED_BIT = 0x01,            /* bit 0 counts as pressed only when held for three frames after being up */
    ANIMATION_STOPPED = 0xFF,
    ANIMATION_LOOPS = 0xFE,
    ITEM_READY_VALUE = 0x0F,
    ITEM_REQUEST = 0x04,
    HISTORY = 4
};

/*
 * @routine 01BB:611 RichterReadPad
 * WHAT IT DOES: Reads the pad for the frame: what is held, and what is newly pressed. Bit 0 counts as pressed only when held
 * for three frames after being up, which steadies it. The last four frames of the pad are kept.
 * WAITS: no.
 */
void player_read_pad(void)
{
    uint8_t held = pad_held(0);
    uint8_t steady, pressed;

    g.pad_previous = g.pad_held;
    g.pad_history[3] = g.pad_history[2];
    g.pad_history[2] = g.pad_history[1];
    g.pad_history[1] = g.pad_history[0];
    g.pad_history[0] = held;
    g.pad_held = held;
    steady = (uint8_t)((held ^ g.pad_history[3]) & g.pad_history[2] & g.pad_history[1] & g.pad_history[0] & PAD_STEADIED_BIT);
    pressed = (uint8_t)((held ^ g.pad_previous) & held & PAD_ORDINARY_BITS);
    g.pad_pressed = (uint8_t)(pressed | steady);
}

/*
 * @routine 01BB:64C RichterClearPadOverrides
 * WHAT IT DOES: Clears the four bytes that force the pad.
 * WAITS: no.
 */
void player_clear_pad_overrides(void)
{
    unsigned i;

    for (i = 0; i < sizeof g.pad_overrides; i++)
        g.pad_overrides[i] = 0;
}

/* The steps of the list of the animation in play.
   @routine 01BB:69C RichterAnimationPoint */
static PlayerAnimList animation_list(const Object *o)
{
    return player_animation_list(o->animation);
}

/* The entry of the step in play: how long, then which frame; a mark of $FE starts the list over. False at the end mark. */
static bool read_entry(Object *o)
{
    for (;;) {
        PlayerAnimStep step = player_animation_step(animation_list(o), ANIMATION_AT(o));

        ANIMATION_TIMER(o) = step.hold;
        if (step.hold == ANIMATION_STOPPED)
            return false;
        if (step.hold != ANIMATION_LOOPS) {
            o->frame = step.frame;
            return true;
        }
        ANIMATION_AT(o) = 0;
    }
}

/*
 * @routine 01BB:669 RichterAnimationTick
 * WHAT IT DOES: Counts down the frame on show; at zero moves to the next step of the list. A timer of $FF means the animation
 * has stopped.
 * WAITS: no.
 */
bool player_animation_tick(void)
{
    Object *o = richter();

    if (ANIMATION_TIMER(o) == ANIMATION_STOPPED)
        return false;
    if (--ANIMATION_TIMER(o) == 0) {
        ANIMATION_AT(o)++;
        read_entry(o);
    } else {
        o->frame = player_animation_step(animation_list(o), ANIMATION_AT(o)).frame;
    }
    return true;
}

/*
 * @routine 01BB:67B RichterSetAnimation
 * WHAT IT DOES: Starts an animation from its first step.
 * WAITS: no.
 */
void player_animation_set(uint8_t animation)
{
    Object *o = richter();

    o->animation = animation;
    ANIMATION_AT(o) = 0;
    read_entry(o);
}

/*
 * @routine 01BB:660 RichterAnimationRunning
 * WHAT IT DOES: Steps the animation; says whether it has ended (the timer is $FF).
 * WAITS: no.
 */
bool player_animation_ended_after_tick(void)
{
    player_animation_tick();
    return ANIMATION_TIMER(richter()) == ANIMATION_STOPPED;
}

/*
 * @routine 01BB:659 RichterAnimationWait
 * WHAT IT DOES: Steps the animation. Once it has ended it says so; until then it says not, and the routine that called it
 * returns at once (the original dropped its caller's return address, so the caller's own work waited for the end).
 * WAITS: no.
 */
bool player_animation_wait(void)
{
    return player_animation_ended_after_tick();
}

/*
 * @routine 01BB:7CA RichterFaceByPad
 * WHAT IT DOES: Turns him to face the way the pad holds, left or right; with neither, as he is.
 * WAITS: no.
 */
void player_face_by_pad(void)
{
    uint8_t held = g.pad_held & PAD_HORIZONTAL;

    if (held == 0)
        return;
    richter()->facing_left = (held & PAD_RIGHT_BIT) ? 0 : 1;
}

/*
 * @routine 01BB:704 RichterCheckTurnWindow
 * WHAT IT DOES: Says whether the state in play lets him turn at the screen's middle (g.door_ready): a table by state, in the
 * first step only, and only on the side of the middle he faces away from.
 * WAITS: no.
 */
void player_check_turn_window(void)
{
    Object *o = richter();
    bool right_half = (object_px_x_in_screen(o) & 0x80) != 0;

    g.door_ready = 0;
    if (SUBSTATE(o) != 0)
        return;
    g.door_ready = player_turn_state(o->state);
    if ((o->facing_left == 0) != right_half)
        g.door_ready = 0;
}

/*
 * @routine 01BB:7DD RichterNoteItemPress
 * WHAT IT DOES: Notes that the item button was pressed this frame: the forced press is set to 4.
 * WAITS: no.
 */
void player_note_item_press(void)
{
    if (g.pad_pressed & PAD_SELECT_PLAYER)
        g.forced_press = ITEM_REQUEST;
}

/*
 * @routine 01BB:7E9 RichterCheckItemHearts
 * WHAT IT DOES: Says whether he has the hearts the item in hand costs: g.item_ready is $0F if so, else 0.
 * WAITS: no.
 */
void player_check_item_hearts(void)
{
    g.item_ready = 0;
    if (HEARTS >= player_item_cost(ITEM_IN_HAND))
        g.item_ready = ITEM_READY_VALUE;
}

/* Hearts less a cost (both numbers 0 to 99). Richter's callers pay only after their own check that the hearts are at least the cost
   (player_items.c: HEARTS >= cost before the crash's pay, HEARTS < player_item_use_cost(item) returning before use_item_pay),
   so a cost above the hearts is not reached from them; if a caller ever does reach it
   (Maria's two callers in maria_input.c are another file's) the run stops here. */
uint8_t player_hearts_subtract(uint8_t hearts, uint8_t cost)
{
    if (hearts < cost) {
        fprintf(stderr, "player_hearts_subtract: hearts %u less than the cost %u (a caller paid without its check)\n",
                (unsigned)hearts, (unsigned)cost);
        exit(1);
    }
    return (uint8_t)(hearts - cost);
}
