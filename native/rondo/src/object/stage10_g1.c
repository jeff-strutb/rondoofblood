/*
 * stage10_g1.c: stage 10's kinds $23 (the walker that scatters), $24 (the box beside it), $25 (the pieces it throws), $27 (the timer
 * that starts the chasers), $28 (the chaser), $2C (the big walker), $2D (the fish its halves become) and $2E (the fish's spit), in the
 * objects' overlay at sector 1019. Written from the reference C (src/rondo: checked_jump_b.c, hit_checks_b.c, calls_b6.c, calls_b2.c,
 * calls_b11.c, calls_b14.c, calls_b9.c, calls_b20.c, calls_b39.c, enemies_l8_st26.c, leaf_b.c, leaf_b3.c, calls_b5.c, calls_b21.c,
 * calls_b41.c, calls_b35.c, calls_b37.c, calls_b38.c, calls_b12.c, jump_tables_b.c, stage0a_objects_c.c). Kind $2C is the same
 * creature as stage 2's kind $4E (object/stage2_a_big.c), here with this overlay's tables.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage10_g1_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage10_g1.h"
#include "player/player.h"
#include "system/pad.h"
#include "system/progress.h"

#define HIT_DEAD 0x80u                  /* hit_status bit 7: it was hit */
#define FIRST_FREE 0x30u                /* the free slots the pieces go in: $30 to $3F */
#define END_FREE 0x40u
#define LAND_HEIGHT 0x04u               /* the probe height of every landing here */

/* A state or substate the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The player's place along the level: the object's screen and low byte plus the scroll's (the original's X low and screen of slot 0
   plus the scroll's low and screen). */
static uint16_t player_level_x(void)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    return (uint16_t)(object_px_x(player) + scroll_level_x(0));
}

/* ---- kind $23: the walker that scatters ---- */

/* Kind $25's own state, which kind $23 sets as it starts the piece. */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0[1];
    uint8_t frame_base;                 /* place 1 (work_e): added to its start argument for its frame */
} G1Piece;
OBJECT_OWN_FITS(G1Piece);
OBJECT_OWN_PLACE(G1Piece, frame_base, 1);

typedef OBJECT_OWN_VIEW {
    uint8_t unused_0[1];
    uint8_t side;                       /* place 1 (work_e): 0 or 1, the walk's direction (the speed table's index) */
    uint8_t unused_2;
    uint8_t wait;                       /* frames to wait before the next state */
    uint8_t unused_5[3];
    uint8_t steps;                      /* place 8 (work_l): steps left before it turns */
} G1Scatterer;
OBJECT_OWN_FITS(G1Scatterer);
OBJECT_OWN_PLACE(G1Scatterer, side, 1);
OBJECT_OWN_PLACE(G1Scatterer, wait, 3);
OBJECT_OWN_PLACE(G1Scatterer, steps, 7);

#define BOX_KIND 0x24
#define PIECE_KIND 0x25
#define PIECE_COUNT 8u
#define PIECE_FRAME_BASE 0x17           /* the pieces' frames start here, by their start argument */
#define NEAR_PLAYER 0x60u
#define SCATTERER_WAIT 0x30
#define SCATTERER_RESTART_WAIT 0x68
#define STATE_WAKE 1
#define STATE_WALK 2
#define STATE_WAITING 3
#define STATE_SCATTER 4

/*
 * @routine 101B:09C LoadAndStart24_101B
 * WHAT IT DOES: State 0. Its record, facing left, half its start argument as its steps before it turns, a kind $24 in the next slot
 * (cleared first) at its place, and a wait of $30.
 * WAITS: no.
 */
static void scatterer_load(unsigned slot, Object *o)
{
    G1Scatterer *s = OBJECT_OWN(G1Scatterer, o);

    (void)object_load_record(slot);
    o->facing_left = 0x01;
    s->steps = (uint8_t)(o->start_arg >> 1);
    object_clear(slot + 1u);
    object_start_at_place(BOX_KIND, slot, slot + 1u);
    s->wait = SCATTERER_WAIT;
}

/*
 * @routine 101B:0BC HitBoxWhenNear101B
 * WHAT IT DOES: State 1. Within $60 of the player along X it is hit-tested ($02) and goes on one state.
 * WAITS: no.
 */
static void scatterer_wake(unsigned slot, Object *o)
{
    if (object_distance_x(slot).distance >= NEAR_PLAYER)
        return;
    o->hitbox_on = 0x02;
    o->state++;
}

/*
 * @routine 101B:0CC WalkAndTurnEvery101B
 * @routine 101B:107 WaitThenState3_101B
 * WHAT IT DOES: State 2. On each new frame of its walking list its X speed's high byte is the table's for its direction and it moves
 * along X; after as many steps as its start argument (half of it the first time) it turns round. Each frame its wait counts down; at
 * zero its animation restarts, the wait is $68 and it goes to state 3.
 * WAITS: no.
 */
static void scatterer_walk(unsigned slot, Object *o)
{
    G1Scatterer *s = OBJECT_OWN(G1Scatterer, o);

    if (object_play_list(slot, stage10_g1_walk_list()) == FRAME_CHANGED) {
        o->vx = stage10_g1_walk_speed(s->side);      /* only this sets the scatterer's X speed, in a slot started emptied: its fraction is 0 */
        object_apply_velocity_x(slot);
        if (--s->steps == 0) {
            s->steps = o->start_arg;
            s->side ^= 0x01;
        }
    }
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    restart_animation(o);
    s->wait = SCATTERER_RESTART_WAIT;
    o->state = STATE_WAITING;
    o->substate = 0;
}

