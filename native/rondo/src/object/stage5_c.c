/*
 * stage5_c.c: zStage 5's flames (kinds $2F and $36), the two-part boss's head (kind $38) and the handlers of states 0 to 9 of
 * the pale enemy (kind $2E, object/stage5_b2.c): the record's stage05_objects_c.c, runs C8EB to D082.
 *
 * The pale enemy's own bytes are named in object/stage5_views.h. A flame's number in the volley and the head's two bytes are named
 * below.
 */
#include "audio/audio.h"
#include "data/stage5_c_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage5_b2.h"
#include "object/stage5_c.h"
#include "object/stage5_views.h"

/* the pale enemy */
#define PALE_ATTRIBUTE 0x8Du            /* the colour it is drawn in while it sleeps */
#define AWAKE_ATTRIBUTE 0u
#define AWAKE_LOOP_FLAGS 0x60u          /* the loop flags it takes on waking */
#define AWAKE_HITBOX 0x02u
#define WAKE_RANGE 0x74u                /* it wakes when the player is this near across */
#define SLEEP_ARGUMENT 0u               /* it wakes only with this start argument */
#define FIRST_TURN_COUNT 0x20u          /* the count to its first turn */
#define NEAR_RANGE 0x60u                /* nearer than this in both directions it picks an attack */
#define CHOICE_PICK_MASK 0x0Fu
#define WAIT_PICK_MASK 0x03u
#define TURN_PICK_MASK 0x03u
#define AIM_ROW_MASK 0x07u
#define CURVE_SPEED 0x0200u             /* the speed it starts a curve at */
#define CURVE_SLOWING 0x0008u           /* and loses each frame */
#define DRIFT_WAIT 0x20u
#define DRIFT_RANGE 0x60u               /* it drifts along an axis the player is this far or more along */
#define SIDE_LEFT 0x01u                 /* object_side_of_player: the object is left of the player */
#define SIDE_ABOVE 0x02u                /* and above him */
#define SIDE_ABOVE_TO_WORD 1u           /* the bit's place, for the word of the speed table */

#define STATE_FAR 6u
#define STATE_WAIT 3u                   /* the state it comes back to */
#define STATE_TURN 7u
#define STATE_ATTACK_FLY 4u

#define ATTACK_ONE_IN_FOUR_MASK 0x03u
#define LEVEL_RANGE 0x18u               /* within this up or down it goes straight for the player */
#define SUBSTATE_DASH 1u
#define SUBSTATE_AIM_BESIDE 4u
#define SUBSTATE_AIM_AT_POINT 7u
#define DASH_AIM_SPEED 0x0300u
#define DASH_WAIT 0x38u
#define BESIDE_SPEED 0x0140u
#define ATTACK_POINT_Y 0x50u            /* the point it aims at across, this far down the page */
#define BESIDE_WAIT 0x30u
#define BELOW_ROW 0x20u                 /* the distance row (a nibble) it hovers at below the player */
#define ROW_MASK 0xF0u
#define THROW_FRAME 0x6Cu               /* the frame it throws and spits on */
#define EDGE_NEAR 0x10u                 /* the flight ends this near the screen's side */
#define EDGE_FAR 0xF0u
#define FLAME_COUNT 7u                  /* the volley it spits */
#define SOUND_FLAMES 0x25u
#define SOUND_BURST 0x26u
#define KIND_BURST 0x2Fu                /* what it throws */
#define KIND_FLAME 0x36u                /* and what it spits */
#define SLOT_THROW_FIRST 0x50u          /* where the thrown one goes */
#define SLOT_THROW_END 0x54u
#define SLOT_FLAME_FIRST 0x30u
#define SLOT_FLAME_END 0x40u
#define LUNGE_SPEED 0x0400u
#define LUNGE_WAIT 0x14u
#define LUNGE_PICK_MASK 0x01u
#define DYING_FRAME 0x43u
#define DYING_COUNT 0x40u
#define SPARK_ROWS 8u

