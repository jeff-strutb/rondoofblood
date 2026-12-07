/*
 * stage11_more.c: stage 11's carrier platform (kind $29), the contact block that turns (kind $3A), the leaper thrown by the kind $31
 * object (kind $32), the object it holds (kind $33), the arm it throws (kind $35), the wave object that crosses the screen (kind $38),
 * the bobbing head that bursts into six segments (kind $3C) and those segments (kind $3E). The objects' overlay at sector 1179. Written
 * from the reference's typed C (src/rondo/object: the calls_b*.c files the routine tags name, leaf_b*.c, stage0b_objects_c.c,
 * check_jump_b.c, jump_tables_b.c) and the overlay's bytes where the reference has no routine ($C937, $D805).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage11_more_tables.h"
#include "math/math.h"
#include "object/contact.h"
#include "object/stage11.h"
#include "object/stage11_more.h"
#include "player/player.h"

#define HIT_DEAD 0x80u

/* A state the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, unsigned state, unsigned limit)
{
    fprintf(stderr, "rondo: %s: state %u has no handler (the table has entries up to %u)\n", routine, state, limit);
    exit(1);
}

/* The whole part of an 8.8 value held in a uint16_t: an angle whose fraction is kept (a wave, a phase, a swing). */
static uint8_t whole_angle(uint16_t value)
{
    return (uint8_t)step_whole((int16_t)value);
}

/* ---- kind $29: the carrier platform ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t carried;                    /* place 0 (work_d): 1 while the player rides it (it is already sinking) */
    uint8_t line;                       /* place 1 (work_e): the Y low byte it rises to and holds */
    uint8_t direction;                  /* place 2 (work_f): 0 or 1, the way of its pacing */
    uint16_t count;                     /* places 3 and 4 (work_g, work_h): frames left of its leg */
    uint8_t settle;                     /* place 5 (work_i): frames it waits after the player leaves before it carries again */
    uint16_t level_x;                   /* places 6 and 7 (work_j, work_k): its X in the level when it was loaded (its pixel plus the scroll's) */
} Stage11Carrier;
OBJECT_OWN_FITS(Stage11Carrier);

#define CARRIER_START_VX (-0x00A0)
#define CARRIER_SINK_VY 0x01C0
#define CARRIER_WIDTH 0x18u
#define CARRIER_HEIGHT 0x1Du
#define CARRIER_SETTLE 0x10u
#define CARRIER_RISE_PULL 0x0030
#define CARRIER_PUSH_BITS 0x30u
#define CARRIER_SOLID 0x01u             /* a column attribute's bit: solid ground under the player */
#define LOOP_STAYS 0x01u                /* loop_flags bit 0: the object stays put */
#define FAR_RIGHT_X 0x0120              /* more than 32 dots off the screen along X: from here on to the right... */
#define FAR_LEFT_X (-0x0020)            /* ...or before here to the left */

static uint16_t scroll_pixel(void)
{
    return scroll_level_x(0);
}

/*
 * @routine 117B:1D4 RiseToLine117B
 * WHAT IT DOES: While its Y low byte is above its line (work_e) it moves along Y and its Y speed falls by $30; at the line (or above
 * it) it is put on it and stopped.
 * WAITS: no.
 */
static void rise_to_line(unsigned slot, Object *o)
{
    Stage11Carrier *c = OBJECT_OWN(Stage11Carrier, o);

    if (object_px_y_in_screen(o) > c->line) {
        object_apply_velocity_y(slot);
        o->vy = (int16_t)(o->vy - CARRIER_RISE_PULL);
        return;
    }
    /* B: the carrier rose under its speed: its Y screen and fraction are run-time state; it is put on its line within the screen. */
    object_set_px_y_in_screen(o, c->line);
    o->vy = 0;
}

/*
 * @routine 117B:14A PlaceAtLevelWhenCount117B
 * WHAT IT DOES: With its direction 0 and its count the first leg's (the table at $B112 by its start argument), it is put at its level X
 * (the X it was loaded at), less the scroll's.
 * WAITS: no.
 */
static void place_at_level_when_count(Object *o)
{
    Stage11Carrier *c = OBJECT_OWN(Stage11Carrier, o);

    if (c->direction != 0)
        return;
    if (c->count != stage11_carrier_range(o->start_arg))
        return;
    object_set_px_x(o, (uint16_t)(c->level_x - scroll_pixel()));
}

/*
 * @routine 117B:299 MoveXWithScrollBand117B
 * WHAT IT DOES: Takes from the object's X (24 bits) what its scroll band's scroll is ahead of the band's background, as a signed 16-bit
 * difference of the fraction and low byte; the band's Y fraction step is left as the scroll's Y fraction less the band's. Its Y it does
 * not move.
 * WAITS: no.
 */
