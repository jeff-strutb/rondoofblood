/*
 * stage7_guards.c: zStage 7's guards and orbiters (the record's stage07_more_c.c and stage07_calls_c.c, sectors 0BFB and 0BFC):
 * the opening object's guard (kind $2D), the orbiter that circles slot $4C (kind $2E) and the spawner of kind $34 (kind $33).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/stage7_tables.h"
#include "math/math.h"
#include "object/stage7.h"
#include "player/player.h"

#define PIECE_FIRST_SLOT 0x30
#define PIECE_END_SLOT 0x40
#define SOUND_PIECE 0x18

/* ---- kind $2D: the opening object's guard ---- */

/* The guard's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t fall;                       /* the frames of its fall left */
} Guard;
OBJECT_OWN_FITS(Guard);

static Guard *guard(Object *o) { return OBJECT_OWN(Guard, o); }
#define GUARD_FIRST_FRAME 0x0E          /* the frame facing the player is this plus a sixteenth of the angle to him */
#define SOUND_GUARD_DOWN 0xB1
#define GUARD_FALL_FRAMES 0x40
#define KIND_GUARD_PIECE 0x9C

/*
 * @routine 0BFB:7D6 FrameByAngleUntilHit0BFB
 * WHAT IT DOES: Shows the frame facing the player; once beaten (hit status bit 7) sounds, stops, starts its fall of $40 frames and
 * goes on a state.
 */
static void face_player_until_beaten(Object *o)
{
    const Object *player = &g.objects[PLAYER_SLOT];
    uint8_t angle = angle_between(object_px_x(o), object_px_y(o), object_px_x(player), object_px_y(player));

    o->frame = (uint8_t)((angle >> 4) + GUARD_FIRST_FRAME);
    if (o->hit_status & 0x80u) {
        sound_play(SOUND_GUARD_DOWN);
        o->vy = 0;
        guard(o)->fall = GUARD_FALL_FRAMES;
        o->state++;
    }
}

/*
 * @routine 0BFC:004 FallDroppingPieces0BFC
 * WHAT IT DOES: Falls and counts its fall down, going at 0; at eight of the counts starts a piece (kind $9C) in a free slot from
 * $30 at its place, with a sound.
 */
static void fall_dropping_pieces(unsigned slot, Object *o)
{
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
    if (--guard(o)->fall == 0) {
        object_clear(slot);
        return;
    }
    for (unsigned index = 0; index < STAGE7_PIECE_COUNTS; index++) {
        int piece;

        if (guard(o)->fall != stage7_guard_piece_count(index))
            continue;
        piece = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);
        if (piece >= 0) {
            object_start_at_place(KIND_GUARD_PIECE, slot, (unsigned)piece);
            sound_play(SOUND_PIECE);
        }
        return;
    }
}

/*
 * @routine 0BFB:7BE AngleFrameByState0BFB
 * WHAT IT DOES: Kind $2D. State 0 loads the record; 1 faces the player until beaten; 2 falls dropping pieces.
 */
void stage7_kind_2d(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0: (void)object_load_record(slot); break;
    case 1: face_player_until_beaten(o); break;
    case 2: fall_dropping_pieces(slot, o); break;
    default: stage7_past_the_table("stage7_kind_2d", o->state, 3); break;   /* the table at $B7D0 has 3 entries */
    }
}

/* ---- kind $2E: the orbiter ---- */

/* The orbiting guard's own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* the angle it moves at, a step of 2 a frame */
    uint8_t pulse;                      /* the angle of the sine that swells its speed */
} OrbitGuard;
OBJECT_OWN_FITS(OrbitGuard);

static OrbitGuard *orbit_of(Object *o) { return OBJECT_OWN(OrbitGuard, o); }
#define ORBIT_CENTRE 0x4C               /* the slot it circles */
#define ORBIT_SWELL 0x2000              /* the sine's scale, and the speed it swells from */
#define ORBIT_BASE_SPEED 0x2400         /* the speed it swells from, 8.8 */
#define ORBIT_REACH_SPEED 0x3000        /* its hit box is on only while its speed (8.8) is this or more */
#define ORBIT_HITBOX 2
#define ORBIT_STEP 2
#define LOOP_FLAG_KEPT_OFF 0xFDu        /* loop flags without bit 1 */

