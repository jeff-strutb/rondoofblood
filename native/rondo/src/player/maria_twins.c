/*
 * maria_twins.c: the small routines of Maria's overlay (01DD) that Richter has a copy of, in her own functions as the brief for
 * stage 7 asks, and the ones that are hers alone. Where the body is his with other tables or other numbers the pair is listed in
 * the hand-over note under UNIFY.
 *
 * Not converted, because nothing is left of them: MariaStepIndex (01DD:5DC) only gave the step (the substate) doubled to index a
 * table of handlers with; the callers read the substate. The three jumps of her vector table at $A006, $A021 and $A024
 * (MariaVecApplyMove, MariaVecWall, MariaVecFloor) are one-jump entries to MariaReadColumns, MariaWall and MariaFloor, which the
 * terrain area owns; the foundation's entry table calls those.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/maria_input_tables.h"
#include "player/maria_input.h"
#include "player/maria_twins.h"
#include "player/player_internal.h"
#include "system/channels.h"

enum {
    SCRIPT_SLOT_PLAYER = 7,             /* the script slot of the player's own scripts */
    SCRIPT_KIND_1 = 1,
    FLOOR_COLUMNS = 3,                  /* the columns of the floor: the first three of her five */
    TILE_FLOOR_BITS = 0x81,
    PUSH_ON_FLOOR = 0x01,
    FLOOR_MARK_FROM = 0x10,             /* the marked floor counts once she is this far down the screen */
    FLOOR_MARKS = 0x24,                 /* the column hit's bits for a marked floor */
    FLOOR_MARK_ALWAYS = 0x20,           /* the mark that counts at once; the other (bit 2) only with the look direction held */
    FALL_PULL = 0x24,                   /* her Y speed's gain a frame while she falls (his is $38) */
    FALL_LIMIT = 7,                     /* the Y speed's high byte it is held at */
    INVINCIBLE_FRAME_BITS = 0x03,       /* the tick works on every fourth frame */
    INVINCIBLE_HIT_TIMER = 0x80,        /* the hit timer value that holds hits off */
    INVINCIBLE_START = 0x80,            /* the timer at which the start sound plays */
    INVINCIBLE_ENDING = 0x10,           /* the timer at which the ending sound plays */
    INVINCIBLE_MARKS = 6,
    INVINCIBLE_FLASH = 2,               /* work_n while the potion's invincibility runs */
    INVINCIBLE_NORMAL = 1,
    SOUND_INVINCIBLE_START = 0x31,
    SOUND_INVINCIBLE_ENDING = 0x32,
    ANIMATION_TURN_A = 0x0A,            /* the animations in which her air turn is the ground's */
    ANIMATION_TURN_B = 0x14
};

/*
 * @routine 01DD:16B MariaClearWork
 * WHAT IT DOES: Clears her work: her own variables (the original's block at $3BC0 to $3BFF, her pad sequence's three bytes
 * included) and the pad bytes and pushes at the start of the zero page ($20C0 to $20D8).
 * WAITS: no.
 */