/*
 * @routine 101B:124 ListThenStateTwo101B
 * WHAT IT DOES: State 3. Steps its waiting list; at the list's end it goes back to state 2.
 * WAITS: no.
 */
static void scatterer_wait(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage10_g1_wait_list()) != FRAME_LIST_ENDED)
        return;
    o->state = STATE_WALK;
    o->substate = 0;
}

/*
 * @routine 101B:17B ScatterEightThenClearPair101B
 * WHAT IT DOES: State 4. Starts eight kind $25 pieces in the first free slots from $30 (stopping when there is none), each with this
 * one's facing, $17 as its frame base and its number 0 to 7 as its start argument; then clears this slot and the next one.
 * WAITS: no.
 */
static void scatterer_scatter(unsigned slot, Object *o)
{
    for (unsigned number = 0; number < PIECE_COUNT; number++) {
        int to = object_find_free(FIRST_FREE, END_FREE);
        Object *piece;

        if (to < 0)
            break;
        object_start_at_place(PIECE_KIND, slot, (unsigned)to);
        piece = &g.objects[to];
        piece->facing_left = o->facing_left;
        OBJECT_OWN(G1Piece, piece)->frame_base = PIECE_FRAME_BASE;
        piece->start_arg = (uint8_t)number;
    }
    object_clear(slot);
    object_clear(slot + 1u);
}

/*
 * @routine 101B:066 CheckedJump101B066
 * @routine 101B:088 HitToState4_101B
 * WHAT IT DOES: Kind $23. It counts its frames; hit, before state 4, it goes to state 4 (its substate stays). Then the handler of its
 * state: 0 loads, 1 wakes, 2 walks, 3 waits, 4 scatters.
 * WAITS: no.
 */
void stage10_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) != 0 && o->state < STATE_SCATTER)
        o->state = STATE_SCATTER;
    switch (o->state) {
    case 0: scatterer_load(slot, o); break;
    case STATE_WAKE: scatterer_wake(slot, o); break;
    case STATE_WALK: scatterer_walk(slot, o); break;
    case STATE_WAITING: scatterer_wait(slot, o); break;
    case STATE_SCATTER: scatterer_scatter(slot, o); break;
    default:
        /* the dispatcher's table (CheckedJump101B066, at $B07E on the disc) has five entries, states 0 to 4; the word after is $A0BD, code
           outside this kind's handlers */
        stop_unhandled("stage10_kind_23", "state", o->state, STATE_SCATTER);
    }
}

/* ---- kind $24: the box beside the previous slot ---- */

#define BOX_FIRST_FRAME 0x06u           /* the previous slot's frames $06 to $15 give the box */
#define BOX_END_FRAME 0x16u
#define BOX_HALF 0x0C

/*
 * @routine 101B:1A8 BoxBesidePrevious101B
 * WHAT IT DOES: Kind $24. State 0 loads its record. Later it is in the previous slot's place, facing and showing the frame the previous
 * slot does; while that frame is $06 to $15 its box (centre by the frame, half sides $0C), else no box (half sides 0).
 * WAITS: no.
 */
void stage10_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *before = &g.objects[slot - 1u];

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    object_copy_place(slot - 1u, slot);
    o->facing_left = before->facing_left;
    if (before->frame >= BOX_FIRST_FRAME && before->frame < BOX_END_FRAME) {
        Stage10G1BoxOffset centre = stage10_g1_box_offset((unsigned)(before->frame - BOX_FIRST_FRAME));

        o->hitbox_dx = centre.dx;
        o->hitbox_dy = centre.dy;
        o->hitbox_half_w = BOX_HALF;
        o->hitbox_half_h = BOX_HALF;
        return;
    }
    o->hitbox_half_w = 0;
    o->hitbox_half_h = 0;
}

/* ---- kind $25: the pieces thrown ---- */

#define DEBRIS_KIND 0x9B
#define PIECE_FALL 0x26                 /* added to its Y speed each frame (8.8) */
#define BEAT_MASK 0x07u

/*
 * @routine 101B:208 LoadByArgSpeeds101B
 * @routine 101B:269 BeatFallMove101B
 * @routine 101B:281 StartKind9BOnBeat101B
 * WHAT IT DOES: Kind $25. State 0: its record, the flash bit ($10) in its attribute, its start argument plus its frame base as its
 * frame, its speeds from the table by the start argument, X negated when it faces left. Later: when bits 1 to 3 of the wave counter
 * are its start argument, a kind $9B in the first free slot from $30 at its place; $0026 added to its Y speed; it moves.
 * WAITS: no.
 */
void stage10_kind_25(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        Stage10G1Speeds speeds;

        (void)object_load_record(slot);
        o->sprite_attr |= 0x10;
        o->frame = (uint8_t)(o->start_arg + OBJECT_OWN(G1Piece, o)->frame_base);
        speeds = stage10_g1_beat_speeds(o->start_arg);
        o->vx = speeds.vx;
        o->vy = speeds.vy;
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (((g.wave_counter >> 1) & BEAT_MASK) == o->start_arg) {
        int to = object_find_free(FIRST_FREE, END_FREE);

        if (to >= 0)
            object_start_at_place(DEBRIS_KIND, slot, (unsigned)to);
    }
    o->vy = (int16_t)(o->vy + PIECE_FALL);
    object_apply_velocity(slot);
}

