/*
 * stage10_g4.c: stage 10's kinds $41 to $4A (the objects' overlay at sector 1019), written from the reference C (src/rondo: calls_b16.c,
 * leaf_b4.c, leaf_b3.c, calls_b9.c, calls_b34.c, calls_b21.c, calls_b22.c, calls_b41.c, calls_b38.c, calls_b4.c, calls_b23.c, calls_b11.c,
 * calls_b31.c, calls_b7.c, calls_b6.c, calls_b5.c, stage_unreached_c.c, stage0a_objects_c.c, calls_b24.c, checked_jump_b.c,
 * hit_checks_b.c, jump_tables_b.c, calls_b14.c, calls_b40.c, calls_b37.c, calls_b10.c) and read against the overlay's own bytes, which
 * differ from the reference C in two places: the lead's pieces are numbered from 0 (the reference C starts the count at 1), and
 * kind $45's turn toward its point takes the turned angle (the reference C's StageUnreached copy takes the angle before the turn).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio.h"
#include "data/stage10_g4_tables.h"
#include "math/math.h"
#include "object/item_views.h"
#include "object/stage10.h"
#include "object/stage10_g4.h"
#include "player/player.h"
#include "system/channels.h"
#include "system/progress.h"

#define HIT_DEAD 0x80u                  /* hit_status bit 7 */

/* A state, substate or index the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}
#define FREE_FIRST 0x30u                /* FindFreeSlotFrom30's range */
#define FREE_END 0x40u

/* ---- the lead (kind $41) and its pieces (kind $42) ---- */

#define LEAD_SLOT 0x10u
#define LEAD_AWAKE_KIND 0xC1u           /* the pieces go on only while slot $10 holds this */
#define PIECE_KIND 0xC2u
#define PIECE_FIRST_SLOT 0x11u
#define PIECES 15u
#define ROW_KIND 0xC3u
#define ROW_FIRST_SLOT 0x11u
#define ROW_END_SLOT 0x19u
#define GONE_KIND 0x9C
#define TRAIL_BYTES 0x1Du               /* the longest lag a piece reads at is $1C (piece 14, the lag table: 0, 2 .. $1C) */
#define TRAIL_START_ANGLE 0x40u

#define LEAD_STATE_START 0
#define LEAD_STATE_LAND 1
#define LEAD_STATE_STALK 2
#define LEAD_STATE_RETREAT 3
#define LEAD_STATE_TURN 4
#define LEAD_STATE_ROW 5

#define LEAD_START_COUNT 0x48
#define LEAD_COUNT_AGAIN 0xC0
#define LEAD_WAKE_NEAR 0x70u            /* the player nearer than this wakes it */
#define LEAD_STALK_NEAR 0x50u
#define LEAD_RETREAT_FAR 0x60u
#define LEAD_HARD_HIT 5u
#define LEAD_LAND_HEIGHT 8
#define LEAD_WALK_HEIGHT 8
#define LEAD_STEER_TARGET 0x40
#define LEAD_STEER_STEP 8
#define LEAD_BOB_SPEED 0x0200u          /* the amplitude of its bob, 8.8 */
#define LEAD_BOB_PHASE_STEP 4
#define LEAD_BOB_STEP 0x0B              /* the step of its bob list from which it bobs */
#define LEAD_TURN_SOUND 0x1A
#define LEAD_ANGLE_MASK 0xF8u
#define LEAD_MODE_FOLLOW 1              /* the pieces follow the trail */
#define LEAD_MODE_LAUNCH 2              /* the pieces fly off on their own angles */

/* The lead's own state (kind $41). */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it points; the trail's source */
    uint16_t bob;                       /* its bob, 8.8; the whole part joins the angle in the trail */
    uint8_t bob_phase;                  /* the angle its bob's cosine is taken of */
    uint8_t frames;                     /* counted on each frame */
    uint8_t way;                        /* which of the two walk speeds */
    uint8_t count;                      /* frames to the next state 4; halved by a hard hit */
    uint8_t mode;                       /* what the pieces do (LEAD_MODE_*; 0 they orbit) */
    uint8_t turns;                      /* turns made; its low bit picks the aim's offset */
} G4Lead;
OBJECT_OWN_FITS(G4Lead);

/* A piece's own state (kind $42). */
typedef OBJECT_OWN_VIEW {
    uint8_t index;                      /* its number from 0, its lag in the trail and its frame */
    uint8_t angle;                      /* the angle it flies along */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t landed;                     /* 1 once piece $E has asked the ground */
} G4Piece;
OBJECT_OWN_FITS(G4Piece);

#define PIECE_TAIL_INDEX 0x0E           /* the piece that is hit-tested and that asks the ground */
#define PIECE_SPEED 0x0500              /* 5 pixels a frame, 8.8 */
#define PIECE_ATTR 0x10
#define PIECE_ORBIT_SOUND 0x19
#define PIECE_PROBE_REQUEST 0x03u       /* floor and wall asked */
#define SPARK_KIND 0x9A
#define SPARKS 6u

/* The trail of angles the lead leaves, newest first, which the pieces read at their lags. */
static uint8_t trail[TRAIL_BYTES];

/* The trail empty (zeros) for a stage 10 start. */
void stage10_trail_clear(void)
{
    memset(trail, 0, sizeof trail);
}

static G4Lead *lead_of(unsigned slot)
{
    return OBJECT_OWN(G4Lead, &g.objects[slot]);
}

static G4Piece *piece_of(unsigned slot)
{
    return OBJECT_OWN(G4Piece, &g.objects[slot]);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 101E:0B2 StartLeaderAndTrail101E
 * WHAT IT DOES: The lead's state 0. Loads its record (a start argument turns its flip to $80), its count $48 and angle $40, fills the
 * trail with $40 and starts fifteen kind $C2 pieces in the next slots, numbered 0 to 14.
 * WAITS: no.
 */
static void lead_start(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    (void)object_load_record(slot);
    if (o->start_arg != 0)
        o->sprite_flip = 0x80;
    l->count = LEAD_START_COUNT;
    l->angle = TRAIL_START_ANGLE;
    memset(trail, TRAIL_START_ANGLE, sizeof trail);
    for (unsigned n = 0; n < PIECES; n++) {
        unsigned to = slot + 1u + n;

        object_clear(to);
        object_start_at_place(PIECE_KIND, slot, to);
        piece_of(to)->index = (uint8_t)n;
    }
}

/*
 * @routine 101E:0F0 LandThenWake101E
 * WHAT IT DOES: The lead's state 1. Plays its list while it falls and lands. Once it is hit, or the player is nearer than $70 across, its
 * animation starts over, its hit box is on and it goes on a state.
 * WAITS: no.
 */
static void lead_land(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, g4_lead_land_list());
    (void)object_stop_on_landing(slot, LEAD_LAND_HEIGHT, true, false);
    if (o->hit_taken == 0 && object_distance_x(slot).distance >= LEAD_WAKE_NEAR)
        return;
    restart_animation(o);
    o->hitbox_on = 2;
    o->state++;
}

