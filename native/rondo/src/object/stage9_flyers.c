/*
 * stage9_flyers.c: stage 9's swooper (kind $3D: it dives at the player, runs off on courses, swoops and climbs, and bursts into six
 * orbiting sparks when killed) and those sparks (kind $3E). Written from the reference C (src/rondo: checked_jump_b.c, hit_checks_b.c,
 * calls_b19.c, calls_b7.c, calls_b39.c, calls_b16.c, calls_b9.c, calls_b25.c, calls_b15.c, calls_b37.c, calls_b14.c,
 * stage_loose_t_c.c), and from the overlay's bytes where the reference C has no routine ($D2C9, $D373, $D398, $D3A8 and kind $3E's
 * check and states 1 and 4).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage9_tables.h"
#include "math/math.h"
#include "object/stage9.h"
#include "player/player.h"
#include <stdio.h>
#include <stdlib.h>

/* A state, substate or kind the routine has no case for stops the run with a message (it is not handled silently). */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is past the last handled one (%u)\n", routine, what, value, limit);
    exit(1);
}

/* ---- kind $3E: the spark ---- */

#define SPARK_KIND 0x3E
#define SPARK_START_ANGLE 0x40
#define SPARK_SPEED 0x0100
#define SPARK_TURN 4u
#define SPARK_BACK_END 0xE0
#define SPARK_FORWARD_END 0xA0
#define SPARK_GONE_STATE 4
#define DEBRIS_KIND 0x9B

/*
 * Kind $3E's own check (the overlay's $D491) and states (the table at $D487)
 * @routine 0EBF:472 CheckThenJump0EBF472
 * @routine 0EBF:49C LoadRecordStartAngle40_0EBF
 * @routine 0EBF:4B1 OrbitStepBack0EBF
 * @routine 0EBF:4D6 OrbitStepForward0EBF
 * WHAT IT DOES: Kind $3E. Its life counts down and at 0 it is done (state 4). State 0: its record, a step of its speeds, its angle $40.
 * 1: its wait, then on. 2: it moves along its angle at 1, the angle turning back by 4; at $E0 the angle is $40 again and on. 3: the
 * same turning on by 4, at $A0 back a state. 4: it becomes debris (kind $9B) from state 0.
 * WAITS: no.
 */
void stage9_kind_3e(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Spark3E *s = OBJECT_OWN(Stage9Spark3E, o);

    if (--s->life == 0)
        o->state = SPARK_GONE_STATE;
    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        object_apply_velocity(slot);
        s->angle = SPARK_START_ANGLE;
        break;
    case 1:
        if (--s->wait == 0)
            o->state++;
        break;
    case 2:
        object_set_velocity_from_angle(o, s->angle, SPARK_SPEED);
        object_apply_velocity(slot);
        s->angle = (uint8_t)(s->angle - SPARK_TURN);
        if (s->angle != SPARK_BACK_END)
            break;
        s->angle = SPARK_START_ANGLE;
        o->state++;
        break;
    case 3:
        object_set_velocity_from_angle(o, s->angle, SPARK_SPEED);
        object_apply_velocity(slot);
        s->angle = (uint8_t)(s->angle + SPARK_TURN);
        if (s->angle != SPARK_FORWARD_END)
            break;
        s->angle = SPARK_START_ANGLE;
        o->state--;
        break;
    case SPARK_GONE_STATE:
        o->kind = DEBRIS_KIND;
        o->state = 0;
        break;
    default:
        stop_unhandled("stage9_kind_3e", "state", o->state, SPARK_GONE_STATE);
        break;
    }
}

/* ---- kind $3D: the swooper ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t count;                      /* frames of its current run */
    uint8_t courses;                    /* counted on with each new course */
    uint8_t frames;                     /* counted on each frame */
    uint8_t row;                        /* its course's row of speeds */
    uint8_t climb_to;                   /* the Y it climbs to */
    uint8_t facing_kept;                /* its facing as it turned back */
} Stage9Swooper;
OBJECT_OWN_FITS(Stage9Swooper);

