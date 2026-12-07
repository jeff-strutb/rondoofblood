/*
 * stage7_column.c: zStage 7's column of throwers (kind $3C, the record's stage07_more_c.c, stage07_calls_c.c and leaf_c.c, sector
 * 0BFD): a leader starts its followers in the slots after it; each stands on the column, can be stood on, waits and steps, turns
 * to throw at the player, and when beaten leaves, the rest of the column numbered again.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/object_tables.h"
#include "data/stage7_tables.h"
#include "math/math.h"
#include "object/contact.h"
#include "object/stage7.h"

/* A column thrower's own state. Its last slot stands at the hit tests' hit-kind place, which it shares with them as the original
   did. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* its frames before it next stands */
    uint16_t steps;                     /* its frames before it next throws */
    uint8_t round;                      /* its rounds of standing: bit 0 picks its lists */
    uint8_t pick;                       /* the throw it picked */
    uint8_t way;                        /* the way its throw goes: 0 as it faces, else 3 (the entries the turned lists are on) */
    uint8_t repeats;                    /* the throws left of this pick */
    uint8_t unused;
    uint8_t leader;                     /* the first slot of its column */
    uint8_t last;                       /* the last slot of its column */
} ColumnThrower;
OBJECT_OWN_FITS(ColumnThrower);

static ColumnThrower *column(Object *o) { return OBJECT_OWN(ColumnThrower, o); }

#define KIND_COLUMN 0x3C
#define FOLLOWER_FIRST_ARG 0x81         /* a follower's start argument: bit 7 set, counted up from 1 */
#define STAND_WIDTH 0x14
#define STAND_HEIGHT 0x20
#define STATE_BEATEN 4
#define SLOW_SKIP_FIRST 0x18            /* the row of the time-slowing patterns its kind reads */
#define SLOW_MODE_SECOND 2
#define PROBE_GROUND 0x09u
#define PROBE_HEIGHT 0x0A
#define HITBOX_BY_FRAME 2
#define HITBOX_LAST_FRAME 0x62          /* from this frame on it has no hit box */
#define THROWN_FIRST_SLOT 0x30
#define THROWN_END_SLOT 0x40
#define THROW_SPEED ((int16_t)0xF800)
#define THROW_TURNED_SPEED ((int16_t)0xEE00)
#define STAND_FRAME 0x5C
#define STAND_FRAME_TURNED 0x5F

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

static unsigned random_pick(void)
{
    return next_random(&g.random);
}

/* @routine 0BFD:0D6 RandomWaitDE0BFD: one of four waits at random. */
static void random_wait(Object *o)
{
    column(o)->wait = stage7_column_wait(random_pick());
}

/* @routine 0BFD:0F2 RandomSpeedFG0BFD: one of four step counts at random. */
static void random_steps(Object *o)
{
    column(o)->steps = stage7_column_steps(random_pick());
}

/*
 * @routine 0BFD:05F LoadAndStartFollowers0BFD
 * @routine 0BFD:0B1 SideStepByArg0BFD
 * @routine 0BFD:0BD OffsetUpByArg0BFD
 * WHAT IT DOES: Loads its record; a leader (start argument below $80) starts that many followers of its kind in the slots after it,
 * each numbered from $81 and told the column's first and last slots. Then, with its number as its start argument, it faces right
 * on an odd number, steps once sideways by it and up by 16 for each, and takes a random wait and step count.
 */
static void start_column(unsigned slot, Object *o)
{
    uint8_t arg;

    (void)object_load_record(slot);
    if ((o->start_arg & 0x80u) == 0 && o->start_arg != 0) {
        uint8_t number = FOLLOWER_FIRST_ARG;
        unsigned follower = slot + 1u;

        column(o)->leader = (uint8_t)slot;
        column(o)->last = (uint8_t)(slot + o->start_arg);
        do {
            unsigned at = stage7_slot(follower);
            Object *f = &g.objects[at];

            object_clear(at);
            object_start_at_place(KIND_COLUMN, slot, at);
            f->start_arg = number++;
            column(f)->leader = (uint8_t)slot;
            column(f)->last = column(o)->last;
            follower++;
        } while (--o->start_arg != 0);
    }
    arg = o->start_arg & 0x7Fu;
    o->start_arg = arg;
    o->facing_left = (uint8_t)((arg & 1u) ^ 1u);
    /* The column's slot was emptied when it started (both speeds 0), and nothing writes its speed before this: whole speeds. */
    o->vx = stage7_column_side_step(arg);
    /* up by 16 pixels for each of its number, the pixels negated in a byte as the reference does (OffsetUpByArg0BFD, stage07_calls_c.c:
       1658-1659): a number of 9 or more gives a speed down (the stream's
       columns have 1 and 2 followers, so it is not reached there) */
    object_set_vy_whole(o, (int8_t)(uint8_t)(0u - (unsigned)(arg << 4)));
    object_apply_velocity(slot);
    o->vx = 0;
    o->vy = 0;
    random_wait(o);
    random_steps(o);
}