/*
 * @routine 101E:151 WalkByTable101E
 * WHAT IT DOES: Plays the walk list, moves along X at the speed its way picks and, where the wall ahead is, turns round and moves back.
 * WAITS: no.
 */
static void lead_walk(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned ahead;

    (void)object_play_list(slot, g4_lead_walk_list());
    o->vx = g4_lead_walk_speed(lead_of(slot)->way);
    object_apply_velocity_x(slot);
    (void)object_probe_terrain(PROBE_WALL, slot, LEAD_WALK_HEIGHT, PROBE_LOOK_PLAIN);
    ahead = o->vx < 0 ? 0u : 2u;
    if (((g.tile_hit[ahead] | g.tile_hit[ahead + 1u]) & PROBE_WALL) == 0)
        return;
    object_negate_velocity_x(slot);
    object_apply_velocity_x(slot);
}

/*
 * @routine 101E:1A2 SteerAndBob101E
 * WHAT IT DOES: Turns its angle toward $40 by 8 and adds a bob (its phase's cosine at amplitude 2) to its bob; the phase moves on by 4,
 * and at the end of each cycle the bob is 0 again and its mark $80.
 * WAITS: no.
 */
static void lead_steer(unsigned slot)
{
    G4Lead *l = lead_of(slot);
    unsigned phase;

    l->angle = turn_angle_toward(l->angle, LEAD_STEER_TARGET, LEAD_STEER_STEP);
    l->bob = (uint16_t)(l->bob + scale_by_cosine(l->bob_phase, LEAD_BOB_SPEED));
    phase = (unsigned)l->bob_phase + LEAD_BOB_PHASE_STEP;
    if (phase > 0xFFu)          /* the phase (an angle of 256 steps) comes round: a new bob cycle */
        l->bob = 0;
    l->bob_phase = (uint8_t)phase;
}

/*
 * @routine 101E:1EB CountToState4_101E
 * WHAT IT DOES: Counts its count down; at 0 the count is $C0 again and the lead is in state 4 (substate 0): true.
 * WAITS: no.
 */
static bool lead_count_to_turn(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    if (l->count == 0) {
        l->count = LEAD_COUNT_AGAIN;
        o->state = LEAD_STATE_TURN;
        o->substate = 0;
        return true;
    }
    l->count--;
    return false;
}

/*
 * @routine 101E:124 StalkNear101E
 * @routine 101E:127 StalkNearOrbit101E
 * WHAT IT DOES: The lead's state 2. Walks, steers and bobs; its way is its facing, and every fourth frame it faces the player. The count
 * runs; with the player nearer than $50 across, state 3.
 * WAITS: no.
 */
static void lead_stalk(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    lead_walk(slot);
    lead_steer(slot);
    l->way = o->facing_left;
    if ((l->frames & 0x03u) == 0)
        o->facing_left = object_left_of_player(slot);
    if (lead_count_to_turn(slot))
        return;
    if (object_distance_x(slot).distance >= LEAD_STALK_NEAR)
        return;
    o->state = LEAD_STATE_RETREAT;
}

/*
 * @routine 101E:207 RetreatFar101E
 * WHAT IT DOES: The lead's state 3. Walks, steers and bobs; its way is the other of its facing, and every fourth frame it faces the
 * player. The count runs; with the player at least $60 across, state 2.
 * WAITS: no.
 */
static void lead_retreat(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    lead_walk(slot);
    lead_steer(slot);
    l->way = (uint8_t)(o->facing_left ^ 0x01u);
    if ((l->frames & 0x03u) == 0)
        o->facing_left = object_left_of_player(slot);
    if (lead_count_to_turn(slot))
        return;
    if (object_distance_x(slot).distance < LEAD_RETREAT_FAR)
        return;
    o->state = LEAD_STATE_STALK;
}

/*
 * @routine 101E:24E RestartAndCountWorkN101E
 * WHAT IT DOES: State 4, substate 0. Its animation starts over, the substate and its turn count go on and the
 * pieces follow the trail.
 * WAITS: no.
 */
static void lead_turn_begin(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    restart_animation(o);
    o->substate++;
    l->turns++;
    l->mode = LEAD_MODE_FOLLOW;
}

/*
 * @routine 101E:26B TurnThenTrail101E
 * WHAT IT DOES: State 4, substate 1. Its angle turns by a step of its facing's while the turn's list plays; at the list's end, sound $1A,
 * its angle is the aim from the next slot at the player (offset in Y by its turn count) in multiples of 8, the whole trail holds that
 * angle, the pieces are launched (mode 2) and the substate goes on.
 * WAITS: no.
 */
static void lead_turn(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);
    const Object *next = &g.objects[slot + 1u];
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t angle;

    l->angle = (uint8_t)(l->angle + g4_lead_turn(o->facing_left));
    if (object_play_list(slot, g4_lead_turn_list()) != FRAME_LIST_ENDED)
        return;
    sound_play(LEAD_TURN_SOUND);
    angle = (uint8_t)(angle_between_offset(object_px_x(next), object_px_y(next), object_px_x(player), object_px_y(player), 0,
                                           g4_lead_offset(l->turns & 0x01u)) & LEAD_ANGLE_MASK);
    l->angle = angle;
    memset(trail, angle, sizeof trail);
    l->mode = LEAD_MODE_LAUNCH;
    o->substate++;
}

/*
 * @routine 101E:2DB BobWhileList101E
 * WHAT IT DOES: State 4, substate 2. From step $0B of its list it is in mode 0 and steers and bobs; at the list's end it is in mode 0
 * and in state 2 again, substate 0.
 * WAITS: no.
 */
static void lead_bob(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    if (o->anim_step >= LEAD_BOB_STEP) {
        l->mode = 0;
        lead_steer(slot);
    }
    if (object_play_list(slot, g4_lead_bob_list()) != FRAME_LIST_ENDED)
        return;
    l->mode = 0;
    o->state = LEAD_STATE_STALK;
    o->substate = 0;
}

/*
 * @routine 101E:236 JumpByPhaseTable101E236
 * WHAT IT DOES: The lead's state 4: the routine for its substate, 0 to 2 (the table at $CA48).
 * WAITS: no.
 */
static void lead_turn_states(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: lead_turn_begin(slot); break;
    case 1: lead_turn(slot); break;
    case 2: lead_bob(slot); break;
    default:
        /* JumpByPhaseTable101E236's table at $CA48 on the disc: three words (substates 0 to 2), then $089E, which is no handler of this kind */
        stop_unhandled("lead_turn_states", "state 4 substate", g.objects[slot].substate, 2);
    }
}

/*
 * @routine 101E:36C StartRowAndClear101E
 * WHAT IT DOES: The lead's state 5. Starts kind $C3 objects at its place in slots $11 to $18 with its flip, then it goes.
 * WAITS: no.
 */
