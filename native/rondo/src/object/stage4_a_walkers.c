/*
 * stage4_a_walkers.c: stage 4's kinds $20 (the bat that charges: the record's CountCheckThenByState07DB, 07DB:2EB, and what its seven
 * states and their substates call), $21 (the piece it throws, 07DB:6FC) and $22 (the walker that shoots and bursts, 07DB:78E).
 */
#include "audio/audio.h"
#include "data/stage4_a_tables.h"
#include "math/math.h"
#include "object/object.h"
#include "object/stage4.h"
#include "object/stage4_a.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define HEIGHT_PROBE 4u
#define SOUND_BURST 0x8Bu
#define STATE_HIT_20 6u                 /* the state a hit sends $20 to (it bursts) */
#define STATE_HIT_22 6u

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The list a step takes, by its number: the word table's entry (the number is the byte offset the original used, twice the index). */
static FrameStep step_facing_player(unsigned slot, unsigned number)
{
    Object *o = &g.objects[slot];

    if (o->state >= 2)
        o->facing_left = object_side_of_player(slot) & 0x01;
    return object_step_frames(slot, stage4_a_list_by_word(S4A_FACING_LISTS, number >> 1));
}

/* @routine 07DC:017 StepFramesFacingPlayerAlways: as step_facing_player without the state test and with the other table. */
static FrameStep step_facing_player_always(unsigned slot, unsigned number)
{
    g.objects[slot].facing_left = object_side_of_player(slot) & 0x01;
    return object_step_frames(slot, stage4_a_list_by_word(S4A_ALWAYS_LISTS, number >> 1));
}

/* A speed word halved, its sign kept. */
static void halve(uint8_t *hi, uint8_t *lo)
{
    unsigned carry = (*hi & 0x01u) ? 0x80u : 0u;

    *hi = (uint8_t)((*hi >> 1) | (*hi & 0x80u));
    *lo = (uint8_t)((*lo >> 1) | carry);
}

/*
 * @routine 07DB:4E7 PickSpeedAndTurnFromTableB
 * WHAT IT DOES: Sets the object's X and Y speeds from a table of four-byte rows (work_i picks the row), adds one to work_e, and
 * reverses its X speed when the player is on its left.
 * WAITS: no.
 */
static void pick_speed_and_turn(unsigned slot, Object *o)
{
    const uint8_t *row = stage4_a_bytes(S4A_PICK_SPEEDS) + (uint8_t)(o->work_i << 2);

    o->vx_lo = row[0];
    o->vx_hi = row[1];
    o->vy_lo = row[2];
    o->vy_hi = row[3];
    o->work_e++;
    if (object_side_of_player(slot) & 0x01u)
        object_negate_velocity_x(slot);
}

/*
 * @routine 07DB:336 SpawnSixPiecesA
 * WHAT IT DOES: Starts up to six kind $21 objects at the place, each in a free slot from $30, with its work_d, work_e, X and Y speed
 * high from a row of four of a table; stops when no slot is free.
 * WAITS: no.
 */
static void spawn_six_pieces(unsigned slot)
{
    const uint8_t *table = stage4_a_bytes(S4A_SIX_PIECES);

    for (unsigned piece = 0; piece < 6; piece++) {
        int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        Object *p;

        if (found < 0)
            return;
        object_start_at_place(0x21, slot, (unsigned)found);
        p = &g.objects[found];
        p->work_d = table[piece << 2];
        p->work_e = table[(piece << 2) + 1u];
        p->vx_hi = table[(piece << 2) + 2u];
        p->vy_hi = table[(piece << 2) + 3u];
    }
}

/*
 * @routine 07DB:311 BurstWhenFlaggedHit
 * WHAT IT DOES: When the object is not yet in state 6 and bit 7 of its hit status is set, plays sound $8B (first screen only),
 * spawns its six pieces, stops its hit box and its animation and enters state 6.
 * WAITS: no.
 */
static void burst_when_flagged_hit(unsigned slot, Object *o)
{
    if (o->state == STATE_HIT_20 || (o->hit_status & 0x80u) == 0)
        return;
    object_sound_if_on_first_screen(SOUND_BURST, slot);
    spawn_six_pieces(slot);
    o->hitbox_on = 0;
    reset_animation(o);
    o->state = STATE_HIT_20;
}

/*
 * @routine 07DB:46E PickStateByPlayerDistance
 * WHAT IT DOES: Clears the substate, then: an object off the first screen across goes to state 3; one off it down goes to state 4;
 * one on it takes a state from a table by the low nibble of the player's distance sum.
 * WAITS: no.
 */