static void move_x_with_scroll_band(Object *o)
{
    unsigned band = o->scroll_band & 0x7Fu;
    uint16_t across;

    if (band >= SCROLL_ENTRIES) {
        /* objects_run_with (loop.c) stops on a band of 8 or more before any kind runs, so this is the same value stopping here */
        fprintf(stderr, "rondo: move_x_with_scroll_band: scroll band %u is past the scroll's %u entries\n", band, (unsigned)SCROLL_ENTRIES);
        exit(1);
    }
    across = (uint16_t)((uint16_t)g.scroll_x[band] - (uint16_t)g.band_x[band]);
    g.band_y_frac_step[band] = (uint8_t)((uint8_t)g.scroll_y[band] - (uint8_t)g.band_y[band]);
    o->x = (o->x - (uint32_t)(int32_t)(int16_t)across) & OBJ_POS_MASK;
}

/*
 * @routine 117B:200 CarrierPlatform117B
 * WHAT IT DOES: A platform. With solid ground under the player (any of his first three columns) its settle count is cleared and it
 * lets go. Otherwise, while it is not carrying and still settling, the settle counts down and nothing else happens. Else, with the
 * player standing on it (ContactWithPlayer, $18 by $1D): the first time it stays put in the loop, sinks at $01C0, goes one pixel down
 * and settles for $10; it follows its scroll band's X, adds $30 to the player's push (and his push along X is its X speed). With no
 * contact the stay-put bit is cleared and it is no longer carrying.
 * WAITS: no.
 */
static void carrier_platform(unsigned slot, Object *o)
{
    Stage11Carrier *c = OBJECT_OWN(Stage11Carrier, o);

    if (((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) & CARRIER_SOLID) != 0) {
        c->settle = 0;
    } else {
        if (c->carried == 0 && c->settle != 0) {
            c->settle--;
            return;
        }
        if (object_contact_with_player(slot, CARRIER_WIDTH, CARRIER_HEIGHT)) {
            if (c->carried == 0) {
                o->loop_flags = (uint8_t)(o->loop_flags | LOOP_STAYS);
                o->vy = CARRIER_SINK_VY;
                /* B: its Y screen and fraction are run-time state; it sinks 1 within the screen. */
                object_add_px_y_in_screen(o, 1);
                c->carried++;
                c->settle = CARRIER_SETTLE;
            }
            move_x_with_scroll_band(o);
            g.player_push = (uint8_t)(g.player_push | CARRIER_PUSH_BITS);
            g.push_x = o->vx;
            return;
        }
    }
    o->loop_flags = (uint8_t)(o->loop_flags & ~LOOP_STAYS);
    c->carried = 0;
}

/*
 * @routine 117B:26F SpeedXTowardTarget117B
 * WHAT IT DOES: Unless its X speed is the target the table at $B1CC gives by its direction, adds the step the table at $B1D0 gives.
 * WAITS: no.
 */
static void speed_x_toward_target(Object *o)
{
    Stage11Carrier *c = OBJECT_OWN(Stage11Carrier, o);

    if ((uint16_t)o->vx == stage11_carrier_target(c->direction))
        return;
    o->vx = (int16_t)(o->vx + stage11_carrier_step(c->direction));
}

/*
 * @routine 117B:199 PaceBackAndForth117B
 * WHAT IT DOES: Moves along X and counts its leg's count down; at zero it turns (its direction flips) and takes the count the table at $B122
 * gives by its start argument.
 * WAITS: no.
 */
static void pace_back_and_forth(unsigned slot, Object *o)
{
    Stage11Carrier *c = OBJECT_OWN(Stage11Carrier, o);

    object_apply_velocity_x(slot);
    c->count--;
    if (c->count != 0)
        return;
    c->direction ^= 0x01u;
    c->count = stage11_carrier_pace(o->start_arg);
}

/*
 * @routine 117B:178 FarOffScreenX117B
 * WHAT IT DOES: True when the object is more than 32 dots off the screen along X.
 * WAITS: no.
 */
static bool far_off_screen_x(const Object *o)
{
    int16_t x = object_px_x_signed(o);

    return x >= FAR_RIGHT_X || x < FAR_LEFT_X;
}

/*
 * @routine 117B:132 RunCarrier117B
 * WHAT IT DOES: The carrier's frame: it is placed at its level when its count says, it carries the player, its X speed goes toward its
 * target and it paces; when it is far off the screen along X it takes the last two steps a second time.
 * WAITS: no.
 */
static void run_carrier(unsigned slot, Object *o)
{
    place_at_level_when_count(o);
    carrier_platform(slot, o);
    speed_x_toward_target(o);
    pace_back_and_forth(slot, o);
    if (far_off_screen_x(o)) {
        speed_x_toward_target(o);
        pace_back_and_forth(slot, o);
    }
}

/*
 * @routine 117B:0D2 LoadCarrier117B
 * WHAT IT DOES: Kind $29. It rises to its line (RiseToLine117B). In state 0: its record, its X speed -$00A0, its level X (its pixel plus the
 * scroll's), its line (its Y low byte) and the count of its first leg from the table at $B112 by its start argument. After that RunCarrier117B.
 * WAITS: no.
 */
