/*
 * stage14_crawler.c: zStage 14's crawling pest and the leapers (the objects' overlay at sector 1619, kinds $35 to $37), written from the
 * reference C (src/rondo: stage0e_objects_c.c, calls_b14.c, calls_b15.c, calls_b16.c, calls_b19.c, calls_b22.c, calls_b39.c,
 * check_jump_b.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/stage14_tables.h"
#include "math/math.h"
#include "object/stage14.h"
#include "player/player.h"

#define FIRST_SLOT_30 0x30u
#define END_SLOT_30 0x40u
#define CRAWLER_STATES 7u               /* $B7B8: $B7D3 $B7E2 $B7ED $B8DA $B8F6 $B934 $B99E, then code */
#define LEAP_SUBSTATES 3u               /* $B946: $B94C $B97D $B988, then code */
#define THROW_WAITS 4u                  /* $B930: four bytes, then the next table */
#define LEAP_HALF 0x80u                 /* the half of the screen by bit 7 of its X low byte (calls_b16.c:863) */

static void stop(const char *where, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: stage14_crawler.c %s: %u is past the %u entries of the table\n", where, value, limit);
    exit(1);
}

/* Kind $37's own state: the piece of the crawler that falls. */
typedef OBJECT_OWN_VIEW {
    uint8_t list;                       /* place 0 (work_d): its list (stage14_toss_list) */
    uint8_t frames;                     /* place 1 (work_e): its frames before it becomes debris */
} Stage14TossOwn;
OBJECT_OWN_FITS(Stage14TossOwn);

/* Kind $35's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames it goes on before it stops, set after a throw */
    uint8_t side;                       /* place 1 (work_e): which way it drifts: 1 when it is left of the player, 0 right */
    uint8_t throws;                     /* place 2 (work_f): throws made */
} Stage14CrawlerOwn;
OBJECT_OWN_FITS(Stage14CrawlerOwn);

#define CRAWLER_START_WAIT 0x50
#define CRAWLER_STATE_FAR 2             /* it comes toward the player */
#define CRAWLER_STATE_NEAR 3            /* it drifts away */
#define CRAWLER_STATE_THROW 4
#define CRAWLER_STATE_LEAP 5
#define CRAWLER_STATE_BREAK 6
#define CRAWLER_NEAR 0x4C
#define CRAWLER_FAR 0x6C
#define CRAWLER_PROBE_HEIGHT 0x04
#define THROWN_FRAME 0x21
#define THROWN_KIND 0x36
#define LEAP_ACROSS_VY (-0x0300)
#define PIECE_KIND 0x37
#define PIECES 6
#define FACE_LIST_DRIFT 0
#define FACE_LIST_THROW 1
#define FACE_LIST_LEAP 2
#define FACE_LIST_LAND 3

/*
 * @routine 161C:01C FaceAndAnimate161C
 * WHAT IT DOES: The object faces the side of the player it is on and steps the list its caller picks (the table at $B831 by `list`).
 * WAITS: no.
 */
static FrameStep crawler_face_and_animate(unsigned slot, unsigned list)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage14_face_list(list));
}

/*
 * @routine 161C:007 AnimateThenDrift161C
 * WHAT IT DOES: Faces the player and steps its first list; on a new frame its X speed's whole part is the table's at $B81A by its
 * place 1 (the side) and it moves along X.
 * WAITS: no.
 */
static void crawler_animate_then_drift(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (crawler_face_and_animate(slot, FACE_LIST_DRIFT) != FRAME_CHANGED)
        return;
    /* The reference writes the X speed's high byte alone (calls_b15.c:225-228). */
    object_set_vx_whole(o, (int8_t)(stage14_drift_speed(OBJECT_OWN(Stage14CrawlerOwn, o)->side) >> 8));
    object_apply_velocity_x(slot);
}

/*
 * @routine 161C:097 CheckGroundAhead161C
 * WHAT IT DOES: Probes the floor (request 9, height 4); unless all three columns have floor, or when a wall probe (request $22) finds a
 * wall, its animation restarts in state 5, substate 0; otherwise its wait counts down and at 0 its animation restarts in state 4.
 * WAITS: no.
 */
static void crawler_check_ground_ahead(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14CrawlerOwn *own = OBJECT_OWN(Stage14CrawlerOwn, o);
    bool blocked = true;

    (void)object_probe_terrain(PROBE_FLOOR | PROBE_FLOOR_PUSH, slot, CRAWLER_PROBE_HEIGHT, PROBE_LOOK_PLAIN);
    if ((g.tile_hit[0] & g.tile_hit[1] & g.tile_hit[2] & 0x01u) != 0) {
        uint8_t wall = object_probe_terrain(PROBE_WALL | PROBE_WALL_PUSH, slot, CRAWLER_PROBE_HEIGHT, PROBE_LOOK_PLAIN);

        blocked = (wall & PROBE_WALL) != 0;
    }
    if (blocked) {
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate = 0;
        o->state = CRAWLER_STATE_LEAP;
        return;
    }
    if (--own->wait == 0) {
        o->anim_step = 0;
        o->anim_timer = 0;
        o->state = CRAWLER_STATE_THROW;
    }
}

