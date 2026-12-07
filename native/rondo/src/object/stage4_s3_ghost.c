/*
 * stage4_s3_ghost.c: stage 4's ghost (kind $2D; the record's src/rondo/object/stage04_objects_f.c and _g.c, 07DE:2C4 to 07DE:70E):
 * a ghost that appears at the screen's edge, sways up, drifts and leaps, and falls pale into a ghoul that walks, throws bones (kind
 * $2F), leaps and bounces, and is struck down to rise and sink away. Its states: 0 set up, 1 sway and rise, 2 drift, 3 fall pale and
 * land, 4 rest, 5 walk, 6 throw, 7 leap, 8 die rising, 9 sink.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage4_s3_tables.h"
#include "math/math.h"
#include "object/stage4_s3.h"

#define SLOT_THROWN_FIRST 0x30u         /* the free slots a thrown bone takes: $30 to $3F */
#define SLOT_THROWN_END 0x40u
#define KIND_BONE 0x2Fu
#define SPRITE_SET_DYING 3u
#define STATE_FALL 3u
#define STATE_REST 4u
#define STATE_WALK 5u
#define STATE_THROW 6u
#define STATE_LEAP 7u
#define STATE_DIE_RISING 8u
#define STATE_SINK 9u
#define PROBE_HEIGHT_LAND 8u            /* the probe height for the ghost falling and for the ground check */
#define PROBE_HEIGHT_LEAP 0x0Au         /* and for the ghoul leaping */
#define PROBE_REQUEST_GROUND 0x2Bu      /* floor, wall, and both pushes */
#define ATTR_GHOST 0x8Fu                /* the ghost's attribute at the start */
#define ATTR_SINKING 0x8Bu
#define ATTR_FALL_BASE 0x8Cu            /* the attribute while it falls pale, by its fall count's high digit */
#define FRAME_FALLING 0x79u
#define FRAME_LEAP 0x74u
#define Y_DEBRIS_NIBBLE 0xD0u           /* where, on the screen, its fall bursts into debris: Y $D0 to $DF */
#define SOUND_DEBRIS 0x23u
#define SOUND_LEAP 0x8Fu
#define GHOST_RISE_LIMIT 0xE0u          /* it has risen far enough above this Y */
#define GHOST_NEAR 0x38u                /* it leaps once it is this far from the player (pixels) */
#define GHOUL_REST_WAIT 0x20u
#define GHOUL_WALK_WAIT 0x40u
#define EDGE_OFF_LEFT 0x40u             /* beyond these X it is cleared; between, it stays */
#define EDGE_OFF_RIGHT 0xC0u
#define SWAY_SCALE 0x00A0u              /* the sway's scale (X) and the drift's two */
#define DRIFT_SCALE_Y 0x0080u
#define DRIFT_SCALE_X 0x00A0u
#define PLAYER_SLOT 0u

/* The ghost's own state (kind $2D). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t ghoul_wait;                 /* frames the ghoul rests or walks */
    uint16_t walk_life;                 /* states 1 and 2: the drift's count, an 8-bit one (a random table value at the start, counted
                                           down in 8 bits, high byte 0); from the leap on (states 3 to 7): the count of the walk, 16 bits,
                                           counted down in state 5 */
    uint8_t pale_count;                 /* the fall's count, from $40: its high digit picks the palette */
    uint8_t bob;                        /* the angle whose sine moves it up and down */
    uint8_t sway;                       /* the angle whose cosine moves it sideways */
    uint8_t ghoul_bounces;              /* the bounces of its leap taken, 0 to 2 */
} Ghost;
OBJECT_OWN_FITS(Ghost);
#define GHOST_BOB(o) (OBJECT_OWN(Ghost, o)->bob)
#define GHOST_SWAY(o) (OBJECT_OWN(Ghost, o)->sway)
#define PALE_COUNT(o) (OBJECT_OWN(Ghost, o)->pale_count)
#define GHOUL_WAIT(o) (OBJECT_OWN(Ghost, o)->ghoul_wait)
#define GHOUL_BOUNCES(o) (OBJECT_OWN(Ghost, o)->ghoul_bounces)
static inline uint16_t object_walk_life(const Object *o) { return OBJECT_OWN(const Ghost, o)->walk_life; }
static inline void object_set_walk_life(Object *o, uint16_t life) { OBJECT_OWN(Ghost, o)->walk_life = life; }

