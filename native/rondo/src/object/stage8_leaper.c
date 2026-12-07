/*
 * stage8_leaper.c: stage 8's leaper (kind $21, the record's stage08_more_c.c, stage08_calls_c.c and enemies_stage08_temp.c, sector
 * 0D5B): it rises into play or waits, faces the player and leaps by his distance and by chance, lands and leaps again; one with a
 * start argument that falls low becomes a piece.
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage8_tables.h"
#include "math/math.h"
#include "object/object_own.h"
#include "object/stage8.h"
#include "player/player.h"

/* Its own state. */
typedef OBJECT_OWN_VIEW {
    uint8_t leap;                       /* the leap it takes next, 0 to 4 */
    uint8_t wait;                       /* its frames of waiting */
} Leaper;
OBJECT_OWN_FITS(Leaper);

static Leaper *leaper(Object *o) { return OBJECT_OWN(Leaper, o); }

#define WAIT_FRAMES 0x18
#define RISER_ARG 1                     /* the start argument of one that rises into play */
#define RISER_TOO_NEAR 0x20
#define NEVER_COUNTS_ARG 0xFF
#define HELD_SLOT 0x54                  /* while the object here shows frame 4 the leaper does not wait */
#define HELD_FRAME 4
#define LOW_Y 0xBC                      /* the Y pixel's low byte from which one with a start argument becomes a piece */
#define KIND_PIECE 0x9C
#define LAND_HEIGHT 4
#define RISE_FRAME 5
#define RISE_PULL 0x14                  /* what comes off its Y speed each frame it rises */
#define HITS_THAT_LEAP_HIGH 5           /* hit, but under this, it takes leap 2 */

enum { STATE_START, STATE_WAIT, STATE_FACE, STATE_CHOOSE, STATE_LEAP, STATE_AIR, STATE_RISE };
enum { CHOICE_A, CHOICE_B, CHOICE_FAR };

/*
 * @routine 0D5B:12B StartFacingPlayerThenCheck
 * WHAT IT DOES: Loads its record, faces the player and waits $18; one with start argument 1 goes if the player is under $20 pixels
 * away, and otherwise rises.
 */
static void start(unsigned slot, Object *o)
{
    (void)object_load_record(slot);
    o->facing_left = object_left_of_player(slot);
    leaper(o)->wait = WAIT_FRAMES;
    if (o->start_arg != RISER_ARG)
        return;
    if (object_distance_x(slot).distance < RISER_TOO_NEAR) {
        object_clear(slot);
        return;
    }
    o->state = STATE_RISE;
}

/*
 * @routine 0D5B:152 AnimateThenCountToState3
 * WHAT IT DOES: Unless the object in slot $54 shows frame 4, plays its list; then, unless its start argument is $FF or it is off
 * its first screen across, counts its wait down and at 0 goes to choose a leap.
 */
static void wait_state(unsigned slot, Object *o)
{
    if (g.objects[HELD_SLOT].frame == HELD_FRAME)
        return;
    (void)object_play_list(slot, stage8_leaper_list());
    if (o->start_arg == NEVER_COUNTS_ARG || object_x_screen(o) != 0)
        return;
    if (--leaper(o)->wait == 0)
        o->state = STATE_CHOOSE;
}

/*
 * @routine 0D5B:1CE PickPhaseAtRandomA
 * @routine 0D5B:1E3 PickPhaseAtRandomB
 * WHAT IT DOES: Picks its leap from a random number's low three bits. A: 0 and 1 leap 3, 2 leap 2, 3 leap 1, else leap 0. B: 0 leap
 * 3, 1 leap 2, 2 leap 0, else leap 1 when it faces the way the player does and leap 0 when not.
 */
static uint8_t pick_leap(const Object *o, unsigned choice)
{
    uint8_t bits = next_random(&g.random) & 7u;

    if (choice == CHOICE_A) {
        if (bits < 2)
            return 3;
        if (bits == 2)
            return 2;
        return bits == 3 ? 1 : 0;
    }
    if (bits == 0)
        return 3;
    if (bits == 1)
        return 2;
    if (bits == 2)
        return 0;
    return o->facing_left == g.objects[PLAYER_SLOT].facing_left ? 1 : 0;
}

/*
 * @routine 0D5B:180 FacePlayerThenActByDistance0D5B
 * @routine 0D5B:192 ActByDistanceToPlayer0D5B
 * @routine 0D5B:200 SetPhase2
 * @routine 0D5B:206 SetPhase3
 * @routine 0D5B:20C SetPhase4
 * WHAT IT DOES: Faces the player and chooses its leap: hit, but not hard, leap 2; else the choice its distance picks, the far one
 * leap 4; and goes on a state.
 */
static void face_and_choose(unsigned slot, Object *o)
{
    unsigned choice;

    o->facing_left = object_left_of_player(slot);
    if (o->hit_taken != 0 && o->hit_taken < HITS_THAT_LEAP_HIGH) {
        leaper(o)->leap = 2;
    } else {
        choice = stage8_leaper_choice(object_distance_x(slot).distance >> 4);
        leaper(o)->leap = choice == CHOICE_FAR ? 4 : pick_leap(o, choice);
    }
    o->state++;
}

/*
 * @routine 0D5B:212 SetSpeedFromPhaseTable
 * WHAT IT DOES: Takes its leap's speeds for the way it faces, and goes on a state.
 */
static void leap(Object *o)
{
    Stage8Speed speed = stage8_leaper_leap(o->facing_left, leaper(o)->leap);

    o->vx = speed.vx;
    o->vy = speed.vy;
    o->state++;
}

/*
 * @routine 0D5B:269 FallFrameThenLand0D5B
 * @routine 0D5B:27E EnterState3_0D5B
 * WHAT IT DOES: Shows its frame rising or falling, and moves; on landing it goes to choose its next leap.
 */
static void in_air(unsigned slot, Object *o)
{
    o->frame = stage8_leaper_frame(o->vy < 0);
    if (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR)
        o->state = STATE_CHOOSE;
}

/*
 * @routine 0D5B:286 Frame5FallOrLand0D5B
 * WHAT IT DOES: Shows frame 5 and moves; on landing it goes to choose its next leap; in the air $14 comes off its Y speed each frame.
 */
static void rise(unsigned slot, Object *o)
{
    o->frame = RISE_FRAME;
    if (object_stop_on_landing(slot, LAND_HEIGHT, true, false) & PROBE_FLOOR) {
        o->state = STATE_CHOOSE;
        return;
    }
    o->vy = (int16_t)(o->vy - RISE_PULL);
}

/*
 * @routine 0D5B:0F6 BecomeKind9CLowOrByState0D5B
 * WHAT IT DOES: Kind $21. One with a start argument whose Y pixel's low byte is $BC or more becomes a piece (kind $9C); else by
 * state: 0 starts, 1 waits, 2 and 3 face the player and choose a leap, 4 leaps, 5 is in the air, 6 rises.
 */
void stage8_kind_21(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->start_arg != 0 && (uint8_t)object_px_y(o) >= LOW_Y) {
        o->kind = KIND_PIECE;
        o->state = 0;
        return;
    }
    switch (o->state) {
    case STATE_START: start(slot, o); break;
    case STATE_WAIT: wait_state(slot, o); break;
    case STATE_FACE: case STATE_CHOOSE: face_and_choose(slot, o); break;
    case STATE_LEAP: leap(o); break;
    case STATE_AIR: in_air(slot, o); break;
    case STATE_RISE: rise(slot, o); break;
    default: stage8_stop("kind $21 (StepByState)", "state", o->state, STATE_RISE + 1u); break;
    }
}
