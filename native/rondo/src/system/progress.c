/*
 * progress.c: the score and the events the save remembers (src/rondo/system/progress.c), and the extra life.
 */
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "system/progress.h"
#include "system/state.h"

#define SCORE_MAX 999999u
#define SOUND_EXTRA_LIFE 0x52
#define STOCK_MAX 99

/*
 * @routine 0045:597 AddScoreByte
 * @routine 0045:5A4 AddScoreWord
 * WHAT IT DOES: Adds the points to the score, held at 999999 (a number), and says whether the thousands digit moved from one
 * class of the mark to another. The original answers with the bits $A0 of the score's middle byte (bits 7 and 5, which are bits 3
 * and 1 of the thousands digit, a decimal digit 0 to 9) that differ before and after the add. The digit's (bit 3, bit 1) pairs
 * are: 0, 1, 4, 5 -> (0,0); 2, 3, 6, 7 -> (0,1); 8, 9 -> (1,0). Two digits differ in those bits exactly when they are in different
 * classes, so the answer is "the classes differ", the same on all 100 pairs of digits.
 */
static unsigned thousands_mark_class(uint32_t score)
{
    switch ((score / 1000u) % 10u) {
    case 0: case 1: case 4: case 5:
        return 0;
    case 2: case 3: case 6: case 7:
        return 1;
    case 8: case 9:
        return 2;
    default:
        fprintf(stderr, "rondo: thousands_mark_class: digit %u is past the 10 digits\n", (unsigned)((score / 1000u) % 10u));
        exit(1);
    }
}

bool score_add_points(uint32_t points)
{
    unsigned old_class = thousands_mark_class(g.score);

    /* The original added the pairs of digits in decimal mode, the carry out of the last pair setting every digit to 9: for
       the decimal points it is given that is the sum, held at 999999. */
    g.score += points;
    if (g.score > SCORE_MAX)
        g.score = SCORE_MAX;
    return old_class != thousands_mark_class(g.score);
}

/*
 * @routine 0519:6EC GiveExtraLife
 * WHAT IT DOES: Plays sound $52 and adds one to the player's stock (a number, at most 99). The stock blend that shows it is the
 * stage tick's, which compares the stock shown with the stock.
 */
void give_extra_life(void)
{
    sound_play(SOUND_EXTRA_LIFE);
    g.stock = g.stock >= STOCK_MAX ? STOCK_MAX : (uint8_t)(g.stock + 1u);       /* the stock a number 0 to 99, held at 99 */
}

/* The byte of the event bit set holding an event: event / 8. An event is a uint8_t, so this is at most 31 and event_flags has 32 bytes
   (state.h); the check stops the run if either ever changes. */
static uint8_t *event_byte(const char *routine, uint8_t event)
{
    if ((unsigned)(event >> 3) >= sizeof g.event_flags) {
        fprintf(stderr, "rondo: %s: event %u is past the %u events\n", routine, (unsigned)event, (unsigned)(8 * sizeof g.event_flags));
        exit(1);
    }
    return &g.event_flags[event >> 3];
}

/*
 * @routine 0046:303 BitOfIndex
 * @routine 0046:323 RecordEvent
 * WHAT IT DOES: Marks an event as having happened, in the bit set the save keeps: byte event / 8, bit event and 7.
 */
void record_event(uint8_t event)
{
    *event_byte("record_event", event) |= (uint8_t)(1u << (event & 7u));
}

/*
 * @routine 0046:303 BitOfIndex
 * WHAT IT DOES: Whether an event is marked in the bit set the save keeps (the byte and mask BitOfIndex gives, ANDed with the set).
 */
bool event_recorded(uint8_t event)
{
    return (*event_byte("event_recorded", event) & (1u << (event & 7u))) != 0;
}

/*
 * @routine 0046:319 RecordObjectEvent
 * WHAT IT DOES: If an object is one the save remembers, marks its event: bit 7 of the object's flags says it is; its event
 * field says which.
 */
bool record_object_event(unsigned slot)
{
    const Object *o;

    if (slot >= OBJECT_SLOTS) {
        fprintf(stderr, "rondo: record_object_event: object slot %u is past the %u slots\n", slot, (unsigned)OBJECT_SLOTS);
        exit(1);
    }
    o = &g.objects[slot];

    if (!(o->scroll_band & OBJ_RECORDS_EVENT))
        return false;
    record_event(o->event_id);
    return true;
}