void stage11_kind_29(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage11Carrier *c = OBJECT_OWN(Stage11Carrier, o);

    rise_to_line(slot, o);
    if (o->state != 0) {
        run_carrier(slot, o);
        return;
    }
    (void)object_load_record(slot);
    o->vx = CARRIER_START_VX;
    c->level_x = (uint16_t)(object_px_x(o) + scroll_pixel());
    c->line = object_px_y_in_screen(o);
    c->count = stage11_carrier_range(o->start_arg);
}

/* ---- kind $3A: the contact block that turns ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames it stays in state 2 */
    uint8_t side;                       /* place 1 (work_e): the player's side when it was touched: the list it plays */
} Stage11Touch;
OBJECT_OWN_FITS(Stage11Touch);

#define TOUCH_ATTR 0x83u
#define TOUCH_WIDTH 0x1Cu
#define TOUCH_HEIGHT 0x1Au
#define TOUCH_WAIT 0x05u
#define PUSH_WALLS 0xF9u                /* the player's push bits 1 and 2 (the walls) cleared */

enum TouchState { TOUCH_LOAD, TOUCH_WAITING, TOUCH_COUNT, TOUCH_LIST };

/*
 * @routine 117B:300 TouchThenTurn117B
 * WHAT IT DOES: State 1. Its colour is $83. With the player standing on it (ContactWithPlayer, $1C by $1A; the push's wall bits taken off
 * again) and his Y speed's high byte not 0, it takes his side as its list, waits 5 and enters state 2.
 * WAITS: no.
 */
static void touch_then_turn(unsigned slot, Object *o)
{
    Stage11Touch *t = OBJECT_OWN(Stage11Touch, o);
    bool touched;
    int16_t player_vy;

    o->sprite_attr = TOUCH_ATTR;
    touched = object_contact_with_player(slot, TOUCH_WIDTH, TOUCH_HEIGHT);
    g.player_push = (uint8_t)(g.player_push & PUSH_WALLS);
    player_vy = g.objects[PLAYER_SLOT].vy;
    if (!touched || (player_vy >= 0 && player_vy < 0x0100))     /* his Y speed's high byte is 0 */
        return;
    t->side = object_left_of_player(slot);
    t->wait = TOUCH_WAIT;
    o->state++;
}

/*
 * @routine 117B:330 PointCallThenCount117B
 * WHAT IT DOES: State 2. ContactWithPlayer ($1C by $1A) with the push's wall bits taken off; when its wait has counted out it enters state 3.
 * WAITS: no.
 */
static void point_call_then_count(unsigned slot, Object *o)
{
    Stage11Touch *t = OBJECT_OWN(Stage11Touch, o);

    (void)object_contact_with_player(slot, TOUCH_WIDTH, TOUCH_HEIGHT);
    g.player_push = (uint8_t)(g.player_push & PUSH_WALLS);
    if (--t->wait == 0)
        o->state++;
}

/*
 * @routine 117B:34A ListByWorkEThenState1_117B
 * WHAT IT DOES: State 3. It steps the list the table at $B364 gives by its side; when the list ends it returns to state 1.
 * WAITS: no.
 */
static void list_by_side_then_state_1(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_touch_list(OBJECT_OWN(Stage11Touch, o)->side)) == FRAME_LIST_ENDED)
        o->state = TOUCH_WAITING;
}

/*
 * @routine 117B:2E6 JumpByStateTable117B2E6 (the table at $B2F8: states 0 to 3)
 * WHAT IT DOES: Kind $3A. The handler of its state: 0 its record, 1 touch then turn, 2 count, 3 its list.
 * WAITS: no.
 */
void stage11_kind_3a(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case TOUCH_LOAD: (void)object_load_record(slot); break;
    case TOUCH_WAITING: touch_then_turn(slot, o); break;
    case TOUCH_COUNT: point_call_then_count(slot, o); break;
    case TOUCH_LIST: list_by_side_then_state_1(slot, o); break;
    default:
        /* JumpByStateTable117B2E6's table at $B2F8 on the disc (sector $1179): four words ($40D2 $B300 $B330 $B34A), then code */
        stop_unhandled("stage11_kind_3a", o->state, TOUCH_LIST);
    }
}

/* ---- kind $32: the leap ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t accel_row;                  /* place 0 (work_d): 1 when it faces left (the second row of its acceleration) */
    uint8_t leap;                       /* place 1 (work_e): the kind of leap its creator gave it (0, 1 or 2) */
    uint8_t frames;                     /* place 2 (work_f): frames it flies before it goes on */
} Stage11Leap;
OBJECT_OWN_FITS(Stage11Leap);

#define LEAP_KIND_REACH 0x02u           /* the leap whose speed is by the player's distance */
#define LEAP_FRAMES 0x38u
#define LEAP_REACH_VY_WHOLE (-5)        /* $FB: the reference stores the Y speed's high byte only */
#define LEAP_FALL_PULL 0x0020

/*
 * @routine 117E:06C SpeedByWorkEAndMove117E
 * WHAT IT DOES: The high bytes of its X and Y speeds from the pair the table at $C888 gives by its leap kind, its X speed turned round when
 * it faces left, then one move.
 * WAITS: no.
 */