static void pick_state_by_distance(unsigned slot, Object *o)
{
    o->substate = 0;
    if (o->x_hi != 0) {
        o->state = 3;
        return;
    }
    if (o->y_hi != 0) {
        o->state = 4;
        return;
    }
    o->state = stage4_a_bytes(S4A_STATE_BY_DISTANCE)[object_player_distance_sum(slot, false) & 0x0Fu];
}

/*
 * @routine 07DB:398 ChargeWhenPlayerNear
 * WHAT IT DOES: Animates the object facing the player (list 0). With bit 7 of its start argument clear and the player under $68
 * away along X, it stops its animation, keeps bit 7 of its scroll byte, takes an X speed by its facing and a Y speed by its start
 * argument, sets work_j to $48 plus five bits of the player's distance sum and enters state 4, substate 2.
 * WAITS: no.
 */
static void charge_when_player_near(unsigned slot, Object *o)
{
    unsigned y;

    step_facing_player(slot, 0);
    if ((o->start_arg & 0x80u) != 0 || object_distance_x(slot).distance >= 0x68)
        return;
    reset_animation(o);
    o->scroll_band &= 0x80;
    o->vx_hi = stage4_a_bytes(S4A_CHARGE_X)[o->facing_left];
    y = (unsigned)((o->start_arg >> 1) << 1);
    o->vy_lo = stage4_a_bytes(S4A_CHARGE_Y)[y];
    o->vy_hi = stage4_a_bytes(S4A_CHARGE_Y)[y + 1u];
    o->work_j = (uint8_t)((object_player_distance_sum(slot, false) & 0x1Fu) + 0x48u);
    o->state = 4;
    o->substate = 2;
}

/* @routine 07DB:622 ThrowUpward: throws an object upward at 3 pixels a frame, unless it is already rising slowly. */
static void throw_upward(Object *o)
{
    if (o->vy_hi >= 0xFE)
        return;
    o->vy_hi = 0xFD;
    o->vy_lo = 0;
}

/* @routine 07DB:632 SoundEveryFourthFrameB: sound $22, on the first screen, on the frames when work_h's low two bits are zero. */
static void sound_every_fourth_frame(unsigned slot, const Object *o)
{
    if ((o->work_h & 0x03u) == 0)
        object_sound_if_on_first_screen(0x22, slot);
}

/* @routine 07DB:5FD ClampSpeedXToTwo: keeps the X speed from passing 2 pixels a frame either way. */
static void clamp_speed_x_to_two(Object *o)
{
    if (o->vx_hi & 0x80u) {
        if (o->vx_hi >= 0xFE)
            return;
        o->vx_hi = 0xFE;
    } else {
        if (o->vx_hi < 2)
            return;
        o->vx_hi = 2;
    }
    o->vx_lo = 0;
}

/*
 * @routine 07DB:4BE SpringAway07DB
 * WHAT IT DOES: Keeps the facing in work_k, picks a row from the distance to the player and takes its speeds, turns both back, halves
 * them, waits $0C and goes to the next substate.
 * WAITS: no.
 */
static void spring_away(unsigned slot, Object *o)
{
    o->work_k = o->facing_left;
    o->work_i = (uint8_t)(object_player_distance_sum(slot, false) & 0x0Fu);
    pick_speed_and_turn(slot, o);
    object_negate_velocity_x(slot);
    object_negate_velocity_y(slot);
    halve(&o->vx_hi, &o->vx_lo);
    halve(&o->vy_hi, &o->vy_lo);
    o->work_d = 0x0C;
    reset_animation(o);
    o->substate++;
}

/*
 * @routine 07DB:568 AnimateMoveThenSetUpNextStep
 * WHAT IT DOES: Animates the object facing the player (list 4), moves it, and counts work_d down; at zero it plays sound $8B (first
 * screen only), picks a speed and turn, sets work_j to $58 plus six bits of the player's distance sum, stops its animation and
 * goes to the next substate.
 * WAITS: no.
 */
static void animate_move_then_set_up(unsigned slot, Object *o)
{
    step_facing_player(slot, 4);
    object_apply_velocity(slot);
    if (--o->work_d != 0)
        return;
    object_sound_if_on_first_screen(SOUND_BURST, slot);
    pick_speed_and_turn(slot, o);
    o->work_j = (uint8_t)((object_player_distance_sum(slot, false) & 0x3Fu) + 0x58u);
    reset_animation(o);
    o->substate++;
}

