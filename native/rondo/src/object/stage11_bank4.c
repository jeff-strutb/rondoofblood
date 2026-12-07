/*
 * stage11_bank4.c: stage 11's leaper (kind $26: it starts at a random edge of the screen, swings on a cosine and leaps at the player)
 * and thrower (kind $28: it sends out the flyers and leapers, the passing object and the thrown objects of its start argument). The
 * objects' overlay at sector 1179 maps the stage's bank four at $8000 and runs these routines there (RunLeaperInBank4_117A at $ABF8,
 * RunThrowerInBank4_117A at $AC0A: the stage's bank four code is tag 1173); natively the mapping is not wanted. Written from the
 * reference's typed C (object/stage0b_objects_c.c).
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "data/stage11_more_tables.h"
#include "math/math.h"
#include "object/stage11.h"
#include "object/stage11_more.h"
#include "player/player.h"

#define SPECIAL_SLOT 0x54u              /* the object in slot $54: while its frame is 4 the thrower waits */
#define SPECIAL_FRAME 0x04u
#define HIT_DEAD 0x80u

/* A state or start argument the routine has no handler for stops the run with a message. */
static void stop_unhandled(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u has no handler (the table has entries up to %u)\n", routine, what, value, limit);
    exit(1);
}

/* ---- kind $26: the leaper ---- */

typedef OBJECT_OWN_VIEW {
    uint8_t angle;                      /* place 0 (work_d): the angle of its swing (its first random byte) */
} Stage11Leaper;
OBJECT_OWN_FITS(Stage11Leaper);

enum LeaperState { LEAPER_START, LEAPER_SWING, LEAPER_FALL, LEAPER_KNOCKED };

#define SWING_SPEED 0x0040u
#define LEAP_NEAR 0x60u                 /* it leaps only with the player nearer than this along X... */
#define LEAP_CHANCE 0x02u               /* ...and a random byte below this */
#define FALL_PULL 0x0020
#define KNOCK_VY (-0x0102)
#define KNOCK_SPRITE_SET 0x03u

/*
 * @routine 1173:26A KnockedUpWhenHitB
 * WHAT IT DOES: In a state below 3, with bit 7 of its hit status set, it stops its hit box and its animation, takes sprite set 3,
 * frame 0 and a Y speed of -$0102 and enters state 3.
 * WAITS: no.
 */
static void knocked_up_when_hit(Object *o)
{
    if ((o->hit_status & HIT_DEAD) == 0 || o->state >= LEAPER_KNOCKED)
        return;
    o->hitbox_on = 0;
    o->anim_step = 0;
    o->anim_timer = 0;
    o->sprite_set = KNOCK_SPRITE_SET;
    o->frame = 0;
    o->vy = KNOCK_VY;
    o->state = LEAPER_KNOCKED;
}

/*
 * @routine 1173:299 StartAtRandomSpeedAndHeight
 * WHAT IT DOES: State 0. Its record (the stage's), a random byte as its swing's angle, its X speed and X place from one of the two rows
 * of the table at $92D4 by one random bit, its Y low byte from the four at $92DC by two more, and its facing from the player's side.
 * WAITS: no.
 */
static void start_at_random_speed_and_height(unsigned slot, Object *o)
{
    Stage11LeaperStart start;

    (void)object_load_record(slot);
    OBJECT_OWN(Stage11Leaper, o)->angle = next_random(&g.random);
    start = stage11_leaper_start(OBJECT_OWN(Stage11Leaper, o)->angle);
    o->vx = start.vx;
    object_set_px_x(o, start.x);
    /* B: the stream gave its Y screen (kept); only the place within it is set; its fraction is the stream's 0. */
    object_set_px_y_in_screen(o, stage11_leaper_y(next_random(&g.random)));
    o->facing_left = object_left_of_player(slot);
}

/*
 * @routine 1173:2E0 SwingOnCosineThenLeapAtPlayer
 * WHAT IT DOES: State 1. It steps the list at $9346; its Y speed is $0040 scaled by the cosine of its angle and it moves along Y, the
 * angle turns on by 1 and it moves along X. With the player nearer than $60 along X and a random byte below 2 it takes one of the
 * eight leaps of the table at $934F (X speed word, Y speed word) by three random bits, its X speed turned round when it faces left, and
 * enters state 2.
 * WAITS: no.
 */