/* ---- kind $27: the timer that starts the chasers ---- */

typedef OBJECT_OWN_VIEW {
    uint16_t timer;                     /* places 0 and 1 (work_d high, work_e low): frames to wait before the next chaser */
} G1Timer;
OBJECT_OWN_FITS(G1Timer);

#define CHASER_KIND 0x28
#define CHASER_FIRST_SLOT 0x18u         /* a chaser goes in the first empty of slots $18 to $1B */
#define CHASER_END_SLOT 0x1Cu
#define CHASER_WAIT 0x0120u
#define CHASE_FROM_X 0x0400u            /* it counts once the player's level X is $0400 or more (CountDownThenStartPieceInSlots18To1B: page >= 4) */

/*
 * @routine 101B:296 CountDownThenStartPieceInSlots18To1B
 * WHAT IT DOES: Kind $27. State 0 loads its record. Later, with the player's place along the level on screen 4 or beyond: while its
 * 16-bit timer is not zero it counts it down; at zero a kind $28 in the first empty slot of $18 to $1B (cleared), at its place, and the
 * timer $0120 (nothing, with no slot empty).
 * WAITS: no.
 */
void stage10_kind_27(unsigned slot)
{
    Object *o = &g.objects[slot];
    G1Timer *t = OBJECT_OWN(G1Timer, o);
    int to;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (player_level_x() < CHASE_FROM_X)
        return;
    if (t->timer != 0) {
        t->timer--;
        return;
    }
    to = object_find_free(CHASER_FIRST_SLOT, CHASER_END_SLOT);
    if (to < 0)
        return;
    object_start_at_place(CHASER_KIND, slot, (unsigned)to);
    t->timer = CHASER_WAIT;
}

/* ---- kind $28: the chaser ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle it flies at, even */
    uint16_t speed;                     /* places 1 and 2 (work_e high, work_f low): its speed, 8.8 */
    uint8_t pick;                       /* place 3 (work_g): which of the eight offsets round the player it aims at */
    uint8_t wait;                       /* place 4 (work_h): frames before it picks again */
    uint8_t settled;                    /* place 5 (work_i): 1 once it has come down the first row */
} G1Chaser;
OBJECT_OWN_FITS(G1Chaser);

#define CHASER_START_X 0x0020u
#define CHASER_START_Y 0x0110u
#define SETTLE_BELOW_Y 0xD0u            /* the first row ends at Y low $D0 */
#define PICKS 8u
#define PICK_WAIT_BASE 0x30u            /* then a wait of $30 to $6F */
#define PICK_WAIT_MASK 0x3Fu
#define TURN_STEP 2u
#define ANGLE_MASK 0xFEu
#define ON_TARGET_BIAS 4u               /* the angle less the target plus 4 under 8: it is pointing at it (within 4 either way) */
#define ON_TARGET_RANGE 8u
#define SPEED_STEP 0x08u                /* gained a frame while it points at the target, up to $0110 */
#define SPEED_TOP 0x0110u               /* the 8.8 speed it is held to */
#define SLOW_FLOOR 0x0050u              /* off the target it slows by $10 a frame, down to under $0050 */
#define SLOW_STEP 0x10u

/*
 * @routine 101B:426 SettleWhenLowOnFirstRow
 * WHAT IT DOES: Until it has settled, once its Y is on the first screen and under $D0 it has settled (1) and its attribute is 0.
 * WAITS: no.
 */
static void chaser_settle(Object *o)
{
    G1Chaser *c = OBJECT_OWN(G1Chaser, o);

    if ((c->settled | object_y_screen(o)) != 0)
        return;
    if (object_px_y_in_screen(o) >= SETTLE_BELOW_Y)
        return;
    c->settled++;
    o->sprite_attr = 0;
}

/*
 * @routine 101B:2EB ChaseWanderingPointWithSpeedRamp
 * WHAT IT DOES: Kind $28. State 0: its record, the flash bit ($10) in its attribute, at X $0020 and Y $0110. Later: it steps its list,
 * settles, faces the player's side, and when its wait is out picks a wait of $30 to $6F and one of eight offsets round the player
 * (the wait's draw first). It counts the wait down, flies at its angle and speed, and takes the player's place plus the picked offset
 * as its target: its angle turns two toward the target's (kept even). Off the target (more than 4 away) it slows by $10 a frame
 * unless it is under $0050; on it, it speeds by 8, to $0110 at most.
 * WAITS: no.
 */
