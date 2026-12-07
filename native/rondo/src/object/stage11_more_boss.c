/*
 * stage11_more_boss.c: stage 11's two large enemies: the guard (kind $2F: it patrols, rushes, lunges, stomps, strikes and, once it is dead, sheds
 * pieces and goes; the kind $30 shield in the slot after it is converted in stage11_things.c) and the keeper (kind $31: it holds the kind $33 object in the
 * slot before it, walks, casts the kind $32 objects, hops and throws pieces when it is hit). The objects' overlay at sector 1179. Written from the reference's
 * typed C (src/rondo/object: stage0b_objects_c.c, the calls_b*.c files the routine tags name, jump_tables_b.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage11_more_tables.h"
#include "math/math.h"
#include "object/stage11.h"
#include "object/stage11_more.h"
#include "player/player.h"
#include "system/channels.h"

#define HIT_DEAD 0x80u
#define FREE_FIRST 0x30u
#define FREE_END 0x40u
#define PIECE_KIND 0x9Cu
#define PIECE_SOUND 0x15u

/* A state or substate the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

/*
 * @routine 117E:5CB StartKind9CByIndex117E
 * @routine 117D:799 ThrowOnCounts117D (its start)
 * WHAT IT DOES: In the first free slot from $30 it starts a kind $9C object at the object's place, plays sound $15, gives it the X and Y speeds' high bytes
 * of the pair `index` of the table and moves it once by them. Nothing happens when no slot is free.
 * WAITS: no.
 */
static void start_piece_by_index(unsigned slot, Stage11Speed speed)
{
    int to = object_find_free(FREE_FIRST, FREE_END);
    Object *piece;

    if (to < 0)
        return;
    object_start_at_place(PIECE_KIND, slot, (unsigned)to);
    sound_play(PIECE_SOUND);
    piece = &g.objects[to];
    object_set_vx_whole(piece, step_whole(speed.vx));     /* the reference stores the high bytes only (shed_piece, stage0b_objects_c.c:233) */
    object_set_vy_whole(piece, step_whole(speed.vy));
    object_apply_velocity((unsigned)to);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* ---- kind $2F: the guard ---- */

/* The guard's own state, at the original's places (work_d to work_m). */
typedef OBJECT_OWN_VIEW {
    uint8_t ticks;                      /* place 0 (work_d): frames it has run (counted on; nothing reads it) */
    uint8_t patrol;                     /* place 1 (work_e): frames left of its patrol leg ($B0 a leg) */
    uint8_t wait;                       /* place 2 (work_f): frames before it picks what it does next (or before its turn ends) */
    uint8_t unused_3;
    uint8_t heading;                    /* place 4 (work_h): the way it walks (its facing kept; turned round at the end of a leg) */
    uint8_t stomp;                      /* place 5 (work_i): 1 when the player was above it when the stomp began (the list it plays) */
    uint8_t unused_6;
    uint8_t reason;                     /* place 7 (work_k): 1 when it turned to the player's height, 2 to his side (nothing in this file reads it) */
    uint8_t shed;                       /* place 8 (work_l): frames left of its end (it sheds a piece at eight of them) */
    uint8_t picks;                      /* place 9 (work_m): the picks it has made: its cycle's position */
} Stage11Guard;
OBJECT_OWN_FITS(Stage11Guard);

enum GuardState { GUARD_LOAD, GUARD_LAND, GUARD_PATROL_A, GUARD_PATROL_B, GUARD_CHASE, GUARD_RUSH, GUARD_LUNGE, GUARD_TURN, GUARD_STOMP, GUARD_PACE,
                  GUARD_STRIKE, GUARD_END };

#define GUARD_SHIELD_KIND 0x30u
#define GUARD_PATROL 0xB0u
#define GUARD_FIRST_WAIT 0x40u
#define GUARD_LAND_HEIGHT 0x10u
#define GUARD_WALK_HEIGHT 0x10u
#define GUARD_END_TIME 0x40u
#define GUARD_END_STATE_BELOW 0x0Bu
#define GUARD_PLAYER_SUBSTATE 0x01u     /* the player's substate that makes it rush from afar */
#define GUARD_RUSH_FAR 0x50u
#define GUARD_NEAR_X 0x64u
#define GUARD_FAR_X 0x78u
#define GUARD_HEIGHT_AWAY 0x40u
#define GUARD_SLOW_BELOW 0x05u
#define GUARD_LOOK_Y 0x20u
#define GUARD_LOOK_X 0x18u
#define GUARD_TURN_AWAY 0x48u
#define GUARD_LUNGE_FRAME 0x07u
#define GUARD_LUNGE_SOUND 0x1Fu
#define GUARD_STOMP_FRAME_A 0x26u
#define GUARD_STOMP_FRAME_B 0x2Du
#define GUARD_PACE_BITS 0x03u
#define GUARD_STRIKE_FIRST 0x0Cu
#define GUARD_STRIKE_FRAMES 0x02u
#define GUARD_STRIKE_SOUND_FRAME 0x0Eu
#define GUARD_STRIKE_SOUND 0x1Au
#define GUARD_STRIKE_TOUCH_ON 0x03u     /* the shield's touch hit while it strikes... */
#define GUARD_STRIKE_TOUCH_OFF 0x02u    /* ...and after */
#define GUARD_END_ATTR 0x8Fu
#define GUARD_END_PICKS 8u

/*
 * @routine 117E:2E7 ProbeHeightCall117E_2E7
 * WHAT IT DOES: Moves along X and turns round at an edge or a wall with the probe of height $10 (BounceAtWalls).
 * WAITS: no.
 */
static void bounce_at_walls_16(unsigned slot)
{
    (void)object_bounce_at_walls(slot, GUARD_WALK_HEIGHT);
}

/*
 * @routine 117E:2CF SlowToPlayer117E
 * WHAT IT DOES: With the player nearer than 5 along X its X speed is that many pixels (the fraction 0) and its heading is the side he is on turned round.
 * WAITS: no.
 */
static void slow_to_player(unsigned slot, Object *o)
{
    uint8_t distance = object_distance_x(slot).distance;

    if (distance >= GUARD_SLOW_BELOW)
        return;
    o->vx = step_with_whole(0, (int8_t)distance);
    OBJECT_OWN(Stage11Guard, o)->heading = (uint8_t)(object_left_of_player(slot) ^ 0x01u);
}

/*
 * @routine 117E:27C ListByAThenCheck117E (the rows at $CAA9: four bytes a row, a list word and an X speed word)
 * WHAT IT DOES: Its X speed is the row's; it steps the row's list and, on a new frame, slows to the player (SlowToPlayer117E), turns its X speed round when its
 * heading says and moves with the probe of height $10 (ProbeHeightCall117E_2E7).
 * WAITS: no.
 */
static void list_by_row_then_check(unsigned slot, Object *o, unsigned row)
{
    Stage11GuardWalk walk = stage11_guard_walk(row);

    o->vx = walk.vx;
    if (object_play_list(slot, walk.list) != FRAME_CHANGED)
        return;
    slow_to_player(slot, o);
    if (OBJECT_OWN(Stage11Guard, o)->heading != 0)
        object_negate_velocity_x(slot);
    bounce_at_walls_16(slot);
}

/*
 * @routine 117E:2EF State4Or7ByPlayerNear117E
 * WHAT IT DOES: With the player less than $20 away along Y it restarts its animation with its reason 1 in state 4; else with him less than $18 away along X,
 * with its reason 2 in state 7.
 * WAITS: no.
 */
static void state_4_or_7_by_player_near(unsigned slot, Object *o)
{
    if (object_distance_y(slot).distance < GUARD_LOOK_Y) {
        restart_animation(o);
        OBJECT_OWN(Stage11Guard, o)->reason = 1;
        o->state = GUARD_CHASE;
    } else if (object_distance_x(slot).distance < GUARD_LOOK_X) {
        restart_animation(o);
        OBJECT_OWN(Stage11Guard, o)->reason = 2;
        o->state = GUARD_TURN;
    }
}

/*
 * @routine 117E:25C PatrolList0_117E
 * @routine 117E:31F PatrolList3_117E
 * WHAT IT DOES: States 2 and 3. It walks by the list of row 0 (state 2) or 3 (state 3), looks for the player (State4Or7ByPlayerNear117E), faces its heading,
 * and every $B0 counts of its patrol it turns its heading round.
 * WAITS: no.
 */
static void patrol(unsigned slot, Object *o, unsigned row)
{
    Stage11Guard *g11 = OBJECT_OWN(Stage11Guard, o);

    list_by_row_then_check(slot, o, row);
    state_4_or_7_by_player_near(slot, o);
    o->facing_left = g11->heading;
    if (--g11->patrol != 0)
        return;
    g11->patrol = GUARD_PATROL;
    g11->heading ^= 0x01u;
}

/* The far distance a distance sum started by the carry the original's PlayerDistanceSum leaves takes: its last step takes the
   player's hurt timer off with the carry set, so the carry is set when no borrow was needed (reference camera.c:134,
   `add_bytes(sum.value, ~hurt_timer, true)`: value + 256 - hurt_timer passes $FF when the sum before it was not under the timer). */
static unsigned far_distance_after(uint8_t sum)
{
    return (unsigned)sum + g.objects[PLAYER_SLOT].hurt_timer < 0x100u ? OBJECT_FAR_AWAY_CARRIED : OBJECT_FAR_AWAY;
}

/*
 * @routine 117E:38B ChooseState117E
 * WHAT IT DOES: When the player is in substate 1 and $50 or more away along X and the low bit of its distance sum is 0, its animation restarts and it enters state 9.
 * Otherwise its wait counts down and at zero, its animation restarted, the wait is the one the table at $CBE2 gives by two bits of its distance sum and the
 * state is the one the table at $CBDF gives by the pick the table at $CBD7 gives by its picks so far (which count on). The distance sums' carry in is the one the
 * original's compares leave (set by the compare of a distance of $50 or more or a player substate above 1; otherwise clear; after a sum, its own).
 * WAITS: no.
 */
static void choose_state(unsigned slot, Object *o)
{
    Stage11Guard *c = OBJECT_OWN(Stage11Guard, o);
    uint8_t player_substate = g.objects[PLAYER_SLOT].substate;
    unsigned far_distance = player_substate > GUARD_PLAYER_SUBSTATE ? OBJECT_FAR_AWAY_CARRIED : OBJECT_FAR_AWAY;
    uint8_t sum;

    if (player_substate == GUARD_PLAYER_SUBSTATE) {
        far_distance = OBJECT_FAR_AWAY;
        if (object_distance_x(slot).distance >= GUARD_RUSH_FAR) {
            sum = object_player_distance_sum_far_from(slot, OBJECT_FAR_AWAY_CARRIED);
            if ((sum & 0x01u) == 0) {
                restart_animation(o);
                o->state = GUARD_PACE;
                return;
            }
            far_distance = far_distance_after(sum);
        }
    }
    if (--c->wait != 0)
        return;
    restart_animation(o);
    sum = object_player_distance_sum_far_from(slot, far_distance);
    c->wait = stage11_guard_wait(sum);
    o->state = stage11_guard_next_state(c->picks);
    c->picks++;
}

/* The end of GuardThenRush117E ($CB5A, which ListCheckThenRush117E jumps into): a height difference of $40 or more sends it back to state 3. */
static void chase_height_check(unsigned slot, Object *o)
{
    if (object_distance_y(slot).distance < GUARD_HEIGHT_AWAY)
        return;
    restart_animation(o);
    o->state = GUARD_PATROL_B;
}

/*
 * @routine 117E:340 GuardThenRush117E
 * WHAT IT DOES: State 4. With the player less than $64 away along X it enters state 5. It walks by row 1, its heading its facing, chooses a state
 * (ChooseState117E), and with the player $40 or more away along Y it restarts its animation and enters state 3.
 * WAITS: no.
 */
static void guard_then_rush(unsigned slot, Object *o)
{
    if (object_distance_x(slot).distance < GUARD_NEAR_X)
        o->state = GUARD_RUSH;
    list_by_row_then_check(slot, o, 1);
    OBJECT_OWN(Stage11Guard, o)->heading = o->facing_left;
    choose_state(slot, o);
    chase_height_check(slot, o);
}

/*
 * @routine 117E:36D ListCheckThenRush117E
 * WHAT IT DOES: State 5. With the player $78 or more away along X it enters state 4. It walks by row 1, its heading its facing turned round, chooses a state
 * (ChooseState117E) and then, as GuardThenRush117E does, goes back to state 3 with the player $40 or more away along Y.
 * WAITS: no.
 */
static void list_check_then_rush(unsigned slot, Object *o)
{
    if (object_distance_x(slot).distance >= GUARD_FAR_X)
        o->state = GUARD_CHASE;
    list_by_row_then_check(slot, o, 1);
    OBJECT_OWN(Stage11Guard, o)->heading = (uint8_t)(o->facing_left ^ 0x01u);
    choose_state(slot, o);
    chase_height_check(slot, o);
}

/*
 * @routine 117E:3E6 ListStrikeThenState4_117E
 * WHAT IT DOES: State 6. It steps the list at $CC1C; at its end its animation restarts and it enters state 4. On a new frame 7 it plays sound $1F, its X speed's
 * high byte is the one the table at $CC1A gives by its facing and it moves with the probe of height $10.
 * WAITS: no.
 */
static void list_strike_then_state_4(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage11_guard_lunge_list());

    if (step == FRAME_LIST_ENDED) {
        restart_animation(o);
        o->state = GUARD_CHASE;
        return;
    }
    if (step != FRAME_CHANGED || o->frame != GUARD_LUNGE_FRAME)
        return;
    sound_play(GUARD_LUNGE_SOUND);
    /* B: the guard's X speed carries the fraction its last write left (its walks are $FC80 or $FB00, a strike's word and the
       landing's 0 differ): only the whole part is set (the table's lunge is a whole speed, low byte 0) */
    object_set_vx_whole(o, step_whole(stage11_guard_lunge(o->facing_left)));
    bounce_at_walls_16(slot);
}