static void lead_row(unsigned slot)
{
    const Object *o = &g.objects[slot];

    for (unsigned to = ROW_FIRST_SLOT; to < ROW_END_SLOT; to++) {
        object_clear(to);
        object_start_at_place(ROW_KIND, slot, to);
        g.objects[to].sprite_flip = o->sprite_flip;
    }
    object_clear(slot);
}

/*
 * @routine 101E:094 JumpByStateTable101E094
 * WHAT IT DOES: The lead's routine for its state, 0 to 5 (the table at $C8A6).
 * WAITS: no.
 */
static void lead_states(unsigned slot)
{
    switch (g.objects[slot].state) {
    case LEAD_STATE_START: lead_start(slot); break;
    case LEAD_STATE_LAND: lead_land(slot); break;
    case LEAD_STATE_STALK: lead_stalk(slot); break;
    case LEAD_STATE_RETREAT: lead_retreat(slot); break;
    case LEAD_STATE_TURN: lead_turn_states(slot); break;
    case LEAD_STATE_ROW: lead_row(slot); break;
    default:
        /* JumpByStateTable101E094's table at $C8A6: six words (states 0 to 5), then $D220, which is no handler of this kind */
        stop_unhandled("lead_states", "state", g.objects[slot].state, LEAD_STATE_ROW);
    }
}

/*
 * @routine 101D:7DA LeadTrail101D
 * @routine 101E:07C HalveWorkKOnHit101E
 * @routine 101E:087 HitToState5_101E
 * WHAT IT DOES: Kind $41. Counts its frames; a hard hit (5 or more) halves its count; a hit that kills it is state 5; then the routine for
 * its state; then the trail moves along one and takes the lead's angle plus the whole part of its bob at its head (the lead's own
 * state, cleared by state 5, gives 0).
 * WAITS: no.
 */
void stage10_kind_41(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Lead *l = lead_of(slot);

    l->frames++;
    if (o->hit_taken >= LEAD_HARD_HIT)
        l->count >>= 1;
    if ((o->hit_status & HIT_DEAD) != 0)
        o->state = LEAD_STATE_ROW;
    lead_states(slot);
    memmove(&trail[1], &trail[0], sizeof trail - 1u);
    trail[0] = (uint8_t)((uint8_t)step_whole((int16_t)l->bob) + l->angle);
}

/*
 * @routine 101E:553 StartSix9A_101E
 * WHAT IT DOES: Starts up to six kind $9A objects at this place in free slots from $30, each thrown item with number 1 and its own row
 * (0 to 5) of the speed table; it stops at the first free slot it does not find.
 * WAITS: no.
 */
static void piece_start_sparks(unsigned slot)
{
    for (unsigned n = 0; n < SPARKS; n++) {
        int to = object_find_free(FREE_FIRST, FREE_END);
        Object *s;

        if (to < 0)
            break;
        s = &g.objects[to];
        THROWN_NUMBER(s) = 1;
        object_start_at_place(SPARK_KIND, slot, (unsigned)to);
        s->sprite_flip = 0x80;
        THROWN_ROW(s) = (uint8_t)n;
    }
}

/*
 * @routine 101E:3AF LoadFrameByWorkD101E
 * WHAT IT DOES: A piece's state 0. Loads its record, takes the lead's flip, and unless it is piece $E has its hit box off and attribute
 * $10; its frame by its number; its speed 5.
 * WAITS: no.
 */
static void piece_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Piece *p = piece_of(slot);

    (void)object_load_record(slot);
    o->sprite_flip = g.objects[LEAD_SLOT].sprite_flip;
    if (p->index != PIECE_TAIL_INDEX) {
        o->hitbox_on = 0;
        o->sprite_attr = PIECE_ATTR;
    }
    o->frame = g4_piece_frame(p->index);
    p->speed = PIECE_SPEED;
}

/*
 * @routine 101E:42B FollowPreviousWithSlot16_101E
 * WHAT IT DOES: A piece takes the lead's hit box state and the place of the slot before it; piece 0 then moves by the whole speeds the
 * lead's frame gives (turned round when the lead faces left).
 * WAITS: no.
 */