/*
 * @routine 07DE:4C0 PictureByRise07DE
 * WHAT IT DOES: Frame $79 while falling; while rising, steps the list at $CCD6.
 * WAITS: no.
 */
static void picture_by_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->vy >= 0) {
        o->frame = FRAME_FALLING;
        return;
    }
    (void)object_play_list(slot, stage4_s3_list(S4S3_LIST_PICTURE_BY_RISE));
}

/*
 * @routine 07DE:4E7 DebrisWithSound07DE
 * WHAT IT DOES: Sound $23 on the first screen and a debris burst with count 0.
 * WAITS: no.
 */
static void debris_with_sound(unsigned slot)
{
    object_sound_if_on_first_screen(SOUND_DEBRIS, slot);
    start_debris_burst(slot, 0);
}

/*
 * @routine 07DE:342 SetUpGhost07DE
 * @routine 07DE:37A RandomPlaceByScroll07DE
 * @routine 07DE:3A8 ShiftByScrollDirection07DE
 * WHAT IT DOES: Loads the record with attribute $8F, a random place (a random X and Y from the tables, shifted toward the screen
 * edge the camera moves to), a random bob phase and life, facing the player, rising at -0.75.
 * WAITS: no.
 */
static void set_up_ghost(unsigned slot)
{
    Object *o = &g.objects[slot];
    int8_t speed;

    (void)object_load_record(slot);
    o->sprite_attr = ATTR_GHOST;
    object_set_px_x(o, stage4_s3_ghost_place_x(next_random(&g.random) & 0x07u));
    speed = g.speed_x[0];
    if (speed != 0)
        object_set_px_x(o, (uint16_t)(object_px_x(o) + stage4_s3_scroll_shift(speed < 0)));
    object_set_px_y(o, stage4_s3_ghost_place_y(next_random(&g.random) & 0x03u));
    GHOST_SWAY(o) = next_random(&g.random);
    object_set_walk_life(o, stage4_s3_ghost_lives(next_random(&g.random) & 0x03u));   /* whole: state 0 of an emptied slot, the high byte is 0 */
    o->facing_left = object_left_of_player(slot);
    o->vy = (int16_t)0xFF40;
}

/*
 * @routine 07DE:3CB SwayAndRise07DE
 * WHAT IT DOES: Sways sideways on the cosine of GHOST_SWAY and rises; above Y $E0 on the first screen goes on.
 * WAITS: no.
 */
static void sway_and_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->vx = scale_by_cosine(GHOST_SWAY(o), SWAY_SCALE);
    object_apply_velocity_x(slot);
    GHOST_SWAY(o)++;
    object_apply_velocity(slot);
    if (object_px_y(o) >= 0x100 || object_px_y_in_screen(o) >= GHOST_RISE_LIMIT)
        return;
    o->state++;
}

/*
 * @routine 07DE:3FC GhostDrift07DE
 * WHAT IT DOES: Steps the list at $CC89, wandering on a sine and cosine and counting its life. While the life lasts, once $38 or
 * more from the player, leaps with a random speed, sound $8F, and goes on.
 * WAITS: no.
 */
