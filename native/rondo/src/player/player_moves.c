/*
 * player_moves.c: Richter's changes of state and the speeds that go with them: standing, falling, taking to the air, being
 * knocked back, the hurt jump with its item reactions, going up off a ledge, taking hold of a ledge to climb, ending an item crash,
 * and the small helpers the states share (the speeds by facing, stopping, the lift, the fall's pull, the marked floor).
 *
 * His speeds are set here; his motion is made by the camera later in the frame (docs/rondo/native/FRAME.md).
 */
#include <stdint.h>

#include "audio/audio.h"
#include "player/player_internal.h"
#include "player/player_camera.h"
#include "player/player_state.h"
#include "player/player_terrain.h"
#include "system/fault.h"
#include "world/world.h"

enum {
    FACING_RIGHT = 0,
    FACING_LEFT = 1,
    ANIM_WALK = 0x00,
    ANIM_STAND = 0x01,
    ANIM_AIR_MOVING = 0x02,
    ANIM_AIR = 0x0A,
    ANIM_CROUCH = 0x0C,
    ANIM_FALL = 0x10,
    ANIM_KNOCK = 0x31,
    ANIM_HURT_AIR = 0x23,
    ANIM_CRASH_FIVE = 0x2A,
    ANIM_LEDGE_CRASH_A = 0x2B,
    ANIM_LEDGE_CRASH_B = 0x2C,
    ANIM_STOPPED = 0xFF,                /* the animation timer's value for an animation held still */
    CROUCH_STEP = 3,
    FALL_DRIFT_FRAMES = 4,              /* frames until a fall's small drift in X */
    FALL_SPEED = 0x0300,                /* the fall's first Y speed */
    JUMP_SPEED = -0x04B0,               /* a jump's Y speed: $FB50 */
    KNOCK_RISE = -0x0240,               /* a knock-back's: $FDC0 */
    LEDGE_JUMP = -0x0540,               /* up off a ledge: $FAC0 */
    LIFT_STEP = 3,
    JUMP_KIND_KNOCKED = 0x01,           /* jump_kind bit 0: a knock-back */
    JUMP_KIND_SAME_WAY = 0x80,          /* jump_kind bit 7: the jump goes the way he already faced */
    FALL_PULL = 0x38,
    FALL_LIMIT = 7,                     /* the Y speed's high byte at which the fall stops getting faster */
    LEDGE_CRASH_STEP = 5,               /* the step of a ledge's item crash */
    CRASH_TIMER_START = 0x60,
    ITEM_CRASH_FIVE = 5,
    HURT_TIMER_FOREVER = 0xFF,
    SOUND_HURT = 0x65,
    REACT_FILL_D = 0x0D, REACT_FILL_B = 0x0B, REACT_E = 0x0E, REACT_10 = 0x10, REACT_11 = 0x11, REACT_12 = 0x12,
    REACT_13 = 0x13,
    REACT_11_TIMER = 0x60,
    SLOT_FIRST = 5,                     /* the first of the slots a reaction fills */
    SLOTS_END = 16,
    CLIMB_PAST_EDGE = 8,                /* the point read past the ledge's edge */
    CLIMB_LOW_BELOW = 0x0A,             /* rows below him the low ledge is read at */
    CLIMB_HIGH_BELOW = 0x1E,            /* and the high ledge */
    CLIMB_LOW_NEAR = 7,
    CLIMB_EDGE_BIT = 0x04,
    CLIMB_STEP = 2,
    CRASH_FIRST_STATE = 5,              /* the first of the climb states an item crash can end in */
    FLOOR_MARK_FROM = 0x10,             /* the marked floor counts once he is this far down the screen */
    FLOOR_MARKS = 0x24,                 /* column-hit bits that mark a floor: $20 always, 4 while down is held */
    FLOOR_MARK_ALWAYS = 0x20
};

/* ---- stops, speeds, the pad's overrides ---- */

/*
 * @routine 01B9:4C0 RichterStopMoving
 * WHAT IT DOES: Stops him along Y and X.
 * WAITS: no.
 */