/*
 * @routine 117E:446 State8WhenWorkFEnds117E
 * WHAT IT DOES: Its wait counts down; at zero its animation restarts, its stomp is 1 when it is above the player (his side's bit 1) and it enters state 8.
 * WAITS: no.
 */
static void state_8_when_wait_ends(unsigned slot, Object *o)
{
    Stage11Guard *c = OBJECT_OWN(Stage11Guard, o);

    if (--c->wait != 0)
        return;
    restart_animation(o);
    c->stomp = object_above_player(slot);
    o->state = GUARD_STOMP;
}

/*
 * @routine 117E:425 TurnToAttack117E
 * WHAT IT DOES: State 7. It walks by row 2, its heading its facing, waits (State8WhenWorkFEnds117E); with the player $48 or more away along X it restarts its
 * animation and enters state 3.
 * WAITS: no.
 */
static void turn_to_attack(unsigned slot, Object *o)
{
    list_by_row_then_check(slot, o, 2);
    OBJECT_OWN(Stage11Guard, o)->heading = o->facing_left;
    state_8_when_wait_ends(slot, o);
    if (object_distance_x(slot).distance < GUARD_TURN_AWAY)
        return;
    restart_animation(o);
    o->state = GUARD_PATROL_B;
}

/*
 * @routine 117E:45E ListByWorkIStomp117E
 * WHAT IT DOES: State 8. It steps the list the table at $CC9F gives by its stomp; on a new frame $26 or $2D it plays sound $1F. At the list's end, with its start
 * argument 0, it enters state 7 with the wait the table at $CC9B gives by two bits of its distance sum (the carry in clear, as the list's end leaves it).
 * WAITS: no.
 */
static void list_by_stomp(unsigned slot, Object *o)
{
    Stage11Guard *c = OBJECT_OWN(Stage11Guard, o);
    FrameStep step = object_play_list(slot, stage11_guard_stomp_list(c->stomp));

    if (step == FRAME_LIST_ENDED) {
        if (o->start_arg != 0)
            return;
        o->state = GUARD_TURN;
        c->wait = stage11_guard_stomp_wait(object_player_distance_sum(slot));
        return;
    }
    if (step == FRAME_CHANGED && (o->frame == GUARD_STOMP_FRAME_A || o->frame == GUARD_STOMP_FRAME_B))
        sound_play(GUARD_LUNGE_SOUND);
}

/*
 * @routine 117E:4D9 ListKeepingPace117E
 * WHAT IT DOES: State 9. Bits 0 and 1 of its pace are set; it steps the list at $CD02; at its end they are cleared again, its animation restarts and it enters state 5.
 * WAITS: no.
 */