/* the flames */
typedef OBJECT_OWN_VIEW { uint8_t number; /* its number in the volley (0 to 6) */ } VolleyFlame;
OBJECT_OWN_FITS(VolleyFlame);
#define FLAME_NUMBER(o) (OBJECT_OWN(VolleyFlame, o)->number)
#define PAGE 0x100u                     /* a pixel position of this or more is off the first screen */
#define BURST_BOX_ROWS 5u               /* the burst's last box row (the frames from $70; a later frame keeps the last) */
#define BURST_FIRST_FRAME 0x70u
#define FLAME_RISE 0xE8u                /* the Y speed (high byte) of its first step, upward */
#define FLAME_SPEED 0x0140u

/* the head */
typedef OBJECT_OWN_VIEW {
    uint8_t unused[OWN_3670];
    uint8_t frames;                     /* frames it has run */
    uint8_t body_released;              /* 1 once its body has been let go */
} BossHead;
OBJECT_OWN_FITS(BossHead);
#define HEAD_FRAMES(o) (OBJECT_OWN(BossHead, o)->frames)
#define HEAD_BODY_RELEASED(o) (OBJECT_OWN(BossHead, o)->body_released)
#define HEAD_LAST_BOX_ROW 0x22u         /* its box rows are for the frames 1 to $23 */
#define HEAD_BOX_WIDEN 0x08u
#define HEAD_STATE_DEAD_END 5u          /* from this state a hit does not send it to state 5 again */
#define HEAD_LOW_HEALTH 0x17u           /* below this it lets the body go */
#define HEAD_PACE_CLEAR 0xFCu
#define BODY_BELOW 1u                   /* the body is the slot before the head's */
#define HIT_DEAD 0x80u

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static uint8_t random_byte(void)
{
    return next_random(&g.random);
}

static uint16_t place_x(const Object *o)
{
    return object_px_x(o);
}

static uint16_t place_y(const Object *o)
{
    return object_px_y(o);
}

/* @routine 0046:02D AngleToPlayer: the angle from the object to the player (slot 0). */
static uint8_t angle_to_player(const Object *o)
{
    const Object *player = &g.objects[0];

    return angle_between(place_x(o), place_y(o), place_x(player), place_y(player));
}

/* ---- kind $2E, states 0 to 9 ---- */

/*
 * @routine 093E:0EB LoadPaleEnemy093E
 * WHAT IT DOES: Loads the record and gives it the sleeping colour.
 * WAITS: no.
 */
void stage5_load_pale_enemy(unsigned slot)
{
    (void)object_load_record(slot);
    g.objects[slot].sprite_attr = PALE_ATTRIBUTE;
}

/*
 * @routine 093E:0F4 WakeWhenNear093E
 * WHAT IT DOES: With start argument 0 and the player within $74 across, drops its colour, sets its loop flags, turns its hit box on
 * and goes to the next state.
 * WAITS: no.
 */
void stage5_wake_when_near(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->start_arg != SLEEP_ARGUMENT)
        return;
    if (object_distance_x(slot).distance >= WAKE_RANGE)
        return;
    o->sprite_attr = AWAKE_ATTRIBUTE;
    o->loop_flags |= AWAKE_LOOP_FLAGS;
    o->hitbox_on = AWAKE_HITBOX;
    o->state++;
}

/*
 * @routine 093E:114 StepThenNext093E
 * WHAT IT DOES: Steps its first list; at the list's end sets the count to its first turn and goes to the next state.
 * WAITS: no.
 */
void stage5_step_then_next(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, stage5_c_list(STAGE5_C_LIST_WAKE)) != FRAME_LIST_ENDED)
        return;
    PALE_TURN_COUNT(o) = FIRST_TURN_COUNT;
    o->state++;
}