static void ghost_drift(unsigned slot)
{
    Object *o = &g.objects[slot];
    unsigned pick;

    (void)object_play_list(slot, stage4_s3_list(S4S3_LIST_GHOST_DRIFT));
    o->vy = scale_by_sine(GHOST_BOB(o), DRIFT_SCALE_Y);
    object_apply_velocity_y(slot);
    o->vx = scale_by_cosine(GHOST_SWAY(o), DRIFT_SCALE_X);
    object_apply_velocity_x(slot);
    GHOST_BOB(o)++;
    GHOST_SWAY(o)++;
    object_set_walk_life(o, (uint8_t)(object_walk_life(o) - 1u));    /* an 8-bit count: from 0 it wraps to $FF with the high byte still 0 */
    if (object_walk_life(o) == 0)
        return;
    if (object_distance_x(slot).distance < GHOST_NEAR)
        return;
    o->vy = (int16_t)0xF680;
    PALE_COUNT(o) = 0x40;
    pick = (next_random(&g.random) >> 1) & 0x07u;     /* the original masked the number to 0, 2 ... 14, a word offset */
    object_set_walk_life(o, stage4_s3_ghost_leap(pick));
    object_sound_if_on_first_screen(SOUND_LEAP, slot);
    o->state++;
}

/*
 * @routine 07DE:492 FallPaleAndLand07DE
 * WHAT IT DOES: While PALE_COUNT counts down, a palette from $8C by it. At Y $D0-$DF bursts debris. Lands (height 8) to the next state;
 * then shows frame $79 or steps the rising picture.
 * WAITS: no.
 */
static void fall_pale_and_land(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (PALE_COUNT(o) != 0) {
        o->sprite_attr = (uint8_t)((PALE_COUNT(o) >> 4) + ATTR_FALL_BASE);
        PALE_COUNT(o)--;
    }
    if ((object_px_y_in_screen(o) & 0xF0u) == Y_DEBRIS_NIBBLE)
        debris_with_sound(slot);
    if (object_stop_on_landing(slot, PROBE_HEIGHT_LAND, true, false) & PROBE_FLOOR) {
        o->substate = 0;
        o->state++;
    }
    picture_by_rise(slot);
}

/*
 * @routine 07DE:555 RestOffEdge07DE
 * WHAT IT DOES: Without ground below (the probe), stops and goes to state 3.
 * WAITS: no.
 */
static void rest_off_edge(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (object_probe_terrain(PROBE_REQUEST_GROUND, slot, PROBE_HEIGHT_LAND, PROBE_LOOK_PLAIN) & PROBE_FLOOR)
        return;
    o->vx = 0;
    o->vy = 0;
    o->state = STATE_FALL;
}

/*
 * @routine 07DE:4F0 RestThenRise07DE
 * WHAT IT DOES: Substate 0: stops with a wait of $20 and clears the object far off the screen. Then steps the ghoul's walk list and,
 * the wait over, faces the player and goes on; checks the ground.
 * WAITS: no.
 */
static void rest_then_rise(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        o->anim_step = 0;
        o->anim_timer = 0;
        o->vx = 0;
        GHOUL_WAIT(o) = GHOUL_REST_WAIT;
        o->substate++;
        if (object_px_x(o) < 0x100)
            return;
        if (object_px_x_signed(o) < 0) {
            if (object_px_x_in_screen(o) >= EDGE_OFF_RIGHT)
                return;
        } else if (object_px_x_in_screen(o) < EDGE_OFF_LEFT) {
            return;
        }
        object_clear(slot);
        return;
    }
    (void)object_play_list(slot, stage4_s3_list(S4S3_LIST_GHOUL_WALK));
    if (--GHOUL_WAIT(o) == 0) {
        o->facing_left = object_left_of_player(slot);
        GHOUL_WAIT(o) = GHOUL_WALK_WAIT;
        o->state++;
        o->substate = 0;
    }
    rest_off_edge(slot);
}

/* @routine 07DE:5F2 WalkSpeedByFacing07DE: the X speed the table gives for the facing. */
static void walk_speed_by_facing(Object *o)
{
    o->vx = (int16_t)stage4_s3_leap_walk_speed(o->facing_left);
}

/*
 * @routine 07DE:59F ChooseGhoulAttack07DE
 * WHAT IT DOES: Faces the player, stops, and by a random table goes to state 6, to state 4, or leaps (state 7), walking on.
 * WAITS: no.
 */