void stage10_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];
    G1Chaser *c = OBJECT_OWN(G1Chaser, o);
    const Object *player = &g.objects[PLAYER_SLOT];
    Stage10G1ChaseOffset offset;
    uint8_t target, off;

    if (o->state == 0) {
        (void)object_load_record(slot);
        o->sprite_attr |= 0x10;
        object_set_px_x(o, CHASER_START_X);
        object_set_px_y(o, CHASER_START_Y);
        return;
    }
    (void)object_play_list(slot, stage10_g1_chase_list());
    chaser_settle(o);
    o->facing_left = object_left_of_player(slot);
    if (c->wait == 0) {
        c->wait = (uint8_t)((next_random(&g.random) & PICK_WAIT_MASK) + PICK_WAIT_BASE);
        c->pick = (uint8_t)(next_random(&g.random) & (PICKS - 1u));
    }
    c->wait--;
    object_set_velocity_from_angle(o, c->angle, c->speed);
    object_apply_velocity(slot);
    offset = stage10_g1_chase_offset(c->pick);
    target = angle_between(object_px_x(o), object_px_y(o), (uint16_t)(object_px_x(player) + offset.x),
                           (uint16_t)(object_px_y(player) + offset.y));
    c->angle = (uint8_t)(turn_angle_toward(c->angle, target, TURN_STEP) & ANGLE_MASK);
    off = (uint8_t)(c->angle - target + ON_TARGET_BIAS);
    if (off >= ON_TARGET_RANGE) {
        if (c->speed < SLOW_FLOOR)      /* the reference's whole part 0 and fraction under $50 is this one compare of the 8.8 value */
            return;
        c->speed = (uint16_t)(c->speed - SLOW_STEP);
        return;
    }
    /*
     * The reference (enemies_l8_st26.c, 101B:2EB) clamps when the whole part is at least 1 and the fraction at least $10, writing 1 and $10.
     * The speed starts 0 (the slot was emptied when kind $27 started it, and only this routine writes it), gains 8 a frame and loses $10 only
     * while it is $0050 or more, so it is always a multiple of 8 and, once it reaches $0108, the next gain makes it $0110 and the clamp holds
     * it there: it never exceeds $0110, and of the speeds from $0100 to $0110 only $0110 has a fraction of $10 or more. So the clamp is
     * exactly this one compare.
     */
    if (c->speed >= SPEED_TOP) {
        c->speed = SPEED_TOP;
        return;
    }
    c->speed = (uint16_t)(c->speed + SPEED_STEP);
}

/* ---- kind $2C: the big walker ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t piece_place;                /* place 1 (work_e): the row of its speeds, before the player's side is mixed in */
    uint8_t charge;                     /* place 2 (work_f): frames it waits out */
} G1Walker;
OBJECT_OWN_FITS(G1Walker);

typedef OBJECT_OWN_VIEW {
    uint8_t timer;                      /* place 0 (work_d): frames it lives */
} G1Fish;
OBJECT_OWN_FITS(G1Fish);

#define FISH_KIND 0x2D
#define STATE_LOAD 0
#define STATE_TWO 2
#define STATE_STAND 3
#define STATE_WATCH 4
#define STATE_DECIDE 5
#define STATE_LEAP_LOW 6
#define STATE_LEAP_HIGH 7
#define STATE_SLOW_LAND 8
#define STATE_FACE 9
#define STATE_TURN 10
#define STATE_SPLIT 11
#define PLAYER_SLIDING 0x03u            /* the player's state it watches for */
#define ROW_FIRST_LAND 0             /* the rows of the frame lists: the entries of the table at $B88F */
#define ROW_CHOOSE 1
#define ROW_FACE_TURN 2
#define ROW_STAND 3
#define ROW_SLOW_LAND 4
#define ROW_LEAP_LOW 5
#define ROW_WATCH_LAND 6
#define ROW_LAST 7
#define ROW_LEAP_HIGH 8
#define ROW_CHARGE 9
#define ROW_TURN 10
#define CHOOSE_NEAR 0x28u
#define CHARGE_NEAR 0x40u
#define POUNCE_NEAR 0x40u
#define POUNCE_PAD_NEAR 0x58u
#define SLOT_THREE 3u                   /* the slot whose use makes it watch the pad */
#define WAKE_FROM 0x0200u               /* it wakes with the player's level X from $0200 to $02ED */
#define WAKE_BEFORE 0x02EEu
#define FRAME_STOPPED 0x2E
#define CHARGE_WAIT 0x40
#define CHARGE_RELOAD 0x50
#define PLACE_TURN 0x0B
#define PLACE_AWAY 0x08
#define PLACE_LOW 0x02
#define PLACE_HIGH 0x04
#define PLACE_FACE 0x06
#define RISE_LOW (-6)                   /* the whole part of the Y speed it leaps at */
#define RISE_HIGH (-4)
#define WALKER_BAND 0xBFu               /* loop_flags bit 6 cleared while it waits */
#define WAKE_FLAG 0x40u

/* The hit box and the record's first two bytes the animation frame names.
   @routine 101B:7ED HitBoxByFrameRow101B */
static void set_frame_box(Object *o)
{
    Stage10G1FrameBox box = stage10_g1_frame_box(o->frame);

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
    o->touch_hit = box.touch_hit;
    o->touch_value = box.touch_value;
}

/*
 * @routine 101C:07C ListByRowThenBox101C
 * WHAT IT DOES: Steps the frame list of a row, then sets the hit box by the frame it shows.
 * WAITS: no.
 */
static FrameStep list_by_row(unsigned slot, unsigned row)
{
    FrameStep step = object_play_list(slot, stage10_g1_row_list(row));

    set_frame_box(&g.objects[slot]);
    return step;
}

/*
 * @routine 101B:73B SpeedByPlayerSide101B
 * WHAT IT DOES: Faces the player; its X speed is the table's for the facing eor its piece place.
 * WAITS: no.
 */
