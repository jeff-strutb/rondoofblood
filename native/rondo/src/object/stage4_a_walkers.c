/*
 * stage4_a_walkers.c: stage 4's kinds $20 (the bat that charges: the record's CountCheckThenByState07DB, 07DB:2EB, and what its seven
 * states and their substates call), $21 (the piece it throws, 07DB:6FC) and $22 (the walker that shoots and bursts, 07DB:78E).
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage4_a_tables.h"
#include "math/math.h"
#include "object/lob.h"
#include "object/object.h"
#include "object/stage4.h"
#include "object/stage4_a.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define HEIGHT_PROBE 4u
#define SOUND_BURST 0x8Bu
#define STATE_HIT_20 6u                 /* the state a hit sends $20 to (it bursts) */
#define STATE_HIT_22 6u

/* ---- the kinds' own state: one typed view a kind, each name below the view's field for the kinds' code ---- */

/* Kind $20, the bat that charges. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames it waits or hovers */
    uint8_t beats;                      /* the speeds it has taken (counted up; nothing reads it) */
    uint8_t unused[2];
    uint8_t ticks;                      /* frames it has run, counted up always; its low bits time the sound */
    uint8_t speed_row;                  /* the row of the table its speeds come from (the distance sum's low nibble) */
    uint8_t rise_to;                    /* the Y, in whole pixels, where it stops rising */
    uint8_t facing_kept;                /* its facing when it sprang away */
} ChargingBat;
OBJECT_OWN_FITS(ChargingBat);
OBJECT_OWN_PLACE(ChargingBat, ticks, 4);
#define BAT_WAIT(o) (OBJECT_OWN(ChargingBat, o)->wait)
#define BAT_BEATS(o) (OBJECT_OWN(ChargingBat, o)->beats)
#define BAT_TICKS(o) (OBJECT_OWN(ChargingBat, o)->ticks)
#define BAT_SPEED_ROW(o) (OBJECT_OWN(ChargingBat, o)->speed_row)
#define BAT_RISE_TO(o) (OBJECT_OWN(ChargingBat, o)->rise_to)
#define BAT_FACING_KEPT(o) (OBJECT_OWN(ChargingBat, o)->facing_kept)
/* Kind $21, the piece it throws, and kind $22, the walker: three counts each. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the piece: frames it holds before it circles; the walker: frames to the next move */
    uint8_t second;                     /* the piece: frames to its end, counted down from the start; the walker: which way it goes,
                                           its facing or the other (indexes the speed tables) */
    uint8_t third;                      /* the piece: the angle it circles at; the walker: the shots it has fired (the low two bits
                                           pick the next wait) */
} Stage4Walker;
OBJECT_OWN_FITS(Stage4Walker);
#define PIECE_WAIT(o) (OBJECT_OWN(Stage4Walker, o)->wait)
#define PIECE_LIFE(o) (OBJECT_OWN(Stage4Walker, o)->second)
#define PIECE_ANGLE(o) (OBJECT_OWN(Stage4Walker, o)->third)
#define WALKER_WAIT(o) (OBJECT_OWN(Stage4Walker, o)->wait)
#define WALKER_WAY(o) (OBJECT_OWN(Stage4Walker, o)->second)
#define WALKER_SHOTS(o) (OBJECT_OWN(Stage4Walker, o)->third)

static void reset_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* The list a step takes, by its number: the word table's entry (the number is the entry of the table: the original used its byte offset, twice the entry).
   @routine 07DB:3ED StepFramesFacingPlayer */
static FrameStep step_facing_player(unsigned slot, unsigned number)
{
    Object *o = &g.objects[slot];

    if (o->state >= 2)
        o->facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage4_a_facing_list(number));
}

/* @routine 07DC:017 StepFramesFacingPlayerAlways: as step_facing_player without the state test and with the other table. */
static FrameStep step_facing_player_always(unsigned slot, unsigned number)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage4_a_always_list(number));
}

/*
 * @routine 07DB:4E7 PickSpeedAndTurnFromTableB
 * WHAT IT DOES: Sets the object's X and Y speeds from a table of four-byte rows (BAT_SPEED_ROW picks the row), adds one to BAT_BEATS, and
 * reverses its X speed when the player is on its left.
 * WAITS: no.
 */
