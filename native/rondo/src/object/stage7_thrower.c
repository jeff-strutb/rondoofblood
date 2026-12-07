/*
 * stage7_thrower.c: zStage 7's thrower (kind $38, the record's stage07_more_c.c and stage07_calls_c.c, sector 0BFC): it lands,
 * walks toward the player until near, backs off until far, turns at ledges and walls, throws kind $39 now and then, leaps, and
 * when beaten bursts into six pieces (kind $3A).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage7_tables.h"
#include "object/lob.h"
#include "object/stage7.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the steps it walks before it throws */
    uint8_t way;                        /* the way it walks: 0 right, 1 left */
    uint8_t turns;                      /* its throws counted; the low two bits pick its rest after one */
} Stage7Thrower;
OBJECT_OWN_FITS(Stage7Thrower);

static Stage7Thrower *thrower(Object *o) { return OBJECT_OWN(Stage7Thrower, o); }

#define FIRST_WAIT 0x50
#define LAND_HEIGHT 6
#define PROBE_HEIGHT 6
#define PROBE_GROUND 0x09u              /* floor, lifted out of it */
#define PROBE_WALLS 0x22u               /* walls, pushed out of them */
#define NEAR 0x4C                       /* it stops coming on this near the player along X */
#define FAR 0x6C                        /* and stops backing off this far */
#define THROW_FRAME 0x47                /* the frame of its list at which it throws */
#define KIND_THROWN 0x39
#define THROWN_FIRST_SLOT 0x30
#define THROWN_END_SLOT 0x40
#define LEAP_SPEED_Y (-0x300)
#define KIND_BURST 0x3A

enum { STATE_LOAD, STATE_LAND, STATE_COME_ON, STATE_BACK_OFF, STATE_THROW, STATE_LEAP, STATE_BURST };

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0BFC:4CE FacePlayerPlayList0BFC
 * WHAT IT DOES: Turns to face the player and plays one of its four lists.
 */
static FrameStep face_player_play_list(unsigned slot, Stage7ThrowerList list)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage7_thrower_list(list));
}

/*
 * @routine 0BFC:4A0 StepWalkByWorkE0BFC
 * WHAT IT DOES: Faces the player and plays its walking list; on each new frame moves a step its way and a pixel down.
 */
static void step_walk(unsigned slot, Object *o)
{
    if (face_player_play_list(slot, STAGE7_THROWER_WALK) != FRAME_CHANGED)
        return;
    /* vx is 0 here: the slot started empty, the leap's speed is whole with a zero fraction, and the landing zeroes it. */
    o->vx = stage7_thrower_step_speed(thrower(o)->way);
    object_apply_velocity_x(slot);
    object_set_px_y(o, (uint16_t)(object_px_y(o) + 1u));
}

/*
 * @routine 0BFC:52F TurnAtEdgeOrCount0BFC
 * WHAT IT DOES: At a ledge (no floor under the probe) or a wall it leaps (state 5, from its start); otherwise it counts its steps
 * down and at 0 throws (state 4).
 */