static void piece_follow(unsigned slot)
{
    Object *o = &g.objects[slot];
    const Object *lead = &g.objects[LEAD_SLOT];
    G4Move move;

    o->hitbox_on = lead->hitbox_on;
    object_copy_place(slot - 1u, slot);
    if (piece_of(slot)->index != 0)
        return;
    move = g4_piece_first_move(lead->frame);
    /* B: piece 0's speeds carry the fractions its angle-velocity (piece_lead, last frame) left; the table gives whole parts only (low byte 0) */
    object_set_vx_whole(o, step_whole(move.vx));
    object_set_vy_whole(o, step_whole(move.vy));
    if (lead->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity(slot);
}

/* The angle the trail holds at a piece's lag (0, 2 .. $1C by the piece's number, all inside the trail). */
static uint8_t piece_trail_angle(const G4Piece *p)
{
    unsigned lag = g4_piece_lag(p->index);

    if (lag >= TRAIL_BYTES)
        stop_unhandled("piece_trail_angle", "lag", lag, TRAIL_BYTES - 1u);
    return trail[lag];
}

/*
 * @routine 101E:3E5 OrbitByTrail101E
 * WHAT IT DOES: A piece's state 1. Follows, then takes the angle the trail holds at its lag and flies out along it; once the lead's mode is
 * not 0, state 2.
 * WAITS: no.
 */
static void piece_orbit(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Piece *p = piece_of(slot);

    piece_follow(slot);
    p->angle = piece_trail_angle(p);
    object_set_velocity_from_angle(o, p->angle, p->speed);
    object_apply_velocity(slot);
    if (lead_of(LEAD_SLOT)->mode == 0)
        return;
    o->state++;
}

/*
 * @routine 101E:4A5 LeadOrLaunch101E
 * WHAT IT DOES: A piece's state 2. Follows. While the lead's mode is 1 it takes the trail's angle at its lag and flies out along it at
 * half the Y speed; otherwise it flies out on its own angle at half the Y speed, its landing byte clear, and goes on a state.
 * WAITS: no.
 */
static void piece_lead(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Piece *p = piece_of(slot);
    bool follows;

    piece_follow(slot);
    follows = lead_of(LEAD_SLOT)->mode == LEAD_MODE_FOLLOW;
    if (!follows)
        p->landed = 0;
    else
        p->angle = piece_trail_angle(p);
    object_set_velocity_from_angle(o, p->angle, p->speed);
    o->vy = (int16_t)(o->vy >> 1);
    object_apply_velocity(slot);
    if (!follows)
        o->state++;
}

/*
 * @routine 101E:4F5 OrbitUntilLanding101E
 * WHAT IT DOES: A piece's state 3. Follows. Its angle turns by a step of the lead's facing's until it is the lead's angle; at it, piece $E
 * asks the ground once (floor and wall, height 0) and where there is any, sound $19 and six sparks. It flies out along its angle; once
 * the lead's mode is 0 it goes two states back.
 * WAITS: no.
 */
static void piece_loop(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Piece *p = piece_of(slot);
    const Object *lead = &g.objects[LEAD_SLOT];

    piece_follow(slot);
    if ((uint8_t)(p->angle & LEAD_ANGLE_MASK) != lead_of(LEAD_SLOT)->angle) {
        p->angle = (uint8_t)(p->angle + g4_orbit_turn(lead->facing_left));
    } else if (p->index == PIECE_TAIL_INDEX && p->landed == 0) {
        p->landed++;
        if ((object_probe_terrain(PIECE_PROBE_REQUEST, slot, 0, PROBE_LOOK_PLAIN) & 0x03u) != 0) {
            sound_play(PIECE_ORBIT_SOUND);
            piece_start_sparks(slot);
        }
    }
    object_set_velocity_from_angle(o, p->angle, p->speed);
    object_apply_velocity(slot);
    if (lead_of(LEAD_SLOT)->mode != 0)
        return;
    o->state -= 2;
}

/*
 * @routine 101E:385 ByStateWhileSlot10IsC1_101E
 * WHAT IT DOES: Kind $42. While slot $10 holds kind $C1 runs the routine for the piece's state (0 to 3); else it becomes kind $9C in
 * state 0.
 * WAITS: no.
 */
void stage10_kind_42(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (g.objects[LEAD_SLOT].kind != LEAD_AWAKE_KIND) {
        o->kind = GONE_KIND;
        o->state = 0;
        return;
    }
    switch (o->state) {
    case 0: piece_load(slot); break;
    case 1: piece_orbit(slot); break;
    case 2: piece_lead(slot); break;
    case 3: piece_loop(slot); break;
    default:
        /* ByStateWhileSlot10IsC1_101E's table at $CBA7: four words (states 0 to 3), then $D220, which is no handler of this kind */
        stop_unhandled("stage10_kind_42", "state", o->state, 3);
    }
}

/* ---- kind $43: the row the lead drops ---- */

#define ROW_SPRITES 0x07
#define ROW_ATTR 0x10
#define ROW_FRAME_FIRST 0x14
#define ROW_SPIT_KIND 0x9D
#define ROW_SPIT_SOUND 0x18
#define ROW_TURN_MASK 0x07u

/*
 * @routine 101E:5F4 SpawnInTurn101E
 * WHAT IT DOES: On the frame of eight (the wave counter's low three bits) that is this slot's number less $11: sound $18 and a kind $9D
 * object at its place in a free slot from $30, with its flip.
 * WAITS: no.
 */
static void row_spit(unsigned slot)
{
    const Object *o = &g.objects[slot];
    int to;

    if ((uint8_t)(slot - ROW_FIRST_SLOT) != (g.wave_counter & ROW_TURN_MASK))
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    sound_play(ROW_SPIT_SOUND);
    object_start_at_place(ROW_SPIT_KIND, slot, (unsigned)to);
    g.objects[to].sprite_flip = o->sprite_flip;
}

/*
 * @routine 101E:579 StartBySlotFrom11_101E
 * @routine 101E:5EB SpawnInTurnAndFall101E
 * WHAT IT DOES: Kind $43. In state 0 starts from its record with sprite set 7, attribute $10 and frame $14 plus its slot less $11, moves
 * once by the whole speeds its slot gives, then takes the full speeds its slot gives. In any other state spits in turn, falls under
 * gravity and moves (SpawnInTurnAndFall101E, $5EB).
 * WAITS: no.
 */
void stage10_kind_43(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned nth = (uint8_t)(slot - ROW_FIRST_SLOT);
    G4Move move;
    G4DropSpeed speed;

    if (o->state != 0) {
        row_spit(slot);
        object_apply_gravity(slot);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    o->sprite_set = ROW_SPRITES;
    o->sprite_attr = ROW_ATTR;
    o->frame = (uint8_t)(nth + ROW_FRAME_FIRST);
    move = g4_drop_move(nth);
    o->vx = move.vx;           /* state 0 of a slot started emptied: both speeds were 0, the table holds the whole first step */
    o->vy = move.vy;
    object_apply_velocity(slot);
    speed = g4_drop_speed(nth);
    o->vx = speed.vx;
    o->vy = speed.vy;
}

/* ---- kind $44: the spawner, and kind $45: what it starts ---- */

#define SPAWN_KIND 0x45
#define SPAWN_FIRST_SLOT 0x20u
#define SPAWN_END_SLOT 0x23u
#define SPAWN_SCROLL_X 0x00C0u          /* the spawner waits for the level scroll to pass this */
#define SPAWN_WAIT_FAILED_BASE 0x40u
#define SPAWN_WAIT_MASK 0x3Fu
#define SPAWN_WAIT_STARTED_BASE 0x100u

/* The spawner's own state (kind $44). */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* places 0 and 1 (work_d, work_e): frames to its next try */
} G4Spawner;
OBJECT_OWN_FITS(G4Spawner);

/*
 * @routine 101E:618 SpawnerPastStart101E
 * WHAT IT DOES: Kind $44. State 0 loads its record. Past the first $C0 of the level it counts its wait down; at 0 it starts a kind $45
 * object at its place in the first empty of slots $20 to $22 and waits $100 plus a random 0 to $3F; with none empty it waits a random
 * $40 to $7F.
 * WAITS: no.
 */
void stage10_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Spawner *s = OBJECT_OWN(G4Spawner, o);
    unsigned to = SPAWN_FIRST_SLOT;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (scroll_level_x(0) < SPAWN_SCROLL_X)
        return;
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    while (g.objects[to].kind != 0) {
        to++;
        if (to >= SPAWN_END_SLOT) {
            s->wait = (uint16_t)((next_random(&g.random) & SPAWN_WAIT_MASK) + SPAWN_WAIT_FAILED_BASE);
            return;
        }
    }
    object_start_at_place(SPAWN_KIND, slot, to);
    s->wait = (uint16_t)(SPAWN_WAIT_STARTED_BASE + (next_random(&g.random) & SPAWN_WAIT_MASK));
}

#define FALLER_FRAME_HIT 0x21
#define FALLER_RETURN_ANGLE_MASK 0xFEu
#define FALLER_POINTS_CLOSE 4u          /* within 4 either way of the point's angle (the compare's 8 wide) */
#define FALLER_POINTS_WIDTH 8u
#define FALLER_TURN 2
#define FALLER_SPEED_STEP_UP 0x0018u
#define FALLER_SPEED_STEP_DOWN 0x0010u
#define FALLER_SPEED_TOP 0x01C0u
#define FALLER_SPEED_FLOOR 0x00E0u
#define FALLER_WAIT_BASE 0x30u
#define FALLER_WAIT_MASK 0x3Fu
#define FALLER_POINT_MASK 0x07u
#define FALLER_X_BASE 0xC0u
#define FALLER_X_MASK 0x7Fu
#define FALLER_START_Y 0xFFF0u
#define FALLER_LAST_SCREEN 1u           /* it is gone once its Y screen is this */
#define FALLER_DROP_KIND 0x9D
#define FALLER_DROP_BEAT 0x07u