static void speed_by_player_side(unsigned slot, Object *o)
{
    G1Walker *w = OBJECT_OWN(G1Walker, o);
    uint8_t side = object_left_of_player(slot);

    o->facing_left = side;
    o->vx = stage10_g1_side_speed((unsigned)(side ^ w->piece_place));
}

/*
 * @routine 101B:7D8 RestartIntoStateTwo101B
 * WHAT IT DOES: Piece place 0, the speed by the player's side, state 2, its animation from the start.
 * WAITS: no.
 */
static void restart_into_state_two(unsigned slot, Object *o)
{
    OBJECT_OWN(G1Walker, o)->piece_place = 0;
    speed_by_player_side(slot, o);
    o->state = STATE_TWO;
    o->substate = 0;
    restart_animation(o);
}

/* The start of a move: the piece place, the speed by the player's side, the state, substate 0, the animation from the start. */
static void start_move(unsigned slot, Object *o, uint8_t place, uint8_t state)
{
    OBJECT_OWN(G1Walker, o)->piece_place = place;
    speed_by_player_side(slot, o);
    o->state = state;
    o->substate = 0;
    restart_animation(o);
}

/* @routine 101B:62A (PounceChoice101B's low leap, also its caller's): piece place 2, state 6, rising at -6. */
static void leap_low(unsigned slot, Object *o)
{
    OBJECT_OWN(G1Walker, o)->piece_place = PLACE_LOW;
    speed_by_player_side(slot, o);
    o->state = STATE_LEAP_LOW;
    object_set_vy_whole(o, RISE_LOW);    /* the Y speed's fraction stays */
    o->substate = 0;
    restart_animation(o);
}

/* @routine 101B:5F5 (PounceChoice101B's high leap, also MoveThenPounceOrChoose101B's): piece place 4, state 7, rising at -4. */
static void leap_high(unsigned slot, Object *o)
{
    OBJECT_OWN(G1Walker, o)->piece_place = PLACE_HIGH;
    speed_by_player_side(slot, o);
    o->state = STATE_LEAP_HIGH;
    object_set_vy_whole(o, RISE_HIGH);   /* the Y speed's fraction stays */
    o->substate = 0;
    restart_animation(o);
}

/*
 * @routine 101B:5D0 FacePlayerIntoState8_101B
 * WHAT IT DOES: Piece place 6, the speed by the player's side, state 8 and its animation from the start.
 * WAITS: no.
 */
static void face_into_state_8(unsigned slot, Object *o)
{
    start_move(slot, o, PLACE_FACE, STATE_SLOW_LAND);
}

/*
 * @routine 101B:580 SlowByFacing101B
 * WHAT IT DOES: Takes the table's step for its facing off its X speed.
 * WAITS: no.
 */
static void slow_by_facing(Object *o)
{
    o->vx = (int16_t)((uint16_t)o->vx - (uint16_t)stage10_g1_slow_step(o->facing_left));
}

/*
 * @routine 101B:725 PlayerMovesAsFacing101B
 * WHAT IT DOES: False when the player's X speed is 0. Else true, and `differs` is 1 when the sign of that speed (negative: left) is
 * not the way the object faces.
 * WAITS: no.
 */
static bool player_moves(const Object *o, unsigned *differs)
{
    const Object *player = &g.objects[PLAYER_SLOT];

    if (player->vx == 0) {
        *differs = 0;
        return false;
    }
    *differs = (unsigned)(((player->vx < 0 ? 1u : 0u) ^ o->facing_left) & 0x01u);
    return true;
}

/*
 * @routine 101B:6B6 ChooseByPlayer101B
 * WHAT IT DOES: Within $28 of the player it stands (state 3, no X speed, piece place 0). Else, under state 3 with the player facing
 * the other way, it turns toward him (piece place 8, state 9). Else, while the player moves the way it faces, it stops, waits $40,
 * takes frame $2E and its box, and goes to state 5.
 * WAITS: no.
 */
static void choose_by_player(unsigned slot, Object *o)
{
    G1Walker *w = OBJECT_OWN(G1Walker, o);
    unsigned differs;

    if (object_distance_x(slot).distance < CHOOSE_NEAR) {
        w->piece_place = 0;
        o->vx = 0;
        o->state = STATE_STAND;
        o->substate = 0;
        restart_animation(o);
        return;
    }
    if (o->state < STATE_STAND && (g.objects[PLAYER_SLOT].facing_left ^ o->facing_left) != 0) {
        w->piece_place = PLACE_AWAY;
        speed_by_player_side(slot, o);
        o->state = STATE_FACE;
        restart_animation(o);
        o->substate = 0;
        return;
    }
    if (!player_moves(o, &differs) || differs != 0)
        return;
    w->piece_place = 0;
    o->vx = 0;
    w->charge = CHARGE_WAIT;
    o->frame = FRAME_STOPPED;
    set_frame_box(o);
    o->state = STATE_DECIDE;
    restart_animation(o);
}

/*
 * @routine 101B:6AA MoveThenPounceOrChoose101B
 * WHAT IT DOES: Moves and lands; landed, it chooses by the player; in the air, it leaps high (state 7).
 * WAITS: no.
 */
static void move_then_pounce_or_choose(unsigned slot, Object *o)
{
    if ((object_move_and_land(slot, LAND_HEIGHT) & PROBE_FLOOR) != 0)
        choose_by_player(slot, o);
    else
        leap_high(slot, o);
}

