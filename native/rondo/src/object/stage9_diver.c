/*
 * stage9_diver.c: stage 9's diver (kind $38: it paces or dives in from the top, chases and backs off, throws leapers, leaps across,
 * and bursts into six tossed pieces when killed) and the ambusher that becomes one (kind $44). Written from the reference C
 * (src/rondo: check_jump_b.c, calls_b18.c, calls_b49.c, calls_b2.c, calls_b43.c, calls_b14.c, calls_b19.c, calls_b16.c,
 * stage_loose_t_c.c, calls_b15.c, calls_b26.c, leaf_b3.c, calls_b38.c, hit_checks_b2.c, calls_b5.c, calls_b8.c, calls_b22.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "player/player.h"
#include "system/progress.h"
#include <stdio.h>
#include <stdlib.h>

/* A state, substate or kind the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}

typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* frames before it turns to throw */
    uint8_t side;                       /* which way it drifts (0 right, 1 left) */
    uint8_t throws;                     /* counted on as it throws; its low two bits pick its next wait */
    uint8_t paces;                      /* its paces before it turns (with a start argument) */
    uint8_t hop;                        /* its hop's step */
} Stage9Diver;
OBJECT_OWN_FITS(Stage9Diver);

#define DIVER_KIND 0x38
#define HIT_DEAD 0x80u
#define DIVER_FIRST_WAIT 0x50
#define DIVER_TOP_Y 0x0002u
#define LEVEL_X_NEAR_START 0x0150       /* short of level X $150 it dives at once */
#define PACE_FRAME 0x41                 /* its first pacing frame */
#define PACE_TURN_AFTER 0x05u
#define PACE_TURN_Y 0x78
#define BOX_HALF_W 0x04
#define BOX_HALF_H 0x0F
#define DIVE_NEAR 0x30u
#define DIVE_DOWN_VY 0x2000             /* its dive: one step of 32 down */
#define DIVE_BOX_HALF_W 0x08
#define DIVE_BOX_HALF_H 0x12
#define DIVE_FRAME 0x22
#define LAND_HEIGHT 0x04
#define CHASE_NEAR 0x4Cu
#define RETREAT_FAR 0x6Cu
#define REQUEST_FLOOR 0x09              /* the floor probe with the lift */
#define REQUEST_WALL 0x22               /* the wall probe with the push */
#define THROW_FRAME 0x2C
#define THROW_KIND 0x39
#define LEAP_VY (-0x0300)               /* its leap's Y speed */
#define BURST_FRAME 0x41
#define BURST_PIECES 6u
#define BURST_KIND 0x3A

/* The frame lists FaceAndAnimate picks: the drift's, the throw's, the leap's and the landing's. */
enum DiverList { LIST_DRIFT, LIST_THROW, LIST_LEAP, LIST_LAND };

enum DiverState { DIVER_LOAD, DIVER_ENTER, DIVER_CHASE, DIVER_RETREAT, DIVER_THROW, DIVER_LEAP, DIVER_BURST };