/* The faller's own state (kind $45). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counted on each frame */
    uint8_t angle;                      /* the angle it flies along, in even values */
    uint16_t speed;                     /* its speed, 8.8 */
    uint8_t point;                      /* which of the eight points about the player it makes for */
    uint8_t timer;                      /* frames left before it picks a point again */
} G4Faller;
OBJECT_OWN_FITS(G4Faller);

/*
 * @routine 101E:68F HitToState2Frame101E
 * WHAT IT DOES: Under state 2, once hit: frame $21, no vertical speed, state 2, substate 0 and the hit box off.
 * WAITS: no.
 */
static void faller_hit(Object *o)
{
    if (o->state >= 2 || (o->hit_status & HIT_DEAD) == 0)
        return;
    o->frame = FALLER_FRAME_HIT;
    o->vy = 0;
    o->state = 2;
    o->substate = 0;
    o->hitbox_on = 0;
}

/*
 * @routine 101E:6B4 LoadAtRandomTop101E
 * WHAT IT DOES: The faller's state 0. Loads its record and puts it above the screen at X a random $C0 to $13F (the low byte of it).
 * WAITS: no.
 */
static void faller_load(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    object_set_px_x(o, (uint8_t)((next_random(&g.random) & FALLER_X_MASK) + FALLER_X_BASE));
    object_set_px_y(o, FALLER_START_Y);
}

/*
 * @routine 101E:6D0 CircleNearPlayer101E
 * WHAT IT DOES: The faller's state 1. Faces by the side of the player and plays its list; every $30 to $6F frames picks one of eight
 * points about the player; moves along its angle at its speed; turns its angle two steps toward the point (in even values); and while
 * within 4 of the point's angle speeds up by $18 to $1C0, else slows by $10 to $E0.
 * WAITS: no.
 */
static void faller_circle(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Faller *f = OBJECT_OWN(G4Faller, o);
    const Object *player = &g.objects[PLAYER_SLOT];
    G4Point point;
    uint8_t aim;

    o->facing_left = object_left_of_player(slot);
    (void)object_play_list(slot, g4_circle_list());
    if (f->timer == 0) {
        f->timer = (uint8_t)((next_random(&g.random) & FALLER_WAIT_MASK) + FALLER_WAIT_BASE);
        f->point = next_random(&g.random) & FALLER_POINT_MASK;
    }
    f->timer--;
    object_set_velocity_from_angle(o, f->angle, f->speed);
    object_apply_velocity(slot);
    point = g4_circle_point(f->point);
    aim = angle_between(object_px_x(o), object_px_y(o), (uint16_t)(object_px_x(player) + point.x),
                        (uint16_t)(object_px_y(player) + point.y));
    f->angle = (uint8_t)(turn_angle_toward(f->angle, aim, FALLER_TURN) & FALLER_RETURN_ANGLE_MASK);
    /*
     * The reference (101E:6D0 CircleNearPlayer101E) tests the 8.8 speed's whole part and fraction: at the top when the whole part is at
     * least 1 and the fraction at least $C0, under the floor when the whole part is 0 and the fraction under $E0. The speed starts 0
     * (a slot is empty only after object_clear, which zeroes it all) and only this routine writes it: it is set to $E0 or $01C0, gains $18 only while it
     * is under $01C0 (the whole-value test below) and loses $10 only from $E0 or more, so it never exceeds $01D7 and never goes under
     * $D0. Within $0000 to $01FF the two tests are exactly `speed >= $01C0` and `speed < $00E0`.
     */
    if ((uint8_t)(f->angle - aim + FALLER_POINTS_CLOSE) < FALLER_POINTS_WIDTH) {
        if (f->speed >= FALLER_SPEED_TOP)
            f->speed = FALLER_SPEED_TOP;
        else
            f->speed = (uint16_t)(f->speed + FALLER_SPEED_STEP_UP);
        return;
    }
    if (f->speed < FALLER_SPEED_FLOOR)
        f->speed = FALLER_SPEED_FLOOR;
    else
        f->speed = (uint16_t)(f->speed - FALLER_SPEED_STEP_DOWN);
}

/*
 * @routine 101E:7D3 FallDroppingKind9D101E
 * WHAT IT DOES: The faller's state 2. Falls and moves down; gone once its Y screen is 1; else on every eighth of its frames starts a kind
 * $9D object at its place in a free slot from $30.
 * WAITS: no.
 */
static void faller_fall(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Faller *f = OBJECT_OWN(G4Faller, o);
    int to;

    object_apply_gravity(slot);
    object_apply_velocity_y(slot);
    if (object_y_screen(o) == FALLER_LAST_SCREEN) {
        object_clear(slot);
        return;
    }
    if ((f->frames & FALLER_DROP_BEAT) != 0)
        return;
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to >= 0)
        object_start_at_place(FALLER_DROP_KIND, slot, (unsigned)to);
}

/*
 * @routine 101E:671 CheckedJump101E671
 * WHAT IT DOES: Kind $45. Counts its frames, takes a hit (HitToState2Frame101E at $CE8F), then runs the routine for its state, 0 to 2
 * (the table at $CE89).
 * WAITS: no.
 */
void stage10_kind_45(unsigned slot)
{
    Object *o = &g.objects[slot];

    OBJECT_OWN(G4Faller, o)->frames++;
    faller_hit(o);
    switch (o->state) {
    case 0: faller_load(slot); break;
    case 1: faller_circle(slot); break;
    case 2: faller_fall(slot); break;
    default:
        /* CheckedJump101E671's table at $CE89: three words (states 0 to 2), then $A8BD, which is no handler of this kind */
        stop_unhandled("stage10_kind_45", "state", o->state, 2);
    }
}

/* ---- kind $48: the spill ---- */

#define SPILL_WATCH_SLOT 0x1Eu          /* it goes on once this slot is empty */
#define SPILL_NEAR 0x50u
#define SPILL_COUNT 0x80
#define SPILL_ATTR 0x10
#define SPILL_SOUND 0x15
#define SPILL_KIND 0x9B
#define SPILL_SCRIPT 0x81
#define SPILL_SCRIPT_SLOT 5u
#define SPILL_BEAT 0x07u
#define SPILL_VY_MASK 0x3Fu
#define SPILL_VY_BASE 0x20
#define SPILL_VX_MASK 0x0Fu
#define SPILL_VX_BASE (-0x18)

/* The spill's own state (kind $48). */
typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* frames of spilling left */
} G4Spill;
OBJECT_OWN_FITS(G4Spill);

/*
 * @routine 101F:68F StateOnWhenSlot30Free101F
 * WHAT IT DOES: The spill's state 1. Goes on a state once slot $1E is empty.
 * WAITS: no.
 */
static void spill_wait(Object *o)
{
    if (g.objects[SPILL_WATCH_SLOT].kind == 0)
        o->state++;
}

/*
 * @routine 101F:698 WakeWhenNear101F
 * WHAT IT DOES: The spill's state 2. With the player nearer than $50 across, goes on a state with its count $80 and attribute $10.
 * WAITS: no.
 */