/*
 * @routine 161B:7ED DriftTowardUntilNear161B
 * WHAT IT DOES: Kind $35, state 2. It drifts (AnimateThenDrift161C), its place 1 the side of the player it is on; with the player under
 * $4C away it goes to state 3; then it checks the ground ahead.
 * WAITS: no.
 */
static void crawler_drift_toward(unsigned slot)
{
    Object *o = &g.objects[slot];

    crawler_animate_then_drift(slot);
    OBJECT_OWN(Stage14CrawlerOwn, o)->side = object_left_of_player(slot);
    if (object_distance_x(slot).distance < CRAWLER_NEAR)
        o->state = CRAWLER_STATE_NEAR;
    crawler_check_ground_ahead(slot);
}

/*
 * @routine 161C:0DA DriftAwayUntilFar161C
 * WHAT IT DOES: Kind $35, state 3. It drifts, its place 1 the side of the player it is not on; with the player $6C or more away it goes
 * to state 2; then it checks the ground ahead.
 * WAITS: no.
 */
static void crawler_drift_away(unsigned slot)
{
    Object *o = &g.objects[slot];

    crawler_animate_then_drift(slot);
    OBJECT_OWN(Stage14CrawlerOwn, o)->side = (uint8_t)(object_left_of_player(slot) ^ 1u);
    if (object_distance_x(slot).distance >= CRAWLER_FAR)
        o->state = CRAWLER_STATE_FAR;
    crawler_check_ground_ahead(slot);
}

/*
 * @routine 161C:0F6 ThrowThenWait161C
 * WHAT IT DOES: Kind $35, state 4. On the first screen's height: it faces the player and steps its second list; on a new frame $21 it
 * throws a kind $36 from a free slot from $30 at its place; while the list runs it goes no further. When the list ends (or it is off the
 * first screen's height) its animation restarts, state 3, its throws count on and its wait is the table's by their low two bits.
 * WAITS: no.
 */
static void crawler_throw_then_wait(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14CrawlerOwn *own = OBJECT_OWN(Stage14CrawlerOwn, o);

    if (object_px_y(o) < 0x0100u) {         /* y_hi == 0 (calls_b19.c:628) */
        FrameStep step = crawler_face_and_animate(slot, FACE_LIST_THROW);

        if (step != FRAME_LIST_ENDED) {
            int to;

            if (step != FRAME_CHANGED)
                return;
            if (o->frame != THROWN_FRAME)
                return;
            to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
            if (to < 0)
                return;
            object_start_at_place(THROWN_KIND, slot, (unsigned)to);
            return;
        }
    }
    o->anim_step = 0;
    o->anim_timer = 0;
    o->state = CRAWLER_STATE_NEAR;
    own->throws = (uint8_t)((own->throws + 1u) % THROW_WAITS);      /* the reference counts on and reads its low two bits (calls_b19.c:646-648) */
    own->wait = stage14_throw_wait(own->throws);
}

/*
 * @routine 161C:14C AnimateThenLeapAcross161C
 * @routine 161C:17D LandThenNextSubstate161C
 * @routine 161C:188 AnimateThenStateThree161C
 * @routine 161C:134 JumpByPhaseTable161C134 (the table at $B946: substates 0 to 2)
 * WHAT IT DOES: Kind $35, state 5. Substate 0: it steps its third list; at its end it leaps toward the half of the screen it is not in
 * (X low under $80: the high byte of its X speed $02, else $FE; its Y speed $FD00) and its animation restarts. Substate 1: it falls
 * and lands (probe height 4), and at the landing the substate goes on. Substate 2: its fourth list; at its end state 3, its animation
 * restarted, substate 0.
 * WAITS: no.
 */
static void crawler_leap_across(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->substate) {
    case 0:
        if (crawler_face_and_animate(slot, FACE_LIST_LEAP) != FRAME_LIST_ENDED)
            return;
        o->vx = stage14_leap_across_speed(object_px_x_in_screen(o) < LEAP_HALF ? 1u : 0u);
        o->vy = LEAP_ACROSS_VY;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate++;
        break;
    case 1:
        if ((object_stop_on_landing(slot, CRAWLER_PROBE_HEIGHT, true, false) & PROBE_FLOOR) != 0)
            o->substate++;
        break;
    case 2:
        if (crawler_face_and_animate(slot, FACE_LIST_LAND) != FRAME_LIST_ENDED)
            return;
        o->state = CRAWLER_STATE_NEAR;
        o->anim_step = 0;
        o->anim_timer = 0;
        o->substate = 0;
        break;
    default:
        stop("kind $35 leap substate", o->substate, LEAP_SUBSTATES);
    }
}