/*
 * @routine 101B:67A LandTwiceThenChoose101B
 * WHAT IT DOES: State 2, substates 0 and 1. Steps row 0's list; while the frame holds it chooses by the player; on a new frame it
 * moves, lands or leaps. When the list ends it counts the substate on; at 2 it counts the piece place on and takes the speed anew;
 * then it moves, lands or leaps.
 * WAITS: no.
 */
static void land_twice_then_choose(unsigned slot, Object *o)
{
    FrameStep step = list_by_row(slot, ROW_FIRST_LAND);

    if (step == FRAME_HELD) {
        choose_by_player(slot, o);
        return;
    }
    if (step == FRAME_LIST_ENDED) {
        o->substate++;
        if (o->substate == 2) {
            OBJECT_OWN(G1Walker, o)->piece_place++;
            speed_by_player_side(slot, o);
        }
    }
    move_then_pounce_or_choose(slot, o);
}

/*
 * @routine 101B:696 LandThenChoose101B
 * WHAT IT DOES: State 2, substate 2. Steps row 2's list; while the frame holds it chooses by the player; on a new frame it moves,
 * lands or leaps; at the list's end it goes back to substate 0 with piece place 0 and the speed anew, then moves, lands or leaps.
 * WAITS: no.
 */
static void land_then_choose(unsigned slot, Object *o)
{
    FrameStep step = list_by_row(slot, ROW_CHOOSE);

    if (step == FRAME_HELD) {
        choose_by_player(slot, o);
        return;
    }
    if (step == FRAME_LIST_ENDED) {
        o->substate = 0;
        OBJECT_OWN(G1Walker, o)->piece_place = 0;
        speed_by_player_side(slot, o);
    }
    move_then_pounce_or_choose(slot, o);
}

/*
 * @routine 101B:657 PlayB8E2ThenRestart101B
 * WHAT IT DOES: State 3. Steps row 6's list; at its end it restarts into state 2.
 * WAITS: no.
 */
static void stand(unsigned slot, Object *o)
{
    if (list_by_row(slot, ROW_STAND) == FRAME_LIST_ENDED)
        restart_into_state_two(slot, o);
}

/*
 * @routine 101B:783 WakeBeforeLevelX101B
 * WHAT IT DOES: State 4, substate 0. With the player's level X from $0200 to $02ED it wakes: its event recorded, hit-tested ($02),
 * bit 6 of its loop flags on, its X speed by the player's side from the table, rising at -4, and the next substate.
 * WAITS: no.
 */
static void wake_before_level_x(unsigned slot, Object *o)
{
    uint16_t level_x = player_level_x();

    if (level_x < WAKE_FROM || level_x >= WAKE_BEFORE)
        return;
    (void)record_object_event(slot);
    o->hitbox_on = 0x02;
    o->loop_flags |= WAKE_FLAG;
    o->vx = stage10_g1_leap_speed(object_left_of_player(slot));
    o->vy = RISE_HIGH * 256;   /* the walker has only waited (state 4 from its load, never moved): its Y fraction is 0 */
    o->substate++;
}

/*
 * @routine 101B:7CC LandThenRestart101B
 * WHAT IT DOES: State 4, substate 1. Steps row $0C's list and lands (stopping); landed, it restarts into state 2.
 * WAITS: no.
 */
static void land_then_restart(unsigned slot, Object *o)
{
    (void)list_by_row(slot, ROW_WATCH_LAND);
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0)
        restart_into_state_two(slot, o);
}

/*
 * @routine 101B:5C6 PlayRow14ThenRestart101B
 * WHAT IT DOES: Steps row $0E's list; at its end it restarts into state 2.
 * WAITS: no.
 */
static void play_last_then_restart(unsigned slot, Object *o)
{
    if (list_by_row(slot, ROW_LAST) == FRAME_LIST_ENDED)
        restart_into_state_two(slot, o);
}

/*
 * @routine 101B:5B5 StopOnLandingThenStep101B
 * WHAT IT DOES: Stops on landing; landed, the next substate with the animation from its start.
 * WAITS: no.
 */
static void stop_on_landing_then_step(unsigned slot, Object *o)
{
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    o->substate++;
    restart_animation(o);
}

/*
 * @routine 101B:5AB LandInTwoSteps101B
 * @routine 101B:59F LandByRow16ThenLand101B
 * WHAT IT DOES: States 6 and 7 (the low and the high leap). Substate 0 steps its list (row $0A, row $10) and stops on landing; once
 * landed, substate 1 plays row $0E's list and restarts into state 2.
 * WAITS: no.
 */
static void leap(unsigned slot, Object *o, unsigned row)
{
    if (o->substate != 0) {
        play_last_then_restart(slot, o);
        return;
    }
    (void)list_by_row(slot, row);
    stop_on_landing_then_step(slot, o);
}

/*
 * @routine 101B:56D LandSlowPlayB913_101B
 * WHAT IT DOES: State 8. Moves and lands, slows, steps row 8's list; at its end it restarts into state 2.
 * WAITS: no.
 */
static void land_slow(unsigned slot, Object *o)
{
    (void)object_move_and_land(slot, LAND_HEIGHT);
    slow_by_facing(o);
    if (list_by_row(slot, ROW_SLOW_LAND) == FRAME_LIST_ENDED)
        restart_into_state_two(slot, o);
}