/*
 * @routine 093E:139 ChooseByDistance093E
 * WHAT IT DOES: Restarts its animation and substate. Far from the player (not within $60 in both directions) it goes to state 6;
 * near, a random pick of sixteen takes one of two rows, which name its state.
 * WAITS: no.
 */
void stage5_choose_by_distance(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t pick, row;

    restart_animation(o);
    o->substate = 0;
    if (object_distance_x(slot).distance >= NEAR_RANGE || object_distance_y(slot).distance >= NEAR_RANGE) {
        o->state = STATE_FAR;
        return;
    }
    pick = (uint8_t)(random_byte() & CHOICE_PICK_MASK);
    row = stage5_c_choice_row(pick);
    o->state = stage5_c_choice_state(row);
}

/*
 * @routine 093E:1A3 CountToTurn093E
 * WHAT IT DOES: Counts the wait out to state 3; else counts the turn count out, then takes a random new turn count, restarts its
 * animation and goes to state 7 from its first substate.
 * WAITS: no.
 */
static void count_to_turn(Object *o)
{
    if (--PALE_WAIT(o) == 0) {
        o->state = STATE_WAIT;
        return;
    }
    if (--PALE_TURN_COUNT(o) != 0)
        return;
    PALE_TURN_COUNT(o) = stage5_c_turn_count((uint8_t)(random_byte() & TURN_PICK_MASK));
    restart_animation(o);
    o->state = STATE_TURN;
    o->substate = 0;
}

/*
 * @routine 093E:198 StepWaiting093E
 * WHAT IT DOES: Steps its waiting list, then counts.
 * WAITS: no.
 */
static void step_waiting(unsigned slot)
{
    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_WAIT));
    count_to_turn(&g.objects[slot]);
}

/*
 * @routine 093E:179 PickWaitThenMove093E
 * WHAT IT DOES: Substate 0 takes a random wait and restarts its animation; the substate after steps its waiting list and counts.
 * WAITS: no.
 */
void stage5_pick_wait_then_move(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate != 0) {
        step_waiting(slot);
        return;
    }
    PALE_WAIT(o) = stage5_c_wait((uint8_t)(random_byte() & WAIT_PICK_MASK));
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 093E:219 CurveSlowing093E
 * WHAT IT DOES: Steps its curve list and moves at its angle at its curve speed, which falls by 8 a frame until
 * it is nothing; then counts.
 * WAITS: no.
 */
static void curve_slowing(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t speed = object_pale_speed(o);

    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_CURVE));
    object_set_velocity_from_angle(o, PALE_ANGLE(o), speed);
    object_apply_velocity(slot);
    if (speed != 0)
        object_set_pale_speed(o, (uint16_t)(speed - CURVE_SLOWING));
    count_to_turn(o);
}

/*
 * @routine 093E:1D9 AimNearPlayer093E
 * WHAT IT DOES: Substate 0 takes the angle to the player plus the angle the next row of its table adds, the row's wait and a
 * speed of $0200, and goes on (the row counts on round eight); the substate after curves.
 * WAITS: no.
 */
void stage5_aim_near_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t row;

    if (o->substate != 0) {
        curve_slowing(slot);
        return;
    }
    row = (uint8_t)(PALE_AIM_ROW(o) & AIM_ROW_MASK);
    PALE_ANGLE(o) = (uint8_t)(angle_to_player(o) + stage5_c_aim_offset(row));
    PALE_WAIT(o) = stage5_c_aim_wait(row);
    object_set_pale_speed(o, CURVE_SPEED);
    PALE_AIM_ROW(o)++;
    o->substate++;
}

/*
 * @routine 093E:2AB DriftUntilWait093E
 * WHAT IT DOES: Steps its curve list and moves; with the wait over, state 3.
 * WAITS: no.
 */
static void drift_until_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_CURVE));
    object_apply_velocity(slot);
    if (--PALE_WAIT(o) == 0)
        o->state = STATE_WAIT;
}