static void spill_wake(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_distance_x(slot).distance >= SPILL_NEAR)
        return;
    o->state++;
    OBJECT_OWN(G4Spill, o)->count = SPILL_COUNT;
    o->sprite_attr = SPILL_ATTR;
}

/*
 * @routine 101F:6AD SpillThenEnd101F
 * WHAT IT DOES: The spill's state 3. Counts down; while it runs, on every eighth frame sound $15, and a kind $9B object at its place in a
 * free slot from $30 with a random Y speed (whole part) of -$20 to $1F and X speed of -$18 to -9, moved once along Y then X. At the end:
 * script $81 in slot 5, its event recorded, the stage's doors released, and it goes.
 * WAITS: no.
 */
static void spill_pour(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Spill *s = OBJECT_OWN(G4Spill, o);
    Object *piece;
    int to;

    if (--s->count != 0) {
        if ((g.wave_counter & SPILL_BEAT) == 0)
            sound_play(SPILL_SOUND);
        to = object_find_free(FREE_FIRST, FREE_END);
        if (to < 0)
            return;
        piece = &g.objects[to];
        object_start_at_place(SPILL_KIND, slot, (unsigned)to);
        piece->vy = (int16_t)(((int)(next_random(&g.random) & SPILL_VY_MASK) - SPILL_VY_BASE) * 256);   /* object_find_free emptied the slot */
        piece->vx = (int16_t)(((int)(next_random(&g.random) & SPILL_VX_MASK) + SPILL_VX_BASE) * 256);
        object_apply_velocity_y((unsigned)to);
        object_apply_velocity_x((unsigned)to);
        return;
    }
    script_slot_start(SPILL_SCRIPT_SLOT, 1, SPILL_SCRIPT);
    (void)record_object_event(slot);
    g.stage_door_held = 0;
    object_clear(slot);
}

/*
 * @routine 101F:675 JumpByStateTable101F675
 * WHAT IT DOES: Kind $48. The routine for its state, 0 to 3 (the table at $D687): its record with its start argument as its frame (the
 * same code as kind $20's), the wait for slot $1E, the wait for the player, the spill.
 * WAITS: no.
 */
void stage10_kind_48(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: stage10_kind_20(slot); break;
    case 1: spill_wait(o); break;
    case 2: spill_wake(slot); break;
    case 3: spill_pour(slot); break;
    default:
        /* JumpByStateTable101F675's table at $D687: four words (states 0 to 3), then $6EAD, which is no handler of this kind */
        stop_unhandled("stage10_kind_48", "state", o->state, 3);
    }
}

/* ---- kind $49: the hopper ---- */

#define SCOUT_STATE_LOAD 0
#define SCOUT_STATE_WAIT 1
#define SCOUT_STATE_WALK 2
#define SCOUT_STATE_ACT 3
#define SCOUT_STATE_ROW 4

#define SCOUT_HIT_SOUND 0xDD
#define SCOUT_FRAME_STAND 0x74
#define SCOUT_FRAME_HOP 0x81
#define SCOUT_COUNT_START 0x40
#define SCOUT_COUNT_BACK 0x10
#define SCOUT_NEAR 0x50u
#define SCOUT_FAR 0x5Cu
#define SCOUT_LAST_SLOT 0x1Au           /* the one slot of its kind that faces left from the start */
#define SCOUT_WALK_LEFT 0x18u           /* x from here to $E7 it walks, else it hops */
#define SCOUT_WALK_RIGHT 0xE8u
#define SCOUT_WALK_HEIGHT 6
#define SCOUT_LAND_HEIGHT 6
#define SCOUT_LAND_COUNT 6
#define SCOUT_WAIT_ARG 0x18             /* with this start argument it waits for the event below */
#define SCOUT_WAIT_EVENT 0x2A
#define SCOUT_FLY_VX (-0x0100)
#define SCOUT_FLY_VY (-0x0200)
#define SCOUT_HOP_VX (-0x01C0)
#define SCOUT_HOP_VY (-0x0600)
#define SCOUT_SPAWN_KIND 0x30
#define SCOUT_SPAWN_SOUND 0x06
#define SCOUT_ROW_KIND 0x25
#define SCOUT_ROWS 8u
#define SCOUT_ROW_COUNT 0x8C
#define SCOUT_CYCLE_MASK 0x07u

/* The hopper's own state (kind $49). */
typedef OBJECT_OWN_VIEW {
    uint8_t frames;                     /* counted on each frame */
    uint8_t count;                      /* frames of a wait left */
    uint8_t cycle;                      /* its turns made; picks the next by its low three bits */
    bool kept;                          /* the start argument's bit 7, then true once its first wait is over */
} G4Scout;
OBJECT_OWN_FITS(G4Scout);

/* The kind $25 objects it starts keep $8C where kind $25 reads its frame base (G1Piece in stage10_g1.c). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused_0;
    uint8_t count;
} G4ScoutRow;
OBJECT_OWN_FITS(G4ScoutRow);

static G4Scout *scout_of(unsigned slot)
{
    return OBJECT_OWN(G4Scout, &g.objects[slot]);
}

/* @routine 101C:374 ToState3_101C: state 3, substate 0. */
static void scout_to_act(Object *o)
{
    o->state = SCOUT_STATE_ACT;
    o->substate = 0;
}

/* @routine 101C:487 (the code the lists' ends and a screen change jump to): frame $74, state 1, substate 0. */
static void scout_to_wait(Object *o)
{
    o->frame = SCOUT_FRAME_STAND;
    o->state = SCOUT_STATE_WAIT;
    o->substate = 0;
}

/*
 * @routine 101C:2AE HitSoundToState4_101C
 * WHAT IT DOES: Once hit, sound $DD and state 4.
 * WAITS: no.
 */
static void scout_hit(Object *o)
{
    if ((o->hit_status & HIT_DEAD) == 0)
        return;
    sound_play(SCOUT_HIT_SOUND);
    o->state = SCOUT_STATE_ROW;
}

/*
 * @routine 101C:2C0 HitBoxSizeByFrame101C
 * WHAT IT DOES: Gives the object the hit box size its frame names, from frame $74 on.
 * WAITS: no.
 */
static void scout_box(Object *o)
{
    G4Box box = g4_scout_box(o->frame);

    o->hitbox_half_w = box.half_w;
    o->hitbox_half_h = box.half_h;
}

/*
 * @routine 101C:670 LoadThenTakeBit7_101C
 * @routine 101C:307 LoadThenSet101C_307
 * WHAT IT DOES: The hopper's state 0. Loads its record, its count $40; bit 7 of its start argument moves into its kept byte (its start
 * argument is left with bit 7 clear); slot $1A faces left.
 * WAITS: no.
 */
static void scout_load(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Scout *s = scout_of(slot);

    (void)object_load_record(slot);
    s->count = SCOUT_COUNT_START;
    /* the reference (LoadThenTakeBit7_101C) shifts bit 7 of the start argument into work_l (ROL); the stream empties the slot before it
       starts the object (stream.c, object_clear), so work_l is 0 and the result is the bit alone */
    s->kept = (o->start_arg & 0x80u) != 0;
    o->start_arg &= 0x7Fu;
    if (slot == SCOUT_LAST_SLOT)
        o->facing_left = 1;
}