/*
 * @routine 101B:4F0 SlowPlayB971AndLand101B
 * WHAT IT DOES: State 10. Slows; steps row $14's list and at its end restarts into state 2; else moves and lands.
 * WAITS: no.
 */
static void turn_back(unsigned slot, Object *o)
{
    slow_by_facing(o);
    if (list_by_row(slot, ROW_TURN) == FRAME_LIST_ENDED) {
        restart_into_state_two(slot, o);
        return;
    }
    (void)object_move_and_land(slot, LAND_HEIGHT);
}

/*
 * @routine 101B:503 FaceOrCharge101B
 * WHAT IT DOES: State 9. Facing as the player faces, it leaps low. Else substate 0 steps row $12's list and, within $40, goes on to
 * substate 1 with its animation restarted, moving and landing meanwhile; substate 1 slows and, with the player on the other side
 * from where it faces and sliding (state 3), turns round (piece place $0B, speed by the side, state 10); else it steps row 4's list
 * (at its end it restarts into state 2) and moves and lands.
 * WAITS: no.
 */
static void face_or_charge(unsigned slot, Object *o)
{
    if ((g.objects[PLAYER_SLOT].facing_left ^ o->facing_left) == 0) {
        leap_low(slot, o);
        return;
    }
    if (o->substate == 0) {
        (void)list_by_row(slot, ROW_CHARGE);
        if (object_distance_x(slot).distance < CHARGE_NEAR) {
            restart_animation(o);
            o->substate++;
        }
        (void)object_move_and_land(slot, LAND_HEIGHT);
        return;
    }
    slow_by_facing(o);
    if (object_left_of_player(slot) != o->facing_left && g.objects[PLAYER_SLOT].state == PLAYER_SLIDING) {
        OBJECT_OWN(G1Walker, o)->piece_place = PLACE_TURN;
        speed_by_player_side(slot, o);
        o->state = STATE_TURN;
        o->facing_left ^= 0x01;
        o->substate = 0;
        restart_animation(o);
        return;
    }
    if (list_by_row(slot, ROW_FACE_TURN) == FRAME_LIST_ENDED) {
        restart_into_state_two(slot, o);
        return;
    }
    (void)object_move_and_land(slot, LAND_HEIGHT);
}

/*
 * @routine 101B:5E7 PounceChoice101B
 * WHAT IT DOES: State 5. Within $40 of the player it leaps low. Else, with slot 3 in use and the player within $58: the pad's down
 * bit clear, it faces him into state 8; set, it leaps high. Else in substate 1 it counts its charge out and restarts into state 2;
 * in substate 0, while the player does not move the way it faces, it takes a charge of $50 and goes on to substate 1; otherwise it
 * counts its charge out and at zero leaps low.
 * WAITS: no.
 */
static void pounce_choice(unsigned slot, Object *o)
{
    G1Walker *w = OBJECT_OWN(G1Walker, o);
    unsigned distance = object_distance_x(slot).distance;
    unsigned differs;

    if (distance >= POUNCE_NEAR) {
        if (g.objects[SLOT_THREE].kind != 0 && distance < POUNCE_PAD_NEAR) {
            if ((pad_held(0) & PAD_DOWN) == 0)
                face_into_state_8(slot, o);
            else
                leap_high(slot, o);
            return;
        }
        if (o->substate != 0) {
            if (--w->charge == 0)
                restart_into_state_two(slot, o);
            return;
        }
        if (!player_moves(o, &differs) || differs != 0) {
            w->charge = CHARGE_RELOAD;
            o->substate++;
            return;
        }
        if (--w->charge != 0)
            return;
    }
    leap_low(slot, o);
}

/*
 * @routine 101B:483 SplitInTwo101B
 * @routine 101B:4D4 LoadAndWait101B
 * WHAT IT DOES: State 11: two kind $2D halves in the first free slots from $30 (stopping when there is none), each at its place,
 * facing as it does, with the table's start argument, count and speeds by the half; then it goes. State 0: its record, facing left,
 * no hit box, bit 6 of its loop flags off, state 4.
 * WAITS: no.
 */
static void split_in_two(unsigned slot, Object *o)
{
    for (unsigned piece = 0; piece < 2u; piece++) {
        int to = object_find_free(FIRST_FREE, END_FREE);
        Object *half;
        Stage10G1Half spec;

        if (to < 0)
            break;
        object_start_at_place(FISH_KIND, slot, (unsigned)to);
        half = &g.objects[to];
        spec = stage10_g1_half(piece);
        half->facing_left = o->facing_left;
        half->start_arg = spec.start_arg;
        OBJECT_OWN(G1Fish, half)->timer = spec.count;
        half->vx = spec.vx;
        half->vy = spec.vy;
    }
    object_clear(slot);
}

static void walker_load(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->facing_left = 0x01;
    o->hitbox_on = 0;
    o->loop_flags &= WALKER_BAND;
    o->state = STATE_WATCH;
    o->substate = 0;
}