/*
 * @routine 093E:25A DriftToPlayer093E
 * WHAT IT DOES: Substate 0 stops it, then sets it drifting toward the player along each axis he is $60 or more away on, and a wait
 * of $20; the substate after steps and moves until the wait is over.
 * WAITS: no.
 */
void stage5_drift_to_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t side;

    if (o->substate != 0) {
        drift_until_wait(slot);
        return;
    }
    o->vx = 0;
    o->vy = 0;
    if (object_distance_x(slot).distance >= DRIFT_RANGE)
        o->vx = (int16_t)stage5_c_drift_speed(object_side_of_player(slot) & SIDE_LEFT);
    if (object_distance_y(slot).distance >= DRIFT_RANGE) {
        side = (uint8_t)(object_side_of_player(slot) & SIDE_ABOVE);
        o->vy = (int16_t)stage5_c_drift_speed((unsigned)side >> SIDE_ABOVE_TO_WORD);
    }
    PALE_WAIT(o) = DRIFT_WAIT;
    o->substate++;
}

/* ---- state 7, by substate: the attack ---- */

/*
 * @routine 093E:46B RestartState3_093E
 * WHAT IT DOES: State 3 from its start.
 * WAITS: no.
 */
static void restart_state_3(Object *o)
{
    restart_animation(o);
    o->state = STATE_WAIT;
    o->substate = 0;
}

/*
 * @routine 093E:305 ChooseAttack093E
 * WHAT IT DOES: One time in four substate 7; else level with the player (within $18 up or down) substate 1, otherwise substate 7
 * when it is below the player and 4 when above.
 * WAITS: no.
 */
static void choose_attack(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((random_byte() & ATTACK_ONE_IN_FOUR_MASK) == 0) {
        o->substate = SUBSTATE_AIM_AT_POINT;
        return;
    }
    if (object_distance_y(slot).distance < LEVEL_RANGE) {
        o->substate = SUBSTATE_DASH;
        return;
    }
    if ((object_side_of_player(slot) & SIDE_ABOVE) == 0) {
        o->substate = SUBSTATE_AIM_AT_POINT;
        return;
    }
    o->substate = SUBSTATE_AIM_BESIDE;
}

/*
 * @routine 093E:33C DashByFacing093E
 * WHAT IT DOES: Takes the X speed its facing names and goes on.
 * WAITS: no.
 */
static void dash_by_facing(Object *o)
{
    o->vx = (int16_t)stage5_c_dash_speed(o->facing_left);
    o->substate++;
}

/*
 * @routine 093E:355 DashThenAim093E
 * WHAT IT DOES: Moves along X while its list steps; at the list's end flies at the player at speed $0300, faces him, restarts its
 * animation and goes on with a wait of $38.
 * WAITS: no.
 */
static void dash_then_aim(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity_x(slot);
    if (object_play_list(slot, stage5_c_list(STAGE5_C_LIST_DASH)) != FRAME_LIST_ENDED)
        return;
    object_set_velocity_from_angle(o, angle_to_player(o), DASH_AIM_SPEED);
    o->facing_left = (uint8_t)(object_side_of_player(slot) & SIDE_LEFT);
    restart_animation(o);
    PALE_WAIT(o) = DASH_WAIT;
    o->substate++;
}

/*
 * @routine 093E:3A5 FlyThenState4_093E
 * WHAT IT DOES: Steps its list and moves; with the wait over restarts its animation and goes to state 4 from its first substate.
 * WAITS: no.
 */
static void fly_then_state_4(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_FLY_TO_STATE_4));
    object_apply_velocity(slot);
    if (--PALE_WAIT(o) != 0)
        return;
    restart_animation(o);
    o->state = STATE_ATTACK_FLY;
    o->substate = 0;
}

/*
 * @routine 093E:3D6 AimBesidePlayer093E
 * WHAT IT DOES: Flies at a point beside the player (the offset its facing names across) at speed $0140, with a wait of $30, and
 * goes on.
 * WAITS: no.
 */