/*
 * @routine 161C:19E BreakIntoSix161C
 * WHAT IT DOES: Kind $35, state 6. Up to six kind $37 pieces started at its place in free slots from $30, facing as it does, each with
 * its wait, frame count and speeds from the table at $B9E9 by its number; then it goes.
 * WAITS: no.
 */
static void crawler_break_into_six(unsigned slot)
{
    const Object *o = &g.objects[slot];

    for (unsigned piece = 0; piece < PIECES; piece++) {
        int to = object_find_free(FIRST_SLOT_30, END_SLOT_30);
        Stage14Fragment f;
        Object *p;

        if (to < 0)
            break;
        object_start_at_place(PIECE_KIND, slot, (unsigned)to);
        p = &g.objects[to];
        p->facing_left = o->facing_left;
        f = stage14_fragment(piece);
        OBJECT_OWN(Stage14TossOwn, p)->list = f.wait;
        OBJECT_OWN(Stage14TossOwn, p)->frames = f.frames;
        p->vx = f.vx;
        p->vy = f.vy;
    }
    object_clear(slot);
}

/*
 * @routine 161B:7A3 CheckThenJump161B7A3 (the table at $B7B8: states 0 to 6; the check at $B7C6 first)
 * @routine 161B:7C6 State6WhenBit7_161B
 * @routine 161B:7D3 StartWorkD50_161B
 * @routine 161B:7E2 LandThenNextState161B
 * WHAT IT DOES: Kind $35, the crawling pest. Each frame, hit (bit 7 of its hit flags) it goes to state 6. State 0: its record, its wait
 * $50, its side and throws 0. State 1: it falls and lands (probe height 4) and the state goes on. States 2 and 3: it drifts toward or
 * away from the player. State 4: it throws. State 5: it leaps across. State 6: it breaks into six pieces.
 * WAITS: no.
 */
void stage14_kind_35(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14CrawlerOwn *own = OBJECT_OWN(Stage14CrawlerOwn, o);

    if ((o->hit_status & 0x80u) != 0)
        o->state = CRAWLER_STATE_BREAK;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        own->wait = CRAWLER_START_WAIT;
        own->side = 0;
        own->throws = 0;
        break;
    case 1:
        if ((object_stop_on_landing(slot, CRAWLER_PROBE_HEIGHT, true, false) & PROBE_FLOOR) != 0)
            o->state++;
        break;
    case 2: crawler_drift_toward(slot); break;
    case 3: crawler_drift_away(slot); break;
    case 4: crawler_throw_then_wait(slot); break;
    case 5: crawler_leap_across(slot); break;
    case 6: crawler_break_into_six(slot); break;
    default: stop("kind $35 state", o->state, CRAWLER_STATES);
    }
}

#define LEAP_STEP_UP_WHOLE (-0x10)
#define LEAP_RISE_VY (-0x0480)
#define LEAP_FALL 0x24u

/*
 * @routine 161C:219 LoadLeapByDistance161C
 * @routine 161C:264 ListFall24_161C
 * WHAT IT DOES: Kind $36, what the crawler throws. State 0: its record; 16 up; it leaps (Y speed $FB80) with an X speed by its distance
 * from the player over 32 (the table at $BA54), toward him. After that: its list at $B867, $24 a frame on its Y speed, and its move.
 * WAITS: no.
 */
void stage14_kind_36(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        (void)object_play_list(slot, stage14_list(S14_LIST_LEAP));
        o->vy = (int16_t)((uint16_t)o->vy + LEAP_FALL);
        object_apply_velocity(slot);
        return;
    }
    (void)object_load_record(slot);
    object_set_vy_whole(o, LEAP_STEP_UP_WHOLE);     /* the high byte alone (calls_b39.c:84) */
    object_apply_velocity_y(slot);
    o->vx = stage14_leap_vx(object_distance_x(slot).distance >> 5);
    o->vy = LEAP_RISE_VY;
    if (object_left_of_player(slot) != 0)
        object_negate_velocity_x(slot);
}

#define TOSS_BECOMES 0x9B               /* the debris kind */

/*
 * @routine 161C:283 TossThenBecome9B161C
 * WHAT IT DOES: Kind $37. State 0: its record, its X speed turned toward the player's side when it is left of him. After that, for its
 * frames: its list (the table at $BABC by its place 0), gravity without a limit and its move; then it becomes kind $9B from state 0.
 * WAITS: no.
 */
void stage14_kind_37(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage14TossOwn *t = OBJECT_OWN(Stage14TossOwn, o);

    if (o->state == 0) {
        (void)object_load_record(slot);
        if (object_left_of_player(slot) != 0)
            object_negate_velocity_x(slot);
        return;
    }
    if (--t->frames == 0) {
        o->kind = TOSS_BECOMES;
        o->state = 0;
        return;
    }
    (void)object_play_list(slot, stage14_toss_list(t->list));
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
}
