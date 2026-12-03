/*
 * stage11_bat.c: stage 11's bat (kind $23: it hangs, charges at the player, swoops and climbs, and bursts into six pieces when hit)
 * and the pieces it throws (kind $24). The objects' overlay at sector 1179, its dispatcher at $B515 (the check $B53B and the state
 * table $B52D) and the check and table of $B8CB. Written from the reference C (src/rondo/object: checked_jump_b.c,
 * enemies_stage0b_temp.c, calls_b25.c, calls_b19.c, stage0b_objects_c.c, state_countdown.c, check_jump_b.c, include/enemy_objects.h).
 * The same monster as stage 4's kind $20 (07DB:2EB) with this overlay's own tables, plain sounds (SoundCommand: no first-screen test)
 * and its own states.
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage11_tables.h"
#include "math/math.h"
#include "object/stage11.h"

#define SLOT_FIRST_FREE 0x30u
#define SLOT_END_FREE 0x40u
#define PIECE_KIND 0x24
#define PIECES 6u
#define SOUND_BURST 0x8Bu
#define SOUND_WING 0x22u
#define STATE_BURST 6u

/* The bat's own state, at the original's places (work_d to work_k). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames it waits or flies */
    uint8_t beats;                      /* place 1 (work_e): the speeds it has taken (counted up; nothing reads it) */
    uint8_t unused_2_3[2];
    uint8_t ticks;                      /* place 4 (work_h): frames it has run, counted up always; its low bits time the wing sound */
    uint8_t speed_row;                  /* place 5 (work_i): the row of the table its speeds come from */
    uint8_t rise_to;                    /* place 6 (work_j): the low byte of Y where it stops rising */
    uint8_t facing_kept;                /* place 7 (work_k): its facing when it turned away */
} Stage11Bat;
OBJECT_OWN_FITS(Stage11Bat);

/* The piece it throws (kind $24): the bat's pieces start with the first two bytes of a row of the table. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it moves on its circle */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
    uint8_t angle;                      /* place 2 (work_f): its angle on the circle */
} Stage11BatPiece;
OBJECT_OWN_FITS(Stage11BatPiece);

