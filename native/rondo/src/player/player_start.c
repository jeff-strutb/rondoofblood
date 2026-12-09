/*
 * player_start.c: Richter's start, the death's leap, and the two things the stage does to the objects around him: clearing them,
 * and the read of his columns after the camera has moved him.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "player/player_internal.h"
#include "player/player_state.h"
#include "system/channels.h"
#include "system/fault.h"

enum {
    START_NEW_RUN = 0,                  /* g.stage_start: a new run: the item and the hearts too */
    START_HEALTH = 1,                   /* the health too */
    START_STAND = 2,                    /* only the stand */
    START_CLEAR = 3,                    /* the clear, and the stand after it */
    START_HEARTS = 10,                  /* the hearts a new run starts with */
    START_HEALTH_FULL = 0x5C,
    OWN_OBJECTS_FIRST = 1,
    OWN_OBJECTS_END = 16,
    OBJECT_WHIP = 3,
    WHIP_KIND = 1,                      /* the kind of the whip's object */
    LEAP_LIST = 0x60,                   /* the sound list the leap starts */
    LEAP_CHANNEL = 6,
    LEAP_SCRIPT = 0x01,
    LEAP_SCRIPT_UNLESS_HELD = 0x0B,
    LEAP_NO_SCRIPT_BIT = 0x20,          /* a hit with this bit set does not start the second script */
    LEAP_ANIMATION = 0x22,
    LEAP_KIND = 1,                      /* the kind object 0 takes in the leap */
    LEAP_UP = -0x0180,                  /* the leap's Y speed (8.8) */
    FLOOR_COLUMNS = 3,
    TILE_FLOOR_BITS = 0x81,
    PUSH_ON_FLOOR = 0x01
};

/*
 * @routine 01B9:11E RichterClearWork
 * WHAT IT DOES: Clears the player's work: his own variables (the columns, the climb, the crash, the hold, the jump and the like) and
 * the pad bytes, pushes and the rider of the raft.
 * WAITS: no.
 */
static void clear_work(void)
{
    unsigned i;

    g.pad_held = 0;
    g.pad_pressed = 0;
    g.pad_previous = 0;
    g.climb_turn_count = 0;
    g.air_turn_count = 0;
    g.player_push = 0;
    g.push_floor_depth = 0;
    g.player_push_depth = 0;
    g.push_x = 0;
    g.push_y = 0;
    g.crash_kind = 0;
    g.crash_phase = 0;
    g.crash_meeting = 0;
    g.pad_override_spare = 0;
    g.raft_rider = 0;
    for (i = 0; i < sizeof g.column_hit; i++) {
        g.column_hit[i] = 0;
        g.column_row[i] = 0;
        g.column_x[i] = 0;
    }
    g.climb_reach = 0;
    g.may_leave_top = 0;
    g.climb_land_facing = 0;
    g.attack_kind = 0;
    g.item_first_use = 0;
    g.door_ready = 0;
    g.time_slow_mode = 0;
    for (i = 0; i < sizeof g.pad_overrides; i++)
        g.pad_overrides[i] = 0;
    g.forced_press = 0;
    g.invincible_timer = 0;
    g.forced_press_b = 0;
    g.item_ready = 0;
    g.whip_struck = 0;
    g.held = 0;
    g.held_count = 0;
    g.feet_on_mark = false;
    g.slow_timer = 0;
    g.kept_raster_stage = 0;
    for (i = 0; i < sizeof g.stage_hit_report; i++)
        g.stage_hit_report[i] = 0;
    g.kind7_caught = 0;
    g.start_pose = 0;
    g.jump_kind = 0;
    g.jump_start_y = 0;
    g.dying = 0;
    g.dying_timer = 0;
    g.anchor_object = 0;
    g.keeps_last_point = 0;
    for (i = 0; i < sizeof g.pad_history; i++)
        g.pad_history[i] = 0;
}

/*
 * @routine 01B9:12D RichterClearKeepPlace
 * WHAT IT DOES: Clears object 0, the player, keeping where it is (X and Y low bytes) and which way it faces.
 * WAITS: no.
 */
static void clear_keep_place(void)
{
    Object *o = richter();
    uint8_t x = object_px_x_in_screen(o);
    uint8_t y = object_px_y_in_screen(o);
    uint8_t facing = o->facing_left;

    object_clear(PLAYER_SLOT);
    /* The reference (richter_state.c clear_keep_place) puts back OBJ_X_LO, OBJ_Y_LO and the facing after ClearObject, so the screen
       numbers and the fractions stay 0: the pixel's low byte set on the emptied place. */
    object_set_px_x_in_screen(o, x);
    object_set_px_y_in_screen(o, y);
    o->facing_left = facing;
}