static void aim_beside_player(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *player = &g.objects[0];
    uint8_t angle;

    angle = angle_between_offset(place_x(o), place_y(o), place_x(player), place_y(player),
                                 stage5_c_beside_offset(o->facing_left), 0);
    object_set_velocity_from_angle(o, angle, BESIDE_SPEED);
    PALE_WAIT(o) = BESIDE_WAIT;
    o->substate++;
}

/*
 * @routine 093E:406 FlyAtPoint093E
 * WHAT IT DOES: Steps its list, moves and faces the player. With the wait over it goes to state 3 from its start; while above the
 * player and from $20 to $2F away down, it restarts its animation and goes on.
 * WAITS: no.
 */
static void fly_at_point(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_FLY_AT_POINT));
    object_apply_velocity(slot);
    o->facing_left = (uint8_t)(object_side_of_player(slot) & SIDE_LEFT);
    if (--PALE_WAIT(o) == 0) {
        restart_state_3(o);
        return;
    }
    if ((object_side_of_player(slot) & SIDE_ABOVE) == 0)
        return;
    if ((object_distance_y(slot).distance & ROW_MASK) != BELOW_ROW)
        return;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 093E:444 ThrowAtFrame6C_093E
 * WHAT IT DOES: Steps its list; at its end, or with no free slot from $50 to $53 when frame $6C comes, state 3 from its start. At
 * frame $6C it starts a kind $2F object at its place, facing as it does.
 * WAITS: no.
 */
static void throw_at_frame_6c(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage5_c_list(STAGE5_C_LIST_THROW));
    int to;

    if (step == FRAME_LIST_ENDED) {
        restart_state_3(o);
        return;
    }
    if (step != FRAME_CHANGED || o->frame != THROW_FRAME)
        return;
    to = object_find_free(SLOT_THROW_FIRST, SLOT_THROW_END);
    if (to < 0) {
        restart_state_3(o);
        return;
    }
    object_start_at_place(KIND_BURST, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
}

/*
 * @routine 093E:499 AimAtPoint50_093E
 * WHAT IT DOES: Flies at the point the facing names across (and $50 down the screen) at speed $0140 and goes on.
 * WAITS: no.
 */
static void aim_at_point(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t angle;

    angle = angle_between(place_x(o), place_y(o), stage5_c_edge_aim_x(o->facing_left), ATTACK_POINT_Y);
    object_set_velocity_from_angle(o, angle, BESIDE_SPEED);
    o->substate++;
}

/*
 * @routine 093E:4BF FlyUntilEdge093E
 * WHAT IT DOES: Moves and steps its list; at the list's end, or when its X is within $10 of either side of the page, restarts its
 * animation and goes on.
 * WAITS: no.
 */
static void fly_until_edge(unsigned slot)
{
    Object *o = &g.objects[slot];

    object_apply_velocity(slot);
    if (object_play_list(slot, stage5_c_list(STAGE5_C_LIST_FLY_TO_EDGE)) != FRAME_LIST_ENDED
        && object_px_x_in_screen(o) < EDGE_FAR && object_px_x_in_screen(o) >= EDGE_NEAR)
        return;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 093E:544 StartSevenFlames093E
 * WHAT IT DOES: Sound $25 and up to seven kind $36 flames in the free slots from $30 to $3F, at its place, facing as it does,
 * numbered from 0.
 * WAITS: no.
 */
static void start_seven_flames(unsigned slot)
{
    unsigned number;
    int to;

    sound_play(SOUND_FLAMES);
    for (number = 0; number < FLAME_COUNT; number++) {
        to = object_find_free(SLOT_FLAME_FIRST, SLOT_FLAME_END);
        if (to < 0)
            return;
        object_start_at_place(KIND_FLAME, slot, (unsigned)to);
        g.objects[to].facing_left = g.objects[slot].facing_left;
        FLAME_NUMBER(&g.objects[to]) = (uint8_t)number;
    }
}

/*
 * @routine 093E:4FD SpitAtFrame6C_093E
 * WHAT IT DOES: Steps its list; at its end state 3 from its start; when frame $6C comes starts the seven flames.
 * WAITS: no.
 */
static void spit_at_frame_6c(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, stage5_c_list(STAGE5_C_LIST_SPIT));

    if (step == FRAME_LIST_ENDED) {
        restart_state_3(o);
        return;
    }
    if (step == FRAME_CHANGED && o->frame == THROW_FRAME)
        start_seven_flames(slot);
}