/*
 * @routine 0BFD:10E CountWaitAndSpeed0BFD
 * @routine 0BFD:115 WaitThenState2_0BFD
 * @routine 0BFD:13E CountFGThenState3_0BFD
 * WHAT IT DOES: Counts its wait down, and when it is out takes another and stands (state 2); while on its first screen, counts its
 * steps down, and when they are out takes more and throws (state 3).
 */
static void count_wait_and_steps(Object *o)
{
    if (column(o)->wait == 0) {
        random_wait(o);
        restart_animation(o);
        o->state = 2;
    } else {
        column(o)->wait--;
    }
    if (object_x_screen(o) != 0)
        return;
    if (column(o)->steps == 0) {
        random_steps(o);
        restart_animation(o);
        o->substate = 0;
        o->state = 3;
        return;
    }
    column(o)->steps--;
}

/*
 * @routine 0BFD:2B6 Stand5COr5F_0BFD
 * WHAT IT DOES: Back to waiting, showing frame $5C, or $5F when its throw went the other way.
 */
static void stand(Object *o)
{
    o->state = 1;
    o->frame = column(o)->way != 0 ? STAND_FRAME_TURNED : STAND_FRAME;
}

/*
 * @routine 0BFD:1A4 ThrowBySubstate0BFD
 * @routine 0BFD:1BE PickThrow0BFD
 * @routine 0BFD:224 ThrowKindByPick0BFD
 * @routine 0BFD:269 ListByPickAndJ0BFD
 * @routine 0BFD:2A5 RepeatOrStand0BFD
 * WHAT IT DOES: Throws: unless the player is on the side it faces (its round's bit 0 turns it), it picks a throw at random, how
 * many times to repeat it and which way it goes; starts the kind of that throw in a free slot from $30 with its pick, its facing,
 * its thrower and its speed (turned the other way when the throw goes back); plays the throwing list; repeats, then stands.
 */
static void throw(unsigned slot, Object *o)
{
    switch (o->substate) {
    case 0: {
        unsigned turn = (o->facing_left ^ column(o)->round) & 1u;

        if (object_left_of_player(slot) != turn) {
            o->state = 1;
            break;
        }
        column(o)->pick = stage7_column_throw_pick(random_pick());
        column(o)->repeats = stage7_column_throw_repeats((random_pick() & 3u) + (uint8_t)(column(o)->pick << 2));
        column(o)->way = stage7_column_throw_way(column(o)->round);
        o->substate++;
        break;
    }
    case 1: {
        int to = object_find_free(THROWN_FIRST_SLOT, THROWN_END_SLOT);
        Object *thrown;

        if (to < 0) {
            stand(o);
            break;
        }
        object_start_at_place(stage7_column_thrown_kind(column(o)->pick), slot, (unsigned)to);
        thrown = &g.objects[to];
        OBJECT_OWN(Stage7Thrown, thrown)->pick = column(o)->pick;
        thrown->facing_left = o->facing_left;
        OBJECT_OWN(Stage7Thrown, thrown)->owner = (uint8_t)slot;
        if (column(o)->way == 0) {
            thrown->vx = THROW_SPEED;     /* the slot was emptied by object_find_free: low byte 0 */
        } else {
            thrown->vx = THROW_TURNED_SPEED;
            thrown->facing_left ^= 1u;
        }
        o->substate++;
        break;
    }
    case 2:
        if (object_play_list(slot, stage7_column_throw_list(column(o)->pick, column(o)->way)) == FRAME_LIST_ENDED)
            o->substate++;
        break;
    case 3:
        if (--column(o)->repeats != 0) {
            restart_animation(o);
            o->substate = 1;
        } else {
            stand(o);
        }
        break;
    default:
        stage7_past_the_table("column throw", o->substate, 4);    /* the table at $C1B6 has 4 entries (substates 0 to 3) */
        break;
    }
}