/*
 * @routine 01B9:10F RichterStart
 * @routine 01B9:14A RichterStartNew
 * @routine 01B9:150 RichterStartHealth
 * @routine 01B9:154 RichterStartClear
 * @routine 01B9:167 RichterStartStand
 * WHAT IT DOES: Starts Richter as g.stage_start says. Each of the four starts goes on into the next: 0 a new run (no item,
 * $10 hearts), 1 the health ($5C), 3 the clear (his work and object cleared, kept where he is, live, hit timer 1), 2 the stand (the
 * item not yet used, standing), and each ends in the sound of the first frame. A value past 3 has no start: the table has four
 * words (PlayerStartHandlers, the disc at sector $1B9 offset $116: A14A A150 A167 A154, then 03F3 and C040, which are not
 * handlers), where the reference's C (richter_state.c RichterStart) takes anything past 2 as the clear. Here a value past 3 is a
 * fault and takes the stand alone.
 * WAITS: no.
 */
void player_start(void)
{
    Object *o = richter();
    uint8_t how = g.stage_start;

    if (how > START_CLEAR) {
        fault("player_start", "stage start", how, START_CLEAR + 1u);
        how = START_STAND;
    }
    if (how == START_NEW_RUN) {
        ITEM_IN_HAND = 0;
        HEARTS = START_HEARTS;
    }
    if (how == START_NEW_RUN || how == START_HEALTH)
        g.player_health = START_HEALTH_FULL;
    if (how != START_STAND) {
        clear_work();
        clear_keep_place();
        o->hitbox_on = 1;
        HIT_KIND(o) = 1;
        HIT_TIMER(o) = 1;
    }
    g.item_first_use = 1;
    player_stand();
    player_animation_sound();
}

/*
 * @routine 01BD:023 RichterLeapClearingOthers
 * WHAT IT DOES: The death's leap: clears every object but him, starts sound list $60 on channel 6 and script 1 (and script $0B
 * unless he is held or the hit he took had bit 5), then he leaps up and back: Y speed $FE80, X speed by facing, animation
 * $22, state 0, object kind 1.
 * WAITS: no.
 */
void player_leap_clearing_others(void)
{
    Object *o = richter();
    unsigned object;

    for (object = OWN_OBJECTS_FIRST; object < OWN_OBJECTS_END; object++)
        object_clear(object);
    list_channel_start(LEAP_CHANNEL, LIST_KIND_ONCE, LEAP_LIST);
    player_start_hit_script(LEAP_SCRIPT);
    if (g.held == 0 && !(o->hit_taken & LEAP_NO_SCRIPT_BIT))
        player_start_hit_script(LEAP_SCRIPT_UNLESS_HELD);
    o->vy = LEAP_UP;
    player_animation_set(LEAP_ANIMATION);
    o->vx = player_leap_speed(o->facing_left);
    o->state = STATE_STAND;
    o->kind = LEAP_KIND;
}

/*
 * @routine 01BE:61D RichterClearOthersKeepWhip
 * WHAT IT DOES: Clears every object but him (slots 1 to 15), leaving the whip when its kind is 1; drops the time-slowing mode
 * and the forced presses.
 * WAITS: no.
 */
void player_clear_others_keep_whip(void)
{
    unsigned object;

    for (object = OWN_OBJECTS_FIRST; object < OWN_OBJECTS_END; object++) {
        if (object == OBJECT_WHIP && g.objects[OBJECT_WHIP].kind == WHIP_KIND)
            continue;
        object_clear(object);
    }
    g.time_slow_mode = 0;
    g.forced_press = 0;
    g.forced_press_b = 0;
}

/*
 * @routine 01B9:02A RichterApplyMoveAndPush
 * WHAT IT DOES: After his move: reads the five columns under him and, if none of the first three is solid or a floor, lets a
 * push on the floor lift him by the push's depth (g.push_floor_depth), which is then cleared.
 * WAITS: no.
 */
void player_apply_move_and_push(void)
{
    unsigned column;

    player_read_columns();
    for (column = 0; column < FLOOR_COLUMNS; column++) {
        if (g.column_hit[column] & TILE_FLOOR_BITS)
            return;
    }
    if (!(g.player_push & PUSH_ON_FLOOR))
        return;
    g.column_row[0] = g.push_floor_depth;
    player_lift_by_column(0);
    g.push_floor_depth = 0;
}

/*
 * @routine 01B9:027 RichterApplyMoveAndPushGoTo (the overlay's entry at $A027, the play step's last call)
 * WHAT IT DOES: The stage flow's entry for the move after the frame: player_apply_move_and_push.
 * WAITS: no.
 */
WaitRun player_move(void)
{
    player_apply_move_and_push();
    return WAIT_DONE;
}