enum BatState { BAT_LOAD, BAT_CHARGE, BAT_PICK, BAT_WALK, BAT_COURSE, BAT_WAIT, BAT_BECOME };
enum BatCourse { COURSE_TURN, COURSE_FLY, COURSE_SWOOP, COURSE_LEVEL };

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 117B:5F5 StepFramesFacingPlayerD
 * WHAT IT DOES: Turns the object to face the player and steps its animation along the list the table at $B60A names by `number`
 * (the original's offset into it, twice the entry).
 * WAITS: no.
 */
static FrameStep step_facing_player(unsigned slot, unsigned number)
{
    Object *o = &g.objects[slot];

    o->facing_left = object_side_of_player(slot) & 0x01u;
    return object_step_frames(slot, stage11_list_by_word(S11_BAT_LISTS, number >> 1));
}

/*
 * @routine 117B:560 SpawnSixPiecesB
 * WHAT IT DOES: Starts up to six objects of kind $24 at the object's place, each in a free slot from $30, giving each its work_d,
 * work_e and its X and Y speeds' high bytes from a row of four of the table at $B596; it stops when no slot is free.
 * WAITS: no.
 */
static void spawn_six_pieces(unsigned slot)
{
    const uint8_t *table = stage11_bytes(S11_BAT_SIX_PIECES);

    for (unsigned piece = 0; piece < PIECES; piece++) {
        int found = object_find_free(SLOT_FIRST_FREE, SLOT_END_FREE);
        Object *p;
        Stage11BatPiece *view;

        if (found < 0)
            return;
        object_start_at_place(PIECE_KIND, slot, (unsigned)found);
        p = &g.objects[found];
        view = OBJECT_OWN(Stage11BatPiece, p);
        view->wait = table[piece << 2];
        view->life = table[(piece << 2) + 1u];
        object_set_vx_high(p, table[(piece << 2) + 2u]);
        object_set_vy_high(p, table[(piece << 2) + 3u]);
    }
}

/*
 * @routine 117B:53B BurstWhenFlaggedHitB
 * WHAT IT DOES: When the object is not yet in state 6 and bit 7 of its hit status is set, plays sound $8B, spawns its six pieces,
 * stops its hit box and its animation and enters state 6.
 * WAITS: no.
 */
static void burst_when_flagged_hit(unsigned slot, Object *o)
{
    if (o->state == STATE_BURST || (o->hit_status & 0x80u) == 0)
        return;
    sound_play(SOUND_BURST);
    spawn_six_pieces(slot);
    o->hitbox_on = 0;
    restart_animation(o);
    o->state = STATE_BURST;
}

/*
 * @routine 117B:5AE ChargeWhenPlayerNearB
 * WHAT IT DOES: Animates the object facing the player (list 0). On the first screen across and down, with the player under $78
 * away along X, it stops its animation, keeps bit 7 of its scroll byte, takes an X speed (high byte) by its facing from the table at
 * $B5F3 and a Y speed (high byte) of 2, sets work_j to $48 plus five bits of the player's distance sum and enters state 4, substate 2.
 * WAITS: no.
 */
static void charge_when_player_near(unsigned slot, Object *o)
{
    (void)step_facing_player(slot, 0);
    if ((object_x_screen(o) | object_y_screen(o)) != 0)
        return;
    if (object_distance_x(slot).distance >= 0x78)
        return;
    restart_animation(o);
    o->scroll_band &= 0x80;
    object_set_vx_high(o, stage11_bytes(S11_BAT_CHARGE_X)[o->facing_left]);
    object_set_vy_high(o, 0x02);
    OBJECT_OWN(Stage11Bat, o)->rise_to = (uint8_t)((object_player_distance_sum(slot, false) & 0x1Fu) + 0x48u);
    o->state = BAT_COURSE;
    o->substate = COURSE_SWOOP;
}

/*
 * @routine 117B:63D PickStateByPlayerDistanceC
 * WHAT IT DOES: Clears the substate, then: an object off the first screen across goes to state 3; one off it down goes to state 4;
 * one on it takes a state from the table at $B663 by the low nibble of the player's distance sum.
 * WAITS: no.
 */
static void pick_state_by_distance(unsigned slot, Object *o)
{
    o->substate = 0;
    if (object_x_screen(o) != 0) {
        o->state = BAT_WALK;
        return;
    }
    if (object_y_screen(o) != 0) {
        o->state = BAT_COURSE;
        return;
    }
    o->state = stage11_bytes(S11_BAT_STATE_BY_DISTANCE)[object_player_distance_sum(slot, false) & 0x0Fu];
}

/*
 * @routine 117B:6B6 PickSpeedAndTurnFromTable
 * WHAT IT DOES: Sets the X and Y speeds from the row of four the table at $B6E2 holds by work_i (X low, X high, Y low, Y high), adds
 * one to work_e and turns the X speed round when the player is to its left.
 * WAITS: no.
 */
static void pick_speed_and_turn(unsigned slot, Object *o)
{
    Stage11Bat *b = OBJECT_OWN(Stage11Bat, o);
    const uint8_t *row = stage11_bytes(S11_BAT_PICK_SPEEDS) + (uint8_t)(b->speed_row << 2);

    o->vx = (int16_t)object_word(row[1], row[0]);
    o->vy = (int16_t)object_word(row[3], row[2]);
    b->beats++;
    if (object_side_of_player(slot) & 0x01u)
        object_negate_velocity_x(slot);
}

/*
 * @routine 117B:68D TurnAround117B
 * WHAT IT DOES: Keeps its facing in work_k, takes work_i from the low nibble of the player's distance sum, takes that row's speeds
 * (PickSpeedAndTurnFromTable), turns both back, halves them, waits $0C and goes on to the next substate.
 * WAITS: no.
 */
static void turn_around(unsigned slot, Object *o)
{
    Stage11Bat *b = OBJECT_OWN(Stage11Bat, o);

    b->facing_kept = o->facing_left;
    b->speed_row = (uint8_t)(object_player_distance_sum(slot, false) & 0x0Fu);
    pick_speed_and_turn(slot, o);
    object_negate_velocity_x(slot);
    object_negate_velocity_y(slot);
    object_halve_velocity(o);
    b->wait = 0x0C;
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 117C:001 SoundEveryFourthFrameC
 * WHAT IT DOES: Plays sound $22 on the frames when the low two bits of work_h are zero.
 * WAITS: no.
 */
static void sound_every_fourth_frame(const Object *o)
{
    if ((OBJECT_OWN(const Stage11Bat, o)->ticks & 0x03u) == 0)
        sound_play(SOUND_WING);
}

/*
 * @routine 117B:737 AnimateMoveThenSetUpNextStepB
 * WHAT IT DOES: Animates the object facing the player (list 4), moves it, and counts work_d down; at zero it plays sound $8B, picks a
 * speed and turn, sets work_j to $58 plus six bits of the player's distance sum, stops its animation and goes on to the next
 * substate.
 * WAITS: no.
 */
static void animate_move_then_set_up(unsigned slot, Object *o)
{
    Stage11Bat *b = OBJECT_OWN(Stage11Bat, o);

    (void)step_facing_player(slot, 4);
    object_apply_velocity(slot);
    if (--b->wait != 0)
        return;
    sound_play(SOUND_BURST);
    pick_speed_and_turn(slot, o);
    b->rise_to = (uint8_t)((object_player_distance_sum(slot, false) & 0x3Fu) + 0x58u);
    restart_animation(o);
    o->substate++;
}

/*
 * @routine 117B:7CC ClampSpeedX117B
 * WHAT IT DOES: Keeps the X speed within -2 to 2 pixels: a high byte of 2 or more becomes 2, a negative one below $FE becomes $FE,
 * and then the fraction is cleared.
 * WAITS: no.
 */
static void clamp_speed_x(Object *o)
{
    uint8_t whole = (uint8_t)((uint16_t)o->vx >> 8);

    if ((whole & 0x80u) == 0) {
        if (whole < 0x02)
            return;
        o->vx = 0x0200;
    } else {
        if (whole >= 0xFE)
            return;
        o->vx = (int16_t)0xFE00;
    }
}

/*
 * @routine 117B:7F1 CapRiseSpeed117B
 * WHAT IT DOES: When the Y speed's high byte is below $FE as an unsigned byte, the Y speed becomes $FD00 (3 pixels up a frame).
 * WAITS: no.
 */
static void cap_rise_speed(Object *o)
{
    if ((uint8_t)((uint16_t)o->vy >> 8) < 0xFE)
        o->vy = (int16_t)0xFD00;
}

/*
 * @routine 117B:761 SwoopAndClimb117B
 * WHAT IT DOES: Moves, is pulled toward the player by the table at $B7C8 (its X speed held within 2), and eases its Y speed by $10.
 * While that is not yet negative it flies with list 4, frame 4 when it moves away from him. Once climbing, its climb held at 3, with
 * list 4 and the wing sound, until on the first screen down it is above Y work_j, when it goes on to the next substate.
 * WAITS: no.
 */
static void swoop_and_climb(unsigned slot, Object *o)
{
    const uint8_t *pulls = stage11_bytes(S11_BAT_PULLS);
    unsigned side;

    object_apply_velocity(slot);
    side = object_side_of_player(slot) & 0x01u;
    o->vx = (int16_t)(o->vx + object_word(pulls[(side << 1) + 1u], pulls[side << 1]));
    clamp_speed_x(o);
    o->vy = (int16_t)(o->vy - 0x10);
    if (o->vy >= 0) {
        (void)step_facing_player(slot, 4);
        if ((((unsigned)(o->vx < 0)) ^ side) != 0)
            o->frame = 0x04;
        return;
    }
    cap_rise_speed(o);
    (void)step_facing_player(slot, 4);
    sound_every_fourth_frame(o);
    if (object_y_screen(o) != 0)
        return;
    if (object_y_low(o) >= OBJECT_OWN(Stage11Bat, o)->rise_to)
        return;
    o->substate++;
}

/*
 * @routine 117C:00E FlyTillLevel117C
 * WHAT IT DOES: Flies with list 4 and the wing sound and moves; on the first screen down, above Y $10, or (on even frames) with its
 * speeds halved down to 0 or -1, it goes to state 5, substate 0.
 * WAITS: no.
 */
static void fly_till_level(unsigned slot, Object *o)
{
    (void)step_facing_player(slot, 4);
    sound_every_fourth_frame(o);
    object_apply_velocity(slot);
    if (object_y_screen(o) != 0)
        return;
    if (object_y_low(o) >= 0x10) {
        if (OBJECT_OWN(Stage11Bat, o)->ticks & 0x01u)
            return;
        object_halve_velocity(o);
        if (o->vy != 0 && o->vy != -1)
            return;
    }
    o->state = BAT_WAIT;
    o->substate = 0;
}

/*
 * @routine 117C:04A TurnOnRandomBeatWalkC
 * @routine 117C:087 TurnOnRandomBeatWalkFollowC
 * WHAT IT DOES: A walk that turns on a random beat: at its first step it takes an X speed (high, low) by the player's side from the
 * table at $B87B and a random wait from the eight at $B87F, stops its animation and counts work_e on; after that it animates facing
 * the player (list 2), counts the wait down and moves along X; at zero it goes to state 5, substate 0.
 * WAITS: no.
 */
static void walk_on_random_beat(unsigned slot, Object *o)
{
    Stage11Bat *b = OBJECT_OWN(Stage11Bat, o);
    const uint8_t *speeds = stage11_bytes(S11_BAT_WALK_SPEEDS);

    if (o->substate == 0) {
        unsigned y = (unsigned)(object_side_of_player(slot) & 0x01u) << 1;

        o->vx = (int16_t)object_word(speeds[y], speeds[y + 1u]);
        b->wait = stage11_bytes(S11_BAT_WALK_TIMERS)[next_random(g.random) & 0x07u];
        restart_animation(o);
        b->beats++;
        o->substate++;
        return;
    }
    (void)step_facing_player(slot, 2);
    if (--b->wait != 0) {
        object_apply_velocity_x(slot);
        return;
    }
    o->state = BAT_WAIT;
    o->substate = 0;
}

/*
 * @routine 117C:09D WaitThenState2C
 * WHAT IT DOES: A two-step wait: the first pass sets work_d to $1C and goes on; after that it animates facing the player (list 2)
 * and counts the wait down; at zero the object enters state 2.
 * WAITS: no.
 */
static void wait_then_state_2(unsigned slot, Object *o)
{
    Stage11Bat *b = OBJECT_OWN(Stage11Bat, o);

    if (o->substate == 0) {
        b->wait = 0x1C;
        o->substate++;
        return;
    }
    (void)step_facing_player(slot, 2);
    if (--b->wait == 0)
        o->state = BAT_PICK;
}

/*
 * @routine 117C:0BB BecomeType9CWhenAnimationEndsB
 * WHAT IT DOES: Animates the object facing the player (list 8); when the list has ended it becomes kind $9C, state 0.
 * WAITS: no.
 */
static void become_9c_when_animation_ends(unsigned slot, Object *o)
{
    if (step_facing_player(slot, 8) != FRAME_LIST_ENDED)
        return;
    o->kind = 0x9C;
    o->state = 0;
}

/*
 * @routine 117B:515 CheckedJump117B515
 * @routine 117B:673 JumpByPhaseTable117B673 (the table at $B685: substates 0 to 3)
 * WHAT IT DOES: Kind $23. Counts work_h on, bursts when hit, and runs the handler of its state (the table at $B52D): 0 its record; 1
 * charges when the player is near; 2 picks a state by his distance; 3 walks on a random beat; 4 by substate turns around, flies and
 * sets up, swoops and climbs, flies till level; 5 waits; 6 becomes kind $9C when its animation ends.
 * WAITS: no.
 */
void stage11_kind_23(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage11Bat, o)->ticks++;
    burst_when_flagged_hit(slot, o);
    switch (o->state) {
    case BAT_LOAD: (void)object_load_record(slot); break;
    case BAT_CHARGE: charge_when_player_near(slot, o); break;
    case BAT_PICK: pick_state_by_distance(slot, o); break;
    case BAT_WALK: walk_on_random_beat(slot, o); break;
    case BAT_COURSE:
        switch (o->substate) {
        case COURSE_TURN: turn_around(slot, o); break;
        case COURSE_FLY: animate_move_then_set_up(slot, o); break;
        case COURSE_SWOOP: swoop_and_climb(slot, o); break;
        case COURSE_LEVEL: fly_till_level(slot, o); break;
        default: break;
        }
        break;
    case BAT_WAIT: wait_then_state_2(slot, o); break;
    case BAT_BECOME: become_9c_when_animation_ends(slot, o); break;
    default: break;
    }
}

#define PIECE_SPEED 0x0100
#define PIECE_ANGLE_START 0x40
#define PIECE_BACK_END 0xE0
#define PIECE_FORWARD_END 0xA0
#define PIECE_TURN 4u
#define PIECE_GONE 4u
#define DEBRIS_KIND 0x9B

/*
 * @routine 117C:0CB CheckThenJump117C0CB
 * @routine 117C:0F5 LoadRecordStartAngle40B
 * @routine 117C:101 CountdownNextStateE
 * @routine 117C:10A OrbitStepBack117C
 * @routine 117C:12F OrbitStepForward117C
 * @routine 117C:154 ChangeToType9BB
 * WHAT IT DOES: Kind $24, the piece the bat throws. Its check ($B8EA) counts work_e down to state 4; the handler of its state (the table at
 * $B8E0): 0 loads the record, moves and takes angle $40 (work_f); 1 counts work_d out and goes on; 2 moves on a circle by the angle
 * (radius 1.0), the angle turning back by 4, and at $E0 takes $40 and goes on; 3 the same forward (at $A0, back a state); 4 becomes
 * kind $9B.
 * WAITS: no.
 */
void stage11_kind_24(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage11BatPiece *p = OBJECT_OWN(Stage11BatPiece, o);

    if (--p->life == 0)
        o->state = PIECE_GONE;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        object_apply_velocity(slot);
        p->angle = PIECE_ANGLE_START;
        break;
    case 1:
        if (--p->wait == 0)
            o->state++;
        break;
    case 2:
        object_set_velocity_from_angle(o, p->angle, PIECE_SPEED);
        object_apply_velocity(slot);
        p->angle = (uint8_t)(p->angle - PIECE_TURN);
        if (p->angle != PIECE_BACK_END)
            break;
        p->angle = PIECE_ANGLE_START;
        o->state++;
        break;
    case 3:
        object_set_velocity_from_angle(o, p->angle, PIECE_SPEED);
        object_apply_velocity(slot);
        p->angle = (uint8_t)(p->angle + PIECE_TURN);
        if (p->angle != PIECE_FORWARD_END)
            break;
        p->angle = PIECE_ANGLE_START;
        o->state--;
        break;
    case 4:
        o->kind = DEBRIS_KIND;
        o->state = 0;
        break;
    default: break;
    }
}