/*
 * @routine 0BFC:061 OrbitSlot4C0BFC
 * WHAT IT DOES: Plays its list and circles slot $4C: takes its place, then moves at its angle (stepped by 2) at a speed of $24
 * plus a sine of its pulse scaled by $20; it can be hit only while that speed is $30 or more.
 */
static void orbit(unsigned slot, Object *o)
{
    uint16_t speed;

    (void)object_play_list(slot, stage7_list(STAGE7_LIST_ORBIT));
    object_copy_place(ORBIT_CENTRE, slot);
    speed = (uint16_t)scale_by_sine(orbit_of(o)->pulse, ORBIT_SWELL);
    orbit_of(o)->pulse++;
    speed = (uint16_t)(speed + ORBIT_BASE_SPEED);
    o->hitbox_on = speed >= ORBIT_REACH_SPEED ? ORBIT_HITBOX : 0;
    object_set_velocity_from_angle(o, orbit_of(o)->angle, speed);
    object_apply_velocity(slot);
    orbit_of(o)->angle = (uint8_t)(orbit_of(o)->angle + ORBIT_STEP);
}

/*
 * @routine 0BFC:0B5 FallFromRest0BFC
 * WHAT IT DOES: First stops, cannot be hit and is no longer kept on screen; then falls.
 */
static void fall_from_rest(unsigned slot, Object *o)
{
    if (o->substate == 0) {
        o->vy = 0;
        o->hitbox_on = 0;
        o->loop_flags &= LOOP_FLAG_KEPT_OFF;
        o->substate++;
        return;
    }
    object_apply_gravity_unlimited(slot);
    object_apply_velocity_y(slot);
}

/*
 * @routine 0BFC:039 OrbitByState0BFC
 * @routine 0BFC:051 StartAngleByArg0BFC
 * WHAT IT DOES: Kind $2E. State 0 loads the record and takes its starting angle by its start argument; 1 circles slot $4C; 2
 * falls.
 */
void stage7_kind_2e(unsigned slot)
{
    Object *o = &g.objects[slot];

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        orbit_of(o)->angle = stage7_orbit_start_angle(o->start_arg);
        break;
    case 1: orbit(slot, o); break;
    case 2: fall_from_rest(slot, o); break;
    default: stage7_past_the_table("stage7_kind_2e", o->state, 3); break;   /* the table at $B84B has 3 entries */
    }
}

/* ---- kind $33: the spawner of kind $34 ---- */

#define KIND_SPAWNED 0x34
#define SPAWN_HELD_SLOT 0x54            /* while this slot shows frame 4 it does not count */
#define SPAWN_HELD_FRAME 4
#define SPAWN_HELD_X 0x0300             /* nor while the scroll stands at exactly this X */

/* The spawner's own state. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* its frames to the next spawn */
} Spawner;
OBJECT_OWN_FITS(Spawner);

/*
 * @routine 0BFC:0D5 StartKind34OnTimer0BFC
 * WHAT IT DOES: Kind $33. In state 0 loads the record; then, unless slot $54 shows frame 4 or the scroll stands at exactly $300,
 * counts its wait down and at 0 starts kind $34 in a free slot from $30 and takes its wait again by its start argument.
 */
void stage7_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];
    Spawner *s = OBJECT_OWN(Spawner, o);
    int spawned;

    if (o->state == 0) {
        (void)object_load_record(slot);
        return;
    }
    if (g.objects[SPAWN_HELD_SLOT].frame == SPAWN_HELD_FRAME)
        return;
    if (scroll_level_x(0) == SPAWN_HELD_X)
        return;
    if (s->wait != 0) {
        s->wait--;
        return;
    }
    spawned = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);
    if (spawned < 0)
        return;
    object_start_at_place(KIND_SPAWNED, slot, (unsigned)spawned);
    s->wait = stage7_spawn_wait(o->start_arg);
}