static void speed_by_leap_and_move(unsigned slot, Object *o)
{
    Stage11Speed step = stage11_leap_step(OBJECT_OWN(Stage11Leap, o)->leap);

    object_set_vx_whole(o, (int8_t)(step.vx >> 8));     /* the reference stores the high bytes only: the fractions stay */
    object_set_vy_whole(o, (int8_t)(step.vy >> 8));
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity(slot);
}

/*
 * @routine 117E:005 LoadLeapByKind117E
 * WHAT IT DOES: State 0. Its record and the first step (SpeedByWorkEAndMove117E), $38 frames of flight. Leap kinds 0 and 1 take the X speed
 * word the table at $C856 gives and no Y speed; kind 2 takes the word the table at $C85C gives by the player's distance over 32 and a Y
 * speed's high byte of $FB. Facing left, its X speed is turned round and its acceleration row is 1.
 * WAITS: no.
 */
static void load_leap_by_kind(unsigned slot, Object *o)
{
    Stage11Leap *l = OBJECT_OWN(Stage11Leap, o);

    (void)object_load_record(slot);
    speed_by_leap_and_move(slot, o);
    l->frames = LEAP_FRAMES;
    if (l->leap != LEAP_KIND_REACH) {
        o->vx = stage11_leap_speed(l->leap);
        o->vy = 0;
    } else {
        unsigned reach = object_distance_x(slot).distance >> 5;

        o->vx = stage11_leap_reach(reach);
        object_set_vy_whole(o, LEAP_REACH_VY_WHOLE);
    }
    if (o->facing_left != 0) {
        object_negate_velocity_x(slot);
        l->accel_row = 1;
    }
}

/*
 * @routine 117E:08E ListFlyThenFall117E
 * WHAT IT DOES: State 1. It steps the list at $C8BE and moves; the kind 2 leap falls ($0020 added to its Y speed), the others count their
 * frames down and enter state 2 at zero.
 * WAITS: no.
 */
static void list_fly_then_fall(unsigned slot, Object *o)
{
    Stage11Leap *l = OBJECT_OWN(Stage11Leap, o);

    (void)object_play_list(slot, stage11_leap_list());
    object_apply_velocity(slot);
    if (l->leap == LEAP_KIND_REACH) {
        o->vy = (int16_t)(o->vy + LEAP_FALL_PULL);
        return;
    }
    if (--l->frames == 0)
        o->state++;
}

/*
 * @routine 117E:0CF AccelerateToSpeed117E
 * WHAT IT DOES: State 2. It steps the list at $C8BE and moves; its X speed takes the step of the row of the table at $C907 by its acceleration
 * row, and at the row's target it enters state 3.
 * WAITS: no.
 */
static void accelerate_to_speed(unsigned slot, Object *o)
{
    Stage11Accel row = stage11_leap_accel(OBJECT_OWN(Stage11Leap, o)->accel_row);

    (void)object_play_list(slot, stage11_leap_list());
    object_apply_velocity(slot);
    o->vx = (int16_t)(o->vx + row.step);
    if ((uint16_t)o->vx == row.target)
        o->state++;
}

/*
 * @routine 117E:10F ListThenMove117E_10F
 * WHAT IT DOES: State 3. It steps the list at $C8BE and moves.
 * WAITS: no.
 */
static void list_then_move(unsigned slot)
{
    (void)object_play_list(slot, stage11_leap_list());
    object_apply_velocity(slot);
}

/*
 * @routine 117E:11D JumpByStateTable117E11D (the table at $C92F: kind $33 states 0 to 3, kind $32's at $C7FD: 0 to 3)
 * WHAT IT DOES: Kind $32. The handler of its state: 0 loads and leaps by its kind, 1 flies then falls, 2 accelerates, 3 moves along its list.
 * WAITS: no.
 */
void stage11_kind_32(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: load_leap_by_kind(slot, o); break;
    case 1: list_fly_then_fall(slot, o); break;
    case 2: accelerate_to_speed(slot, o); break;
    case 3: list_then_move(slot); break;
    default:
        /* JumpByStateTable117E11D's table at $C7FD on the disc (sector $1179): four words ($C805 $C88E $C8CF $C90F), then code */
        stop_unhandled("stage11_kind_32", o->state, 3);
    }
}

/* ---- kind $33: the object the kind $31 object holds ---- */

#define HELD_RELEASE_HEALTH 0x08u       /* the holder (the next slot) lets go below this health */
#define HELD_PACE_KEEP 0xFCu            /* it takes bits 0 and 1 of the holder's pace off */
#define HELD_STAYS_OFF 0xFDu            /* and bit 1 of its own loop flags */
#define HELD_LEAP_VY_WHOLE (-2)         /* $FE: kinds $33 and $35 store the Y speed's high byte only */