#define HIT_DEAD 0x80u
#define SWOOPER_HIT_SOUND 0xC7
#define SWOOPER_COURSE_SOUND 0xC7
#define SWOOPER_WING_SOUND 0x22
#define SPARKS 6u
#define SWOOPER_NEAR 0x60u
#define DIVE_VY 0x0300                  /* its dive's Y speed */
#define SCROLL_BAND_KEEP 0x80u
#define CLIMB_BASE 0x44u
#define COURSE_CLIMB_BASE 0x18u
#define TURN_RUN 0x0C
#define SWOOP_SINK 0x0010
#define SWOOP_TURN_FRAME 0x4F
#define VX_MOST 0x0200                  /* $D373: its X speed is kept within -2 and 2 */
#define VX_LEAST (-0x0200)
#define VY_CLIMB_MOST (-0x0200)         /* $D398: a climb of more than 2 is held at 3 */
#define VY_CLIMB (-0x0300)
#define LEVEL_TOP 0x10u
#define WAIT_FRAMES 0x1C
#define GONE_KIND 0x9C

/* The frame lists FaceAndAnimate0EBF picks. */
enum SwooperList { LIST_WATCH, LIST_FLY, LIST_RUN, LIST_GONE = 4 };

enum SwooperState { SW_LOAD, SW_WATCH, SW_CHOOSE, SW_AWAY, SW_COURSE, SW_WAIT, SW_GONE };

static Stage9Swooper *swooper_of(unsigned slot)
{
    return OBJECT_OWN(Stage9Swooper, &g.objects[slot]);
}

static void restart_animation(Object *o)
{
    o->anim_step = 0;
    o->anim_timer = 0;
}

/* @routine 0EBF:19C FaceAndAnimate0EBF: it faces the player and steps the frame list `list` picks. */
static FrameStep face_and_animate(unsigned slot, enum SwooperList list)
{
    g.objects[slot].facing_left = object_left_of_player(slot);
    return object_play_list(slot, stage9_swooper_list(list));
}

/* The whole pixels of a tabled speed: the original's table holds the speeds' high bytes only, and its code writes only that byte of
   the object's speed (the low byte stays), which object_set_vx_whole and object_set_vy_whole do. */
static int8_t whole_pixels(int16_t speed)
{
    return (int8_t)(speed / 256);
}

/*
 * @routine 0EBF:110 StartSixAt0EBF
 * WHAT IT DOES: Up to six sparks (kind $3E) at its place in free slots from $30, each with its wait, life and speeds' high bytes.
 */
static void start_six(unsigned slot)
{
    for (unsigned i = 0; i < SPARKS; i++) {
        int to = object_find_free(0x30, 0x40);
        Object *p;
        Stage9Spark3E *s;
        Stage9Spark spark;

        if (to < 0)
            return;
        object_start_at_place(SPARK_KIND, slot, (unsigned)to);
        p = &g.objects[to];
        spark = stage9_swooper_spark(i);
        s = OBJECT_OWN(Stage9Spark3E, p);
        s->wait = spark.wait;
        s->life = spark.life;
        object_set_vx_whole(p, whole_pixels(spark.vx));
        object_set_vy_whole(p, whole_pixels(spark.vy));
    }
}

/*
 * @routine 0EBF:25D SpeedRowByWorkI0EBF
 * WHAT IT DOES: The speeds of its row, its courses counted on, its X speed turned toward the player when he is to its left.
 */
static void speed_row(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Swooper *w = swooper_of(slot);

    o->vx = stage9_swooper_row_vx(w->row);
    o->vy = stage9_swooper_row_vy(w->row);
    w->courses++;
    if (object_left_of_player(slot) != 0)
        object_negate_velocity_x(slot);
}

/* The overlay's $D2C9: both its speeds halved (an arithmetic shift right). */
static void halve_speeds(Object *o)
{
    o->vx = (int16_t)(o->vx >> 1);
    o->vy = (int16_t)(o->vy >> 1);
}

/* The overlay's $D3A8: on every fourth of its frames, sound $22.
   @routine 0EBF:3A8 SoundEveryFourthFrame0EBF */
static void wing_sound(unsigned slot)
{
    if ((swooper_of(slot)->frames & 0x03u) == 0)
        sound_play(SWOOPER_WING_SOUND);
}