static void list_keeping_pace(unsigned slot, Object *o)
{
    o->pace = (uint8_t)(o->pace | GUARD_PACE_BITS);
    if (object_play_list(slot, stage11_guard_pace_list()) == FRAME_LIST_ENDED) {
        o->pace = (uint8_t)(o->pace & ~GUARD_PACE_BITS);
        restart_animation(o);
        o->state = GUARD_RUSH;
    }
}

/*
 * @routine 117E:521 StrikeByFrame117E
 * WHAT IT DOES: State 10. The touch hit of the object after it (the shield) is 3; it steps the list at $CD80; at its end that is 2 and it restarts its animation and
 * enters state 4. On a new frame $0E it plays sound $1A; on the frames $0C and $0D its X speed is the word the table at $CD78 gives by the frame and its facing and
 * it moves with the probe of height $10.
 * WAITS: no.
 */
static void strike_by_frame(unsigned slot, Object *o)
{
    Object *shield = &g.objects[slot + 1u];
    FrameStep step;
    unsigned along;

    shield->touch_hit = GUARD_STRIKE_TOUCH_ON;
    step = object_play_list(slot, stage11_guard_strike_list());
    if (step == FRAME_LIST_ENDED) {
        shield->touch_hit = GUARD_STRIKE_TOUCH_OFF;
        restart_animation(o);
        o->state = GUARD_CHASE;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->frame == GUARD_STRIKE_SOUND_FRAME)
        sound_play(GUARD_STRIKE_SOUND);
    along = (uint8_t)(o->frame - GUARD_STRIKE_FIRST);
    if (along >= GUARD_STRIKE_FRAMES)
        return;
    o->vx = stage11_guard_strike_speed(along, o->facing_left);
    bounce_at_walls_16(slot);
}

/*
 * @routine 117E:595 ShedKind9CThenClear117E
 * WHAT IT DOES: State 11. Its colour is $8F; it steps the list at $CDBC and counts its end down; at zero it is gone. When the count is one of the eight of the
 * table at $CDF6 it starts a piece (StartKind9CByIndex117E) with that entry's speeds.
 * WAITS: no.
 */
static void shed_then_clear(unsigned slot, Object *o)
{
    Stage11Guard *c = OBJECT_OWN(Stage11Guard, o);

    o->sprite_attr = GUARD_END_ATTR;
    (void)object_play_list(slot, stage11_guard_shed_list());
    if (--c->shed == 0) {
        object_clear(slot);
        return;
    }
    for (unsigned i = 0; i < GUARD_END_PICKS; i++) {
        if (c->shed == stage11_guard_shed_count(i)) {
            start_piece_by_index(slot, stage11_guard_shed_speed(i));
            return;
        }
    }
}

/*
 * @routine 117E:221 LoadAndStart30_117E
 * WHAT IT DOES: State 0. Its record, its patrol $B0 and its wait $40, the next slot emptied and a kind $30 object (its shield) started there at its place. With a
 * start argument it takes the side's bit 1 as its stomp and enters state 8.
 * WAITS: no.
 */
static void load_and_start_shield(unsigned slot, Object *o)
{
    Stage11Guard *c = OBJECT_OWN(Stage11Guard, o);

    (void)object_load_record(slot);
    c->patrol = GUARD_PATROL;
    c->wait = GUARD_FIRST_WAIT;
    object_clear(slot + 1u);
    object_start_at_place(GUARD_SHIELD_KIND, slot, slot + 1u);
    if (o->start_arg == 0)
        return;
    c->stomp = object_above_player(slot);
    o->state = GUARD_STOMP;
}

/*
 * @routine 117E:24B StopOnLandingThen117E_24B
 * WHAT IT DOES: State 1. It falls and stops dead on landing (probe height $10); landed, its animation restarts and it enters state 2.
 * WAITS: no.
 */