static Stage9Diver *diver_of(unsigned slot)
{
    return OBJECT_OWN(Stage9Diver, &g.objects[slot]);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0EBE:1EF LevelXBefore150_0EBE
 * WHAT IT DOES: Whether its X in the level (the scroll's X plus its own) is under $150, or negative.
 */
static bool level_x_before_near_start(unsigned slot)
{
    int16_t level = (int16_t)(scroll_level_x(0) + object_px_x(&g.objects[slot]));

    return level < LEVEL_X_NEAR_START;
}

/* The whole pixels of a tabled speed: the original's tables hold the speeds' high bytes only, and its code writes only that byte of
   the object's speed (the low byte stays), which object_set_vx_whole and object_set_vy_whole do. */
static int8_t whole_pixels(int16_t speed)
{
    return (int8_t)(speed / 256);
}

/*
 * @routine 0EBE:386 FaceAndAnimate0EBE
 * WHAT IT DOES: Faces the player and steps the frame list `list` picks.
 */
static FrameStep face_and_animate(unsigned slot, enum DiverList list)
{
    Object *o = &g.objects[slot];

    o->facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage9_diver_list(list));
}

/*
 * @routine 0EBE:1AE LoadAtTopOrFace0EBE
 * WHAT IT DOES: Its record, its wait $50. Without a start argument it is put at one of four spots along the top at random, and
 * goes there short of level X $150; else it faces the player.
 */
static void diver_load(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_load_record(slot);
    diver_of(slot)->wait = DIVER_FIRST_WAIT;
    if (o->start_arg != 0)
        return;
    object_set_px_x(o, stage9_diver_spot_x(next_random(&g.random)));
    object_set_px_y(o, DIVER_TOP_Y);
    if (level_x_before_near_start(slot)) {
        object_clear(slot);
        return;
    }
    o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 0EBE:226 PacingDiver0EBE
 * WHAT IT DOES: Its pacing list (the hopping one with a start argument): on each new frame with a start argument it hops a step; at
 * the list's end it paces a step its facing's way (frame $41), and with a start argument after five paces it turns (a step back, Y
 * $78). Its hitbox by its frame. Without a start argument, short of level X $150, or near the player (within $30) at random, it
 * dives: one step across by its frame's dive and 32 down, a wider box, frame $22, no speed, and the next substate.
 */
static void pacing_diver(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Diver *d = diver_of(slot);
    bool argued = o->start_arg != 0;
    FrameStep step = object_play_list(slot, stage9_diver_pace_list(argued));

    if (step == FRAME_CHANGED) {
        if (argued) {
            object_set_vy_whole(o, whole_pixels(stage9_diver_hop_speed(d->hop)));
            object_apply_velocity_y(slot);
            d->hop++;
        }
    } else if (step == FRAME_LIST_ENDED) {
        o->frame = PACE_FRAME;
        object_set_vx_whole(o, whole_pixels(stage9_diver_pace_speed(o->facing_left)));
        object_apply_velocity_x(slot);
        if (argued && ++d->paces >= PACE_TURN_AFTER) {
            object_set_vx_whole(o, whole_pixels(stage9_diver_turn_speed(o->facing_left)));
            object_apply_velocity_x(slot);
            /* B: the diver's Y screen is the one its load set (DIVER_TOP_Y, screen 0) and its Y fraction is 0 (hops are whole speeds), but only the place within the screen is the original's write, so only that is set. */
            object_set_px_y_in_screen(o, PACE_TURN_Y);
            d->paces = 0;
            d->hop = 0;
            o->facing_left ^= 0x01u;
        }
    }
    o->hitbox_dx = stage9_diver_box_dx((uint8_t)(o->frame - PACE_FRAME));
    o->hitbox_dy = stage9_diver_box_dy((uint8_t)(o->frame - PACE_FRAME));
    o->hitbox_half_w = BOX_HALF_W;
    o->hitbox_half_h = BOX_HALF_H;
    if (argued)
        return;
    if (!level_x_before_near_start(slot)) {
        bool carries;

        if (object_distance_x(slot).distance >= DIVE_NEAR)
            return;
        carries = next_random_carries(g.random);        /* the carry the step's last add leaves, as the state is before it */
        (void)next_random(&g.random);
        if (carries)
            return;
    }
    object_set_vx_whole(o, whole_pixels(stage9_diver_dive_speed((uint8_t)(o->frame - PACE_FRAME))));
    object_set_vy_whole(o, DIVE_DOWN_VY / 256);
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    object_apply_velocity(slot);
    o->hitbox_dx = 0;
    o->hitbox_dy = 0;
    o->hitbox_half_w = DIVE_BOX_HALF_W;
    o->hitbox_half_h = DIVE_BOX_HALF_H;
    o->frame = DIVE_FRAME;
    o->vx = 0;
    o->vy = 0;
    o->substate++;
}

/*
 * @routine 0EBE:210 JumpByPhaseTable0EBE210 (the table at $CA22: substates 0 and 1)
 * @routine 0EBE:312 StopOnLandingThen0EBE_312
 * WHAT IT DOES: State 1: it paces or dives; then it falls (height 4) and, landed, the next state.
 */
static void diver_enter(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        pacing_diver(slot);
        return;
    }
    /* the original's table at $CA22 has two entries (substates 0 and 1) */
    if (o->substate != 1)
        stop_unhandled("diver_enter", "substate", o->substate, 1);
    if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & 0x01u) == 0)
        return;
    o->state++;
    o->substate = 0;
}