void player_stop_moving(void)
{
    Object *o = richter();

    o->vy = 0;
    player_stop_x();
}

/*
 * @routine 01B9:542 RichterPadOverridesOff
 * WHAT IT DOES: Clears the forced presses and the byte cleared with them (the pad's overrides are the frame's own, cleared
 * each frame).
 * WAITS: no.
 */
void player_pad_overrides_off(void)
{
    g.forced_press = 0;
    g.forced_press_b = 0;
    g.pad_override_spare = 0;
}

/* The X speed from a table of two speeds by his facing. */
static void speed_by_facing(int16_t (*speed)(unsigned facing))
{
    Object *o = richter();

    o->vx = speed(o->facing_left);
}

/*
 * @routine 01B9:46C RichterSpeedWalk
 * WHAT IT DOES: Sets the X speed to walking, by facing.
 * WAITS: no.
 */
void player_speed_walk(void)
{
    speed_by_facing(player_walk_speed);
}

/*
 * @routine 01B9:47E RichterSpeedJump
 * WHAT IT DOES: Sets the X speed for a jump, by facing.
 * WAITS: no.
 */
void player_speed_jump(void)
{
    speed_by_facing(player_jump_speed_x);
}

/*
 * @routine 01B9:494 RichterSpeedBackstep
 * WHAT IT DOES: Sets the X speed for walking backward, by facing.
 * WAITS: no.
 */
void player_speed_backstep(void)
{
    speed_by_facing(player_backstep_speed);
}

/*
 * @routine 01B9:71C RichterLiftThree
 * WHAT IT DOES: Lifts him three pixels, stopping at the top of the map (past it his Y is zero).
 * WAITS: no.
 */
void player_lift_three(void)
{
    Object *o = richter();
    uint16_t y = (uint16_t)(object_px_y(o) - LIFT_STEP);

    object_set_px_y(o, y >= 0xFF00u && !world_goes_on_above() ? 0 : y);     /* past the top (a high byte of $FF) it stops at 0 */
}

/*
 * @routine 01B9:70C RichterJumpSpeed
 * WHAT IT DOES: Sets a jump's Y speed ($FB50), stopped along X, the jump's kind cleared, and lifts him three pixels off the floor.
 * WAITS: no.
 */
void player_jump_speed(void)
{
    Object *o = richter();

    g.jump_kind = 0;
    player_stop_moving();
    o->vy = JUMP_SPEED;
    player_lift_three();
}

/*
 * @routine 01BA:3CB RichterFallGravity
 * WHAT IT DOES: Pulls him down while he falls: $38 more Y speed a frame, held at $0700 (the low byte cleared once the high
 * byte is 7 or more, not negative).
 * WAITS: no.
 */
void player_fall_gravity(void)
{
    Object *o = richter();

    object_pull_down(o, FALL_PULL, FALL_LIMIT);
}

/*
 * @routine 01BA:389 RichterOnMarkedFloor
 * WHAT IT DOES: Says whether the floor under him is marked: once he is $10 down the screen, the first column's hit with bit 5
 * set, or with bit 2 set while the look direction (bit 4 of the pad) is held.
 * WAITS: no.
 */
bool player_on_marked_floor(void)
{
    uint8_t marks;

    if (object_px_y_in_screen(richter()) < FLOOR_MARK_FROM)
        return false;
    marks = g.column_hit[0] & FLOOR_MARKS;
    if (marks == 0)
        return false;
    if (marks & FLOOR_MARK_ALWAYS)
        return true;
    return (g.pad_held & PAD_DOWN_HELD) != 0;
}

/*
 * @routine 01BA:62F RichterMoveStopped
 * WHAT IT DOES: Moves him along X (the low byte only) by `move`, stops his animation and sets the state's step back to 0.
 * Gives his facing.
 * WAITS: no.
 */
uint8_t player_move_stopped(int8_t move)
{
    Object *o = richter();

    object_add_px_x_in_screen(o, move);   /* RichterMoveStopped: A added to OBJ_X_LO alone, the byte wrapping */
    ANIMATION_TIMER(o) = ANIM_STOPPED;
    SUBSTATE(o) = 0;
    return o->facing_left;
}