static void stop_on_landing_then_state_2(unsigned slot, Object *o)
{
    if ((object_stop_on_landing(slot, GUARD_LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    restart_animation(o);
    o->state = GUARD_PATROL_A;
}

/*
 * @routine 117E:1AF FacePlayerInStates117E_1AF
 * WHAT IT DOES: In the states the table at $C9C0 marks (4, 5 and 7) it faces the player.
 * WAITS: no.
 */
static void face_player_in_states(unsigned slot, Object *o)
{
    if (stage11_guard_faces(o->state) != 0)
        o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 117E:1D0 BreakWhenDead117E
 * WHAT IT DOES: In a state below $0B, with bit 7 of its hit status set, the next slot is emptied, it is no longer hit-tested, its animation restarts, its end is
 * $40 counts away and it enters state $0B.
 * WAITS: no.
 */
static void break_when_dead(unsigned slot, Object *o)
{
    if (o->state >= GUARD_END_STATE_BELOW || (o->hit_status & HIT_DEAD) == 0)
        return;
    object_clear(slot + 1u);
    o->hitbox_on = 0;
    restart_animation(o);
    OBJECT_OWN(Stage11Guard, o)->shed = GUARD_END_TIME;
    o->state = GUARD_END;
}

/*
 * @routine 117E:1A3 CountFaceBreakAndAct117E
 * @routine 117E:1F7 JumpByState117E (the table at $CA09: states 0 to $0B)
 * WHAT IT DOES: Kind $2F. Counts its ticks, faces the player in some states, breaks when dead, then runs its state: 0 loads and starts its shield, 1 lands, 2 and 3
 * patrol, 4 and 5 guard and rush, 6 lunges, 7 turns to attack, 8 stomps, 9 keeps pace, 10 strikes, 11 sheds pieces and goes.
 * WAITS: no.
 */
void stage11_kind_2f(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage11Guard, o)->ticks++;
    face_player_in_states(slot, o);
    break_when_dead(slot, o);
    switch (o->state) {
    case GUARD_LOAD: load_and_start_shield(slot, o); break;
    case GUARD_LAND: stop_on_landing_then_state_2(slot, o); break;
    case GUARD_PATROL_A: patrol(slot, o, 0); break;
    case GUARD_PATROL_B: patrol(slot, o, 3); break;
    case GUARD_CHASE: guard_then_rush(slot, o); break;
    case GUARD_RUSH: list_check_then_rush(slot, o); break;
    case GUARD_LUNGE: list_strike_then_state_4(slot, o); break;
    case GUARD_TURN: turn_to_attack(slot, o); break;
    case GUARD_STOMP: list_by_stomp(slot, o); break;
    case GUARD_PACE: list_keeping_pace(slot, o); break;
    case GUARD_STRIKE: strike_by_frame(slot, o); break;
    case GUARD_END: shed_then_clear(slot, o); break;
    default:
        /* JumpByState117E's table at $CA09 on the disc (sector $1179): twelve words ($CA21 .. $CD95), then code */
        stop_unhandled("stage11_kind_2f", "state", o->state, GUARD_END);
    }
}

/* ---- kind $31: the keeper ---- */

/* The keeper's own state, at the original's places (work_d to work_i). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it changes step ($40 at the start and when hit; then the table at $C5BE's), and in state 5 before it is gone */
    uint8_t unused_1;
    uint8_t side;                       /* place 2 (work_f): the side it walks to (the index of its X speed) */
    uint8_t ticks;                      /* place 3 (work_g): frames it has run (counted on; nothing reads it) */
    uint8_t hops;                       /* place 4 (work_h): the hops it has made in state 5, to 6 */
    uint8_t pattern;                    /* place 5 (work_i): the steps of its pattern so far */
} Stage11Keeper;
OBJECT_OWN_FITS(Stage11Keeper);

/* What the keeper gives the kind $32 object it casts (stage11_more.c's view of it: only its place 1). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;                   /* place 0 (work_d): the object's own */
    uint8_t leap;                       /* place 1 (work_e): the kind of its leap */
} Stage11CastLeap;
OBJECT_OWN_FITS(Stage11CastLeap);

enum KeeperState { KEEPER_LOAD, KEEPER_LAND, KEEPER_FORWARD, KEEPER_BACK, KEEPER_CAST, KEEPER_FALL };
enum CastStep { CAST_PICK, CAST_FIRST, CAST_SECOND, CAST_THIRD, CAST_STEP };

#define KEEPER_HELD_KIND 0x33u
#define KEEPER_CAST_KIND 0x32u
#define KEEPER_FIRST_WAIT 0x40u
#define KEEPER_ATTR_ARG 0x02u
#define KEEPER_ATTR 0x87u
#define KEEPER_LAND_HEIGHT 0x06u
#define KEEPER_NEAR_X 0x4Eu
#define KEEPER_FAR_X 0x60u
#define KEEPER_WALK_HEIGHT 0x06u
#define KEEPER_FAR_Y 0x18u
#define KEEPER_CAST_FRAME 0x05u         /* it casts on this step of its list */
#define KEEPER_CAST_SOUND 0x06u
#define KEEPER_HALF_W 0x08u
#define KEEPER_HALF_W_WIDE 0x13u
#define KEEPER_WIDE_FRAME 0x53u
#define KEEPER_KNOCK_VY (-0x01C0)
#define KEEPER_HOLD_FRAME 0x42u         /* the offsets it holds the held object at are by its frame from this */
#define KEEPER_HOLD_STATES 2u           /* it holds the object while its state is below this */
#define KEEPER_HOPS 6u
#define KEEPER_HOP_FRAME 0x5Cu
#define KEEPER_THROWS 8u
#define KEEPER_STEP_FIRST_STEP 2u       /* it moves while its list is at this step or after */
#define KEEPER_STEP_HEIGHT 0x06u
#define KEEPER_PATTERN_MASK 0x07u
#define KEEPER_CYCLE_MASK 0x0Fu
#define KEEPER_CYCLE_ROW 16u
#define KEEPER_PAUSE_MASK 0x03u
#define KEEPER_PAUSE_SUBSTATE 3u

/*
 * @routine 117D:496 FacePlayerInStates117D_496
 * WHAT IT DOES: In the states the table at $C4A7 marks (2 and 3) it faces the player.
 * WAITS: no.
 */
static void keeper_face_player(unsigned slot, Object *o)
{
    if (stage11_keeper_faces(o->state) != 0)
        o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 117D:4AD KnockedLoose117D
 * WHAT IT DOES: Hit (bit 7 of its hit status) outside state 5: no hit box, the slot before it emptied, its animation restarted, its X speed 0, its Y speed -$01C0,
 * its wait $40 and state 5.
 * WAITS: no.
 */
static void knocked_loose(unsigned slot, Object *o)
{
    if (o->state == KEEPER_FALL || (o->hit_status & HIT_DEAD) == 0)
        return;
    o->hitbox_on = 0;
    object_clear(slot - 1u);
    restart_animation(o);
    o->vx = 0;
    o->vy = KEEPER_KNOCK_VY;
    OBJECT_OWN(Stage11Keeper, o)->wait = KEEPER_FIRST_WAIT;
    o->state = KEEPER_FALL;
}

/*
 * @routine 117D:4E5 HitBoxWidthByFrame117D
 * WHAT IT DOES: Its hit box is 8 half wide, or $13 at frame $53.
 * WAITS: no.
 */
static void hit_box_width_by_frame(Object *o)
{
    o->hitbox_half_w = o->frame == KEEPER_WIDE_FRAME ? KEEPER_HALF_W_WIDE : KEEPER_HALF_W;
}

/*
 * @routine 117D:515 LoadFacingWithPrevious117D
 * WHAT IT DOES: State 0. Its record, facing the player, its wait $40, the slot before it emptied and a kind $33 object (what it holds) started there at its
 * place; with the start argument 2 its colour is $87.
 * WAITS: no.
 */
static void load_facing_with_previous(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->facing_left = object_left_of_player(slot);
    OBJECT_OWN(Stage11Keeper, o)->wait = KEEPER_FIRST_WAIT;
    object_clear(slot - 1u);
    object_start_at_place(KEEPER_HELD_KIND, slot, slot - 1u);
    if (o->start_arg == KEEPER_ATTR_ARG)
        o->sprite_attr = KEEPER_ATTR;
}

/*
 * @routine 117D:563 ListSpeedProbe117D
 * WHAT IT DOES: It steps the list at $C58B; its X speed is the word the table at $C587 gives by its side; it moves with the probe of height 6 (BounceAtWalls).
 * WAITS: no.
 */
static void list_speed_probe(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage11_keeper_walk_list());
    o->vx = stage11_keeper_walk_speed(OBJECT_OWN(Stage11Keeper, o)->side);
    (void)object_bounce_at_walls(slot, KEEPER_WALK_HEIGHT);
}

/*
 * @routine 117D:598 WaitThenStepPattern117D
 * WHAT IT DOES: While its wait is not 0 it counts it down and says false. At 0 it takes the next wait from the table at $C5BE by its pattern step, restarts its
 * animation, enters state 4, substate 0 and says true.
 * WAITS: no.
 */
static bool wait_then_step_pattern(Object *o)
{
    Stage11Keeper *k = OBJECT_OWN(Stage11Keeper, o);

    if (k->wait != 0) {
        k->wait--;
        return false;
    }
    k->wait = stage11_keeper_wait(k->pattern & KEEPER_PATTERN_MASK);
    restart_animation(o);
    o->state = KEEPER_CAST;
    o->substate = 0;
    return true;
}

/*
 * @routine 117D:548 WalkForwardUntilNear117D
 * WHAT IT DOES: State 2. It walks (ListSpeedProbe117D), its side its facing; unless the wait has run out (which takes it to state 4) it enters state 3 once the
 * player is less than $4E away along X.
 * WAITS: no.
 */
static void keeper_walk_forward(unsigned slot, Object *o)
{
    list_speed_probe(slot, o);
    OBJECT_OWN(Stage11Keeper, o)->side = o->facing_left;
    if (wait_then_step_pattern(o))
        return;
    if (object_distance_x(slot).distance < KEEPER_NEAR_X)
        o->state = KEEPER_BACK;
}

/*
 * @routine 117D:5C6 WalkBackUntilFar117D
 * WHAT IT DOES: State 3. It walks (ListSpeedProbe117D), its side its facing turned round; unless the wait has run out it enters state 2 once the player is $60 or
 * more away along X.
 * WAITS: no.
 */
static void keeper_walk_back(unsigned slot, Object *o)
{
    list_speed_probe(slot, o);
    OBJECT_OWN(Stage11Keeper, o)->side = (uint8_t)(o->facing_left ^ 0x01u);
    if (wait_then_step_pattern(o))
        return;
    if (object_distance_x(slot).distance >= KEEPER_FAR_X)
        o->state = KEEPER_FORWARD;
}

/*
 * @routine 117D:5FF NextSubstateByHeight117D
 * WHAT IT DOES: Cast substate 0. With the player $18 or more away along Y its pattern counts on and: unless its low two bits are 0 it enters state 3, else its
 * substate is 3. Otherwise its substate is the entry of the table at $C638 by its start argument (16 to a row) and its pattern's low four bits, and the pattern counts on.
 * WAITS: no.
 */
static void next_substate_by_height(unsigned slot, Object *o)
{
    Stage11Keeper *k = OBJECT_OWN(Stage11Keeper, o);

    if (object_distance_y(slot).distance >= KEEPER_FAR_Y) {
        k->pattern++;
        if ((k->pattern & KEEPER_PAUSE_MASK) != 0)
            o->state = KEEPER_BACK;
        else
            o->substate = KEEPER_PAUSE_SUBSTATE;
        return;
    }
    o->substate = stage11_keeper_cycle((uint8_t)((uint8_t)(o->start_arg * KEEPER_CYCLE_ROW) + (k->pattern & KEEPER_CYCLE_MASK)));
    k->pattern++;
}

/*
 * @routine 117D:67B ToState3_117D
 * WHAT IT DOES: State 3, substate 0.
 * WAITS: no.
 */
static void to_state_3(Object *o)
{
    o->state = KEEPER_BACK;
    o->substate = 0;
}

/*
 * @routine 117D:691 StartKind32AtStep5_117D
 * WHAT IT DOES: At step 5 of its list it plays sound 6 and starts a kind $32 object at its place in a free slot from $30, facing as it does, with its substate less 1 as
 * the new object's leap kind (its place 1).
 * WAITS: no.
 */
static void start_kind_32_at_step_5(unsigned slot, Object *o)
{
    int to;

    if (o->anim_step != KEEPER_CAST_FRAME)
        return;
    sound_play(KEEPER_CAST_SOUND);
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    object_start_at_place(KEEPER_CAST_KIND, slot, (unsigned)to);
    g.objects[to].facing_left = o->facing_left;
    OBJECT_OWN(Stage11CastLeap, &g.objects[to])->leap = (uint8_t)(o->substate - 1u);
}

/*
 * @routine 117D:668 PlayC684AndStartKind32_117D
 * @routine 117D:6B5 PlayC6C8AndStartKind32_117D
 * @routine 117D:6D3 PlayC6E6AndStartKind32_117D
 * WHAT IT DOES: Cast substates 1 to 3. It steps the list (at $C684, $C6C8 or $C6E6); at its end it enters state 3, substate 0; on a new frame it casts
 * (StartKind32AtStep5_117D).
 * WAITS: no.
 */
static void play_and_cast(unsigned slot, Object *o, unsigned cast)
{
    FrameStep step = object_play_list(slot, stage11_keeper_cast_list(cast));

    if (step == FRAME_LIST_ENDED)
        to_state_3(o);
    else if (step == FRAME_CHANGED)
        start_kind_32_at_step_5(slot, o);
}

/*
 * @routine 117D:6F5 PlayC725MovingAlongX117D
 * WHAT IT DOES: Cast substate 4. It steps the list at $C725; at its end it enters state 3, substate 0. Otherwise its X speed is the word the table at $C73E gives by its
 * facing, and from the list's step 2 on it moves with the probe of height 6 (BounceAtWalls).
 * WAITS: no.
 */
static void play_moving_along_x(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_keeper_step_list()) == FRAME_LIST_ENDED) {
        to_state_3(o);
        return;
    }
    o->vx = stage11_keeper_step_speed(o->facing_left);
    if (o->anim_step >= KEEPER_STEP_FIRST_STEP)
        (void)object_bounce_at_walls(slot, KEEPER_STEP_HEIGHT);
}