/*
 * @routine 0EBE:371 AnimateThenDrift0EBE
 * WHAT IT DOES: It faces the player and steps its drifting list; on a new frame it steps across by its side's drift.
 */
static void animate_then_drift(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (face_and_animate(slot, LIST_DRIFT) != FRAME_CHANGED)
        return;
    object_set_vx_whole(o, whole_pixels(stage9_diver_drift_speed(diver_of(slot)->side)));
    object_apply_velocity_x(slot);
}

/* @routine 0EBE:401 TurnAtEdges0EBE from $CC24: its animation restarted, substate 0, state 5 (it leaps). */
static void to_leap(Object *o)
{
    restart_animation(o);
    o->substate = 0;
    o->state = DIVER_LEAP;
}

/*
 * @routine 0EBE:401 TurnAtEdges0EBE
 * WHAT IT DOES: With all three columns under it solid and no wall ahead, its wait counts and at 0 it turns to throw (state 4);
 * else, at a ledge or a wall, it leaps (state 5).
 */
static void turn_at_edges(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_probe_terrain(REQUEST_FLOOR, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & 0x01u) != 0
        && (object_probe_terrain(REQUEST_WALL, slot, LAND_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_WALL) == 0) {
        if (--diver_of(slot)->wait != 0)
            return;
        restart_animation(o);
        o->state = DIVER_THROW;
        return;
    }
    to_leap(o);
}

/*
 * @routine 0EBE:357 ChaseNear0EBE
 * @routine 0EBE:444 RetreatFar0EBE
 * WHAT IT DOES: State 2 drifts toward the player and from within 76 backs off (state 3); state 3 drifts away and from 108 chases
 * again (state 2); both then look at the edges.
 */
static void diver_drift(unsigned slot, bool toward)
{
    Object *o = &g.objects[slot];
    Stage9Diver *d = diver_of(slot);
    uint8_t distance;

    animate_then_drift(slot);
    d->side = (uint8_t)(object_left_of_player(slot) ^ (toward ? 0u : 1u));
    distance = object_distance_x(slot).distance;
    if (toward && distance < CHASE_NEAR)
        o->state = DIVER_RETREAT;
    if (!toward && distance >= RETREAT_FAR)
        o->state = DIVER_CHASE;
    turn_at_edges(slot);
}

/*
 * @routine 0EBE:460 ThrowThenWait0EBE
 * WHAT IT DOES: On the first screen down it faces the player with its throwing list, and at frame $2C throws a leaper (kind $39, a
 * free slot from $30). At the list's end, or below the first screen, it backs off (state 3) with its next wait.
 */
static void diver_throw(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Diver *d = diver_of(slot);
    FrameStep step;
    int to;

    if (object_y_screen(o) == 0) {
        step = face_and_animate(slot, LIST_THROW);
        if (step != FRAME_LIST_ENDED) {
            if (step != FRAME_CHANGED || o->frame != THROW_FRAME)
                return;
            to = object_find_free(0x30, 0x40);
            if (to >= 0)
                object_start_at_place(THROW_KIND, slot, (unsigned)to);
            return;
        }
    }
    restart_animation(o);
    o->state = DIVER_RETREAT;
    d->throws++;
    d->wait = stage9_diver_wait(d->throws);
}