/*
 * @routine 0EBF:15E DiveWhenNear0EBF
 * WHAT IT DOES: It faces the player with its watching list; on the first screen within $60 of him it dives (Y speed's whole part 3,
 * only its scroll band's bit 7 kept) to climb back to a random Y of $44 to $C3 (state 4, its swoop).
 */
static void swooper_watch(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)face_and_animate(slot, LIST_WATCH);
    if ((object_x_screen(o) | object_y_screen(o)) != 0)
        return;
    if (object_distance_x(slot).distance >= SWOOPER_NEAR)
        return;
    restart_animation(o);
    o->scroll_band &= SCROLL_BAND_KEEP;
    object_set_vy_whole(o, DIVE_VY / 256);
    swooper_of(slot)->climb_to = (uint8_t)((next_random(&g.random) & 0x7Fu) + CLIMB_BASE);
    o->state = SW_COURSE;
    o->substate = 0x02;
}

/*
 * @routine 0EBF:1E4 StateByPlace0EBF
 * WHAT IT DOES: Off the first screen across it flies away (state 3), off it down it takes a course (4); else the state its distance
 * sum's low four bits pick (the carry in clear).
 */
static void swooper_choose(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->substate = 0;
    if (object_x_screen(o) != 0) {
        o->state = SW_AWAY;
        return;
    }
    if (object_y_screen(o) != 0) {
        o->state = SW_COURSE;
        return;
    }
    o->state = stage9_swooper_state(object_player_distance_sum(slot));
}

/*
 * @routine 0EBF:3F1 AimAwayThenDelay0EBF
 * @routine 0EBF:42E FlyUntilCount0EBF
 * WHAT IT DOES: It takes a speed by the player's side and a random delay, its courses counted on; then flies with its list along X
 * for the delay, and waits (state 5).
 */
static void swooper_away(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Swooper *w = swooper_of(slot);

    if (o->substate != 0) {
        (void)face_and_animate(slot, LIST_FLY);
        if (--w->count != 0) {
            object_apply_velocity_x(slot);
            return;
        }
        o->state = SW_WAIT;
        o->substate = 0;
        return;
    }
    o->vx = stage9_swooper_away(object_left_of_player(slot));
    w->count = stage9_swooper_delay(next_random(&g.random) & 7u);
    restart_animation(o);
    w->courses++;
    o->substate++;
}

/*
 * @routine 0EBF:308 SwoopAndClimb0EBF
 * WHAT IT DOES: It moves and is pulled across toward the player, its X speed kept within 2 ($D373); while sinking (its Y speed eased by
 * $10 still not negative) it flies with its run list, frame $4F while it moves away from him. Climbing, its climb held at 3 ($D398),
 * with its list and its wing sound ($D3A8), until it is above its climb's Y on the first screen down.
 */
static void swoop_and_climb(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned side;

    object_apply_velocity(slot);
    side = object_left_of_player(slot);
    o->vx = (int16_t)(o->vx + stage9_swooper_pull(side));
    if (o->vx >= 0) {
        if (o->vx >= VX_MOST)
            o->vx = VX_MOST;
    } else if (o->vx < VX_LEAST) {
        o->vx = VX_LEAST;
    }
    o->vy = (int16_t)(o->vy - SWOOP_SINK);
    if (o->vy >= 0) {
        (void)face_and_animate(slot, LIST_RUN);
        if (((o->vx < 0 ? 1u : 0u) ^ side) != 0)
            o->frame = SWOOP_TURN_FRAME;
        return;
    }
    if (o->vy < VY_CLIMB_MOST)
        o->vy = VY_CLIMB;
    (void)face_and_animate(slot, LIST_RUN);
    wing_sound(slot);
    if (object_y_screen(o) != 0)
        return;
    if (object_px_y_in_screen(o) >= swooper_of(slot)->climb_to)
        return;
    o->substate++;
}