/* ---- standing, falling, the air ---- */

/*
 * @routine 01B9:7AC RichterStand
 * WHAT IT DOES: Stands him: may go above the map and the attack's kind cleared, state 0, step 0, animation 1, no speed.
 * WAITS: no.
 */
void player_stand(void)
{
    g.may_leave_top = 0;
    g.attack_kind = 0;
    player_set_state(STATE_STAND, 0);
    player_animation_set(ANIM_STAND);
    player_stop_moving();
}

/*
 * @routine 01B9:4AE RichterCrouch
 * WHAT IT DOES: Crouches: overrides off, state 2, step 3, animation $0C, all speed gone.
 * WAITS: no.
 */
void player_crouch(void)
{
    player_pad_overrides_off();
    player_set_state(STATE_CROUCH, CROUCH_STEP);
    player_animation_set(ANIM_CROUCH);
    player_stop_moving();
}

/*
 * @routine 01B9:521 RichterToFall
 * WHAT IT DOES: Starts falling: state 4, animation $10, Y speed 3 (high byte), the drift's delay 4 frames, no X speed, overrides off.
 * WAITS: no.
 */
void player_to_fall(void)
{
    Object *o = richter();

    player_set_state(STATE_FALL, 0);
    player_animation_set(ANIM_FALL);
    o->vy = FALL_SPEED;
    FALL_DRIFT_DELAY(o) = FALL_DRIFT_FRAMES;
    player_stop_x();
    player_pad_overrides_off();
}

/*
 * @routine 01B9:6C5 RichterToAir
 * WHAT IT DOES: Takes to the air: state 3, the jump's speed; with right or left held a moving jump (animation 2, the speed by
 * the way the pad holds, his facing kept as it was), and when that is the way he already faced it marks the jump's kind with
 * bit 7; otherwise (and for a jump against the way he faced) animation $0A.
 * WAITS: no.
 */
void player_to_air(void)
{
    Object *o = richter();
    uint8_t way, facing;
    bool same_way;

    g.may_leave_top = 0;
    g.forced_press_b = 0;
    g.air_turn_count = 0;
    player_set_state(STATE_AIR, 0);
    player_jump_speed();
    if (g.pad_held & PAD_RIGHT_BIT) {
        way = FACING_RIGHT;
    } else if (g.pad_held & PAD_LEFT_BIT) {
        way = FACING_LEFT;
    } else {
        player_animation_set(ANIM_AIR);
        return;
    }
    facing = o->facing_left;
    o->facing_left = way;
    player_animation_set(ANIM_AIR_MOVING);
    player_speed_jump();
    same_way = facing == o->facing_left;
    o->facing_left = facing;
    if (same_way) {
        g.jump_kind = JUMP_KIND_SAME_WAY;
        return;
    }
    player_animation_set(ANIM_AIR);
}

/*
 * @routine 01B9:683 RichterKnockBack
 * WHAT IT DOES: Knocked into the air: state 3, step 0, animation $31, the knock's X speed by facing and Y speed $FDC0, and the jump's
 * kind marked with bit 0.
 * WAITS: no.
 */
void player_knock_back(void)
{
    Object *o = richter();

    g.may_leave_top = 0;
    g.forced_press_b = 0;
    g.air_turn_count = 0;
    player_jump_speed();
    player_set_state(STATE_AIR, 0);
    player_animation_set(ANIM_KNOCK);
    speed_by_facing(player_knock_speed);
    o->vy = KNOCK_RISE;
    g.jump_kind |= JUMP_KIND_KNOCKED;
}

/* ---- the hurt jump and its reactions ---- */

/* The slots from 5 filled with one kind of object. */
static void react_fill_slots(uint8_t kind)
{
    unsigned slot;

    for (slot = SLOT_FIRST; slot < SLOTS_END; slot++)
        g.objects[slot].kind = kind;
}