/*
 * @routine 117E:11D JumpByStateTable117E11D (the table at $C92F; its state 1 is the overlay's code at $C937, which has no routine of its
 * own in the reference: its disc bytes, sector 117E offset $137, are LDA $2B19,X; STA $2B18,X; LDA $32A9,X; CMP #8; BCS to the RTS;
 * LDA $3149,X; AND #$FC; STA $3149,X; LDA $30F0,X; AND #$FD; STA $30F0,X; STZ $2B18,X; INC $27A8,X; RTS)
 * @routine 117E:189 LeapByNextFacing117E
 * @routine 117E:19D FallUnlimited117E
 * WHAT IT DOES: Kind $33. State 0: its record. State 1 (the overlay's code at $C937): it takes the colour of the object after it (its
 * holder); once that holder's health is below 8 it takes bits 0 and 1 off the holder's pace and bit 1 off its own loop flags, its colour is 0 and it
 * enters state 2. State 2: its Y speed's high byte is -2, its X speed's high byte 2 (facing right) or -2 by the facing of the object after it, and
 * it enters state 3. State 3: gravity with no limit and a move.
 * WAITS: no.
 */
void stage11_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *holder = &g.objects[slot + 1u];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:
        o->sprite_attr = holder->sprite_attr;
        if (holder->health >= HELD_RELEASE_HEALTH)
            break;
        holder->pace = (uint8_t)(holder->pace & HELD_PACE_KEEP);
        o->loop_flags = (uint8_t)(o->loop_flags & HELD_STAYS_OFF);
        o->sprite_attr = 0;
        o->state++;
        break;
    case 2:
        object_set_vy_whole(o, HELD_LEAP_VY_WHOLE);
        object_set_vx_whole(o, (int8_t)(stage11_held_speed(holder->facing_left) >> 8));
        o->state++;
        break;
    case 3:
        object_apply_gravity_unlimited(slot);
        object_apply_velocity(slot);
        break;
    default:
        /* JumpByStateTable117E11D's table at $C92F on the disc (sector $1179): four words ($40D2 $C937 $C989 $C99D), then code */
        stop_unhandled("stage11_kind_33", o->state, 3);
    }
}

/* ---- kind $35: the arm the kind $34 object throws ---- */

#define ARM_STAYS_OFF 0xFDu

/*
 * @routine 117F:7C7 JumpByStateTable117F7C7 (the table at $D7D9: states 0 to 2)
 * @routine 117F:7DF LeapByFacing117F
 * @routine 1180:00A FallUnderGravity1180
 * WHAT IT DOES: Kind $35. State 0: its record. State 1 does nothing. State 2: in its first substate its X speed is the word the table at $D806
 * gives by its facing, its Y speed's high byte -2, bit 1 of its loop flags is cleared (so that it may be cleared far off the screen) and the
 * substate goes on; after that gravity and a move.
 * WAITS: no.
 */
void stage11_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        break;
    case 1:                             /* the table's entry $D805: nothing */
        break;
    case 2:
        if (o->substate != 0) {
            object_apply_gravity(slot);
            object_apply_velocity(slot);
            break;
        }
        o->vx = stage11_arm_speed(o->facing_left);          /* the reference stores the X speed's word */
        object_set_vy_whole(o, HELD_LEAP_VY_WHOLE);
        o->loop_flags = (uint8_t)(o->loop_flags & ARM_STAYS_OFF);
        o->substate++;
        break;
    default:
        /* JumpByStateTable117F7C7's table at $D7D9 on the disc (sector $1179): three words ($40D2 $D805 $D7DF), then code */
        stop_unhandled("stage11_kind_35", o->state, 2);
    }
}

/* ---- kind $38: the object that crosses the screen on a wave ---- */

typedef OBJECT_OWN_VIEW {
    uint16_t wave;                      /* places 0 and 1 (work_d, work_e): the angle of its wave (its high byte), turned on by $0280 a frame */
    uint8_t marked;                     /* place 2 (work_f): set to 1 at the start by one in four of them (nothing reads it) */
} Stage11Wave;
OBJECT_OWN_FITS(Stage11Wave);

#define WAVE_HIGH_Y 0x00C0u             /* its Y when its start argument is not 0 */
#define WAVE_BELOW_PLAYER 0x000Cu       /* otherwise the player's Y plus this */
#define WAVE_LEFT_FROM 0x88u            /* the player's X low byte from which it starts at the left... */
#define WAVE_RIGHT_BELOW 0x78u          /* ...below which at the right, and between them by the player's facing */
#define WAVE_LEFT_X 0xFFF0u
#define WAVE_LEFT_VX 0x0110
#define WAVE_RIGHT_X 0x0110u
#define WAVE_RIGHT_VX (-0x0110)
#define WAVE_TOUCH_HIT 0x21u            /* one in four are given this hit (their touch's), the mark and the colour $8C */
#define WAVE_MARKED_ATTR 0x8Cu
#define WAVE_SPEED 0x0240u
#define WAVE_TURN 0x0280u