/*
 * @routine 101B:43C CheckedJump101B43C
 * @routine 101B:46C HitToState11_101B
 * @routine 101B:662 JumpByPhaseTable101B662
 * @routine 101B:76D JumpByPhaseTable101B76D
 * WHAT IT DOES: Kind $2C. It counts its frames; hit, under state 11, it goes to state 11 (substate 0). Then the handler of its state:
 * 0 loads, 2 walks and chooses (substates 0 and 1, then 2), 3 stands, 4 waits for the player and then lands (substates 0, 1),
 * 5 decides, 6 and 7 leap, 8 lands slowing, 9 faces or charges, 10 turns back, 11 splits. (State 1 is never entered.)
 * WAITS: no.
 */
void stage10_kind_2c(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state < STATE_SPLIT && (o->hit_status & HIT_DEAD) != 0) {
        o->state = STATE_SPLIT;
        o->substate = 0;
    }
    switch (o->state) {
    case STATE_LOAD: walker_load(slot, o); break;
    case STATE_TWO:
        if (o->substate < 2)
            land_twice_then_choose(slot, o);
        else if (o->substate == 2)
            land_then_choose(slot, o);
        else
            stop_unhandled("stage10_kind_2c", "state 2 substate", o->substate, 2); /* JumpByPhaseTable101B662: $B674, three words */
        break;
    case STATE_STAND: stand(slot, o); break;
    case STATE_WATCH:
        if (o->substate == 0)
            wake_before_level_x(slot, o);
        else if (o->substate == 1)
            land_then_restart(slot, o);
        else
            stop_unhandled("stage10_kind_2c", "state 4 substate", o->substate, 1); /* JumpByPhaseTable101B76D: $B77F, two words */
        break;
    case STATE_DECIDE: pounce_choice(slot, o); break;
    case STATE_LEAP_LOW: leap(slot, o, ROW_LEAP_LOW); break;
    case STATE_LEAP_HIGH: leap(slot, o, ROW_LEAP_HIGH); break;
    case STATE_SLOW_LAND: land_slow(slot, o); break;
    case STATE_FACE: face_or_charge(slot, o); break;
    case STATE_TURN: turn_back(slot, o); break;
    case STATE_SPLIT: split_in_two(slot, o); break;
    default:
        /* CheckedJump101B43C's table at $B454 has twelve words, states 0 to 11; state 1's word is $0000 (no handler, the state is never
           entered); the word after the table is $A8BD, outside this kind's handlers */
        stop_unhandled("stage10_kind_2c", "state", o->state, STATE_SPLIT);
    }
}

/* ---- kind $2D: the fish ---- */

#define SPIT_KIND 0x2E
#define FISH_RISING_FRAME 0x5Eu         /* from this frame it rises at -1 */
#define FISH_RISE (-0x0100)               /* its Y speed then */
#define FISH_SINK 0x10                  /* it drops this far (the low byte of its Y) on landing */
#define FISH_SPIT_EVERY 0x07u           /* once landed, every eighth count of its timer it spits */
#define FISH_LANDED_ATTR 0x10
#define STATE_LEAPING 1

/*
 * @routine 101C:17E LeapingFish101C
 * WHAT IT DOES: Kind $2D. State 0: its record, its X speed negated when the player is to its left. State 1 (on odd counts of its
 * timer only): at the timer's end it becomes a kind $9B (state 0); else it steps its list (by its start argument); at the list's end
 * it goes; from frame $5E it rises at -1; else gravity and a stop on landing; landed, state 2, the attribute $10 and its Y low byte
 * $10 further. Later states: its timer counts down and at zero it goes; on every eighth count a kind $2E in the first free slot from
 * $30, at its place, facing as it does.
 * WAITS: no.
 */
void stage10_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];
    G1Fish *f = OBJECT_OWN(G1Fish, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_left_of_player(slot) != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (o->state != STATE_LEAPING) {
        int to;

        if (--f->timer == 0) {
            object_clear(slot);
            return;
        }
        if ((f->timer & FISH_SPIT_EVERY) != 0)
            return;
        to = object_find_free(FIRST_FREE, END_FREE);
        if (to < 0)
            return;
        object_start_at_place(SPIT_KIND, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
        return;
    }
    if (--f->timer == 0) {
        o->kind = DEBRIS_KIND;
        o->state = 0;
        return;
    }
    if ((f->timer & 0x01u) == 0)
        return;
    if (object_play_list(slot, stage10_g1_fish_list(o->start_arg)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    if (o->frame >= FISH_RISING_FRAME) {
        o->vy = FISH_RISE;
        object_apply_velocity_y(slot);
        return;
    }
    object_apply_gravity_unlimited(slot);
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    o->state++;
    o->sprite_attr = FISH_LANDED_ATTR;
    /* B: it landed under gravity: its Y screen and fraction are run-time state; it sinks within the screen. */
    object_add_px_y_in_screen(o, FISH_SINK);
}

/* ---- kind $2E: the fish's spit ---- */

#define SPIT_SOUND 0x13
#define SPIT_RISE (-0x0300)               /* its Y speed at the start: -3 */

/*
 * @routine 101C:23E LoadSoundThenListClear101C
 * WHAT IT DOES: Kind $2E. State 0: its record, sound $13, its animation from the start, rising at -3. Later it moves along Y and
 * steps its list; at the list's end it goes.
 * WAITS: no.
 */
void stage10_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        sound_play(SPIT_SOUND);
        restart_animation(o);
        o->vy = SPIT_RISE;
        return;
    }
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage10_g1_spit_list()) == FRAME_LIST_ENDED)
        object_clear(slot);
}