/*
 * @routine 07DB:592 ChaseAndRise07DB
 * WHAT IT DOES: Moves, accelerates toward the player (clamped to 2), and rises faster. While moving down, steps its list and shows
 * frame $4A when moving toward the player; once moving up, throws upward and sounds, and at the height in work_j goes to the
 * next substate.
 * WAITS: no.
 */
static void chase_and_rise(unsigned slot, Object *o)
{
    const uint8_t *pulls = stage4_a_bytes(S4A_PULLS);
    unsigned side, sum;

    object_apply_velocity(slot);
    side = object_side_of_player(slot) & 0x01u;
    sum = (unsigned)o->vx_lo + pulls[side << 1];
    o->vx_lo = (uint8_t)sum;
    o->vx_hi = (uint8_t)(o->vx_hi + pulls[(side << 1) + 1u] + (sum > 0xFFu ? 1u : 0u));
    clamp_speed_x_to_two(o);
    o->vy_hi = (uint8_t)(o->vy_hi - (o->vy_lo < 0x10 ? 1u : 0u));
    o->vy_lo = (uint8_t)(o->vy_lo - 0x10u);
    if ((o->vy_hi & 0x80u) == 0) {
        step_facing_player(slot, 4);
        if ((((o->vx_hi >> 7) ^ side) & 0x01u) != 0)
            o->frame = 0x4A;
        return;
    }
    throw_upward(o);
    step_facing_player(slot, 4);
    sound_every_fourth_frame(slot, o);
    if (o->y_hi != 0 || o->y_lo >= o->work_j)
        return;
    o->substate++;
}

/*
 * @routine 07DB:63F HoverNearTop07DB
 * WHAT IT DOES: Steps the list with its sound and moves. On the first screen: high up, goes to state 5; otherwise every other count
 * halves the speeds, and once they have died away (0 or -1) goes to state 5.
 * WAITS: no.
 */
static void hover_near_top(unsigned slot, Object *o)
{
    step_facing_player(slot, 4);
    sound_every_fourth_frame(slot, o);
    object_apply_velocity(slot);
    if (o->y_hi != 0)
        return;
    if (o->y_lo >= 0x10) {
        if (o->work_h & 0x01u)
            return;
        halve(&o->vx_hi, &o->vx_lo);
        halve(&o->vy_hi, &o->vy_lo);
        if ((o->vy_hi | o->vy_lo) != 0 && (o->vy_hi & o->vy_lo) != 0xFF)
            return;
    }
    o->state = 5;
    o->substate = 0;
}

/*
 * @routine 07DB:67B TurnOnRandomBeatWalkA
 * @routine 07DB:6B8 TurnOnRandomBeatWalkFollowA
 * WHAT IT DOES: A walk that turns on a random beat: at its first step it takes an X speed by the player's side and a random wait
 * from eight, stops the animation and moves on; after that it animates facing the player (list 2), counts the wait down and moves
 * along X; at zero it enters state 5.
 * WAITS: no.
 */
static void walk_on_random_beat(unsigned slot, Object *o)
{
    const uint8_t *speeds = stage4_a_bytes(S4A_WALK_SPEEDS);

    if (o->substate == 0) {
        unsigned y = (unsigned)(object_side_of_player(slot) & 0x01u) << 1;

        o->vx_hi = speeds[y];
        o->vx_lo = speeds[y + 1u];
        o->work_d = stage4_a_bytes(S4A_WALK_TIMERS)[next_random(g.random) & 0x07u];
        reset_animation(o);
        o->work_e++;
        o->substate++;
        return;
    }
    step_facing_player(slot, 2);
    if (--o->work_d != 0) {
        object_apply_velocity_x(slot);
        return;
    }
    o->state = 5;
    o->substate = 0;
}

/*
 * @routine 07DB:6CE WaitThenState2
 * WHAT IT DOES: A two-step wait: the first time (substate 0) it sets work_d to $1C and goes on; after that it animates facing the
 * player (list 2) and counts the wait down; at zero the object enters state 2.
 * WAITS: no.
 */
static void wait_then_state_2(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        o->work_d = 0x1C;
        o->substate++;
        return;
    }
    step_facing_player(slot, 2);
    if (--o->work_d == 0)
        o->state = 2;
}