static void turn_at_edge_or_count(unsigned slot, Object *o)
{
    bool turn;

    (void)object_probe_terrain(PROBE_GROUND, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN);
    turn = (g.tile_hit[0] & PROBE_FLOOR) == 0;
    if (!turn)
        turn = (object_probe_terrain(PROBE_WALLS, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_WALL) != 0;
    if (turn) {
        restart_animation(o);
        o->substate = 0;
        o->state = STATE_LEAP;
        return;
    }
    if (--thrower(o)->wait == 0) {
        restart_animation(o);
        o->state = STATE_THROW;
    }
}

/*
 * @routine 0BFC:488 WalkTowardUntilNear0BFC
 * @routine 0BFC:56C WalkAwayUntilFar0BFC
 * WHAT IT DOES: Walks a step toward the player (or away, backing off); near him it backs off, far from him it comes on again;
 * then it checks the ground ahead.
 */
static void walk(unsigned slot, Object *o, bool toward)
{
    unsigned distance;

    step_walk(slot, o);
    thrower(o)->way = toward ? o->facing_left : (uint8_t)(o->facing_left ^ 1u);
    distance = object_distance_x(slot).distance;
    if (toward && distance < NEAR)
        o->state = STATE_BACK_OFF;
    if (!toward && distance >= FAR)
        o->state = STATE_COME_ON;
    turn_at_edge_or_count(slot, o);
}

/*
 * @routine 0BFC:586 ThrowOnFrame47_0BFC
 * WHAT IT DOES: Faces the player and plays its throwing list; at frame $47 throws kind $39 from a free slot from $30; at the
 * list's end backs off again, its throws counted and its steps to the next throw set by them.
 */
static void throw_on_frame(unsigned slot, Object *o)
{
    FrameStep step = face_player_play_list(slot, STAGE7_THROWER_THROW);
    int thrown;

    if (step == FRAME_LIST_ENDED) {
        restart_animation(o);
        o->state = STATE_BACK_OFF;
        thrower(o)->turns++;
        thrower(o)->wait = stage7_thrower_rest(thrower(o)->turns);
        return;
    }
    if (step != FRAME_CHANGED || o->frame != THROW_FRAME)
        return;
    thrown = object_find_free(THROWN_FIRST_SLOT, THROWN_END_SLOT);
    if (thrown >= 0)
        object_start_at_place(KIND_THROWN, slot, (unsigned)thrown);
}

/*
 * @routine 0BFC:5C9 LeapBySubstate0BFC
 * @routine 0BFC:5E1 LeapAfterList0BFC
 * @routine 0BFC:619 LandThenSubstate0BFC
 * @routine 0BFC:624 LandListThenState3_0BFC
 * WHAT IT DOES: Leaps: plays its leaping list, then jumps its way (with a start argument, the way it faces turned) at 2 pixels
 * across and 3 up; lands; plays its landing list and backs off again.
 */
static void leap(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0:
        if (face_player_play_list(slot, STAGE7_THROWER_LEAP) != FRAME_LIST_ENDED)
            break;
        o->vx = stage7_thrower_leap_speed(thrower(o)->way);
        o->vy = LEAP_SPEED_Y;
        restart_animation(o);
        o->substate++;
        if (o->start_arg != 0)
            o->vx = stage7_thrower_leap_speed(o->facing_left ^ 1u);   /* the line above wrote a zero fraction */
        break;
    case 1:
        if (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR)
            o->substate++;
        break;
    case 2:
        if (face_player_play_list(slot, STAGE7_THROWER_LAND) == FRAME_LIST_ENDED) {
            o->state = STATE_BACK_OFF;
            restart_animation(o);
            o->substate = 0;
        }
        break;
    default:
        stage7_past_the_table("thrower leap", o->substate, 3);   /* the table at $BDDB has 3 entries */
        break;
    }
}

/*
 * @routine 0BFC:63A BurstSixPieces0BFC
 * WHAT IT DOES: Bursts into six pieces (kind $3A) in free slots from $30, each facing its way with its own two bytes and speeds,
 * stopping at the first search that finds no slot; then goes.
 */
static void burst(unsigned slot, const Object *o)
{
    for (unsigned piece = 0; piece < STAGE7_THROWER_PIECES; piece++) {
        int to;
        Stage7Burst start;
        Object *p;

        to = object_find_free(THROWN_FIRST_SLOT, THROWN_END_SLOT);
        if (to < 0)
            break;
        object_start_at_place(KIND_BURST, slot, (unsigned)to);
        p = &g.objects[to];
        p->facing_left = o->facing_left;
        start = stage7_thrower_piece(piece);
        OBJECT_OWN(Faller, p)->list = start.first;
        OBJECT_OWN(Faller, p)->wait = start.second;
        p->vx = start.vx;
        p->vy = start.vy;
    }
    object_clear(slot);
}

/* ---- kind $39: what the thrower throws, and kind $3A: its pieces ---- */

/* @routine 0BFC:6B5 LeapAtPlayer0BFC, 0BFC:700 ArcWithGravity24_0BFC: kind $39, the lob (object_lob). */
void stage7_kind_39(unsigned slot)
{
    object_lob(slot, OBJECT_TABLES_STAGE7);
}

/* @routine 0BFC:71F HopThenBecome9B_0BFC: kind $3A, the faller (object_faller). */
void stage7_kind_3a(unsigned slot)
{
    object_faller(slot, OBJECT_TABLES_STAGE7);
}

/*
 * @routine 0BFC:444 HitThenByState0BFC
 * @routine 0BFC:467 State6WhenHit0BFC
 * @routine 0BFC:474 LoadRecordWait50_0BFC
 * @routine 0BFC:47D LandThenStateOn0BFC
 * WHAT IT DOES: Kind $38. Once beaten (hit status bit 7) it bursts; by state: 0 its record and its first $50 steps, 1 lands, 2
 * comes on, 3 backs off, 4 throws, 5 leaps, 6 bursts.
 */
void stage7_kind_38(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hit_status & 0x80u)
        o->state = STATE_BURST;
    switch (o->state) {
    case STATE_LOAD:
        (void)object_load_record(slot);
        thrower(o)->wait = FIRST_WAIT;
        break;
    case STATE_LAND:
        if (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR)
            o->state++;
        break;
    case STATE_COME_ON: walk(slot, o, true); break;
    case STATE_BACK_OFF: walk(slot, o, false); break;
    case STATE_THROW: throw_on_frame(slot, o); break;
    case STATE_LEAP: leap(slot, o); break;
    case STATE_BURST: burst(slot, o); break;
    default: stage7_past_the_table("stage7_kind_38", o->state, 7); break;   /* the table at $BC59 has 7 entries (states 0 to 6) */
    }
}