/*
 * @routine 01B9:633 RichterReactFillD
 * @routine 01B9:640 RichterReactFillB
 * @routine 01B9:661 RichterReactE
 * @routine 01B9:67B RichterReact12
 * @routine 01B9:677 RichterReact10
 * @routine 01B9:667 RichterReact11
 * @routine 01B9:67F RichterReact13
 * WHAT IT DOES: What a hurt jump starts, by the item in hand: item 0 fills the slots from 5 with object $0D; items 1 and 2 with
 * $0B; item 3 puts object $12 in slot 5; item 4 $0E; item 6 $10; item 7 puts $11 in slot 5, sets him hit-testable and his hit
 * timer to $60; item 5 the crash; item 8 $13; an item past 8 is a fault and starts nothing.
 * WAITS: no.
 */
static void hurt_air_reaction(uint8_t item)
{
    Object *o = richter();

    switch (item) {
    case 0:
        react_fill_slots(REACT_FILL_D);
        break;
    case 1:
    case 2:
        react_fill_slots(REACT_FILL_B);
        break;
    case 3:
        g.objects[SLOT_FIRST].kind = REACT_12;
        break;
    case 4:
        g.objects[SLOT_FIRST].kind = REACT_E;
        break;
    case ITEM_CRASH_FIVE:
        player_item_crash_five();   /* the table's entry for item 5 (A644, RichterItemCrashFive); the call above returns first */
        break;
    case 6:
        g.objects[SLOT_FIRST].kind = REACT_10;
        break;
    case 7:
        g.objects[SLOT_FIRST].kind = REACT_11;
        o->hitbox_on = 1;
        HIT_TIMER(o) = REACT_11_TIMER;
        break;
    case 8:
        g.objects[SLOT_FIRST].kind = REACT_13;
        break;
    default:
        /* HitReactionHandlers (0xA621, sector $1B9 off $621) has nine words, items 0 to 8: A633 A640 A640 A67B A661 A644 A677 A667
         * A67F; the words after them (0DA9 05A0) are not code. */
        fault("hurt_air_reaction", "item in hand", item, 9);
        break;
    }
}

/*
 * @routine 01B9:644 RichterItemCrashFive
 * WHAT IT DOES: Item 5's crash, from a hurt jump: no speed, animation $2A, the hurt sound, state 0, step 2, the crash's timer $60.
 * WAITS: no.
 */
void player_item_crash_five(void)
{
    player_stop_moving();
    player_animation_set(ANIM_CRASH_FIVE);
    sound_play(SOUND_HURT);
    player_set_state(STATE_STAND, 2);
    CRASH_TIMER(richter()) = CRASH_TIMER_START;
}

/*
 * @routine 01B9:5F2 RichterToHurtAir
 * WHAT IT DOES: The hurt jump: overrides off; item 5 goes to its crash; otherwise state 3, step 2, the jump's speeds, hit timer
 * $FF, not hit-testable, animation $23, the hurt sound, and the reaction of the item in hand.
 * WAITS: no.
 */
void player_to_hurt_air(void)
{
    Object *o = richter();

    player_pad_overrides_off();
    if (ITEM_IN_HAND == ITEM_CRASH_FIVE) {
        player_item_crash_five();
        return;
    }
    player_set_state(STATE_AIR, 2);
    player_jump_speed();
    HIT_TIMER(o) = HURT_TIMER_FOREVER;
    o->hitbox_on = 0;
    player_animation_set(ANIM_HURT_AIR);
    sound_play(SOUND_HURT);
    hurt_air_reaction(ITEM_IN_HAND);
}

/* ---- off a ledge ---- */

/* Moves him along X (the low byte) by the table's entry for his facing; he may no longer go above the map. */
static void nudge_by_facing(int8_t (*nudge)(unsigned facing))
{
    Object *o = richter();

    object_add_px_x_in_screen(o, nudge(o->facing_left));   /* RichterNudgeA/B: the entry added to OBJ_X_LO alone, the byte wrapping */
    g.may_leave_top = 0;
}