/*
 * @routine 0BFD:2CB NumberKind3CThenClear0BFD
 * WHAT IT DOES: Beaten: plays its leaving list; when it ends, numbers the column's standing members again from 0 (the first of them
 * their new leader) and goes.
 */
static void leave_and_renumber(unsigned slot, Object *o)
{
    uint8_t number = 0, leader = 0;

    if (object_play_list(slot, stage7_column_leave_list(column(o)->round)) != FRAME_LIST_ENDED)
        return;
    for (unsigned part = column(o)->leader; part < (unsigned)(uint8_t)(column(o)->last + 1u); part++) {
        Object *p = &g.objects[stage7_slot(part)];

        if (p->kind != KIND_COLUMN || p->state >= STATE_BEATEN)
            continue;
        if (number == 0)
            leader = (uint8_t)part;
        p->start_arg = number;
        column(p)->leader = leader;
        number++;
    }
    object_clear(slot);
}

/*
 * @routine 0BFC:7B3 SkipFrameWhenSlowed0BFC
 * WHAT IT DOES: Whether time slowing skips this frame for it: never at its start or once beaten.
 */
static bool skip_frame_when_slowed(const Object *o)
{
    if (o->state == 0 || o->state == STATE_BEATEN || g.time_slow_mode == 0)
        return false;
    return loop_slow_skip(OBJECT_TABLES_STAGE7, g.time_slow_mode == SLOW_MODE_SECOND ? 2 : 1,
                          (uint8_t)((g.wave_counter & 0x07u) + SLOW_SKIP_FIRST)) != 0;
}

/*
 * @routine 0BFC:7E3 FallProbedBelow0BFC
 * WHAT IT DOES: Past its start and on its first screen down, falls with the floor probed 16 pixels below it for each of its number,
 * stopping on floor.
 */
static void fall_probed_below(unsigned slot, Object *o)
{
    uint8_t below;

    if (o->state == 0 || object_y_screen(o) != 0)
        return;
    below = (uint8_t)(o->start_arg << 4);
    object_set_px_y(o, (uint16_t)(object_px_y(o) + below));
    object_apply_velocity_y(slot);
    object_apply_gravity(slot);
    if (object_probe_terrain(PROBE_GROUND, slot, PROBE_HEIGHT, PROBE_LOOK_PLAIN) & PROBE_FLOOR)
        o->vy = 0;
    object_set_px_y(o, (uint16_t)(object_px_y(o) - below));
}

/*
 * @routine 0BFD:03B HitBoxXByFrame0BFD
 * WHAT IT DOES: Its hit box is on with an X offset by its frame, up to frame $61; from $62 on it has none.
 */
static void hitbox_by_frame(Object *o)
{
    if (o->frame < HITBOX_LAST_FRAME) {
        o->hitbox_on = HITBOX_BY_FRAME;
        o->hitbox_dx = stage7_column_hitbox_dx(o->frame);
        return;
    }
    o->hitbox_on = 0;
    o->hitbox_dx = 0;
}

/*
 * @routine 0BFC:760 FrameChecksThenByState0BFC
 * @routine 0BFD:16F ListByWorkHThenState1_0BFD
 * @routine 0BFC:78E StandOnBox14By20_0BFC
 * @routine 0BFC:799 State4WhenHit0BFC
 * WHAT IT DOES: Kind $3C. The player can stand on it; once beaten (hit status bit 7) it leaves; unless time slowing skips the frame,
 * it falls with its probe, takes its hit box by frame and runs its state: 0 starts the column, 1 waits and steps, 2 stands, 3
 * throws, 4 leaves.
 */
void stage7_kind_3c(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_contact_with_player(slot, STAND_WIDTH, STAND_HEIGHT);
    if (o->state != STATE_BEATEN && (o->hit_status & 0x80u)) {
        restart_animation(o);
        o->state = STATE_BEATEN;
    }
    if (skip_frame_when_slowed(o))
        return;
    fall_probed_below(slot, o);
    hitbox_by_frame(o);
    switch (o->state) {
    case 0: start_column(slot, o); break;
    case 1: count_wait_and_steps(o); break;
    case 2:
        if (object_play_list(slot, stage7_column_stand_list(column(o)->round)) == FRAME_LIST_ENDED) {
            column(o)->round++;
            o->state = 1;
        }
        break;
    case 3: throw(slot, o); break;
    case STATE_BEATEN: leave_and_renumber(slot, o); break;
    default: stage7_past_the_table("stage7_kind_3c", o->state, 5); break;   /* the table at $BF84 has 5 entries (states 0 to 4) */
    }
}