/*
 * @routine 117E:724 CrossScreenOnWave117E
 * WHAT IT DOES: Kind $38. State 0: its record; its Y is $C0 (start argument not 0) or the player's plus $0C; at the left it faces left at X $FFF0
 * with X speed $0110 (when the player's X low byte is $88 or more, or $78 to $87 while he faces left), else at X $0110 with X speed -$0110.
 * With the low two bits of the player's distance sum 0 (the carry in the one the compare of his X left: set at $88 or more) its touch hit is $21,
 * it is marked and its colour is $8C. After that it steps the list at $CFF2 (2 added to a new frame while it moves up), moves along X, its Y speed is
 * $0240 scaled by the cosine of its wave's angle, it moves along Y and the wave turns on by $0280.
 * WAITS: no.
 */
void stage11_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage11Wave *w = OBJECT_OWN(Stage11Wave, o);
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t player_x;

    if (o->state != 0) {
        if (object_play_list(slot, stage11_wave_list()) == FRAME_CHANGED && o->vy < 0)
            o->frame = (uint8_t)(o->frame + 2u);
        object_apply_velocity_x(slot);
        o->vy = scale_by_cosine(whole_angle(w->wave), WAVE_SPEED);
        object_apply_velocity_y(slot);
        w->wave = (uint16_t)(w->wave + WAVE_TURN);
        return;
    }
    (void)object_load_record(slot);
    if (o->start_arg != 0)
        object_set_px_y(o, WAVE_HIGH_Y);
    else
        object_set_px_y(o, (uint16_t)(object_px_y(player) + WAVE_BELOW_PLAYER));
    player_x = object_px_x_in_screen(player);
    if (player_x >= WAVE_RIGHT_BELOW && (player_x >= WAVE_LEFT_FROM || player->facing_left != 0)) {
        o->facing_left = 1;
        object_set_px_x(o, WAVE_LEFT_X);
        o->vx = WAVE_LEFT_VX;
    } else {
        object_set_px_x(o, WAVE_RIGHT_X);
        o->vx = WAVE_RIGHT_VX;
    }
    if ((object_player_distance_sum_far_from(slot, player_x >= WAVE_LEFT_FROM ? OBJECT_FAR_AWAY_CARRIED : OBJECT_FAR_AWAY) & 0x03u) == 0) {
        o->touch_hit = WAVE_TOUCH_HIT;
        w->marked = 1;
        o->sprite_attr = WAVE_MARKED_ATTR;
    }
}

/* ---- kinds $3C and $3E: the head and its six segments ---- */

/* The head's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it heads at (it starts at $F0) */
    uint8_t count;                      /* place 1 (work_e): frames before it goes once it has burst (state 4) */
    uint8_t unused_2_3[2];
    uint8_t bob;                        /* place 4 (work_h): the angle of the swell of its speed, turned on by 2 a frame */
} Stage11Head;
OBJECT_OWN_FITS(Stage11Head);

/* A segment's own state (kind $3E), which the head sets in the six slots two after it. */
typedef OBJECT_OWN_VIEW {
    uint8_t lag;                        /* place 0 (work_d): frames it waits, once the head has started homing, before it takes its frame */
    uint16_t angle;                     /* places 1 and 2 (work_e, work_f): the angle it is put out at (its high byte), 8.8 */
    uint16_t phase;                     /* places 3 and 4 (work_g, work_h): the angle of the swell of its angle's turn (its high byte), 8.8 */
    uint8_t rate;                       /* place 5 (work_i): which of the four steps of the phase it takes, counted on at each wrap of the phase */
    uint16_t radius;                    /* places 6 and 7 (work_j, work_k): how far out it is put, 8.8 (it grows to 6 pixels) */
    uint8_t leader;                     /* place 8 (work_l): the slot of the head */
    uint8_t number;                     /* place 9 (work_m): its number, 0 to 5 (number 0 is put on the object two before it, 4 pixels down; the others on the one before them) */
    uint8_t life;                       /* place 10 (work_n): frames before it bursts (0: not set) */
} Stage11Segment;
OBJECT_OWN_FITS(Stage11Segment);

enum HeadState { HEAD_LOAD, HEAD_NEAR, HEAD_SPLIT, HEAD_HOME, HEAD_GONE };

#define AIM_KIND 0x3Du                  /* the object after the head, which aims at the player */
#define SEGMENT_KIND 0x3Eu
#define PIECE_KIND 0x9Cu
#define SEGMENTS 6u
#define HEAD_HIT_BOX 0x02u
#define HEAD_WAIT 0x60u
#define NEAR_X 0x20u
#define HEAD_START_ANGLE 0xF0u
#define HEAD_HEALTH 0x03u
#define SEGMENT_FIRST_LAG 0x03u
#define SEGMENT_LAG_STEP 0x08u
#define PIECE_PACE_KEEP 0x87u
#define HOME_ABOVE (-0x20)              /* it heads for the point 32 above the player */
#define HOME_TURN 1u
#define HOME_SWELL 0x00C0u
#define HOME_SWELL_STEP 2u
#define HOME_BASE 0x0140u
#define SEGMENT_BURST_SOUND 0x10u
#define SEGMENT_DEBRIS_KIND 0x9Bu
#define SEGMENT_WAIT_STATE 3u           /* a segment starts once its head has reached this state */
#define SEGMENT_ANGLE_START 0x4000u
#define SEGMENT_SWELL 0x0400u
#define SEGMENT_RADIUS_FULL 0x06        /* its radius grows by 8 while its high byte is below this */
#define SEGMENT_RADIUS_STEP 0x0008u
#define SEGMENT_PLACE_DOWN 0x0004u      /* the first segment is put 4 pixels down from the second's place */