static void swing_on_cosine_then_leap(unsigned slot, Object *o)
{
    Stage11Leaper *l = OBJECT_OWN(Stage11Leaper, o);

    (void)object_play_list(slot, stage11_leaper_list());
    o->vy = scale_by_cosine(l->angle, SWING_SPEED);
    object_apply_velocity_y(slot);
    l->angle++;
    object_apply_velocity_x(slot);
    if (object_distance_x(slot).distance >= LEAP_NEAR)
        return;
    if (next_random(&g.random) >= LEAP_CHANCE)
        return;
    {
        Stage11Speed leap = stage11_leaper_leap(next_random(&g.random) & 7u);

        o->vx = leap.vx;
        o->vy = leap.vy;
    }
    if (o->facing_left != 0)
        object_negate_velocity_x(slot);
    o->state++;
}

/*
 * @routine 1173:36F FallAnimated1171
 * @routine 117C:3D8 LandOnRowThenDebris117C (the overlay's, which the bank four's code calls: stage11_land_on_row_then_debris)
 * WHAT IT DOES: State 2. It steps the list at $9346; on the row $D0 to $DF it plays sound $23 and bursts into debris; its Y speed gains
 * $0020 and it moves.
 * WAITS: no.
 */
static void fall_animated(unsigned slot, Object *o)
{
    (void)object_play_list(slot, stage11_leaper_list());
    stage11_land_on_row_then_debris(slot);
    o->vy = (int16_t)(o->vy + FALL_PULL);
    object_apply_velocity(slot);
}

/*
 * @routine 117A:3F8 RunLeaperInBank4_117A
 * @routine 1173:24D RunLeaperByState1171 (the table at $9262: states 0 to 3)
 * WHAT IT DOES: Kind $26. Checks its hit (KnockedUpWhenHitB), then runs the routine of its state: 0 starts at a random speed and height,
 * 1 swings on a cosine then leaps at the player, 2 falls animated, 3 flashes, falls and is removed (the overlay's FlashFallAnimateThenRemove,
 * which the bank four's table points to at $BE09).
 * WAITS: no.
 */
void stage11_kind_26(unsigned slot)
{
    Object *o = &g.objects[slot];

    knocked_up_when_hit(o);
    switch (o->state) {
    case LEAPER_START: start_at_random_speed_and_height(slot, o); break;
    case LEAPER_SWING: swing_on_cosine_then_leap(slot, o); break;
    case LEAPER_FALL: fall_animated(slot, o); break;
    case LEAPER_KNOCKED: stage11_flash_fall_then_remove(slot); break;
    default:
        /* RunLeaperByState1171's table at $9262 on the disc (sector $1171 maps at $8000): four words ($9299 $92E0 $936F $BE09), then code */
        stop_unhandled("stage11_kind_26", "state", o->state, LEAPER_KNOCKED);
    }
}

/* ---- kind $28: the thrower ---- */

typedef OBJECT_OWN_VIEW {
    uint16_t wait;                      /* places 0 and 1 (work_d, work_e): frames until its next act (counted down) */
    uint8_t pieces;                     /* place 2 (work_f): the pieces it has started, whose kind the table at $9204 picks by its low bits */
} Stage11Thrower;
OBJECT_OWN_FITS(Stage11Thrower);

#define PLAYER_LOW_Y 0x70u              /* the player's Y low byte from which the thrower throws */
#define PIECE_FIRST_SLOT 0x28u
#define PIECE_END_SLOT 0x30u
#define PIECE_WAIT 0x00A0u
#define PASSER_KIND 0x2Au
#define PASSER_WAIT 0x00C0u
#define PASSER_ARG 0x04u                /* its start argument that sends the passer whatever the player's height */
#define THROWN_KIND 0x38u
#define THROWN_FIRST_SLOT 0x30u
#define THROWN_END_SLOT 0x40u
#define THROWN_ARG_BASE 0x02u
#define THROWN_RANDOM 0x7Fu
#define PIECES_AT_START 2u

/*
 * @routine 1173:1D6 StartPieceInSlotsFrom28
 * WHAT IT DOES: With the player's Y low byte below $70: its piece count goes on and in the first free slot of $28 to $2F it starts a
 * piece at its place, of the kind the table at $9204 gives by the count's low three bits (nothing happens when the eight slots are
 * taken, and then its wait stays as it is). Then (and with the player low) its wait is $A0.
 * WAITS: no.
 */