/* @routine 07DB:6EC BecomeType9CWhenAnimationEnds: animates (list 8, facing the player); when the list has ended it becomes kind $9C. */
static void become_9c_when_animation_ends(unsigned slot, Object *o)
{
    if (step_facing_player(slot, 8) != FRAME_LIST_ENDED)
        return;
    o->kind = 0x9C;
    o->state = 0;
}

/*
 * @routine 07DB:2EB CountCheckThenByState07DB
 * @routine 07DB:384 LoadRecordFacingAndRandomFrame
 * @routine 07DB:4A4 BySubstate07DAB4A4
 * WHAT IT DOES: Counts work_h up, bursts when hit, and runs the handler of its state: 0 loads the record with the facing bit 0 of its
 * start argument and a random animation step; 1 charges when the player is near; 2 picks a state by the player's distance; 3 walks
 * on a random beat; 4 springs away, animates and moves, chases and rises, then hovers (by substate); 5 waits; 6 (hit) becomes
 * kind $9C when its animation ends.
 * WAITS: no.
 */
void stage4_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->work_h++;
    burst_when_flagged_hit(slot, o);
    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->facing_left = o->start_arg & 0x01u;
        o->anim_step = (uint8_t)(next_random(g.random) & 0x0Fu);
        break;
    case 1: charge_when_player_near(slot, o); break;
    case 2: pick_state_by_distance(slot, o); break;
    case 3: walk_on_random_beat(slot, o); break;
    case 4:
        switch (o->substate) {
        case 0: spring_away(slot, o); break;
        case 1: animate_move_then_set_up(slot, o); break;
        case 2: chase_and_rise(slot, o); break;
        case 3: hover_near_top(slot, o); break;
        default: break;
        }
        break;
    case 5: wait_then_state_2(slot, o); break;
    case 6: become_9c_when_animation_ends(slot, o); break;
    default: break;
    }
}

/*
 * @routine 07DB:6FC CountThenByState07DB6FC
 * @routine 07DB:71B CountdownThenState4
 * @routine 07DB:726 LoadRecordStartAngle40
 * @routine 07DB:732 CountdownNextStateB
 * @routine 07DB:73B OrbitStepBack
 * @routine 07DB:760 OrbitStepForward
 * @routine 07DB:785 ChangeToType9B
 * WHAT IT DOES: The piece the bat throws: counts work_e down to state 4 and runs the handler of its state: 0 loads the record, moves
 * and takes angle $40; 1 counts work_d out and goes on; 2 moves on a circle by the angle (radius 1.0), the angle turning back by
 * 4, and at $E0 takes $40 and goes on; 3 the same forward (at $A0, back a state); 4 becomes kind $9B.
 * WAITS: no.
 */
void stage4_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--o->work_e == 0)
        o->state = 4;
    switch (o->state) {
    case 0:
        object_load_record(slot);
        object_apply_velocity(slot);
        o->work_f = 0x40;
        break;
    case 1:
        if (--o->work_d == 0)
            o->state++;
        break;
    case 2:
        object_set_velocity_from_angle(o, o->work_f, 0x0100);
        object_apply_velocity(slot);
        o->work_f = (uint8_t)(o->work_f - 4u);
        if (o->work_f != 0xE0)
            break;
        o->work_f = 0x40;
        o->state++;
        break;
    case 3:
        object_set_velocity_from_angle(o, o->work_f, 0x0100);
        object_apply_velocity(slot);
        o->work_f = (uint8_t)(o->work_f + 4u);
        if (o->work_f != 0xA0)
            break;
        o->work_f = 0x40;
        o->state--;
        break;
    case 4:
        o->kind = 0x9B;
        o->state = 0;
        break;
    default: break;
    }
}

/*
 * @routine 07DB:7F1 WalkWhileFrameChanges
 * WHAT IT DOES: Animates the object facing the player (always) and, on the frames where the picture changed, gives it an X speed
 * high byte from a table by work_e and moves it along X.
 * WAITS: no.
 */
static void walk_while_frame_changes(unsigned slot, Object *o)
{
    if (step_facing_player_always(slot, 0) != FRAME_CHANGED)
        return;
    o->vx_hi = stage4_a_bytes(S4A_WALK_X)[o->work_e];
    object_apply_velocity_x(slot);
}

/*
 * @routine 07DC:078 CheckGroundAhead07DB
 * WHAT IT DOES: Without solid ground ahead and below (the three columns of the floor probe must all say floor), goes to state 5
 * with its animation restarted; otherwise counts work_d down to state 4 (the animation stopped).
 * WAITS: no.
 */