/*
 * @routine 101C:36F CountWorkFThenState3_101C
 * @routine 101C:37D CountDownWorkF101C
 * WHAT IT DOES: Counts its count down; when it is already 0, state 3 (substate 0).
 * WAITS: no.
 */
static void scout_count_to_act(unsigned slot)
{
    G4Scout *s = scout_of(slot);

    if (s->count != 0) {
        s->count--;
        return;
    }
    scout_to_act(&g.objects[slot]);
}

/*
 * @routine 101C:310 FacePlayerNextIfNear101C
 * WHAT IT DOES: Faces the player; with the player nearer than $50 across goes on a state, else counts its count to state 3.
 * WAITS: no.
 */
static void scout_face_near(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->facing_left = object_left_of_player(slot);
    if (object_distance_x(slot).distance >= SCOUT_NEAR) {
        scout_count_to_act(slot);
        return;
    }
    o->state++;
}

/*
 * @routine 101C:6A8 SubstateUnlessEvent101C
 * WHAT IT DOES: State 1, substate 0. The substate goes on; with start argument $18 only once event $2A is recorded.
 * WAITS: no.
 */
static void scout_wait_event(Object *o)
{
    if (o->start_arg == SCOUT_WAIT_ARG && !event_recorded(SCOUT_WAIT_EVENT))
        return;
    o->substate++;
}

/*
 * @routine 101C:6C0 FlyOffWhenSourceGone101C
 * WHAT IT DOES: State 1, substate 1. Once the slot its start argument names is empty it flies off at X speed -1 and Y speed -2 (turned
 * round when it faces left), frame $81, and the substate goes on. The reference reads the kind column at any start argument; a start
 * argument past the last slot has no slot here, and stops the run with a message. Kind $49 is started only by the stage's object
 * stream, which has three such records (gen/object_1019_data.c:202, :204, :205) with start arguments $18, $80 and $1A; scout_load
 * clears bit 7, so the arguments here are 24, 0 and 26, all below 88: the stop is not reachable from the disc's data.
 * WAITS: no.
 */
static void scout_fly_off(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->start_arg >= OBJECT_SLOTS)
        stop_unhandled("scout_fly_off", "start argument (a slot)", o->start_arg, OBJECT_SLOTS - 1u);
    if (g.objects[o->start_arg].kind != 0)
        return;
    o->vy = SCOUT_FLY_VY;
    o->vx = SCOUT_FLY_VX;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    o->frame = SCOUT_FRAME_HOP;
    o->substate++;
}

/*
 * @routine 101C:6ED LandThenFrame74_101C
 * WHAT IT DOES: Falls and lands (height 6); on landing frame $74, the substate goes on and its animation timer is 6.
 * WAITS: no.
 */
static void scout_land(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((object_stop_on_landing(slot, SCOUT_LAND_HEIGHT, true, false) & PROBE_FLOOR) == 0)
        return;
    o->frame = SCOUT_FRAME_STAND;
    o->substate++;
    o->anim_timer = SCOUT_LAND_COUNT;
}

/*
 * @routine 101C:702 CountAnimTimerThenNextState101C
 * WHAT IT DOES: State 1, substate 3. Counts its animation timer down; at 0 its kept byte is 1, the state goes on (substate 0) and its
 * animation starts over.
 * WAITS: no.
 */
static void scout_count_timer(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (--o->anim_timer != 0)
        return;
    scout_of(slot)->kept = true;
    o->state++;
    o->substate = 0;
    restart_animation(o);
}

/*
 * @routine 101C:686 BySubstateUnlessWorkL101C
 * WHAT IT DOES: The hopper's state 1. With its kept byte not 0 it faces the player (FacePlayerNextIfNear101C); else the routine for its
 * substate, 0 to 3 (the table at $BEA0).
 * WAITS: no.
 */
static void scout_wait(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (scout_of(slot)->kept) {
        scout_face_near(slot);
        return;
    }
    switch (o->substate) {
    case 0: scout_wait_event(o); break;
    case 1: scout_fly_off(slot); break;
    case 2: scout_land(slot); break;
    case 3: scout_count_timer(slot); break;
    default:
        /* BySubstateUnlessWorkL101C's table at $BEA0: four words (substates 0 to 3), then $40BC, which is no handler of this kind */
        stop_unhandled("scout_wait", "state 1 substate", o->substate, 3);
    }
}

/*
 * @routine 101C:326 WalkOnFrameChange101C
 * WHAT IT DOES: Plays the walk list; on each new frame takes the X speed its facing gives and moves with BounceAtWalls (height 6); on
 * turning at a wall, state 3; once the player is $5C or more away, frame $74, count $10 and a state back.
 * WAITS: no.
 */
static void scout_walk(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_play_list(slot, g4_scout_walk_list()) != FRAME_CHANGED)
        return;
    o->vx = g4_scout_walk_speed(o->facing_left);
    if (object_bounce_at_walls(slot, SCOUT_WALK_HEIGHT)) {
        scout_to_act(o);
        return;
    }
    if (object_distance_x(slot).distance >= SCOUT_FAR) {
        o->frame = SCOUT_FRAME_STAND;
        scout_of(slot)->count = SCOUT_COUNT_BACK;
        o->state--;
    }
}

/*
 * @routine 101C:719 HopBackOrWalk101C
 * WHAT IT DOES: The hopper's state 2. Substate 0: with its X low byte from $18 to $E7 faces the player and walks; else its Y speed is
 * $FA00 and its X speed $FE40 (turned round when it faces left), frame $81, and the substate goes on. Substate 1 lands (LandThenFrame74).
 * Later it counts its animation timer down and at 0 is in substate 0 with its animation started over.
 * WAITS: no.
 */
static void scout_hop(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t x;

    if (o->substate == 1) {
        scout_land(slot);
        return;
    }
    if (o->substate != 0) {
        if (--o->anim_timer == 0) {
            o->substate = 0;
            restart_animation(o);
        }
        return;
    }
    x = object_px_x_in_screen(o);
    if (x < SCOUT_WALK_RIGHT && x >= SCOUT_WALK_LEFT) {
        o->facing_left = object_left_of_player(slot);
        scout_walk(slot);
        return;
    }
    o->vy = SCOUT_HOP_VY;
    o->vx = SCOUT_HOP_VX;
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    o->frame = SCOUT_FRAME_HOP;
    o->substate++;
}

/*
 * @routine 101C:44D SpawnAtStep101C
 * WHAT IT DOES: At animation step `step`: sound 6 and a kind $30 object at its place in a free slot from $30 with its facing and the
 * start argument `arg`.
 * WAITS: no.
 */