static void start_piece_in_slots_from_28(unsigned slot, Object *o)
{
    Stage11Thrower *t = OBJECT_OWN(Stage11Thrower, o);

    if (object_px_y_in_screen(&g.objects[PLAYER_SLOT]) < PLAYER_LOW_Y) {
        int piece;

        t->pieces++;
        piece = object_find_free(PIECE_FIRST_SLOT, PIECE_END_SLOT);
        if (piece < 0)
            return;
        object_start_at_place(stage11_thrower_piece(t->pieces), slot, (unsigned)piece);
    }
    t->wait = PIECE_WAIT;
}

/*
 * @routine 1173:20C SpawnType2AThenRestartTimer
 * WHAT IT DOES: With its start argument 4, or the player's Y low byte $70 or more, it starts a kind $2A at its place in a free slot from
 * $30 (and with none free it does nothing more). Then, and when neither held, its wait is $C0.
 * WAITS: no.
 */
static void spawn_passer_then_restart(unsigned slot, Object *o)
{
    if (o->start_arg == PASSER_ARG || object_px_y_in_screen(&g.objects[PLAYER_SLOT]) >= PLAYER_LOW_Y) {
        int passer = object_find_free(THROWN_FIRST_SLOT, THROWN_END_SLOT);

        if (passer < 0)
            return;
        object_start_at_place(PASSER_KIND, slot, (unsigned)passer);
    }
    OBJECT_OWN(Stage11Thrower, o)->wait = PASSER_WAIT;
}

/*
 * @routine 1173:22A ThrowByArg1171
 * WHAT IT DOES: With a slot from $30 free, it starts a kind $38 at its place with its start argument less 2 as the new object's, and its
 * wait is a random 0 to $7F plus the byte of the table at $924B for that value. Nothing happens when no slot is free.
 * WAITS: no.
 */
static void throw_by_arg(unsigned slot, Object *o)
{
    int thrown = object_find_free(THROWN_FIRST_SLOT, THROWN_END_SLOT);
    uint8_t which;

    if (thrown < 0)
        return;
    object_start_at_place(THROWN_KIND, slot, (unsigned)thrown);
    which = (uint8_t)(o->start_arg - THROWN_ARG_BASE);
    g.objects[thrown].start_arg = which;
    OBJECT_OWN(Stage11Thrower, o)->wait =
        (uint8_t)((next_random(&g.random) & THROWN_RANDOM) + stage11_thrower_wait(which));
}

/*
 * @routine 1173:199 WaitThenThrowByArg1171 (the table at $91CC: start arguments 0 to 4)
 * WHAT IT DOES: Nothing while the object in slot $54 shows frame 4. It counts its wait (16 bits) down to 0; at 0 it runs the routine of its
 * start argument: 0 starts a piece, 1 and 4 the passer, 2 and 3 a throw.
 * WAITS: no.
 */
static void wait_then_throw_by_arg(unsigned slot, Object *o)
{
    Stage11Thrower *t = OBJECT_OWN(Stage11Thrower, o);

    if (g.objects[SPECIAL_SLOT].frame == SPECIAL_FRAME)
        return;
    if (t->wait != 0) {
        t->wait--;
        return;
    }
    switch (o->start_arg) {
    case 0: start_piece_in_slots_from_28(slot, o); break;
    case 1: case 4: spawn_passer_then_restart(slot, o); break;
    case 2: case 3: throw_by_arg(slot, o); break;
    default:
        /* WaitThenThrowByArg1171's table at $91CC on the disc (sector $1171 maps at $8000): five words ($91D6 $920C $922A $922A $920C),
           then code */
        stop_unhandled("stage11_kind_28", "start argument", o->start_arg, 4);
    }
}

/*
 * @routine 117A:40A RunThrowerInBank4_117A
 * @routine 1173:110 RunThrowerByState1171
 * @routine 1173:12C LoadObjectRecordFromTable
 * WHAT IT DOES: Kind $28. State 0: its record (the stage's) and, with start argument 0, two pieces started (StartPieceInSlotsFrom28 twice).
 * After that WaitThenThrowByArg1171.
 * WAITS: no.
 */
void stage11_kind_28(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state != 0) {
        wait_then_throw_by_arg(slot, o);
        return;
    }
    (void)object_load_record(slot);
    if (o->start_arg != 0)
        return;
    for (unsigned piece = 0; piece < PIECES_AT_START; piece++)
        start_piece_in_slots_from_28(slot, o);
}