static void check_ground_ahead(unsigned slot, Object *o)
{
    object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, HEIGHT_PROBE, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & 0x01u) != 0) {
        if (--o->work_d == 0) {
            reset_animation(o);
            o->state = 4;
        }
        return;
    }
    reset_animation(o);
    o->substate = 0;
    o->state = 5;
}

/*
 * @routine 07DB:78E FlagThenByState07DB78E
 * @routine 07DB:7B1 EnterState6IfFlagged
 * @routine 07DB:7BE LoadRecordTimer50
 * @routine 07DB:7C7 LandUnlessSlot54_07DB
 * @routine 07DB:7D9 WalkNearOrAttack07DB
 * @routine 07DC:0AE WalkFarOrRetreat07DB
 * @routine 07DC:0C8 AnimateThenFireOrWait
 * @routine 07DC:10B BySubstate07DAB90B
 * @routine 07DC:123 StartHopAtListEnd07DB
 * @routine 07DC:14A NextSubstateOnLanding07DB
 * @routine 07DC:155 State3AtListEnd07DB
 * @routine 07DC:16B BurstIntoSixPieces
 * WHAT IT DOES: The walker: enters state 6 when hit, and runs the handler of its state: 0 loads the record with a wait of $50; 1
 * lands (unless the object in slot $54 shows frame 4); 2 walks near and attacks within $4C; 3 walks far and retreats from $6C; 4
 * animates and fires a kind $23 at frame $32, or waits by the shot count; 5 hops (substates: start at its list's end, land, back to
 * state 3); 6 bursts into six kind $24 pieces and goes.
 * WAITS: no.
 */
void stage4_kind_22(unsigned slot)
{
    Object *o = &g.objects[slot];
    int found;

    if (o->hit_status & 0x80u)
        o->state = STATE_HIT_22;
    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->work_d = 0x50;
        break;
    case 1:
        if (g.objects[0x54].frame == 0x04)
            break;
        if (object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR)
            o->state++;
        break;
    case 2:
        walk_while_frame_changes(slot, o);
        o->work_e = o->facing_left;
        if (object_distance_x(slot).distance < 0x4C)
            o->state = 3;
        check_ground_ahead(slot, o);
        break;
    case 3:
        walk_while_frame_changes(slot, o);
        o->work_e = (uint8_t)(o->facing_left ^ 0x01u);
        if (object_distance_x(slot).distance >= 0x6C)
            o->state = 2;
        check_ground_ahead(slot, o);
        break;
    case 4:
        switch (step_facing_player_always(slot, 2)) {
        case FRAME_LIST_ENDED:
            reset_animation(o);
            o->state = 3;
            o->work_f++;
            o->work_d = stage4_a_bytes(S4A_FIRE_TIMERS)[o->work_f & 0x03u];
            break;
        case FRAME_CHANGED:
            if (o->frame != 0x32)
                break;
            found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
            if (found >= 0)
                object_start_at_place(0x23, slot, (unsigned)found);
            break;
        default: break;
        }
        break;
    case 5:
        switch (o->substate) {
        case 0:
            if (step_facing_player_always(slot, 4) != FRAME_LIST_ENDED)
                break;
            o->vx_hi = stage4_a_bytes(S4A_HOP_SPEEDS)[o->work_e];
            o->vy_hi = 0xFD;
            o->vx_lo = 0;
            o->vy_lo = 0;
            reset_animation(o);
            o->substate++;
            break;
        case 1:
            if (object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR)
                o->substate++;
            break;
        case 2:
            if (step_facing_player_always(slot, 6) != FRAME_LIST_ENDED)
                break;
            o->state = 3;
            reset_animation(o);
            o->substate = 0;
            break;
        default: break;
        }
        break;
    case 6:
        for (unsigned piece = 0; piece < 6; piece++) {
            const uint8_t *row = stage4_a_bytes(S4A_SIX_BURST) + (piece << 3);
            Object *p;

            found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
            if (found < 0)
                break;
            object_start_at_place(0x24, slot, (unsigned)found);
            p = &g.objects[found];
            p->facing_left = o->facing_left;
            p->work_d = row[0];
            p->work_e = row[1];
            p->vx_hi = row[2];
            p->vx_lo = row[3];
            p->vy_hi = row[4];
            p->vy_lo = row[5];
        }
        object_clear(slot);
        break;
    default: break;
    }
}