/*
 * @routine 093E:2DF BySubstate093ECADF
 * WHAT IT DOES: Goes to the substate's handler (the table at $CAF1): 0 chooses an attack, 1 dashes along X, 2 dashes then aims
 * at the player, 3 flies and goes to state 4, 4 aims beside the player, 5 flies at the point, 6 throws, 7 aims at the point
 * across, 8 flies until the edge, 9 spits the flames.
 * WAITS: no.
 */
void stage5_state7_by_substate(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0: choose_attack(slot); break;
    case 1: dash_by_facing(o); break;
    case 2: dash_then_aim(slot); break;
    case 3: fly_then_state_4(slot); break;
    case 4: aim_beside_player(slot); break;
    case 5: fly_at_point(slot); break;
    case 6: throw_at_frame_6c(slot); break;
    case 7: aim_at_point(slot); break;
    case 8: fly_until_edge(slot); break;
    case 9: spit_at_frame_6c(slot); break;
    default: break;
    }
}

/* ---- state 8, by substate: the lunge from the one that holds it ---- */

/*
 * @routine 093E:583 LungeFromHolder093E
 * WHAT IT DOES: Flies from the place of the hit box of the object that holds it (its held slot; its box's X offset, turned round when
 * that object faces left, added to its X as a plain byte) at speed $0400, along the angle to that place turned by one of two
 * angles at random, with a wait of $14.
 * WAITS: no.
 */
static void lunge_from_holder(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *holder = &g.objects[PALE_HELD_SLOT(o)];
    uint8_t offset = holder->hitbox_dx;
    uint8_t angle;

    if (holder->facing_left != 0)
        offset = (uint8_t)-offset;
    angle = angle_between(place_x(o), place_y(o), (uint16_t)(place_x(holder) + offset), place_y(holder));
    angle = (uint8_t)(angle + stage5_c_lunge_turn(random_byte() & LUNGE_PICK_MASK));
    object_set_velocity_from_angle(o, angle, LUNGE_SPEED);
    PALE_WAIT(o) = LUNGE_WAIT;
    o->substate++;
}

/*
 * @routine 093E:5D7 LungeAway093E
 * WHAT IT DOES: Steps its list and moves; with the wait over takes a new wait of $14 and goes on.
 * WAITS: no.
 */
static void lunge_away(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_LUNGE_AWAY));
    object_apply_velocity(slot);
    if (--PALE_WAIT(o) != 0)
        return;
    PALE_WAIT(o) = LUNGE_WAIT;
    o->substate++;
}

/*
 * @routine 093E:602 CountThenState3_093E
 * WHAT IT DOES: With the wait over, restarts its animation and goes to state 3.
 * WAITS: no.
 */
static void count_then_state_3(Object *o)
{
    if (--PALE_WAIT(o) != 0)
        return;
    restart_animation(o);
    o->state = STATE_WAIT;
}

/*
 * @routine 093E:56B BySubstate093ECD6B
 * WHAT IT DOES: Goes to the substate's handler (the table at $CD7D): 0 lunges from the one that holds it, 1 lunges away, 2 counts
 * to state 3.
 * WAITS: no.
 */
void stage5_state8_by_substate(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0: lunge_from_holder(slot); break;
    case 1: lunge_away(slot); break;
    case 2: count_then_state_3(o); break;
    default: break;
    }
}

