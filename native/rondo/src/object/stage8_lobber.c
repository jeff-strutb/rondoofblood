/*
 * stage8_lobber.c: stage 8's lobber (kind $40, the record's stage08_calls_c.c, stage08_more_c.c and enemies_stage08_temp.c, sector
 * 0D5E): it walks toward the player until near and away until far, turns at ledges and walls by leaping, throws the lob (kind $41)
 * when its steps run out, and when beaten bursts into six fallers (kind $42). Stage 7's thrower (kind $38) is its kin; this one starts
 * walking at once, probes all three columns at height $0A, turns its way round at a wall, and throws only with the player near or
 * with a start argument.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage8_tables.h"
#include "object/lob.h"
#include "object/stage8.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* the steps it walks before it throws */
    uint8_t way;                        /* the way it walks: 0 right, 1 left */
    uint8_t throws;                     /* its throws counted; the low two bits pick its steps after one */
} Stage8Lobber;
OBJECT_OWN_FITS(Stage8Lobber);

static Stage8Lobber *lobber(Object *o) { return OBJECT_OWN(Stage8Lobber, o); }

#define PROBE_HEIGHT 0x0A
#define PROBE_GROUND 0x09u              /* floor, lifted out of it */
#define PROBE_WALLS 0x22u               /* walls, pushed out of them */
#define NEAR 0x4C                       /* it stops coming on this near the player along X */
#define FAR 0x6C                        /* and stops backing off this far */
#define THROW_REACH 0x70                /* with no start argument it throws only with the player nearer than this */
#define THROW_FRAME 0x6B                /* the frame of its list at which it throws */
#define KIND_LOB 0x41
#define KIND_FALLER 0x42
#define FREE_FIRST_SLOT 0x30
#define FREE_END_SLOT 0x40
#define LEAP_SPEED_Y (-0x300)
#define BEATEN 0x80u                    /* hit status bit 7 */

enum { STATE_START, STATE_ON, STATE_COME_ON, STATE_BACK_OFF, STATE_THROW, STATE_LEAP, STATE_BURST };

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/*
 * @routine 0D5E:1A4 StepFramesFacingPlayerE
 * WHAT IT DOES: Turns to face the player and plays one of its four lists.
 */
static FrameStep face_player_play_list(unsigned slot, Stage8LobberList list)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage8_lobber_list(list));
}

/*
 * @routine 0D5E:18F WalkWhileFrameChangesC
 * WHAT IT DOES: Faces the player and plays its walking list; on each new frame takes the step's X speed its way gives and moves
 * across.
 */
static void step_walk(unsigned slot, Object *o)
{
    if (face_player_play_list(slot, STAGE8_LOBBER_WALK) != FRAME_CHANGED)
        return;
    o->vx = stage8_lobber_step_speed(lobber(o)->way);   /* vx is 0: the slot started empty, the leap's landing zeroes it */
    object_apply_velocity_x(slot);
}

/*
 * @routine 0D5E:21F TurnAtLedgeOrWall0D5E
 * WHAT IT DOES: Probes the floor at height $0A: unless all three columns have floor it leaps (state 5, substate 0, its animation from
 * the start); with floor, a wall ahead turns its way round and it leaps likewise; else it counts its steps down and at 0 throws
 * (state 4, its animation from the start).
 */
static void turn_at_ledge_or_wall(unsigned slot, Object *o)
{
    (void)object_probe_terrain(PROBE_GROUND, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & PROBE_FLOOR) != 0) {
        if ((object_probe_terrain(PROBE_WALLS, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_WALL) == 0) {
            if (--lobber(o)->wait == 0) {
                restart_animation(o);
                o->state = STATE_THROW;
            }
            return;
        }
        lobber(o)->way ^= 1u;
    }
    restart_animation(o);
    o->substate = 0;
    o->state = STATE_LEAP;
}

/*
 * @routine 0D5E:175 WalkTowardUntilNear0D5E
 * @routine 0D5E:26A WalkAwayUntilFar0D5E
 * WHAT IT DOES: Walks a step; its way is then toward the player (or away, backing off); nearer than $4C it backs off, $6C or more
 * away it comes on again; then it checks the ground ahead.
 */
static void walk(unsigned slot, Object *o, bool toward)
{
    unsigned distance;
    uint8_t side;

    step_walk(slot, o);
    side = object_left_of_player(slot);
    lobber(o)->way = toward ? side : (uint8_t)(side ^ 1u);
    distance = object_distance_x(slot).distance;
    if (toward && distance < NEAR)
        o->state = STATE_BACK_OFF;
    if (!toward && distance >= FAR)
        o->state = STATE_COME_ON;
    turn_at_ledge_or_wall(slot, o);
}