/*
 * @routine 117D:742 ThrowAndRise117D
 * @routine 117D:799 ThrowOnCounts117D
 * WHAT IT DOES: State 5. It steps the list at $C790 and counts its wait down; at zero it is gone. Otherwise, when the wait is one of the eight counts of the table at
 * $C7D3 it throws a piece (StartKind9CByIndex117E's work, with the speeds of the table at $C7DB); it falls and stops dead on landing (probe height 6) and, landed on frame
 * $5C, its Y speed is the word the table at $C782 gives by its hops (which count on to 6).
 * WAITS: no.
 */
static void throw_and_rise(unsigned slot, Object *o)
{
    Stage11Keeper *k = OBJECT_OWN(Stage11Keeper, o);

    (void)object_play_list(slot, stage11_keeper_rise_list());
    if (--k->wait == 0) {
        object_clear(slot);
        return;
    }
    for (unsigned i = 0; i < KEEPER_THROWS; i++) {
        if (k->wait == stage11_keeper_throw_count(i)) {
            start_piece_by_index(slot, stage11_keeper_throw_speed(i));
            break;
        }
    }
    if ((object_stop_on_landing(slot, KEEPER_LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0 || o->frame != KEEPER_HOP_FRAME)
        return;
    o->vy = stage11_keeper_hop(k->hops);
    if (k->hops != KEEPER_HOPS)
        k->hops++;
}

/*
 * (the end of ActByStateHoldingKind33_117D: the object before it, while it is a kind $33 in state 0 or 1)
 * WHAT IT DOES: The object before it is put at its place, faces as it does and is moved once by the speeds' high bytes the table at $C95B gives by its frame from $42
 * (the X one negated when it faces left).
 * WAITS: no.
 */
static void hold_previous(unsigned slot, Object *o)
{
    Object *held = &g.objects[slot - 1u];
    Stage11Speed offset;

    if (held->kind != KEEPER_HELD_KIND || held->state >= KEEPER_HOLD_STATES)
        return;
    object_copy_place(slot, slot - 1u);
    offset = stage11_keeper_hold_offset((uint8_t)(o->frame - KEEPER_HOLD_FRAME));
    held->facing_left = o->facing_left;
    /* the reference stores the high bytes only, and when it faces left negates the X speed's high byte alone ((hi ^ $FF) + 1: stage0b_objects_c.c:1139) */
    {
        int8_t whole = step_whole(offset.vx);

        if (o->facing_left != 0)
            whole = (int8_t)(-whole);
        object_set_vx_whole(held, whole);
    }
    object_set_vy_whole(held, step_whole(offset.vy));
    object_apply_velocity(slot - 1u);
}

/*
 * @routine 117D:444 ActByStateHoldingKind33_117D
 * @routine 117D:4F7 JumpByStateTable117D4F7 (the table at $C509: states 0 to 5)
 * @routine 117D:5E3 JumpByPhaseTable117D5E3 (the table at $C5F5: state 4's substates 0 to 4)
 * @routine 117D:53D LandThenStateOn117D
 * WHAT IT DOES: Kind $31. Counts its ticks, faces the player in some states, is knocked loose when hit, sets its hit box's width, runs its state (0 loads and starts what it
 * holds, 1 lands, 2 and 3 walk, 4 casts or steps by substate, 5 throws pieces and rises), then holds the object before it.
 * WAITS: no.
 */
void stage11_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(Stage11Keeper, o)->ticks++;
    keeper_face_player(slot, o);
    knocked_loose(slot, o);
    hit_box_width_by_frame(o);
    switch (o->state) {
    case KEEPER_LOAD: load_facing_with_previous(slot, o); break;
    case KEEPER_LAND:
        if ((object_stop_on_landing(slot, KEEPER_LAND_HEIGHT, true, false) & PROBE_FLOOR) != 0)
            o->state++;
        break;
    case KEEPER_FORWARD: keeper_walk_forward(slot, o); break;
    case KEEPER_BACK: keeper_walk_back(slot, o); break;
    case KEEPER_CAST:
        switch (o->substate) {
        case CAST_PICK: next_substate_by_height(slot, o); break;
        case CAST_FIRST: play_and_cast(slot, o, 0); break;
        case CAST_SECOND: play_and_cast(slot, o, 1); break;
        case CAST_THIRD: play_and_cast(slot, o, 2); break;
        case CAST_STEP: play_moving_along_x(slot, o); break;
        default:
            /* JumpByPhaseTable117D5E3's table at $C5F5 on the disc (sector $1179): five words ($C5FF $C668 $C6B5 $C6D3 $C6F5), then code */
            stop_unhandled("stage11_kind_31", "cast substate", o->substate, CAST_STEP);
        }
        break;
    case KEEPER_FALL: throw_and_rise(slot, o); break;
    default:
        /* JumpByStateTable117D4F7's table at $C509 on the disc (sector $1179): six words ($C515 $C53D $C548 $C5C6 $C5E3 $C742), then code */
        stop_unhandled("stage11_kind_31", "state", o->state, KEEPER_FALL);
    }
    hold_previous(slot, o);
}

/* ---- kind $34: the boss ---- */

/* The boss's own state, at the original's places (work_d to work_k). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames of the move it is in ($60 and $40 at its start) */
    uint8_t count;                      /* place 1 (work_e): frames on the first screen before it moves (state 4) */
    uint8_t heading;                    /* place 2 (work_f): the side it moves to (the index of its X speed) */
    uint8_t rounds;                     /* place 3 (work_g): the rounds it has made: the count of its next look is by its low two bits */
    uint8_t cycle;                      /* place 4 (work_h): the moves it has made (it starts at a random one): the next is by its low three bits */
    uint8_t ticks;                      /* place 5 (work_i): frames it has run (counted on; nothing reads it) */
    uint8_t released;                   /* place 6 (work_j): 1 once its health has gone below $17 and it let go of the object before it */
    uint8_t throws;                     /* place 7 (work_k): the throws it has left (a random 0 to 3 at each new move) */
} Stage11Boss;
OBJECT_OWN_FITS(Stage11Boss);

enum BossState { BOSS_LOAD, BOSS_ENTER, BOSS_ADVANCE, BOSS_RETREAT, BOSS_MOVE, BOSS_END };
enum EnterStep { ENTER_LOCK, ENTER_DROP, ENTER_DASH };
enum MoveStep { MOVE_NEXT, MOVE_CHARGE, MOVE_RUN, MOVE_RAM, MOVE_THROW, MOVE_REST };
enum EndStep { END_SOUND, END_SHED, END_RAISE };