/*
 * @routine 093E:613 DieWithSparks093E
 * WHAT IT DOES: Substate 0 shows frame $43 and sets a count of $40. After, it falls and moves down; at the count's end it is
 * cleared; at each of eight counts the table names it sparks (stage5_spark_of_row).
 * WAITS: no.
 */
void stage5_die_with_sparks(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned row;

    if (o->substate == 0) {
        o->frame = DYING_FRAME;
        PALE_SPARK_COUNT(o) = DYING_COUNT;
        o->substate++;
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
    if (--PALE_SPARK_COUNT(o) == 0) {
        object_clear(slot);
        return;
    }
    for (row = 0; row < SPARK_ROWS; row++) {
        if (PALE_SPARK_COUNT(o) == stage5_c_spark_time((uint8_t)row)) {
            stage5_spark_of_row(slot, row);
            return;
        }
    }
}

/* ---- kind $2F and kind $36: the flames ---- */

/*
 * @routine 093E:690 FlameBurst093E
 * WHAT IT DOES: State 0 loads it and sounds $26. Later it steps its list, clears itself at the list's end, and takes the hit box
 * the frame names (frames from $70; a later frame has the sixth row).
 * WAITS: no.
 */
void stage5_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t index;

    if (o->state == 0) {
        (void)object_load_record(slot);
        sound_play(SOUND_BURST);
        return;
    }
    if (object_play_list(slot, stage5_c_list(STAGE5_C_LIST_FLAME_BURST)) == FRAME_LIST_ENDED) {
        object_clear(slot);
        return;
    }
    index = (uint8_t)(o->frame - BURST_FIRST_FRAME);
    if (index >= BURST_BOX_ROWS)
        index = BURST_BOX_ROWS;
    o->hitbox_dx = stage5_c_flame_burst_box(index, 0);
    o->hitbox_dy = stage5_c_flame_burst_box(index, 1);
    o->hitbox_half_w = stage5_c_flame_burst_box(index, 2);
    o->hitbox_half_h = stage5_c_flame_burst_box(index, 3);
}

/*
 * @routine 093E:728 FlyFlame093E
 * WHAT IT DOES: Steps its list; beyond the first screen it is cleared, else it moves.
 * WAITS: no.
 */
static void fly_flame(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage5_c_list(STAGE5_C_LIST_FLAME_FLY));
    if ((object_px_x(o) | object_px_y(o)) >= PAGE) {
        object_clear(slot);
        return;
    }
    object_apply_velocity(slot);
}

/*
 * @routine 093E:6ED LaunchFlame093E
 * WHAT IT DOES: State 0 loads it, steps it once at -$18 upward with the facing's X, then takes the angle the facing names turned by
 * its number's spread at speed $0140. Later it flies (the routine above).
 * WAITS: no.
 */
void stage5_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t angle;

    if (o->state != 0) {
        fly_flame(slot);
        return;
    }
    (void)object_load_record(slot);
    o->vx = stage5_c_flame_launch_speed(o->facing_left);       /* a started slot: the fractions are 0 (the speeds are replaced below) */
    o->vy = (int16_t)(FLAME_RISE << 8);
    object_apply_velocity(slot);
    angle = (uint8_t)(stage5_c_flame_launch_angle(o->facing_left) + stage5_c_flame_spread(FLAME_NUMBER(o)));
    object_set_velocity_from_angle(o, angle, FLAME_SPEED);
}

/* ---- kind $38: the head ---- */

/*
 * @routine 093E:7C9 FacePlayerInSomeStates093E
 * WHAT IT DOES: Faces the player in the states its table marks.
 * WAITS: no.
 */
static void face_player_in_some_states(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (stage5_c_head_faces_player(o->state) == 0)
        return;
    o->facing_left = (uint8_t)(object_side_of_player(slot) & SIDE_LEFT);
}