/*
 * @routine 01B9:5AB RichterNudgeA
 * WHAT IT DOES: Moves him off a ledge by the first table, by facing, and clears may_leave_top.
 * WAITS: no.
 */
void player_nudge_a(void)
{
    nudge_by_facing(player_ledge_nudge);
}

/*
 * @routine 01B9:5BC RichterNudgeB
 * WHAT IT DOES: As RichterNudgeA by the second table.
 * WAITS: no.
 */
void player_nudge_b(void)
{
    nudge_by_facing(player_ledge_nudge_b);
}

/* After a nudge off the ledge: into the air, rising at $FAC0. */
static void jump_off_ledge(void)
{
    Object *o = richter();

    player_to_air();
    o->vy = LEDGE_JUMP;
}

/*
 * The whip's reach up a ledge, with the table of nudges for the side: without up held, off the ledge and up into the air at
 * $FAC0; with up held at a ladder, onto it and falling into its grip; with up held and no ladder, nothing.
 */
static void up_whip(bool second)
{
    player_clear_pad_overrides();
    g.forced_press_b = 0;
    g.air_turn_count = 0;
    if (!(g.pad_held & PAD_UP_HELD)) {
        if (second)
            player_nudge_b();
        else
            player_nudge_a();
        jump_off_ledge();
        return;
    }
    if (!player_ladder_check())
        return;
    nudge_by_facing(second ? player_ledge_nudge_b : player_ledge_nudge);
    player_to_fall();
}

/*
 * @routine 01B9:580 RichterUpWhipLeft
 * WHAT IT DOES: Off a ledge by the first table of nudges: without up held, up into the air at $FAC0; with up held at a ladder,
 * onto it, falling.
 * WAITS: no.
 */
void player_up_whip_left(void)
{
    up_whip(false);
}

/*
 * @routine 01B9:5C8 RichterUpWhipRight
 * WHAT IT DOES: As RichterUpWhipLeft by the second table of nudges.
 * WAITS: no.
 */
void player_up_whip_right(void)
{
    up_whip(true);
}

/* The crash of item 5 on a ledge: its animation, no speed, step 5 and the crash's timer; state kept. */
static void ledge_crash(uint8_t animation)
{
    player_animation_set(animation);
    player_stop_moving();
    SUBSTATE(richter()) = LEDGE_CRASH_STEP;
    CRASH_TIMER(richter()) = CRASH_TIMER_START;
}

/*
 * @routine 01B9:54B RichterLedgeHurtA
 * WHAT IT DOES: A hurt jump off a ledge the first way: overrides off; item 5 crashes there (animation $2B, step 5, timer $60);
 * otherwise the first nudge off the ledge and the hurt jump.
 * WAITS: no.
 */
void player_ledge_hurt_a(void)
{
    player_pad_overrides_off();
    if (ITEM_IN_HAND == ITEM_CRASH_FIVE) {
        ledge_crash(ANIM_LEDGE_CRASH_A);
        return;
    }
    player_nudge_a();
    player_to_hurt_air();
}

/*
 * @routine 01B9:55A RichterLedgeHurtB
 * WHAT IT DOES: A hurt jump off a ledge the second way: as RichterLedgeHurtA with the second nudge and animation $2C.
 * WAITS: no.
 */
void player_ledge_hurt_b(void)
{
    player_pad_overrides_off();
    if (ITEM_IN_HAND == ITEM_CRASH_FIVE) {
        ledge_crash(ANIM_LEDGE_CRASH_B);
        return;
    }
    player_nudge_b();
    player_to_hurt_air();
}

/* ---- the climb ---- */

/*
 * @routine 01B9:7C4 RichterClimbStart
 * WHAT IT DOES: Takes hold of the ledge the ledge check found, to climb it: the low ledge or the high one, each in one of two holds by
 * whether the point past the ledge's edge reads bit 2: states 5 (edge) and 6 low, 7 and 8 high. g.climb_reach is how far he has
 * to go across to the edge. The point past the edge is the column's offset plus his X plus 8, read $0A (low) or $1E (high) rows
 * below him; the reach is the column's offset less the ledge's pixel (low: the pixel across its tile the check found; high: the
 * column's own), less 8 (low edge) or 1 (high edge), or plus 15 (low) or 8 (high) when the ledge is open. He starts the walk
 * animation unless he was walking, stops, and the state's step is 2.
 * WAITS: no.
 */