static void choose_ghoul_attack(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint8_t choice;

    o->facing_left = object_left_of_player(slot);
    o->vx = 0;
    choice = stage4_s3_attack_choice(next_random(&g.random) >> 4);
    if (choice == 0) {
        o->state = STATE_THROW;
        return;
    }
    if (choice == 1) {
        o->state = STATE_REST;
        o->substate = 0;
        return;
    }
    o->vy = (int16_t)0xFE00;
    o->hitbox_half_w = 0x16;
    o->hitbox_half_h = 0x08;
    o->frame = FRAME_LEAP;
    GHOUL_BOUNCES(o) = 0;
    o->state = STATE_LEAP;
    o->substate = 0;
    walk_speed_by_facing(o);
}

/*
 * @routine 07DE:574 WalkThenChoose07DE
 * WHAT IT DOES: Steps the walk list and walks the way it faces while GHOUL_WAIT counts; at zero chooses what to do.
 * WAITS: no.
 */
static void walk_then_choose(unsigned slot)
{
    Object *o = &g.objects[slot];

    (void)object_play_list(slot, stage4_s3_list(S4S3_LIST_GHOUL_WALK));
    if (--GHOUL_WAIT(o) == 0) {
        choose_ghoul_attack(slot);
        return;
    }
    o->vx = (int16_t)stage4_s3_walk_speed(o->facing_left);
    object_apply_velocity_x(slot);
    rest_off_edge(slot);
}

/*
 * @routine 07DE:618 ThrowAtListEnd07DE
 * WHAT IT DOES: Steps the throw list; at its end starts a kind $2F object facing the same way and goes to state 4. Then the ground
 * check.
 * WAITS: no.
 */
static void throw_at_list_end(unsigned slot)
{
    Object *o = &g.objects[slot];
    int to;

    if (object_play_list(slot, stage4_s3_list(S4S3_LIST_THROW)) != FRAME_LIST_ENDED) {
        rest_off_edge(slot);
        return;
    }
    to = object_find_free(SLOT_THROWN_FIRST, SLOT_THROWN_END);
    if (to >= 0) {
        object_start_at_place(KIND_BONE, slot, (unsigned)to);
        g.objects[to].facing_left = o->facing_left;
    }
    o->state = STATE_REST;
    o->substate = 0;
    rest_off_edge(slot);
}

/*
 * @routine 07DE:680 SlowAndLandAfterLeap07DE
 * WHAT IT DOES: Slows the X speed and moves with the ground. Stopped, hit a wall or fallen off: hops up in state 3 or rests.
 * WAITS: no.
 */
static void slow_and_land_after_leap(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t step = stage4_s3_leap_slow(o->facing_left);
    unsigned hits;

    o->vx = (int16_t)(o->vx + step);
    if (o->vx != 0) {
        hits = object_move_and_land(slot, PROBE_HEIGHT_LEAP);
        if ((hits & PROBE_WALL) == 0) {
            if (hits & PROBE_FLOOR)
                return;
            o->vx = 0;
            o->vy = 0;
            o->state = STATE_FALL;
            o->substate = 0;
            return;
        }
    }
    o->anim_step = 0;
    o->anim_timer = 0;
    o->vx = 0;
    o->vy = (int16_t)0xFD00;
    o->hitbox_half_w = 0x0C;
    o->hitbox_half_h = 0x10;
    o->state = STATE_FALL;
}

/*
 * @routine 07DE:64D LeapAndBounce07DE
 * WHAT IT DOES: Substate 0: on landing takes the walking speed and bounces up to twice by the table; then substate 1 slows and lands.
 * WAITS: no.
 */
static void leap_and_bounce(unsigned slot)
{
    Object *o = &g.objects[slot];
    uint16_t bounce;

    if (o->substate != 0) {
        slow_and_land_after_leap(slot);
        return;
    }
    if ((object_stop_on_landing(slot, PROBE_HEIGHT_LEAP, true, false) & PROBE_FLOOR) == 0)
        return;
    walk_speed_by_facing(o);
    if (GHOUL_BOUNCES(o) >= 2) {
        o->substate++;
        return;
    }
    bounce = stage4_s3_bounce(GHOUL_BOUNCES(o));
    o->vy = (int16_t)bounce;
    GHOUL_BOUNCES(o)++;
}