/*
 * @routine 117F:016 StartPiecesWhenHit117F
 * WHAT IT DOES: Once bit 7 of its hit status is set, and it is not in state 4: the next slot becomes kind $9C (state 0); the six after that
 * get their wait (work_n) from the table at $D054, no hit box, and their pace kept to bits 7, 2, 1 and 0; the head has no hit box
 * and no frame and enters state 4.
 * WAITS: no.
 */
static void start_pieces_when_hit(unsigned slot, Object *o)
{
    if ((o->hit_status & HIT_DEAD) == 0 || o->state == HEAD_GONE)
        return;
    g.objects[slot + 1u].kind = PIECE_KIND;
    g.objects[slot + 1u].state = 0;
    for (unsigned i = 0; i < SEGMENTS; i++) {
        Object *segment = &g.objects[slot + 2u + i];

        OBJECT_OWN(Stage11Segment, segment)->life = stage11_piece_wait(i);
        segment->hitbox_on = 0;
        segment->pace = (uint8_t)(segment->pace & PIECE_PACE_KEEP);
    }
    o->hitbox_on = 0;
    o->frame = 0;
    o->state = HEAD_GONE;
}

/*
 * @routine 117F:05A LoadHitBoxAndSpawn117F
 * WHAT IT DOES: State 0. Its record, a hit box of 2, a wait of $60, and a kind $3D object (which aims at the player) in the next slot, at its place.
 * WAITS: no.
 */
static void load_hit_box_and_spawn(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->hitbox_on = HEAD_HIT_BOX;
    OBJECT_OWN(Stage11Head, o)->count = HEAD_WAIT;
    object_clear(slot + 1u);
    object_start_at_place(AIM_KIND, slot, slot + 1u);
}

/*
 * @routine 117F:073 StateOnWhenNear117F
 * WHAT IT DOES: State 1. Enters state 2 once the player is within 32 pixels along X.
 * WAITS: no.
 */
static void state_on_when_near(unsigned slot, Object *o)
{
    if (object_distance_x(slot).distance < NEAR_X)
        o->state++;
}

/*
 * @routine 117F:07E StartSixSegments117F
 * WHAT IT DOES: State 2. Its animation is restarted, it enters state 3 with its angle $F0 and its health 3, and it starts six kind $3E objects
 * at its place in the six slots from two on (each emptied first): each with the head as its leader, its lag 3 and 8 more for each, and its number 0 to 5.
 * WAITS: no.
 */
static void start_six_segments(unsigned slot, Object *o)
{
    uint8_t lag = SEGMENT_FIRST_LAG;

    o->anim_step = 0;
    o->anim_timer = 0;
    o->state++;
    OBJECT_OWN(Stage11Head, o)->angle = HEAD_START_ANGLE;
    o->health = HEAD_HEALTH;
    for (unsigned number = 0; number < SEGMENTS; number++) {
        unsigned to = slot + 2u + number;
        Stage11Segment *s;

        object_clear(to);
        object_start_at_place(SEGMENT_KIND, slot, to);
        s = OBJECT_OWN(Stage11Segment, &g.objects[to]);
        s->leader = (uint8_t)slot;
        s->lag = lag;
        lag = (uint8_t)(lag + SEGMENT_LAG_STEP);
        s->number = (uint8_t)number;
    }
}

/*
 * @routine 117F:0CF HomeBobbing117F
 * WHAT IT DOES: State 3. It steps the list at $D128; its angle turns by 1 toward the angle to the point 32 above the player; its speed is $0140 plus
 * $00C0 scaled by the cosine of its bob (which turns on by 2); it moves along its angle at that speed.
 * WAITS: no.
 */
static void home_bobbing(unsigned slot, Object *o)
{
    Stage11Head *h = OBJECT_OWN(Stage11Head, o);
    const Object *player = &g.objects[PLAYER_SLOT];
    uint16_t speed;

    (void)object_play_list(slot, stage11_home_list());
    h->angle = turn_angle_toward(h->angle,
                                 angle_between_offset(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player), 0, HOME_ABOVE),
                                 HOME_TURN);
    speed = (uint16_t)(scale_by_cosine(h->bob, HOME_SWELL) + HOME_BASE);
    h->bob = (uint8_t)(h->bob + HOME_SWELL_STEP);
    object_set_velocity_from_angle(o, h->angle, speed);
    object_apply_velocity(slot);
}

/*
 * @routine 117E:7F7 CheckThenJump117E7F7 (the table at $D00C: states 0 to 4)
 * @routine 117F:131 (the overlay's code at $D131, which has no routine of its own in the reference: its disc bytes, sector 117F offset
 * $131, are DEC $3510,X; BNE to the RTS; JMP $4054 (ClearObject); RTS)
 * WHAT IT DOES: Kind $3C. Starts its pieces when it is hit (StartPiecesWhenHit117F), then the handler of its state: 0 loads and spawns, 1 waits for
 * the player to come near, 2 starts its six segments, 3 homes bobbing, 4 counts its wait down and goes at zero.
 * WAITS: no.
 */