#define BOSS_LEFT_ARM_KIND 0x35u
#define BOSS_RIGHT_ARM_KIND 0x37u
#define BOSS_SPLIT_KIND 0x34u
#define BOSS_THROWN_KIND 0x36u
#define BOSS_PIECE_KIND 0x9Eu
#define BOSS_LOOK_FIRST 0x50u
#define BOSS_HOLD_HEALTH 0x17u          /* it lets go of the object before it below this health */
#define BOSS_HOLD_PACE_KEEP 0xFCu
#define BOSS_DEAD_STATE_BELOW 0x05u
#define BOSS_WALK_HEIGHT 0x12u
#define BOSS_DASH_VX (-0x0500)
#define BOSS_DASH_END_X 0xC0u           /* the dash ends with its X low byte under this on the first screen */
#define BOSS_SCROLL_SCREEN 0x03u        /* the screen it locks the scroll's start at */
#define BOSS_SCROLL_FROM_X 0x0300u      /* the level's X while the scroll is on that screen: from here... */
#define BOSS_SCROLL_END_X 0x0400u       /* ...to before here */
#define BOSS_LOCK_WAIT 0x60u
#define BOSS_LOCK_ATTACKS 0x02u
#define BOSS_HOLD_FORCE_FRAMES 0x10u
#define BOSS_START_POSE 0x02u
#define BOSS_DROP_CHANNEL 5u
#define BOSS_DROP_CHANNEL_KIND LIST_KIND_ONCE
#define BOSS_DROP_LIST 0x83u
#define BOSS_DROP_SLOT 3u               /* the object it starts is this many slots on */
#define BOSS_DROP_X 0xFFE0u
#define BOSS_DROP_ARG 0x01u
#define BOSS_NEAR_X 0x50u               /* it turns to the player at this distance (state 2 to state 3) */
#define BOSS_FAR_X 0x78u                /* and back at this */
#define BOSS_CHARGE_STEP 8u             /* the charge sounds on this step of its list... */
#define BOSS_CHARGE_SOUND_A 0xE0u
#define BOSS_CHARGE_SOUND_B 0x1Au
#define BOSS_RAM_STEP 9u                /* the ram's... */
#define BOSS_RAM_SOUND 0x07u
#define BOSS_CHARGE_WAIT 0x40u
#define BOSS_THROW_FRAME 0x25u
#define BOSS_THROW_SOUND_A 0x1Bu
#define BOSS_THROW_SOUND_B 0xE1u
#define BOSS_THROW_REPEAT_STEP 6u
#define BOSS_END_WAIT 0x40u
#define BOSS_END_SOUND 0xE2u
#define BOSS_SHED_ATTR 0x10u
#define BOSS_PIECE_SOUND 0x18u
#define BOSS_RAISE_SLOT 0x43u           /* the object in this slot is raised in its last step... */
#define BOSS_RAISE_STEP 2u
#define BOSS_RAISE_STOP 0x9Fu           /* ...to this Y */
#define BOSS_RAISE_FLIP 0x80u
#define BOSS_ARM_COUNT_MASK 0x07u
#define BOSS_SHED_COUNTS 8u

static Stage11Boss *boss_of(Object *o)
{
    return OBJECT_OWN(Stage11Boss, o);
}

/*
 * @routine 117F:2D4 HitBoxByFrameRow117F
 * WHAT IT DOES: Its hit box is the row of the table at $D8A6 the byte of the table at $D2FD gives by its frame less 2: X offset, Y offset, half width plus 8, half height.
 * WAITS: no.
 */
static void boss_hit_box_by_frame_row(Object *o)
{
    Stage11Box box = stage11_boss_box((uint8_t)(o->frame - 2u));

    o->hitbox_dx = box.dx;
    o->hitbox_dy = box.dy;
    o->hitbox_half_w = (uint8_t)(box.half_w + 8u);
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 117F:296 FacePlayerInStates117F_296
 * WHAT IT DOES: In the states the table at $D2A7 marks (0, 2 and 3) it faces the player.
 * WAITS: no.
 */
static void boss_face_player(unsigned slot, Object *o)
{
    if (stage11_boss_faces(o->state) != 0)
        o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 117F:2B7 State5WhenDead117F
 * WHAT IT DOES: In a state below 5, with bit 7 of its hit status set, its animation restarts and it enters state 5, substate 0.
 * WAITS: no.
 */
static void boss_state_5_when_dead(Object *o)
{
    if (o->state >= BOSS_DEAD_STATE_BELOW || (o->hit_status & HIT_DEAD) == 0)
        return;
    restart_animation(o);
    o->state = BOSS_END;
    o->substate = 0;
}

/*
 * @routine 117F:379 LoadWithArms117F
 * WHAT IT DOES: State 0. Its record; the slot before it emptied and a kind $35 object (an arm) started there at its place; the slot after it emptied and a kind $37 (the
 * other) started there; its count $50 and its cycle a random byte. With a start argument it goes on to the next state at once.
 * WAITS: no.
 */
static void load_with_arms(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    object_clear(slot - 1u);
    object_start_at_place(BOSS_LEFT_ARM_KIND, slot, slot - 1u);
    object_clear(slot + 1u);
    object_start_at_place(BOSS_RIGHT_ARM_KIND, slot, slot + 1u);
    boss_of(o)->count = BOSS_LOOK_FIRST;
    boss_of(o)->cycle = next_random(&g.random);
    if (o->start_arg != 0)
        o->state++;
}

/*
 * @routine 117F:3BE LockScrollAtScreen3_117F
 * WHAT IT DOES: Enter substate 0. Once the scroll's screen is 3: the scroll's start along X is screen 3, its wait is $60, the player's attacks that hit are marked 2 and the substate goes on.
 * WAITS: no.
 */
static void lock_scroll_at_screen_3(Object *o)
{
    if (scroll_level_x(0) < BOSS_SCROLL_FROM_X || scroll_level_x(0) >= BOSS_SCROLL_END_X)
        return;
    g.scroll_x_min_screen = BOSS_SCROLL_SCREEN;
    boss_of(o)->wait = BOSS_LOCK_WAIT;
    g.hit_attack_flags = BOSS_LOCK_ATTACKS;
    o->substate++;
}

/*
 * @routine 117F:3D8 HoldThenDrop117F
 * WHAT IT DOES: Enter substate 1. It holds the player (his forced pad 0 for $10 frames, his starting pose 2) and clears the player attacks marked; its wait counts down and at zero
 * list channel 5 starts as kind 2 playing list $83, the slot three after it is emptied and a kind $34 started there at its place, at X $FFE0, with the start argument 1; the substate goes on.
 * WAITS: no.
 */
static void hold_then_drop(unsigned slot, Object *o)
{
    Stage11Boss *b = boss_of(o);
    int dropped = (int)(slot + BOSS_DROP_SLOT);

    player_force_pad(BOSS_HOLD_FORCE_FRAMES, 0);
    g.start_pose = BOSS_START_POSE;
    g.hit_attack_flags = 0;
    if (--b->wait != 0)
        return;
    list_channel_start(BOSS_DROP_CHANNEL, BOSS_DROP_CHANNEL_KIND, BOSS_DROP_LIST);
    object_clear((unsigned)dropped);
    object_start_at_place(BOSS_SPLIT_KIND, slot, (unsigned)dropped);
    object_set_px_x(&g.objects[dropped], BOSS_DROP_X);
    g.objects[dropped].start_arg = BOSS_DROP_ARG;
    o->substate++;
}

/*
 * @routine 117F:459 ListThenProbe117F
 * @routine 117F:46F ProbeHeightCall117F_46F
 * WHAT IT DOES: It steps the list at $D479; on a new frame its X speed's high byte is the one the table at $D477 gives by its heading and it moves with the probe of height $12
 * (BounceAtWalls).
 * WAITS: no.
 */
static void list_then_probe(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_boss_walk_list()) != FRAME_CHANGED)
        return;
    object_set_vx_whole(o, step_whole(stage11_boss_dash_speed(boss_of(o)->heading)));     /* the reference writes only vx_hi (calls_b5.c ListThenProbe117F), so the fraction stays what it was */
    (void)object_bounce_at_walls(slot, BOSS_WALK_HEIGHT);
}

/*
 * @routine 117F:416 ListDashThenState117F
 * WHAT IT DOES: Enter substate 2. It steps the list at $D479; on a new frame its X speed's high byte is $FB and it moves along X; once it is on the first screen with its X low byte
 * under $C0 it enters state 2, substate 0.
 * WAITS: no.
 */
