/*
 * stage16_shade.c: stage 16's kind $2B: the shade drawn over the
 * screen as the boss dies. It works the marked raster effects' table (g.raster_marks): the bands it marks (bit 7) follow the
 * deep wave in raster effect $1A, and their low seven bits are moved toward or away from the middle while the boss's health and its gauge
 * differ. The boss (object/stage16_boss.c) starts it from state 1 and moves it on from state 5.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "math/math.h"
#include "object/stage16.h"
#include "system/channels.h"

#define BOSS_SLOT 0x10
#define MARKS_FIRST 1u                  /* the first byte of the table is never read by the effects' step 0 */
#define MARKS 0x70u                     /* the bytes the shade marks and takes */
#define MARK_TRIES 0x10                 /* random tries before the search from the first */
#define SHADE_LAST 0x1Bu                /* the bands the shade moves: the first $1C */
#define SHADE_MIDDLE 0x0Eu
#define SHADE_RASTER 0x1A
#define DONE_SCRIPT 0x85
#define DONE_SCRIPT_SLOT 0x0B
#define HOLD_FRAMES 0x40

/* Kind $2B's own state: the frames of a hold. */
typedef OBJECT_OWN_VIEW {
    uint8_t hold;
} Stage16ShadeOwn;
OBJECT_OWN_FITS(Stage16ShadeOwn);

static uint8_t *mark(unsigned index)
{
    return &g.raster_marks[MARKS_FIRST + index];
}

static bool *marked(unsigned index)
{
    return &g.raster_marked[MARKS_FIRST + index];
}

/* An entry with bit 7 as `want`: sixteen random picks below $70 first, then the first from the start; -1 when there is none. */
static int pick(bool want)
{
    for (unsigned tries = MARK_TRIES; tries != 0; tries--) {
        unsigned index;

        do {
            /* a 7-bit draw redrawn while it is $70 or more (18DD:173 MarkInPool18DD: index = random & $7F, again while >= $70) */
            index = next_random(&g.random) & 0x7Fu;
        } while (index >= MARKS);
        if (*marked(index) == want)
            return (int)index;
    }
    for (unsigned index = 0; index < MARKS; index++)
        if (*marked(index) == want)
            return (int)index;
    return -1;
}

/*
 * @routine 18DD:173 MarkInPool18DD
 * WHAT IT DOES: Marks (bit 7) one unmarked entry of the 112; with none left, script $85 in slot $0B, a hold of $40 and the next state.
 * WAITS: no.
 */
static void mark_one(unsigned slot)
{
    Object *o = &g.objects[slot];
    int index = pick(false);

    if (index >= 0) {
        *marked((unsigned)index) = true;
        return;
    }
    script_slot_start(DONE_SCRIPT_SLOT, 1, DONE_SCRIPT);
    OBJECT_OWN(Stage16ShadeOwn, o)->hold = HOLD_FRAMES;
    o->state++;
}

/*
 * @routine 18DD:1AD TakeFromPool18DD
 * WHAT IT DOES: Clears one marked entry of the 112; with none left, a hold of $40, the raster effect off and the next state.
 * WAITS: no.
 */
static void take_one(unsigned slot)
{
    Object *o = &g.objects[slot];
    int index = pick(true);

    if (index >= 0) {
        *mark((unsigned)index) = 0;
        *marked((unsigned)index) = false;
        return;
    }
    OBJECT_OWN(Stage16ShadeOwn, o)->hold = HOLD_FRAMES;
    g.raster_effect = 0;
    o->state++;
}

/*
 * @routine 18DD:1EA ShadeToGauge18DD
 * WHAT IT DOES: Each marked band of the first $1C moves its low seven bits by an amount that grows toward the middle band ($0E): up while
 * the boss has health and it is under its gauge, down otherwise; down, the amount is halved (its dropped bit carrying in the frame's
 * wave bit). Bit 7 stays set.
 * HOW: The amount is the index (or $1B less it from the middle on), plus one; from the middle on, or when halving drops a set bit, the
 * frame's wave bit (the wave counter's low bit) is added. The moves wrap within seven bits.
 * WAITS: no.
 */
static void shade_to_gauge(void)
{
    const Object *boss = &g.objects[BOSS_SLOT];
    uint8_t health = boss->health;
    bool rising = false;
    const unsigned wave_bit = g.wave_counter & 1u;      /* the wave counter's low bit for this frame */

    if (!object_health_none(boss))
        rising = health < g.boss_gauge_shown;
    for (int index = (int)SHADE_LAST; index >= 0; index--) {
        uint8_t *m = mark((unsigned)index);
        unsigned amount = (unsigned)index;
        bool add_wave = index >= (int)SHADE_MIDDLE;

        if (!*marked((unsigned)index))
            continue;
        if (add_wave)
            amount = SHADE_LAST - (unsigned)index;
        if (!rising) {
            add_wave = (amount & 1u) != 0;
            amount >>= 1;
        }
        amount += 1u;                   /* the amount is at most 14 here: it does not wrap a byte */
        if (add_wave)
            amount += wave_bit;
        /* the band's seven bits wrap as the original's (calls_b*.c ShadeToGauge18DD: (value +- amount) & $7F, bit 7 kept set) */
        *m = (uint8_t)((rising ? *m + amount : *m - amount) & 0x7Fu);
    }
}

/*
 * @routine 18DD:134 JumpByStateTable18DD134
 * @routine 18DD:158 LoadThenClearBuffer18DD
 * @routine 18DD:165 Raster1A_18DD
 * @routine 18DD:16D RasterBack_18DD
 * @routine 18DD:1DF CountDown18DD_1DF
 * WHAT IT DOES: Kind $2B by its state (the table at $C146): 0 its record and the 112 entries cleared; 1 and 8 nothing (the boss moves
 * it from 1 to 2); 2 raster effect $1A and on; 3 marks an entry a frame until all are marked; 4 a hold, then on with the raster effect
 * one on ($1B); 5 the shade toward the gauge (the boss moves it on); 6 the raster effect one back and on; 7 takes an entry a frame until
 * none is left.
 * WAITS: no.
 */
void stage16_kind_2b(unsigned slot)
{
    Object *o = &g.objects[slot];
    Stage16ShadeOwn *own = OBJECT_OWN(Stage16ShadeOwn, o);

    switch (o->state) {
    case 0:
        (void)object_load_record(slot);
        for (unsigned i = 0; i < MARKS; i++)
            *mark(i) = 0;
        break;
    case 2:
        g.raster_effect = SHADE_RASTER;
        o->state++;
        break;
    case 3:
        mark_one(slot);
        break;
    case 4:
        if (--own->hold != 0)
            break;
        o->state++;
        g.raster_effect++;
        break;
    case 5:
        shade_to_gauge();
        break;
    case 6:
        g.raster_effect--;
        o->state++;
        break;
    case 7:
        take_one(slot);
        break;
    case 1:                             /* the table's plain returns (18DD:164) */
    case 8:
        break;
    default:
        /* the state table at $C146 holds 9 words, states 0 to 8 ($C158 $C164 $C165 $C173 $C1DF $C1EA $C16D $C1AD $C164); the next word is $D220, not a handler */
        fprintf(stderr, "rondo: stage16_shade.c stage16_kind_2b: state %u is past the 9 states of the table\n", (unsigned)o->state);
        exit(1);
    }
}