/*
 * @routine 0EBF:21A JumpByPhaseTable0EBF21A (the table at $D22C: substates 0 to 3)
 * @routine 0EBF:234 TurnBackAtRandom0EBF
 * @routine 0EBF:2DE RunThenNewCourse0EBF
 * @routine 0EBF:3B5 FlyTillLevel0EBF
 * WHAT IT DOES: State 4. 0: its facing kept, a row by its distance sum, those speeds turned back and halved, a run of 12. 1: it runs
 * with its list; at the run's end sound $C7, the row's speeds again, a climb to a random Y of $18 to $97. 2: it swoops and climbs. 3:
 * it flies with its list and wing sound until on the first screen down it is above Y $10, or (on even frames) its speeds halved have
 * levelled to 0 or -1; then it waits (state 5).
 */
static void swooper_course(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Swooper *w = swooper_of(slot);

    switch (o->substate) {
    case 0:
        w->facing_kept = o->facing_left;
        w->row = (uint8_t)(object_player_distance_sum(slot) & 0x0Fu);
        speed_row(slot);
        object_negate_velocity_x(slot);
        object_negate_velocity_y(slot);
        halve_speeds(o);
        w->count = TURN_RUN;
        restart_animation(o);
        o->substate++;
        break;
    case 1:
        (void)face_and_animate(slot, LIST_RUN);
        object_apply_velocity(slot);
        if (--w->count != 0)
            break;
        sound_play(SWOOPER_COURSE_SOUND);
        speed_row(slot);
        w->climb_to = (uint8_t)((next_random(&g.random) & 0x7Fu) + COURSE_CLIMB_BASE);
        restart_animation(o);
        o->substate++;
        break;
    case 2:
        swoop_and_climb(slot);
        break;
    case 3:
        (void)face_and_animate(slot, LIST_RUN);
        wing_sound(slot);
        object_apply_velocity(slot);
        if (object_y_screen(o) != 0)
            break;
        if (object_px_y_in_screen(o) >= LEVEL_TOP) {
            if ((w->frames & 0x01u) != 0)
                break;
            halve_speeds(o);
            if (o->vy != 0 && o->vy != -1)
                break;
        }
        o->state = SW_WAIT;
        o->substate = 0;
        break;
    default:
        stop_unhandled("swooper_course", "substate", o->substate, 3);
        break;
    }
}

/*
 * @routine 0EBF:0C5 CheckedJump0EBF0C5 (the table at $D0DD: states 0 to 6)
 * @routine 0EBF:0EB HitSoundAndSix0EBF
 * @routine 0EBF:444 WaitFrameListThenState0EBF
 * @routine 0EBF:462 AnimateThenBecome9C_0EBF
 * WHAT IT DOES: Kind $3D. It counts its frames; hit to death (not yet in state 6), sound $C7, six sparks, not hit-tested, state 6.
 * State 0: its record. 1: it watches, diving when near. 2: it chooses. 3: it flies away. 4: its courses. 5: $1C frames with its flying
 * list, then it chooses again. 6: its last list, then it becomes kind $9C.
 * WAITS: no.
 */
void stage9_kind_3d(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage9Swooper *w = swooper_of(slot);

    w->frames++;
    if (o->state != SW_GONE && (o->hit_status & HIT_DEAD) != 0) {
        sound_play(SWOOPER_HIT_SOUND);
        start_six(slot);
        o->hitbox_on = 0;
        restart_animation(o);
        o->state = SW_GONE;
    }
    switch (o->state) {
    case SW_LOAD:
        (void)object_load_record(slot);
        break;
    case SW_WATCH:
        swooper_watch(slot);
        break;
    case SW_CHOOSE:
        swooper_choose(slot);
        break;
    case SW_AWAY:
        swooper_away(slot);
        break;
    case SW_COURSE:
        swooper_course(slot);
        break;
    case SW_WAIT:
        if (o->substate == 0) {
            w->count = WAIT_FRAMES;
            o->substate++;
            break;
        }
        (void)face_and_animate(slot, LIST_FLY);
        if (--w->count != 0)
            break;
        o->state = SW_CHOOSE;
        break;
    case SW_GONE:
        if (face_and_animate(slot, LIST_GONE) != FRAME_LIST_ENDED)
            break;
        o->kind = GONE_KIND;
        o->state = 0;
        break;
    default:
        stop_unhandled("stage9_kind_3d", "state", o->state, SW_GONE);
        break;
    }
}