static void list_dash_then_state(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_boss_walk_list()) != FRAME_CHANGED)
        return;
    object_set_vx_whole(o, step_whole(BOSS_DASH_VX));      /* the reference writes only vx_hi $FB (calls_b8.c ListDashThenState117F), so the fraction stays what it was */
    object_apply_velocity_x(slot);
    if (object_x_screen(o) != 0 || object_px_x_in_screen(o) >= BOSS_DASH_END_X)
        return;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 117F:486 CountOnScreenToState4_117F
 * WHAT IT DOES: On the first screen along X its count goes down; at zero it enters state 4, substate 0 and says true. Else false.
 * WAITS: no.
 */
static bool count_on_screen_to_state_4(Object *o)
{
    Stage11Boss *b = boss_of(o);

    if (object_x_screen(o) != 0)
        return false;
    if (b->count != 0) {
        b->count--;
        return false;
    }
    o->state = BOSS_MOVE;
    o->substate = 0;
    return true;
}

/*
 * @routine 117F:43E TurnToAttack117F
 * WHAT IT DOES: State 2. It walks (ListThenProbe117F), its heading its facing; unless it has gone to state 4 it enters state 3 with the player less than $50 away along X.
 * WAITS: no.
 */
static void turn_to_attack_boss(unsigned slot, Object *o)
{
    list_then_probe(slot, o);
    boss_of(o)->heading = o->facing_left;
    if (count_on_screen_to_state_4(o))
        return;
    if (object_distance_x(slot).distance < BOSS_NEAR_X)
        o->state = BOSS_RETREAT;
}

/*
 * @routine 117F:49F TurnToBackOff117F
 * WHAT IT DOES: State 3. It walks (ListThenProbe117F), its heading its facing turned round; unless it has gone to state 4 it enters state 2 with the player $78 or more away along X.
 * WAITS: no.
 */
static void turn_to_back_off(unsigned slot, Object *o)
{
    list_then_probe(slot, o);
    boss_of(o)->heading = (uint8_t)(o->facing_left ^ 0x01u);
    if (count_on_screen_to_state_4(o))
        return;
    if (object_distance_x(slot).distance >= BOSS_FAR_X)
        o->state = BOSS_ADVANCE;
}

/*
 * @routine 117F:4DA NextOfCycle117F_4DA
 * WHAT IT DOES: Move substate 0. Its animation restarts, its throws are a random 0 to 3 and its substate is the one the table at $D4F8 gives by its cycle (which counts on).
 * WAITS: no.
 */
static void next_of_cycle(Object *o)
{
    Stage11Boss *b = boss_of(o);

    restart_animation(o);
    b->throws = next_random(&g.random) & 0x03u;
    o->substate = stage11_boss_cycle(b->cycle & BOSS_ARM_COUNT_MASK);
    b->cycle++;
}

/*
 * @routine 117F:65D NextWaitToState3_117F
 * WHAT IT DOES: Its animation restarts, it enters state 3, its rounds count on and its count is the one the table at $D678 gives by their low two bits.
 * WAITS: no.
 */
static void next_wait_to_state_3(Object *o)
{
    Stage11Boss *b = boss_of(o);

    restart_animation(o);
    o->state = BOSS_RETREAT;
    b->rounds++;
    b->count = stage11_boss_wait(b->rounds);
}

/*
 * @routine 117F:500 ChargeUntilListEnds117F
 * WHAT IT DOES: Move substate 1. It steps the list at $D538; at its end its wait is $40 and the substate goes on. On a new frame, at step 8 it plays sounds $E0 and $1A; its X speed's
 * high byte is the one the table at $D551 gives by its facing and it moves with the probe of height $12.
 * WAITS: no.
 */
static void charge_until_list_ends(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage11_boss_charge_list());

    if (step == FRAME_LIST_ENDED) {
        boss_of(o)->wait = BOSS_CHARGE_WAIT;
        o->substate++;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->anim_step == BOSS_CHARGE_STEP) {
        sound_play(BOSS_CHARGE_SOUND_A);
        sound_play(BOSS_CHARGE_SOUND_B);
    }
    object_set_vx_whole(o, step_whole(stage11_boss_charge_speed(o->facing_left)));   /* the reference stores the high byte only */
    (void)object_bounce_at_walls(slot, BOSS_WALK_HEIGHT);
}

/*
 * @routine 117F:553 ListSpeedThenCount117F
 * WHAT IT DOES: Move substate 2. It steps the list at $D575; on a new frame its X speed's high byte is the one the table at $D582 gives by its facing and it moves with the probe of
 * height $12. Its wait counts down; at zero NextWaitToState3_117F.
 * WAITS: no.
 */
static void list_speed_then_count(unsigned slot, Object *o)
{
    if (object_play_list(slot, stage11_boss_run_list()) == FRAME_CHANGED) {
        object_set_vx_whole(o, step_whole(stage11_boss_run_speed(o->facing_left)));   /* the reference stores the high byte only */
        (void)object_bounce_at_walls(slot, BOSS_WALK_HEIGHT);
    }
    if (--boss_of(o)->wait == 0)
        next_wait_to_state_3(o);
}

/*
 * @routine 117F:584 ChargeList117F
 * WHAT IT DOES: Move substate 3. It steps the list at $D5BD; at its end its wait is $40 and the substate is 2. On a new frame, at step 9 it plays sounds $E0 and $07; its X speed's high
 * byte is the one the table at $D5BB gives by its facing and it moves with the probe of height $12.
 * WAITS: no.
 */