/*
 * @routine 07DE:6E6 DieRisingThenFall07DE
 * WHAT IT DOES: Substate 0 starts a rise of -4; later bursts at Y $D0-$DF, falls, and shows the falling picture.
 * WAITS: no.
 */
static void die_rising_then_fall(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->substate == 0) {
        o->vy = (int16_t)0xFC00;
        o->substate++;
        return;
    }
    if ((object_px_y_in_screen(o) & 0xF0u) == Y_DEBRIS_NIBBLE)
        debris_with_sound(slot);
    object_apply_gravity_unlimited(slot);
    object_apply_velocity(slot);
    picture_by_rise(slot);
}

/*
 * @routine 07DE:70E SinkPaleAndClear07DE
 * WHAT IT DOES: Palette $8B, moves down the Y speed and clears the object when the list at $CF27 ends.
 * WAITS: no.
 */
void stage4_sink_pale_and_clear(unsigned slot)
{
    Object *o = &g.objects[slot];

    o->sprite_attr = ATTR_SINKING;
    object_apply_velocity_y(slot);
    if (object_play_list(slot, stage4_s3_list(S4S3_LIST_SINK_PALE)) == FRAME_LIST_ENDED)
        object_clear(slot);
}

/*
 * @routine 07DE:2F0 CountRiseTime07DE
 * WHAT IT DOES: In state 5 counts the walk's life, the 16-bit count (object_walk_life), out and goes to
 * state 8.
 * WAITS: no.
 */
static void count_rise_time(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != STATE_WALK)
        return;
    object_set_walk_life(o, (uint16_t)(object_walk_life(o) - 1u));
    if (object_walk_life(o) != 0)
        return;
    o->state = STATE_DIE_RISING;
}

/*
 * @routine 07DE:313 DieWhenHit07DE
 * WHAT IT DOES: A hit under state 9 turns it into sprite set 3 rising slowly, without a hit box, in state 9.
 * WAITS: no.
 */
static void die_when_hit(unsigned slot)
{
    Object *o = &g.objects[slot];

    if ((o->hit_status & 0x80u) == 0)
        return;
    if (o->state >= STATE_SINK)
        return;
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->sprite_set = SPRITE_SET_DYING;
    o->frame = 0;
    o->vy = (int16_t)0xFEFE;
    o->state = STATE_SINK;
}

/*
 * @routine 07DE:2C4 AscendHitThenByState07DE
 * WHAT IT DOES: Counts the rise down, takes a hit and goes to the state's handler (the table at $CADC).
 * WAITS: no.
 */
void stage4_kind_2d(unsigned slot)
{
    count_rise_time(slot);
    die_when_hit(slot);
    switch (g.objects[slot].state) {
    case 0: set_up_ghost(slot); break;
    case 1: sway_and_rise(slot); break;
    case 2: ghost_drift(slot); break;
    case STATE_FALL: fall_pale_and_land(slot); break;
    case STATE_REST: rest_then_rise(slot); break;
    case STATE_WALK: walk_then_choose(slot); break;
    case STATE_THROW: throw_at_list_end(slot); break;
    case STATE_LEAP: leap_and_bounce(slot); break;
    case STATE_DIE_RISING: die_rising_then_fall(slot); break;
    case STATE_SINK: stage4_sink_pale_and_clear(slot); break;
    /* The original's table has 10 entries (0 to 9), each named by a case above; a state past them indexes code bytes there, so the
     * original has no handler for it. */
    default:
        fprintf(stderr, "rondo: stage4_kind_2d: state %u is past its table of 10 entries\n", (unsigned)(g.objects[slot].state));
        exit(1);
    }
}
