/*
 * stage16_shade.c: stage 16's kind $2B (the objects' overlay at sector 18D9, its code at 18DD:134 to 18DD:25F): the shade drawn over the
 * screen as the boss dies. It works the marked raster effects' table (g.raster_marks, $3F8F on): the bands it marks (bit 7) follow the
 * deep wave in raster effect $1A, and their low seven bits are moved toward or away from the middle while the boss's health and its gauge
 * differ. The boss (object/stage16_boss.c) starts it from state 1 and moves it on from state 5.
 */
#include <stdbool.h>
#include <stdint.h>

#include "math/math.h"
#include "object/stage16.h"
#include "system/channels.h"

#define BOSS_SLOT 0x10
#define MARKS_FIRST 1u                  /* $3F90: the table's byte 0 is $3F8F, which the effects' step 0 never reads */
#define MARKS 0x70u                     /* the bytes the shade marks and takes */
#define MARKED 0x80u
#define MARK_TRIES 0x10                 /* random tries before the search from the first */
#define SHADE_LAST 0x1Bu                /* the bands the shade moves: the first $1C */
#define SHADE_MIDDLE 0x0Eu
#define SHADE_RASTER 0x1A
#define DONE_SCRIPT 0x85
#define DONE_SCRIPT_SLOT 0x0B
#define HOLD_FRAMES 0x40
#define HEALTH_NONE 0x80u               /* the boss's health negative: none left */

/* Kind $2B's own state: the wave counter's low bit for this frame, and the frames of a hold (the original's $34B8 and $3510). */
typedef OBJECT_OWN_VIEW {
    uint8_t wave_bit;
    uint8_t hold;
} Stage16ShadeOwn;
OBJECT_OWN_FITS(Stage16ShadeOwn);

static uint8_t *mark(unsigned index)
{
    return &g.raster_marks[MARKS_FIRST + index];
}

/* An entry with bit 7 as `want`: sixteen random picks below $70 first, then the first from the start; -1 when there is none. */
static int pick(bool want)
{
    for (unsigned tries = MARK_TRIES; tries != 0; tries--) {
        unsigned index;

        do {
            index = next_random(&g.random) & 0x7Fu;
        } while (index >= MARKS);
        if (((*mark(index) & MARKED) != 0) == want)
            return (int)index;
    }
    for (unsigned index = 0; index < MARKS; index++)
        if (((*mark(index) & MARKED) != 0) == want)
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
        *mark((unsigned)index) |= MARKED;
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
static void shade_to_gauge(unsigned slot)
{
    Stage16ShadeOwn *own = OBJECT_OWN(Stage16ShadeOwn, &g.objects[slot]);
    uint8_t health = g.objects[BOSS_SLOT].health;
    bool rising = false;

    own->wave_bit = g.wave_counter & 1u;
    if ((health & HEALTH_NONE) == 0)
        rising = health < g.boss_gauge_shown;
    for (int index = (int)SHADE_LAST; index >= 0; index--) {
        uint8_t *m = mark((unsigned)index);
        unsigned amount = (unsigned)index;
        bool add_wave = index >= (int)SHADE_MIDDLE;

        if ((*m & MARKED) == 0)
            continue;
        if (add_wave)
            amount = SHADE_LAST - (unsigned)index;
        if (!rising) {
            add_wave = (amount & 1u) != 0;
            amount >>= 1;
        }
        amount = (amount + 1u) & 0xFFu;
        if (add_wave)
            amount = (amount + own->wave_bit) & 0xFFu;
        *m = (uint8_t)((((rising ? *m + amount : *m - amount)) & 0x7Fu) | MARKED);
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
        shade_to_gauge(slot);
        break;
    case 6:
        g.raster_effect--;
        o->state++;
        break;
    case 7:
        take_one(slot);
        break;
    default:                            /* 1 and 8: an RTS ($C164) */
        break;
    }
}