/*
 * @routine 0EBE:49E JumpByPhaseTable0EBE49E (the table at $CCB0: substates 0 to 2)
 * @routine 0EBE:4B6 AnimateThenLeapAcross0EBE
 * @routine 0EBE:4E7 NextSubstateOnLanding0EBE
 * @routine 0EBE:4F2 AnimateThenStateThree0EBE
 * WHAT IT DOES: State 5: its leaping list, then a leap (Y speed -3) across toward the screen's farther half; landed (height 4), its
 * landing list; then it backs off (state 3).
 */
static void diver_leap(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0:
        if (face_and_animate(slot, LIST_LEAP) != FRAME_LIST_ENDED)
            return;
        o->vx = stage9_diver_leap_speed((object_px_x_in_screen(o) >> 7) ^ 0x01u);
        o->vy = LEAP_VY;
        restart_animation(o);
        o->substate++;
        return;
    case 1:
        if ((object_stop_on_landing(slot, LAND_HEIGHT, true, false) & 0x01u) == 0)
            return;
        o->substate++;
        return;
    case 2:
        if (face_and_animate(slot, LIST_LAND) != FRAME_LIST_ENDED)
            return;
        o->state = DIVER_RETREAT;
        restart_animation(o);
        o->substate = 0;
        return;
    default:
        stop_unhandled("diver_leap", "substate", o->substate, 2);
        return;
    }
}

/*
 * @routine 0EBE:508 BurstIntoSix0EBE
 * WHAT IT DOES: From frame $41 it pops a step by its frame (32 down, across its facing's way); then up to six tossed pieces (kind
 * $3A, its facing, each its list, frames and speeds) in free slots from $30, and it goes.
 */
static void diver_burst(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->frame >= BURST_FRAME) {
        object_set_vx_whole(o, whole_pixels(stage9_diver_dive_speed((uint8_t)(o->frame - BURST_FRAME))));
        object_set_vy_whole(o, DIVE_DOWN_VY / 256);  /* kept, live: a hit in the air (gravity ran) leaves a Y fraction */
        if (o->facing_left != 0)
            object_negate_velocity_x(slot);
        object_apply_velocity(slot);
    }
    for (unsigned i = 0; i < BURST_PIECES; i++) {
        int to = object_find_free(0x30, 0x40);
        Object *p;
        Stage9Toss *t;
        Stage9Piece piece;

        if (to < 0)
            break;
        object_start_at_place(BURST_KIND, slot, (unsigned)to);
        p = &g.objects[to];
        p->facing_left = o->facing_left;
        piece = stage9_diver_piece(i);
        t = OBJECT_OWN(Stage9Toss, p);
        t->list = piece.list;
        t->frames = piece.frames;
        p->vx = piece.vx;
        p->vy = piece.vy;
    }
    object_clear(slot);
}

/*
 * @routine 0EBE:17E CheckThenJump0EBE17E (the table at $C993: states 0 to 6)
 * @routine 0EBE:1A1 ToState6WhenHitBit7
 * WHAT IT DOES: Kind $38. Hit to death it bursts (state 6); then its state's handler.
 * WAITS: no.
 */
void stage9_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) != 0)
        o->state = DIVER_BURST;
    switch (o->state) {
    case DIVER_LOAD: diver_load(slot); break;
    case DIVER_ENTER: diver_enter(slot); break;
    case DIVER_CHASE: diver_drift(slot, true); break;
    case DIVER_RETREAT: diver_drift(slot, false); break;
    case DIVER_THROW: diver_throw(slot); break;
    case DIVER_LEAP: diver_leap(slot); break;
    case DIVER_BURST: diver_burst(slot); break;
    default: stop_unhandled("stage9_kind_38", "state", o->state, DIVER_BURST); break;
    }
}

/* ---- kind $44: the ambusher ---- */