/*
 * @routine 093E:7EA State5WhenHit093E
 * WHAT IT DOES: Before state 5, a hit sends it to state 5 from its start.
 * WAITS: no.
 */
static void state_5_when_hit(Object *o)
{
    if (o->state >= HEAD_STATE_DEAD_END)
        return;
    if ((o->hit_status & HIT_DEAD) == 0)
        return;
    restart_animation(o);
    o->state = HEAD_STATE_DEAD_END;
    o->substate = 0;
}

/*
 * @routine 093F:007 SetHitBoxByFrame093F
 * WHAT IT DOES: Takes the hit box the frame names (frames 1 to $23; a later frame has the last row), its half width widened by 8.
 * WAITS: no.
 */
static void set_hit_box_by_frame(Object *o)
{
    uint8_t index = (uint8_t)(o->frame - 1u);

    if (index >= HEAD_LAST_BOX_ROW)
        index = HEAD_LAST_BOX_ROW;
    o->hitbox_dx = stage5_c_head_box(index, 0);
    o->hitbox_dy = stage5_c_head_box(index, 1);
    o->hitbox_half_w = (uint8_t)(stage5_c_head_box(index, 2) + HEAD_BOX_WIDEN);
    o->hitbox_half_h = stage5_c_head_box(index, 3);
}

/*
 * @routine 093E:7AB ByState093ECFAB
 * WHAT IT DOES: Goes to the state's handler (the table at $CFBD, six states) of the head's other file.
 * WAITS: no.
 */
static void head_by_state(unsigned slot)
{
    switch (g.objects[slot].state) {
    case 0: stage5_set_up_riders_around(slot); break;
    case 1: stage5_next_on_first_screen(slot); break;
    case 2: stage5_walk_left_until_map_x(slot); break;
    case 3: stage5_walk_right_until_map_x(slot); break;
    case 4: stage5_by_substate_attack(slot); break;
    case 5: stage5_by_substate_rain(slot); break;
    default: break;
    }
}

/*
 * @routine 093F:032 DriveBodyBelow093F
 * WHAT IT DOES: Once, when its health is under $17: the body (the slot before) goes on a state and the head's pace bits are
 * cleared (its released flag says it is done). Otherwise the body takes its place, facing and colour and one step at the speeds the frame
 * names, turned round when it faces left.
 * WAITS: no.
 */
static void drive_body_below(unsigned slot)
{
    Object *o = &g.objects[slot];
    Object *body = &g.objects[slot - BODY_BELOW];
    uint8_t offset;

    if (HEAD_BODY_RELEASED(o) != 0)
        return;
    if (o->health < HEAD_LOW_HEALTH) {
        body->state++;
        HEAD_BODY_RELEASED(o)++;
        o->pace &= HEAD_PACE_CLEAR;
        return;
    }
    object_copy_place(slot, slot - BODY_BELOW);
    body->facing_left = o->facing_left;
    body->sprite_attr = o->sprite_attr;
    offset = (uint8_t)((uint8_t)(o->frame - 1u) << 1);
    /* only these writes (and the negate of a whole speed) touch the body's speeds until it is released, and then this is no longer run:
       the fractions are 0 */
    body->vx = stage5_c_body_speed(offset);
    body->vy = stage5_c_body_speed((uint8_t)(offset + 1u));
    if (body->facing_left != 0)
        object_negate_velocity_x(slot - BODY_BELOW);
    object_apply_velocity(slot - BODY_BELOW);
}

/*
 * @routine 093E:799 HeadChecksThenBody093E
 * WHAT IT DOES: Counts a frame, faces the player in some states, goes to state 5 when hit, sets its hit box, runs the state's
 * handler and drives the body below.
 * WAITS: no.
 */
void stage5_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];

    HEAD_FRAMES(o)++;
    face_player_in_some_states(slot);
    state_5_when_hit(o);
    set_hit_box_by_frame(o);
    head_by_state(slot);
    drive_body_below(slot);
}