static void scout_spawn_at_step(unsigned slot, uint8_t step, uint8_t arg)
{
    const Object *o = &g.objects[slot];
    Object *shot;
    int to;

    if (o->anim_step != step)
        return;
    sound_play(SCOUT_SPAWN_SOUND);
    to = object_find_free(FREE_FIRST, FREE_END);
    if (to < 0)
        return;
    shot = &g.objects[to];
    object_start_at_place(SCOUT_SPAWN_KIND, slot, (unsigned)to);
    shot->facing_left = o->facing_left;
    shot->start_arg = arg;
}

/*
 * @routine 101C:39B PickNextSubstate101C
 * WHAT IT DOES: State 3, substate 0. Its animation starts over. Off the first screen: frame $74, state 1. Else when its frame is not $74
 * the substate goes on; at $74 the cycle (its turns made, low three bits) names the next substate and the count, and the cycle goes on.
 * WAITS: no.
 */
static void scout_pick(unsigned slot)
{
    Object *o = &g.objects[slot];
    G4Scout *s = scout_of(slot);
    unsigned turn;

    restart_animation(o);
    if (object_x_screen(o) != 0) {
        scout_to_wait(o);
        return;
    }
    if (o->frame != SCOUT_FRAME_STAND) {
        o->substate++;
        return;
    }
    turn = s->cycle & SCOUT_CYCLE_MASK;
    o->substate = g4_scout_next_substate(turn);
    s->count = g4_scout_next_count(turn);
    s->cycle++;
}

/*
 * @routine 101C:3DA ListSpawnTwice101C
 * WHAT IT DOES: State 3, substate 1. Plays its list; on each new frame the spawn at step 3 (start argument 1) and at step $18 (0).
 * WAITS: no.
 */
static void scout_twice(unsigned slot)
{
    if (object_play_list(slot, g4_scout_twice_list()) != FRAME_CHANGED)
        return;
    scout_spawn_at_step(slot, 0x03, 1);
    scout_spawn_at_step(slot, 0x18, 0);
}

/*
 * @routine 101C:46F ListSpawnOrEnd101C
 * WHAT IT DOES: State 3, substate 2. Plays its list; at its end frame $74 and state 1; on each new frame the spawn at step 8 (0).
 * WAITS: no.
 */
static void scout_end(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, g4_scout_end_list());

    if (step == FRAME_LIST_ENDED) {
        scout_to_wait(o);
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    scout_spawn_at_step(slot, 0x08, 0);
}

/*
 * @routine 101C:4C6 ListSpawnOrFrame101C
 * WHAT IT DOES: State 3, substate 3. Plays its list; at its end frame $74 and state 1; on each new frame the spawn at step 3 (1).
 * WAITS: no.
 */
static void scout_frame_list(unsigned slot)
{
    Object *o = &g.objects[slot];
    FrameStep step = object_play_list(slot, g4_scout_frame_list());

    if (step == FRAME_LIST_ENDED) {
        scout_to_wait(o);
        return;
    }
    if (step != FRAME_CHANGED)
        return;
    scout_spawn_at_step(slot, 0x03, 1);
}

/*
 * @routine 101C:381 JumpByPhaseTable101C381
 * WHAT IT DOES: The hopper's state 3: the routine for its substate, 0 to 3 (the table at $BB93).
 * WAITS: no.
 */
static void scout_act(unsigned slot)
{
    switch (g.objects[slot].substate) {
    case 0: scout_pick(slot); break;
    case 1: scout_twice(slot); break;
    case 2: scout_end(slot); break;
    case 3: scout_frame_list(slot); break;
    default:
        /* JumpByPhaseTable101C381's table at $BB93: four words (substates 0 to 3), then $089E, which is no handler of this kind */
        stop_unhandled("scout_act", "state 3 substate", g.objects[slot].substate, 3);
    }
}

/*
 * @routine 101C:504 StartRowThenClear101C
 * WHAT IT DOES: The hopper's state 4. Starts eight kind $25 objects at its place in free slots from $30, with its facing, numbered 0 to 7
 * in their start arguments and $8C in the place of work_e; it goes.
 * WAITS: no.
 */
static void scout_row(unsigned slot)
{
    const Object *o = &g.objects[slot];

    for (unsigned n = 0; n < SCOUT_ROWS; n++) {
        int to = object_find_free(FREE_FIRST, FREE_END);
        Object *piece;

        if (to < 0)
            break;
        piece = &g.objects[to];
        object_start_at_place(SCOUT_ROW_KIND, slot, (unsigned)to);
        piece->facing_left = o->facing_left;
        piece->start_arg = (uint8_t)n;
        OBJECT_OWN(G4ScoutRow, piece)->count = SCOUT_ROW_COUNT;
    }
    object_clear(slot);
}

/*
 * @routine 101C:64B CheckedJump101C64B
 * WHAT IT DOES: Kind $49. Counts its frames, takes a hit (sound $DD, state 4), gives itself its frame's hit box size, then runs the
 * routine for its state, 0 to 4 (the table at $BE66).
 * WAITS: no.
 */
void stage10_kind_49(unsigned slot)
{
    Object *o = &g.objects[slot];

    scout_of(slot)->frames++;
    scout_hit(o);
    scout_box(o);
    switch (o->state) {
    case SCOUT_STATE_LOAD: scout_load(slot); break;
    case SCOUT_STATE_WAIT: scout_wait(slot); break;
    case SCOUT_STATE_WALK: scout_hop(slot); break;
    case SCOUT_STATE_ACT: scout_act(slot); break;
    case SCOUT_STATE_ROW: scout_row(slot); break;
    default:
        /* CheckedJump101C64B's table at $BE66: five words (states 0 to 4), then $0720, which is no handler of this kind */
        stop_unhandled("stage10_kind_49", "state", o->state, SCOUT_STATE_ROW);
    }
}

/* ---- kind $4A: the arena's limits ---- */

#define ARENA_SCREEN 6u
#define ARENA_FREE_SCREEN 8u            /* the scroll limit's screen along X once the arena is clear */
#define ARENA_WATCH_A 0x18u             /* the slots that must empty */
#define ARENA_WATCH_B 0x1Au
#define ARENA_WATCH_C 0x1Cu

/*
 * @routine 101C:620 ArenaLimits101C
 * WHAT IT DOES: Kind $4A. In state 0, on screen 6 of the level the scroll's first screen is 6 and the state goes on. Then, once slots $18,
 * $1A and $1C are all empty, the scroll's limit along X is screen 8, its event is recorded and it goes.
 * WAITS: no.
 */
void stage10_kind_4a(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        if (g.x_hi_screen[0] != ARENA_SCREEN)
            return;
        g.scroll_x_min_screen = ARENA_SCREEN;
        o->state++;
        return;
    }
    if ((g.objects[ARENA_WATCH_A].kind | g.objects[ARENA_WATCH_B].kind | g.objects[ARENA_WATCH_C].kind) != 0)
        return;
    g.scroll_x_max = scroll_limit_with_screen(g.scroll_x_max, ARENA_FREE_SCREEN);     /* the limit's high byte alone (ArenaLimits101C, calls_b9.c:356) */
    (void)record_object_event(slot);
    object_clear(slot);
}