void maria_clear_work(void)
{
    unsigned i;

    g.pad_held = 0;
    g.pad_pressed = 0;
    g.pad_previous = 0;
    g.player_field_c4 = 0;
    g.player_field_c6 = 0;
    g.player_push = 0;
    g.player_field_ca = 0;
    g.player_push_depth = 0;
    g.push_x = 0;
    g.push_y = 0;
    g.crash_kind = 0;
    g.crash_phase = 0;
    g.crash_field_d2 = 0;
    g.player_field_d3 = 0;
    g.raft_rider = 0;                   /* $20D5, in the same block */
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
    g.feet_on_mark = 0;
    maria_pad_sequence_clear();
    g.slow_timer_lo = 0;
    g.slow_timer_hi = 0;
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
 * @routine 01DD:17A MariaClearKeepPlace
 * WHAT IT DOES: Clears object 0, the player, keeping where it is (X and Y low bytes) and which way it faces.
 * WAITS: no.
 */
void maria_clear_keep_place(void)
{
    Object *o = richter();
    uint8_t x = o->x_lo;
    uint8_t y = o->y_lo;
    uint8_t facing = o->facing_left;

    object_clear(PLAYER_SLOT);
    o->x_lo = x;
    o->y_lo = y;
    o->facing_left = facing;
}

/*
 * @routine 01DD:359 MariaStartHitScript
 * WHAT IT DOES: Starts a script in the player's own script slot (7).
 * WAITS: no.
 */
void maria_start_hit_script(uint8_t script)
{
    script_slot_start(SCRIPT_SLOT_PLAYER, SCRIPT_KIND_1, script);
}

/*
 * @routine 01DD:02A MariaApplyMoveAndPush
 * WHAT IT DOES: After her move, unless she may go above the map (g.may_leave_top not zero, when it does nothing): reads the
 * five columns under her and, if none of the first three is solid or a floor, lets a push on the floor lift her by the push's
 * depth (g.player_field_ca), which is then cleared. (The table entry $A027: the stage's flow takes the WaitRun.)
 * WAITS: no.
 */
WaitRun maria_apply_move_and_push(void)
{
    unsigned column;

    if (g.may_leave_top != 0)
        return WAIT_DONE;
    maria_read_columns();
    for (column = 0; column < FLOOR_COLUMNS; column++) {
        if (g.column_hit[column] & TILE_FLOOR_BITS)
            return WAIT_DONE;
    }
    if (!(g.player_push & PUSH_ON_FLOOR))
        return WAIT_DONE;
    g.column_row[0] = g.player_field_ca;
    maria_lift_by_column(0);
    g.player_field_ca = 0;
    return WAIT_DONE;
}

/*
 * @routine 01DE:226 MariaOnMarkedFloor
 * WHAT IT DOES: Says whether the floor under her is marked: once she is $10 down the screen, the first column's hit with bit 5
 * set, or with bit 2 set while the look direction (bit 4 of the pad) is held.
 * WAITS: no.
 */
bool maria_on_marked_floor(void)
{
    uint8_t marks;

    if (richter()->y_lo < FLOOR_MARK_FROM)
        return false;
    marks = g.column_hit[0] & FLOOR_MARKS;
    if (marks == 0)
        return false;
    if (marks & FLOOR_MARK_ALWAYS)
        return true;
    return (g.pad_held & PAD_DOWN_HELD) != 0;
}

/*
 * @routine 01DE:20B MariaFallGravity
 * WHAT IT DOES: Pulls her down: $24 more Y speed a frame (his is $38), held at $0700 (the low byte cleared once the high byte is
 * 7 or more, not negative).
 * WAITS: no.
 * Note: the hold at $0700 has never been traced; no script let her fall that fast.
 */
void maria_fall_gravity(void)
{
    Object *o = richter();
    unsigned speed = ((unsigned)o->vy_hi << 8 | o->vy_lo) + FALL_PULL;

    o->vy_lo = (uint8_t)speed;
    o->vy_hi = (uint8_t)(speed >> 8);
    if (!(o->vy_hi & 0x80) && o->vy_hi >= FALL_LIMIT)
        o->vy_lo = 0;
}

/*
 * @routine 01E0:266 MariaInvincibleTick
 * WHAT IT DOES: Runs the invincibility a potion gives: while its timer runs, on every fourth frame her hit timer is held at $80
 * and the timer counts down, with a sound as it starts ($80) and another as it wears off ($10), a flashing script at each of
 * six marks, and her hit timer and flash back to 1 at the end.
 * WAITS: no.
 * Note: the original asks for the second sound of what the first sound's call leaves in a register (a bank number), not of the
 * timer; that is never $10, so the second sound plays only on its own timer value here (as in Richter's).
 */
void maria_invincible_tick(void)
{
    Object *o = richter();
    unsigned mark;
    uint8_t timer = g.invincible_timer;

    if (timer == 0)
        return;
    g.slow_timer_lo = 0;
    g.slow_timer_hi = 0;
    o->work_n = INVINCIBLE_FLASH;
    if ((g.wave_counter & INVINCIBLE_FRAME_BITS) != 0)
        return;
    HIT_TIMER(o) = INVINCIBLE_HIT_TIMER;
    if (timer == INVINCIBLE_START)
        sound_play(SOUND_INVINCIBLE_START);
    else if (timer == INVINCIBLE_ENDING)
        sound_play(SOUND_INVINCIBLE_ENDING);
    timer = --g.invincible_timer;
    if (timer == 0) {
        HIT_TIMER(o) = 1;
        o->work_n = INVINCIBLE_NORMAL;
        return;
    }
    for (mark = 0; mark < INVINCIBLE_MARKS; mark++) {
        if (timer == maria_input_table8(MIT_INVINCIBLE_MARKS, mark)) {
            maria_start_hit_script(maria_input_table8(MIT_INVINCIBLE_SCRIPTS, mark));
            return;
        }
    }
}

/*
 * @routine 01DE:095 MariaPadForcesOff
 * WHAT IT DOES: Clears the two bytes that force presses onto her pad.
 * WAITS: no.
 */
void maria_pad_forces_off(void)
{
    g.forced_press = 0;
    g.forced_press_b = 0;
}

/* Her X speed for the way she faces, from a table of two words. */
static void speed_by_facing(MariaInputTable table)
{
    Object *o = richter();
    uint16_t speed = maria_input_table16(table, o->facing_left);

    o->vx_lo = (uint8_t)speed;
    o->vx_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 01DE:143 MariaTurnOnPress
 * WHAT IT DOES: A new press of the way she faces sets her walking speed; a new press of the other way turns her round first,
 * counting the turn (g.player_field_c6), and sets it. No press of either, nothing.
 * WAITS: no.
 */
void maria_turn_on_press(void)
{
    Object *o = richter();
    uint8_t toward = o->facing_left == 0 ? PAD_RIGHT_BIT : PAD_LEFT_BIT;
    uint8_t away = o->facing_left == 0 ? PAD_LEFT_BIT : PAD_RIGHT_BIT;

    if (!(g.pad_pressed & toward)) {
        if (!(g.pad_pressed & away))
            return;
        g.player_field_c6++;
        o->facing_left = o->facing_left == 0 ? 1 : 0;
    }
    speed_by_facing(MIT_WALK_SPEEDS);
}

/*
 * @routine 01DE:17F MariaAirTurn
 * WHAT IT DOES: Her turn in the air: in animations $0A and $14 as maria_turn_on_press; otherwise a new press against the way she
 * moves (left while moving right or still, right while moving left) turns her, counts the turn (g.player_field_c6) and sets her
 * air speed.
 * WAITS: no.
 * Note: everything for a speed to the left, and the return when she faces left while moving right, have never been traced.
 */
void maria_air_turn(void)
{
    Object *o = richter();

    if (ANIMATION(o) == ANIMATION_TURN_A || ANIMATION(o) == ANIMATION_TURN_B) {
        maria_turn_on_press();
        return;
    }
    if (!(o->vx_hi & 0x80)) {
        if (o->facing_left != 0 || !(g.pad_pressed & PAD_LEFT_BIT))
            return;
        o->facing_left = 1;
    } else {
        if (o->facing_left == 0 || !(g.pad_pressed & PAD_RIGHT_BIT))
            return;
        o->facing_left = 0;
    }
    g.player_field_c6++;
    speed_by_facing(MIT_AIR_SPEEDS);
}

/*
 * @routine 01E1:4E4 MariaStateDoubled
 * WHAT IT DOES: Twice the state of the object whose code is running (g.richter_object), for a table of words.
 * WAITS: no.
 */
uint8_t maria_state_doubled(void)
{
    return (uint8_t)(g.objects[g.richter_object].state << 1);
}

/*
 * @routine 01E1:28B MariaSetVelocityYFromTable
 * WHAT IT DOES: Gives the object a vertical velocity from the table of words of her objects' speeds, entry `entry`.
 * WAITS: no.
 */
void maria_set_velocity_y_from_table(unsigned slot, unsigned entry)
{
    uint16_t speed = maria_input_table16(MIT_OBJECT_SPEEDS_Y, entry);

    g.objects[slot].vy_lo = (uint8_t)speed;
    g.objects[slot].vy_hi = (uint8_t)(speed >> 8);
}

/*
 * @routine 01E1:2BC MariaSetVelocityXFromTable
 * WHAT IT DOES: Gives the object a horizontal velocity from the table of words of her objects' speeds, entry `entry`.
 * WAITS: no.
 */
void maria_set_velocity_x_from_table(unsigned slot, unsigned entry)
{
    uint16_t speed = maria_input_table16(MIT_OBJECT_SPEEDS_X, entry);

    g.objects[slot].vx_lo = (uint8_t)speed;
    g.objects[slot].vx_hi = (uint8_t)(speed >> 8);
}