#define AMBUSH_SPRITE_SET 0x04
#define AMBUSH_BOX_HALF_W 0x04
#define AMBUSH_BOX_HALF_H 0x0F
#define SUB_MODE_HELD 0x03              /* in this sub-mode it waits */
#define AMBUSH_HIT_TESTED 0x02
#define AMBUSH_NEAR 0x70u
#define AMBUSH_FAR 0x78u
#define AMBUSH_SHIFT 0x34u              /* it becomes a diver 52 to its right */
#define AMBUSH_COUNT 0x10               /* the count it gives the kind $45 before it */
#define AMBUSH_LOOP_FLAGS 0x60

enum AmbushState { AMBUSH_LOAD, AMBUSH_WATCH, AMBUSH_WAIT };

/*
 * @routine 0EBD:173 HitCheckThenByState0EBD (the table at $C18B: states 0 to 2)
 * @routine 0EBD:248 HitBecomesKind38_0EBD
 * @routine 0EBD:191 LoadSetBoxAndList0EBD
 * @routine 0EBD:1AE ListThenWhenNear0EBD
 * @routine 0EBD:1D8 AmbushFromBehind0EBD
 * WHAT IT DOES: Kind $44. Hit to death: the object before it records its event and goes, and it becomes a diver bursting (kind $38,
 * state 6, frame 0) at once. State 0: its record, sprite set 4, a narrow box, its list. 1 (not in sub-mode 3): hit-tested, staying in
 * the scroll, its list; at the list's end within $70 of the player, not hit-tested, on. 2 (not in sub-mode 3): with the player to its
 * left, back from $78 away (state 1); to its right, from $78 away it gives the kind $45 before it a count of $10 and becomes a diver 52
 * to its right, hit-tested, its loop flags $60, leaping (state 5).
 * WAITS: no.
 */
void stage9_kind_44(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & HIT_DEAD) != 0) {
        (void)record_object_event(slot - 1u);
        object_clear(slot - 1u);
        o->kind = DIVER_KIND;
        o->state = DIVER_BURST;
        o->frame = 0;
        stage9_kind_38(slot);
        return;
    }
    switch (o->state) {
    case AMBUSH_LOAD:
        (void)object_load_record(slot);
        o->sprite_set = AMBUSH_SPRITE_SET;
        o->hitbox_half_w = AMBUSH_BOX_HALF_W;
        o->hitbox_half_h = AMBUSH_BOX_HALF_H;
        (void)object_play_list(slot, stage9_ambusher_list());
        break;
    case AMBUSH_WATCH:
        if (g.game_sub_mode == SUB_MODE_HELD)
            break;
        o->hitbox_on = AMBUSH_HIT_TESTED;
        o->loop_flags = 0;
        if (object_play_list(slot, stage9_ambusher_list()) != FRAME_LIST_ENDED)
            break;
        if (object_distance_x(slot).distance >= AMBUSH_NEAR)
            break;
        o->state++;
        o->hitbox_on = 0;
        break;
    case AMBUSH_WAIT:
        if (g.game_sub_mode == SUB_MODE_HELD)
            break;
        if (object_left_of_player(slot) == 0) {
            if (object_distance_x(slot).distance < AMBUSH_FAR)
                break;
            o->state--;
            break;
        }
        if (object_distance_x(slot).distance < AMBUSH_FAR)
            break;
        OBJECT_OWN(Stage9Count, &g.objects[slot - 1u])->count = AMBUSH_COUNT;
        o->kind = DIVER_KIND;
        o->state = DIVER_LOAD;
        object_set_px_x(o, (uint16_t)(object_px_x(o) + AMBUSH_SHIFT));
        o->hitbox_on = AMBUSH_HIT_TESTED;
        o->loop_flags = AMBUSH_LOOP_FLAGS;
        to_leap(o);
        break;
    default:
        stop_unhandled("stage9_kind_44", "state", o->state, AMBUSH_WAIT);
        break;
    }
}