void stage11_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];

    start_pieces_when_hit(slot, o);
    switch (o->state) {
    case HEAD_LOAD: load_hit_box_and_spawn(slot, o); break;
    case HEAD_NEAR: state_on_when_near(slot, o); break;
    case HEAD_SPLIT: start_six_segments(slot, o); break;
    case HEAD_HOME: home_bobbing(slot, o); break;
    case HEAD_GONE:
        if (--OBJECT_OWN(Stage11Head, o)->count == 0)
            object_clear(slot);
        break;
    default:
        /* CheckThenJump117E7F7's table at $D00C on the disc (sector $1179): five words ($D05A $D073 $D07E $D0CF $D131), then code */
        stop_unhandled("stage11_kind_3c", o->state, HEAD_GONE);
    }
}

/*
 * @routine 117F:20B OrbitPrevious117F
 * WHAT IT DOES: A segment but the first (number 0) is put at the place of the object before it; the first at the place of the one two before,
 * 4 pixels down. Then it moves along its angle's high byte at its radius.
 * WAITS: no.
 */
static void orbit_previous(unsigned slot, Object *o)
{
    Stage11Segment *s = OBJECT_OWN(Stage11Segment, o);

    if (s->number != 0) {
        object_copy_place(slot - 1u, slot);
    } else {
        object_copy_place(slot - 2u, slot);
        object_set_px_y(o, (uint16_t)(object_px_y(o) + SEGMENT_PLACE_DOWN));
    }
    object_set_velocity_from_angle(o, whole_angle(s->angle), s->radius);
    object_apply_velocity(slot);
}

/*
 * @routine 117F:156 WaitOnLeader117F
 * WHAT IT DOES: State 1. It keeps its leader's place; once the leader is in state 3 or more and its lag has counted out it takes the frame the table
 * at $D17A gives by its number, its angle's high byte is $40 and it enters state 2.
 * WAITS: no.
 */
static void wait_on_leader(unsigned slot, Object *o)
{
    Stage11Segment *s = OBJECT_OWN(Stage11Segment, o);

    object_copy_place(s->leader, slot);
    if (g.objects[s->leader].state < SEGMENT_WAIT_STATE)
        return;
    if (--s->lag != 0)
        return;
    o->frame = stage11_segment_frame(s->number);
    s->angle = SEGMENT_ANGLE_START;     /* its fraction is 0: the head cleared the slot (object_clear) and nothing writes the angle before this */
    o->state++;
}

/*
 * @routine 117F:180 OrbitingSkull117F
 * WHAT IT DOES: State 2. It takes its leader's colour and goes out on its orbit (OrbitPrevious117F). Its life, once set, counts down and at zero it
 * plays sound $10 and becomes kind $9B (state 0). Its radius grows by 8 while its high byte is below 6. Its angle turns on by $0400 scaled by the
 * cosine of its phase's high byte; its phase turns on by the step the table at $D203 gives by the low two bits of its rate, and at each wrap of the
 * phase its angle's high byte is $40 again (its fraction 0) and the rate counts on.
 * WAITS: no.
 */
static void orbiting_skull(unsigned slot, Object *o)
{
    Stage11Segment *s = OBJECT_OWN(Stage11Segment, o);
    uint32_t phase;

    o->sprite_attr = g.objects[s->leader].sprite_attr;
    orbit_previous(slot, o);
    if (s->life != 0 && --s->life == 0) {
        sound_play(SEGMENT_BURST_SOUND);
        o->kind = SEGMENT_DEBRIS_KIND;
        o->state = 0;
        return;
    }
    if (step_whole((int16_t)s->radius) < SEGMENT_RADIUS_FULL)
        s->radius = (uint16_t)(s->radius + SEGMENT_RADIUS_STEP);
    s->angle = (uint16_t)(s->angle + scale_by_cosine(whole_angle(s->phase), SEGMENT_SWELL));
    phase = (uint32_t)s->phase + stage11_segment_rate(s->rate);
    s->phase = (uint16_t)phase;
    if (phase > 0xFFFFu) {
        s->angle = SEGMENT_ANGLE_START;
        s->rate++;
    }
}

/*
 * @routine 117F:13A JumpByStateTable117F13A (the table at $D14C: states 0 to 2)
 * @routine 117F:152 StartFromRecord117F
 * WHAT IT DOES: Kind $3E. The handler of its state: 0 its record, 1 waits on its leader, 2 orbits.
 * WAITS: no.
 */
void stage11_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: wait_on_leader(slot, o); break;
    case 2: orbiting_skull(slot, o); break;
    default:
        /* JumpByStateTable117F13A's table at $D14C on the disc (sector $1179): three words ($D152 $D156 $D180), then code */
        stop_unhandled("stage11_kind_3e", o->state, 2);
    }
}