static void pick_speed_and_turn(unsigned slot, Object *o)
{
    Stage4Velocity speed = stage4_a_pick_speed(BAT_SPEED_ROW(o));

    o->vx = speed.vx;
    o->vy = speed.vy;
    BAT_BEATS(o)++;
    if (object_left_of_player(slot))
        object_negate_velocity_x(slot);
}

/*
 * @routine 07DB:336 SpawnSixPiecesA
 * WHAT IT DOES: Starts up to six kind $21 objects at the place, each in a free slot from $30, with its PIECE_WAIT, PIECE_LIFE, X and Y speed
 * high from a row of four of a table; stops when no slot is free.
 * WAITS: no.
 */
static void spawn_six_pieces(unsigned slot)
{
    for (unsigned piece = 0; piece < STAGE4_SIX_PIECES; piece++) {
        int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        Stage4SixPiece row = stage4_a_six_piece(piece);
        Object *p;

        if (found < 0)
            return;
        object_start_at_place(0x21, slot, (unsigned)found);
        p = &g.objects[found];
        PIECE_WAIT(p) = row.wait;
        PIECE_LIFE(p) = row.life;
        p->vx = row.vx;                         /* a slot just emptied: the speeds' fractions are zero */
        p->vy = row.vy;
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
    if (object_px_x(o) >= 0x100) {
        o->state = 3;
        return;
    }
    if (object_px_y(o) >= 0x100) {
        o->state = 4;
        return;
    }
    o->state = stage4_a_state_by_distance(object_player_distance_sum(slot) & 0x0Fu);
}

/*
 * @routine 07DB:398 ChargeWhenPlayerNear
 * WHAT IT DOES: Animates the object facing the player (list 0). With bit 7 of its start argument clear and the player under $68
 * away along X, it stops its animation, keeps bit 7 of its scroll byte, takes an X speed by its facing and a Y speed by its start
 * argument, sets BAT_RISE_TO to $48 plus five bits of the player's distance sum and enters state 4, substate 2.
 * WAITS: no.
 */
static void charge_when_player_near(unsigned slot, Object *o)
{

    step_facing_player(slot, 0);
    if ((o->start_arg & 0x80u) != 0 || object_distance_x(slot).distance >= 0x68)
        return;
    reset_animation(o);
    o->scroll_band &= 0x80;
    /* Whole: state 1 is reached only from state 0 (object_load_record), the bat is started by the stream alone (an emptied slot), and
       state 0 does not touch the speeds: its X speed is 0, fraction too, here. */
    o->vx = stage4_a_charge_x(o->facing_left);
    o->vy = stage4_a_charge_y(o->start_arg);
    BAT_RISE_TO(o) = (uint8_t)((object_player_distance_sum(slot) & 0x1Fu) + 0x48u);
    o->state = 4;
    o->substate = 2;
}

/* @routine 07DB:622 ThrowUpward: throws an object upward at 3 pixels a frame, unless it is already rising slowly. */
static void throw_upward(Object *o)
{
    if ((uint16_t)o->vy >= 0xFE00u)
        return;
    o->vy = (int16_t)0xFD00;
}

/* @routine 07DB:632 SoundEveryFourthFrameB: sound $22, on the first screen, on the frames when BAT_TICKS's low two bits are zero. */
static void sound_every_fourth_frame(unsigned slot, const Object *o)
{
    if ((BAT_TICKS(o) & 0x03u) == 0)
        object_sound_if_on_first_screen(0x22, slot);
}

/* @routine 07DB:5FD ClampSpeedXToTwo: keeps the X speed from passing 2 pixels a frame either way. */
static void clamp_speed_x_to_two(Object *o)
{
    if (o->vx < 0) {
        if (o->vx >= -0x0200)           /* the whole part $FE or $FF */
            return;
        o->vx = (int16_t)0xFE00;
    } else {
        if (o->vx < 0x0200)             /* the whole part 0 or 1 */
            return;
        o->vx = 0x0200;
    }
}

/*
 * @routine 07DB:4BE SpringAway07DB
 * WHAT IT DOES: Keeps the facing in BAT_FACING_KEPT, picks a row from the distance to the player and takes its speeds, turns both back, halves
 * them, waits $0C and goes to the next substate.
 * WAITS: no.
 */
static void spring_away(unsigned slot, Object *o)
{
    BAT_FACING_KEPT(o) = o->facing_left;
    BAT_SPEED_ROW(o) = (uint8_t)(object_player_distance_sum(slot) & 0x0Fu);
    pick_speed_and_turn(slot, o);
    object_negate_velocity_x(slot);
    object_negate_velocity_y(slot);
    object_halve_velocity(o);
    BAT_WAIT(o) = 0x0C;
    reset_animation(o);
    o->substate++;
}

/*
 * @routine 07DB:568 AnimateMoveThenSetUpNextStep
 * WHAT IT DOES: Animates the object facing the player (list 4), moves it, and counts BAT_WAIT down; at zero it plays sound $8B (first
 * screen only), picks a speed and turn, sets BAT_RISE_TO to $58 plus six bits of the player's distance sum, stops its animation and
 * goes to the next substate.
 * WAITS: no.
 */
static void animate_move_then_set_up(unsigned slot, Object *o)
{
    step_facing_player(slot, 2);
    object_apply_velocity(slot);
    if (--BAT_WAIT(o) != 0)
        return;
    object_sound_if_on_first_screen(SOUND_BURST, slot);
    pick_speed_and_turn(slot, o);
    BAT_RISE_TO(o) = (uint8_t)((object_player_distance_sum(slot) & 0x3Fu) + 0x58u);
    reset_animation(o);
    o->substate++;
}

/*
 * @routine 07DB:592 ChaseAndRise07DB
 * WHAT IT DOES: Moves, accelerates toward the player (clamped to 2), and rises faster. While moving down, steps its list and shows
 * frame $4A when moving toward the player; once moving up, throws upward and sounds, and at the height in BAT_RISE_TO goes to the
 * next substate.
 * WAITS: no.
 */
static void chase_and_rise(unsigned slot, Object *o)
{
    unsigned side;

    object_apply_velocity(slot);
    side = object_left_of_player(slot);
    o->vx = (int16_t)(o->vx + stage4_a_pull(side));
    clamp_speed_x_to_two(o);
    o->vy = (int16_t)(o->vy - 0x10);
    if (o->vy >= 0) {
        step_facing_player(slot, 2);
        if ((((unsigned)(o->vx < 0) ^ side) & 0x01u) != 0)
            o->frame = 0x4A;
        return;
    }
    throw_upward(o);
    step_facing_player(slot, 2);
    sound_every_fourth_frame(slot, o);
    if (object_px_y(o) >= 0x100)
        return;
    if (object_px_y_in_screen(o) >= BAT_RISE_TO(o))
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
    step_facing_player(slot, 2);
    sound_every_fourth_frame(slot, o);
    object_apply_velocity(slot);
    if (object_px_y(o) >= 0x100)
        return;
    if (object_px_y_in_screen(o) >= 0x10) {
        if (BAT_TICKS(o) & 0x01u)
            return;
        object_halve_velocity(o);
        if (o->vy != 0 && o->vy != -1)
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
    if (o->substate == 0) {
        o->vx = stage4_a_walk_speed(object_left_of_player(slot));
        BAT_WAIT(o) = stage4_a_walk_timer(next_random(&g.random) & 0x07u);
        reset_animation(o);
        BAT_BEATS(o)++;
        o->substate++;
        return;
    }
    step_facing_player(slot, 1);
    if (--BAT_WAIT(o) != 0) {
        object_apply_velocity_x(slot);
        return;
    }
    o->state = 5;
    o->substate = 0;
}

/*
 * @routine 07DB:6CE WaitThenState2
 * WHAT IT DOES: A two-step wait: the first time (substate 0) it sets BAT_WAIT to $1C and goes on; after that it animates facing the
 * player (list 2) and counts the wait down; at zero the object enters state 2.
 * WAITS: no.
 */
static void wait_then_state_2(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        BAT_WAIT(o) = 0x1C;
        o->substate++;
        return;
    }
    step_facing_player(slot, 1);
    if (--BAT_WAIT(o) == 0)
        o->state = 2;
}

/* @routine 07DB:6EC BecomeType9CWhenAnimationEnds: animates (list 8, facing the player); when the list has ended it becomes kind $9C. */
static void become_9c_when_animation_ends(unsigned slot, Object *o)
{
    if (step_facing_player(slot, 4) != FRAME_LIST_ENDED)
        return;
    o->kind = 0x9C;
    o->state = 0;
}

/*
 * @routine 07DB:2EB CountCheckThenByState07DB
 * @routine 07DB:384 LoadRecordFacingAndRandomFrame
 * @routine 07DB:4A4 BySubstate07DAB4A4
 * WHAT IT DOES: Counts BAT_TICKS up, bursts when hit, and runs the handler of its state: 0 loads the record with the facing bit 0 of its
 * start argument and a random animation step; 1 charges when the player is near; 2 picks a state by the player's distance; 3 walks
 * on a random beat; 4 springs away, animates and moves, chases and rises, then hovers (by substate); 5 waits; 6 (hit) becomes
 * kind $9C when its animation ends.
 * WAITS: no.
 */
void stage4_kind_20(unsigned slot)
{
    Object *o = &g.objects[slot];

    BAT_TICKS(o)++;
    burst_when_flagged_hit(slot, o);
    switch (o->state) {
    case 0:
        object_load_record(slot);
        o->facing_left = o->start_arg & 0x01u;
        o->anim_step = (uint8_t)(next_random(&g.random) & 0x0Fu);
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
        /* The original's table has 4 entries (0 to 3), each named by a case above; a substate past them indexes code bytes there, so the
         * original has no handler for it. */
        default:
            fprintf(stderr, "rondo: stage4_kind_20: substate %u is past its table of 4 entries\n", (unsigned)(o->substate));
            exit(1);
        }
        break;
    case 5: wait_then_state_2(slot, o); break;
    case 6: become_9c_when_animation_ends(slot, o); break;
    /* The original's table has 7 entries (0 to 6), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_20: state %u is past its table of 7 entries\n", (unsigned)(o->state));
        exit(1);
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
 * WHAT IT DOES: The piece the bat throws: counts PIECE_LIFE down to state 4 and runs the handler of its state: 0 loads the record, moves
 * and takes angle $40; 1 counts PIECE_WAIT out and goes on; 2 moves on a circle by the angle (radius 1.0), the angle turning back by
 * 4, and at $E0 takes $40 and goes on; 3 the same forward (at $A0, back a state); 4 becomes kind $9B.
 * WAITS: no.
 */
void stage4_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--PIECE_LIFE(o) == 0)
        o->state = 4;
    switch (o->state) {
    case 0:
        object_load_record(slot);
        object_apply_velocity(slot);
        PIECE_ANGLE(o) = 0x40;
        break;
    case 1:
        if (--PIECE_WAIT(o) == 0)
            o->state++;
        break;
    case 2:
        object_set_velocity_from_angle(o, PIECE_ANGLE(o), 0x0100);
        object_apply_velocity(slot);
        PIECE_ANGLE(o) = (uint8_t)(PIECE_ANGLE(o) - 4u);
        if (PIECE_ANGLE(o) != 0xE0)
            break;
        PIECE_ANGLE(o) = 0x40;
        o->state++;
        break;
    case 3:
        object_set_velocity_from_angle(o, PIECE_ANGLE(o), 0x0100);
        object_apply_velocity(slot);
        PIECE_ANGLE(o) = (uint8_t)(PIECE_ANGLE(o) + 4u);
        if (PIECE_ANGLE(o) != 0xA0)
            break;
        PIECE_ANGLE(o) = 0x40;
        o->state--;
        break;
    case 4:
        o->kind = 0x9B;
        o->state = 0;
        break;
    /* The original's table has 5 entries (0 to 4), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_21: state %u is past its table of 5 entries\n", (unsigned)(o->state));
        exit(1);
    }
}

/*
 * @routine 07DB:7F1 WalkWhileFrameChanges
 * WHAT IT DOES: Animates the object facing the player (always) and, on the frames where the picture changed, gives it an X speed
 * high byte from a table by WALKER_WAY and moves it along X.
 * WAITS: no.
 */
static void walk_while_frame_changes(unsigned slot, Object *o)
{
    if (step_facing_player_always(slot, 0) != FRAME_CHANGED)
        return;
    /* Whole: the walker is started by the stream alone (an emptied slot) and its X speed is only ever written from the whole tables
       (this, the hop's) or zeroed by the landing; object_apply_velocity does not change it, so its fraction is always 0. */
    o->vx = stage4_a_walk_x(WALKER_WAY(o));
    object_apply_velocity_x(slot);
}

/*
 * @routine 07DC:078 CheckGroundAhead07DB
 * @routine 07DC:09D CountdownStopThenState4
 * WHAT IT DOES: Without solid ground ahead and below (the three columns of the floor probe must all say floor), goes to state 5
 * with its animation restarted; otherwise counts WALKER_WAIT down to state 4 (the animation stopped).
 * WAITS: no.
 */
static void check_ground_ahead(unsigned slot, Object *o)
{
    object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, HEIGHT_PROBE, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & 0x01u) != 0) {
        if (--WALKER_WAIT(o) == 0) {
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
        WALKER_WAIT(o) = 0x50;
        break;
    case 1:
        if (g.objects[0x54].frame == 0x04)
            break;
        if (object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR)
            o->state++;
        break;
    case 2:
        walk_while_frame_changes(slot, o);
        WALKER_WAY(o) = o->facing_left;
        if (object_distance_x(slot).distance < 0x4C)
            o->state = 3;
        check_ground_ahead(slot, o);
        break;
    case 3:
        walk_while_frame_changes(slot, o);
        WALKER_WAY(o) = (uint8_t)(o->facing_left ^ 0x01u);
        if (object_distance_x(slot).distance >= 0x6C)
            o->state = 2;
        check_ground_ahead(slot, o);
        break;
    case 4:
        switch (step_facing_player_always(slot, 1)) {
        case FRAME_LIST_ENDED:
            reset_animation(o);
            o->state = 3;
            WALKER_SHOTS(o)++;
            WALKER_WAIT(o) = stage4_a_fire_timer(WALKER_SHOTS(o) & 0x03u);
            break;
        case FRAME_CHANGED:
            if (o->frame != 0x32)
                break;
            found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
            if (found >= 0)
                object_start_at_place(0x23, slot, (unsigned)found);
            break;
        case FRAME_HELD:
            break;
        }
        break;
    case 5:
        switch (o->substate) {
        case 0:
            if (step_facing_player_always(slot, 2) != FRAME_LIST_ENDED)
                break;
            o->vx = stage4_a_hop_speed(WALKER_WAY(o));
            o->vy = (int16_t)0xFD00;
            reset_animation(o);
            o->substate++;
            break;
        case 1:
            if (object_stop_on_landing(slot, HEIGHT_PROBE, true, false) & PROBE_FLOOR)
                o->substate++;
            break;
        case 2:
            if (step_facing_player_always(slot, 3) != FRAME_LIST_ENDED)
                break;
            o->state = 3;
            reset_animation(o);
            o->substate = 0;
            break;
        /* The original's table has 3 entries (0 to 2), each named by a case above; a substate past them indexes code bytes there, so the
         * original has no handler for it. */
        default:
            fprintf(stderr, "rondo: stage4_kind_22: substate %u is past its table of 3 entries\n", (unsigned)(o->substate));
            exit(1);
        }
        break;
    case 6:
        for (unsigned piece = 0; piece < STAGE4_SIX_PIECES; piece++) {
            Stage4Burst row = stage4_a_burst(piece);
            Object *p;

            found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
            if (found < 0)
                break;
            object_start_at_place(0x24, slot, (unsigned)found);
            p = &g.objects[found];
            p->facing_left = o->facing_left;
            OBJECT_OWN(Faller, p)->list = row.list;
            OBJECT_OWN(Faller, p)->wait = row.wait;
            p->vx = row.vx;
            p->vy = row.vy;
        }
        object_clear(slot);
        break;
    /* The original's table has 7 entries (0 to 6), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_22: state %u is past its table of 7 entries\n", (unsigned)(o->state));
        exit(1);
    }
}