void player_climb_start(const Ledge *ledge)
{
    Object *o = richter();
    int8_t offset = player_column_offset(ledge->column);
    /* The reach is the original's byte arithmetic (richter_state.c RichterClimbStart: add_bytes / sub_bytes on OBJ_X_LO, the column's
     * offset and its X; PlayerClimbReach is the byte they leave). The wrap is reachable (his X's low byte near the end of a screen
     * plus the offset) and is the game's behaviour, so each step is a signed byte (int8_t) that wraps as the original's byte does. */
    uint8_t ahead = (uint8_t)(offset + object_px_x_in_screen(o) + CLIMB_PAST_EDGE);
    int8_t across, reach;
    uint8_t state;
    bool past;

    player_pad_overrides_off();
    g.climb_turn_count = 0;
    g.may_leave_top = 1;
    if (ledge->kind == LEDGE_LOW) {
        past = (player_read_below(ahead, CLIMB_LOW_BELOW).answer & CLIMB_EDGE_BIT) != 0;
        across = (int8_t)(offset - ledge->edge_x);
        if (past) {
            reach = (int8_t)(across - CLIMB_PAST_EDGE);
            state = STATE_CLIMB_LOW_EDGE;
        } else {
            reach = (int8_t)(across + CLIMB_LOW_NEAR + CLIMB_PAST_EDGE);
            state = STATE_CLIMB_LOW_OPEN;
        }
    } else {
        past = (player_read_below(ahead, CLIMB_HIGH_BELOW).answer & CLIMB_EDGE_BIT) != 0;
        across = (int8_t)(offset - g.column_x[ledge->column]);
        if (past) {
            reach = (int8_t)(across - 1);
            state = STATE_CLIMB_HIGH_EDGE;
        } else {
            reach = (int8_t)(across + CLIMB_PAST_EDGE);
            state = STATE_CLIMB_HIGH_OPEN;
        }
    }
    g.climb_reach = reach;
    if (o->state != STATE_WALK)
        player_animation_set(ANIM_WALK);
    player_set_state(state, CLIMB_STEP);
    player_stop_moving();
}

/*
 * @routine 01BB:180 RichterEndItemCrash
 * WHAT IT DOES: Ends an item crash on the climb: no attack, the crash's last frame shown and its animation held and stopped
 * (two climb states share each entry of the tables: by state less 5, halved), the step back to 0.
 * WAITS: no.
 */
void player_end_item_crash(void)
{
    Object *o = richter();
    /* richter_state.c RichterEndItemCrash: Y = (state less 5) >> 1 as a byte; the readers end the run for an entry past the two. */
    unsigned index = (uint8_t)(o->state - CRASH_FIRST_STATE) >> 1;

    g.attack_kind = 0;
    o->frame = player_crash_end_frame(index);
    o->animation = player_crash_end_animation(index);
    ANIMATION_TIMER(o) = ANIM_STOPPED;
    SUBSTATE(o) = 0;
}

/*
 * @routine 01BA:73A RichterCrashFrame
 * WHAT IT DOES: Gives the frame an item crash on the climb shows: by which pair of crash states he is in (states 5 and 6, 7 and
 * 8) and by the attack's kind.
 * WAITS: no.
 */
uint8_t player_crash_frame(void)
{
    /* richter_state.c RichterCrashFrame: the pair of states is ((state less 5) & $FE) << 1 as a byte, then the attack's kind is added;
     * the reader faults on an entry past the eight and reads the first. */
    uint8_t pair = (uint8_t)(((uint8_t)(richter()->state - CRASH_FIRST_STATE) & 0xFE) << 1);

    return player_crash_frame_at((uint8_t)(pair + g.attack_kind));
}