/*
 * @routine 0D5E:286 AnimateAndSpawnThenPause
 * WHAT IT DOES: With a start argument, or with the player nearer than $70 along X, faces him and plays its throwing list, throwing
 * the lob (kind $41) from a free slot from $30 as the list turns to frame $6B. When the list ends, or with no start argument and the
 * player farther, it backs off (state 3, its animation from the start), its throws counted and its steps to the next throw set by
 * them.
 */
static void throw_lob(unsigned slot, Object *o)
{
    bool pause = o->start_arg == 0 && object_distance_x(slot).distance >= THROW_REACH;

    if (!pause) {
        FrameStep step = face_player_play_list(slot, STAGE8_LOBBER_THROW);
        int to;

        if (step != FRAME_LIST_ENDED) {
            if (step != FRAME_CHANGED || o->frame != THROW_FRAME)
                return;
            to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
            if (to >= 0)
                object_start_at_place(KIND_LOB, slot, (unsigned)to);
            return;
        }
    }
    restart_animation(o);
    o->state = STATE_BACK_OFF;
    lobber(o)->throws++;
    lobber(o)->wait = stage8_lobber_rest(lobber(o)->throws);
}

/*
 * @routine 0D5E:2CB ActBySubstate0D5E
 * @routine 0D5E:2E3 JumpAfterList0D5E
 * @routine 0D5E:316 LandThenSubstate0D5E
 * @routine 0D5E:321 ListThenState3_0D5E
 * WHAT IT DOES: Leaps: plays its leaping list, then jumps its way at the leap's X speed and 3 pixels up, its steps to the next throw
 * set to 1; lands (height $0A); plays its landing list and backs off again (state 3, substate 0, its animation from the start).
 */
static void leap(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0:
        if (face_player_play_list(slot, STAGE8_LOBBER_LEAP) != FRAME_LIST_ENDED)
            break;
        o->vx = stage8_lobber_leap_speed(lobber(o)->way);
        o->vy = LEAP_SPEED_Y;
        restart_animation(o);
        lobber(o)->wait = 1;
        o->substate++;
        break;
    case 1:
        if (object_stop_on_landing(slot, PROBE_HEIGHT, true, false) & PROBE_FLOOR)
            o->substate++;
        break;
    case 2:
        if (face_player_play_list(slot, STAGE8_LOBBER_LAND) != FRAME_LIST_ENDED)
            break;
        o->state = STATE_BACK_OFF;
        restart_animation(o);
        o->substate = 0;
        break;
    default:
        stage8_stop("kind $40 (leap)", "substate", o->substate, 3);
    }
}

/*
 * @routine 0D5E:337 BurstIntoSixKind42_0D5E
 * WHAT IT DOES: Bursts into six fallers (kind $42) in free slots from $30, each facing its way with its own list, wait and speeds,
 * stopping at the first search that finds no slot; then goes. (The original keeps the piece's number in zHitSlot and the lobber's
 * slot in zRichterObject for its loop; here they are the loop's `piece` and the argument `slot`.)
 */
static void burst(unsigned slot, const Object *o)
{
    for (unsigned piece = 0; piece < STAGE8_LOBBER_PIECES; piece++) {
        Stage8LobberPiece start;
        Object *p;
        int to;

        to = object_find_free(FREE_FIRST_SLOT, FREE_END_SLOT);
        if (to < 0)
            break;
        object_start_at_place(KIND_FALLER, slot, (unsigned)to);
        p = &g.objects[to];
        p->facing_left = o->facing_left;
        start = stage8_lobber_piece(piece);
        OBJECT_OWN(Faller, p)->list = start.list;
        OBJECT_OWN(Faller, p)->wait = start.wait;
        p->vx = start.vx;
        p->vy = start.vy;
    }
    object_clear(slot);
}

/*
 * @routine 0D5E:12C ActByStateUnlessFlagged0D5E
 * @routine 0D5E:14F EnterState6IfFlaggedB
 * @routine 0D5E:15C StartWithTimerByNextKind
 * @routine 0D5E:171 AdvanceState
 * WHAT IT DOES: Kind $40. Once beaten (hit status bit 7) it bursts; by state: 0 its record, its first steps by its start argument,
 * its way and throws cleared; 1 on to state 2; 2 comes on; 3 backs off; 4 throws; 5 leaps; 6 bursts.
 */
void stage8_kind_40(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->hit_status & BEATEN)
        o->state = STATE_BURST;
    switch (o->state) {
    case STATE_START:
        (void)object_load_record(slot);
        lobber(o)->wait = stage8_lobber_first_wait(o->start_arg);
        lobber(o)->way = 0;
        lobber(o)->throws = 0;
        break;
    case STATE_ON: o->state++; break;
    case STATE_COME_ON: walk(slot, o, true); break;
    case STATE_BACK_OFF: walk(slot, o, false); break;
    case STATE_THROW: throw_lob(slot, o); break;
    case STATE_LEAP: leap(slot, o); break;
    case STATE_BURST: burst(slot, o); break;
    default: stage8_stop("kind $40", "state", o->state, STATE_BURST + 1u); break;
    }
}