static void charge_list(unsigned slot, Object *o)
{
    FrameStep step = object_play_list(slot, stage11_boss_ram_list());

    if (step == FRAME_LIST_ENDED) {
        boss_of(o)->wait = BOSS_CHARGE_WAIT;
        o->substate = MOVE_RUN;
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    if (o->anim_step == BOSS_RAM_STEP) {
        sound_play(BOSS_CHARGE_SOUND_A);
        sound_play(BOSS_RAM_SOUND);
    }
    object_set_vx_whole(o, step_whole(stage11_boss_ram_speed(o->facing_left)));   /* the reference stores the high byte only */
    (void)object_bounce_at_walls(slot, BOSS_WALK_HEIGHT);
}

/*
 * @routine 117F:600 ListThrow117F
 * WHAT IT DOES: Move substate 4. It steps the list at $D642; on a new frame $25 it plays sounds $1B and $E1 and starts a kind $36 object at its place in a free slot from $30, facing
 * as it does. At the list's end, with throws left it counts one off and goes back to step 6 of the list; without, NextWaitToState3_117F.
 * WAITS: no.
 */
static void list_throw(unsigned slot, Object *o)
{
    Stage11Boss *b = boss_of(o);
    FrameStep step = object_play_list(slot, stage11_boss_throw_list());

    if (step == FRAME_LIST_ENDED) {
        if (b->throws == 0) {
            next_wait_to_state_3(o);
            return;
        }
        b->throws--;
        o->anim_step = BOSS_THROW_REPEAT_STEP;
        return;
    }
    if (step == FRAME_CHANGED && o->frame == BOSS_THROW_FRAME) {
        int thrown;

        sound_play(BOSS_THROW_SOUND_A);
        sound_play(BOSS_THROW_SOUND_B);
        thrown = object_find_free(FREE_FIRST, FREE_END);
        if (thrown < 0)
            return;
        object_start_at_place(BOSS_THROWN_KIND, slot, (unsigned)thrown);
        g.objects[thrown].facing_left = o->facing_left;
    }
}

/*
 * @routine 117F:4DA NextOfCycle117F_4DA
 * @routine 117F:4BC JumpByPhaseTable117F4BC (the table at $D4CE: substates 0 to 5)
 * WHAT IT DOES: State 4. The substate's move: 0 picks the next, 1 charges until its list ends, 2 runs, 3 rams, 4 throws, 5 goes back to state 3 with its next count.
 * WAITS: no.
 */
static void boss_move(unsigned slot, Object *o)
{
    switch (o->substate) {
    case MOVE_NEXT: next_of_cycle(o); break;
    case MOVE_CHARGE: charge_until_list_ends(slot, o); break;
    case MOVE_RUN: list_speed_then_count(slot, o); break;
    case MOVE_RAM: charge_list(slot, o); break;
    case MOVE_THROW: list_throw(slot, o); break;
    case MOVE_REST: next_wait_to_state_3(o); break;
    default:
        /* JumpByPhaseTable117F4BC's table at $D4CE on the disc (sector $1179): six words ($D4DA $D500 $D553 $D584 $D600 $D65D), then code */
        stop_unhandled("stage11_kind_34", "move substate", o->substate, MOVE_REST);
    }
}

/*
 * @routine 117F:694 SoundE2AndClearNext117F
 * WHAT IT DOES: End substate 0. No hit box, sound $E2, the next slot emptied, its wait $40 and the substate goes on.
 * WAITS: no.
 */
static void sound_and_clear_next(unsigned slot, Object *o)
{
    o->hitbox_on = 0;
    sound_play(BOSS_END_SOUND);
    object_clear(slot + 1u);
    boss_of(o)->wait = BOSS_END_WAIT;
    o->substate++;
}

/*
 * @routine 117F:6DD StartKind9EOnCount117F
 * WHAT IT DOES: When its wait is one of the eight counts of the table at $D717 it starts a kind $9E object at its place in a free slot from $30, plays sound $18, gives it the speeds'
 * high bytes of that count's pair of the table at $D71F and moves it once. Nothing when no slot is free.
 * WAITS: no.
 */
static void start_kind_9e_on_count(unsigned slot, Object *o)
{
    for (unsigned i = 0; i < BOSS_SHED_COUNTS; i++) {
        if (boss_of(o)->wait == stage11_boss_shed_count(i)) {
            Stage11Speed speed = stage11_boss_shed_speed(i);
            int to = object_find_free(FREE_FIRST, FREE_END);

            if (to < 0)
                return;
            object_start_at_place(BOSS_PIECE_KIND, slot, (unsigned)to);
            sound_play(BOSS_PIECE_SOUND);
            object_set_vx_whole(&g.objects[to], step_whole(speed.vx));     /* the reference stores the high bytes only (shed_piece, stage0b_objects_c.c:233) */
            object_set_vy_whole(&g.objects[to], step_whole(speed.vy));
            object_apply_velocity((unsigned)to);
            return;
        }
    }
}

/*
 * @routine 117F:6AB PlayD6D2ShedKind9E117F
 * WHAT IT DOES: End substate 1. Its colour is $10; it steps the list at $D6D2 and while it runs counts its wait down and sheds pieces (StartKind9EOnCount117F). At the list's end, with a
 * start argument it is gone; else its frame is 0 and the substate goes on.
 * WAITS: no.
 */
static void play_and_shed(unsigned slot, Object *o)
{
    o->sprite_attr = BOSS_SHED_ATTR;
    if (object_play_list(slot, stage11_boss_shed_list()) != FRAME_LIST_ENDED) {
        boss_of(o)->wait--;
        start_kind_9e_on_count(slot, o);
        return;
    }
    if (o->start_arg != 0) {
        object_clear(slot);
        return;
    }
    o->frame = 0;
    o->substate++;
}

/*
 * @routine 117F:72F RaiseSlot67_117F
 * WHAT IT DOES: End substate 2. Once the slot three after it is empty, the object in slot $43 is flipped ($80) with no hit, and raised two pixels a call; when its Y (screen 0) falls below $9F it is put
 * at $9F and this object is gone.
 * WAITS: no.
 */
static void raise_slot_67(unsigned slot, Object *o)
{
    Object *raised = &g.objects[BOSS_RAISE_SLOT];

    (void)o;
    if (g.objects[slot + BOSS_DROP_SLOT].kind != 0)
        return;
    raised->sprite_flip = BOSS_RAISE_FLIP;
    raised->hit_taken = 0;
    object_set_px_y(raised, (uint16_t)(object_px_y(raised) - BOSS_RAISE_STEP));
    if (object_y_screen(raised) != 0 || object_px_y_in_screen(raised) >= BOSS_RAISE_STOP)
        return;
    /* B: the raised object's Y screen and fraction are run-time state (screen 0 here, tested above); it stops at the line within the screen. */
    object_set_px_y_in_screen(raised, BOSS_RAISE_STOP);
    object_clear(slot);
}

/*
 * @routine 117F:67C JumpByPhaseTable117F67C (the table at $D68E: substates 0 to 2)
 * WHAT IT DOES: State 5. The substate's step: 0 sounds and clears the next slot, 1 plays its list shedding pieces, 2 raises the object in slot $43.
 * WAITS: no.
 */
static void boss_end(unsigned slot, Object *o)
{
    switch (o->substate) {
    case END_SOUND: sound_and_clear_next(slot, o); break;
    case END_SHED: play_and_shed(slot, o); break;
    case END_RAISE: raise_slot_67(slot, o); break;
    default:
        /* JumpByPhaseTable117F67C's table at $D68E on the disc (sector $1179): three words ($D694 $D6AB $D72F), then code */
        stop_unhandled("stage11_kind_34", "end substate", o->substate, END_RAISE);
    }
}

/*
 * @routine 117F:328 HoldPreviousWhileHealth17_117F
 * WHAT IT DOES: Until it has let go: while its health is $17 or more, the object before it is put at its place, takes its facing and colour and is moved once by the speeds' high bytes the
 * table at $D810 gives by its frame less 2 (its X speed turned round when it faces left). Below $17 health it steps the state of the object before it on, has let go, and bits 0 and 1 of its pace are cleared.
 * WAITS: no.
 */
static void hold_previous_while_health(unsigned slot, Object *o)
{
    Stage11Boss *b = boss_of(o);
    Object *held = &g.objects[slot - 1u];
    Stage11Speed offset;

    if (b->released != 0)
        return;
    if (o->health < BOSS_HOLD_HEALTH) {
        held->state++;
        b->released = 1;
        o->pace = (uint8_t)(o->pace & BOSS_HOLD_PACE_KEEP);
        return;
    }
    object_copy_place(slot, slot - 1u);
    held->facing_left = o->facing_left;
    held->sprite_attr = o->sprite_attr;
    offset = stage11_boss_hold_offset((uint8_t)(o->frame - 2u));
    object_set_vx_whole(held, step_whole(offset.vx));     /* the reference stores the high bytes only, then negates the X speed as a word (NegateVelocityX) */
    object_set_vy_whole(held, step_whole(offset.vy));
    if (held->facing_left != 0)
        object_negate_velocity_x(slot - 1u);
    object_apply_velocity(slot - 1u);
}

/*
 * @routine 117F:266 ActByStateThenHoldPrevious117F
 * @routine 117F:278 JumpByStateTable117F278 (the table at $D28A: states 0 to 5)
 * @routine 117F:3A6 JumpByPhaseTable117F3A6 (the table at $D3B8: state 1's substates 0 to 2)
 * WHAT IT DOES: Kind $34. Counts its ticks, faces the player in some states, goes to state 5 once dead, takes its frame's hit box, runs its state (0 loads with its arms, 1 enters, 2 and 3
 * advance and retreat, 4 moves, 5 ends) and then holds the object before it.
 * WAITS: no.
 */
void stage11_kind_34(unsigned slot)
{
    Object *o = &g.objects[slot];

    boss_of(o)->ticks++;
    boss_face_player(slot, o);
    boss_state_5_when_dead(o);
    boss_hit_box_by_frame_row(o);
    switch (o->state) {
    case BOSS_LOAD: load_with_arms(slot, o); break;
    case BOSS_ENTER:
        switch (o->substate) {
        case ENTER_LOCK: lock_scroll_at_screen_3(o); break;
        case ENTER_DROP: hold_then_drop(slot, o); break;
        case ENTER_DASH: list_dash_then_state(slot, o); break;
        default:
            /* JumpByPhaseTable117F3A6's table at $D3B8 on the disc (sector $1179): three words ($D3BE $D3D8 $D416), then code */
            stop_unhandled("stage11_kind_34", "enter substate", o->substate, ENTER_DASH);
        }
        break;
    case BOSS_ADVANCE: turn_to_attack_boss(slot, o); break;
    case BOSS_RETREAT: turn_to_back_off(slot, o); break;
    case BOSS_MOVE: boss_move(slot, o); break;
    case BOSS_END: boss_end(slot, o); break;
    default:
        /* JumpByStateTable117F278's table at $D28A on the disc (sector $1179): six words ($D379 $D3A6 $D43E $D49F $D4BC $D67C), then code */
        stop_unhandled("stage11_kind_34", "state", o->state, BOSS_END);
    }
    hold_previous_while_health(slot, o);
}
