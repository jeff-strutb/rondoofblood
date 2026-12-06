/*
 * progress.c: the score and the events the save remembers (src/rondo/system/progress.c), and the extra life.
 */
#include "audio/audio.h"
#include "system/progress.h"
#include "system/state.h"

#define SCORE_MARK_BITS 0xA0
#define SCORE_MAX 999999u
#define SOUND_EXTRA_LIFE 0x52
#define STOCK_MAX 99

/* The sum of `low` and `middle` points on the score; past 999999 every digit becomes 9. */
bool score_add_points(uint32_t points)
{
    uint8_t old_middle = decimal_pair(g.score, 1);

    /* The original added the pairs of digits in decimal mode, the carry out of the last pair setting every digit to 9: for
       the decimal points it is given that is the sum, held at 999999. */
    g.score += points;
    if (g.score > SCORE_MAX)
        g.score = SCORE_MAX;
    return ((old_middle ^ decimal_pair(g.score, 1)) & SCORE_MARK_BITS) != 0;
}

/*
 * @routine 0045:597 AddScoreByte
 * WHAT IT DOES: Adds up to 99 points to the score, which stops at 999999, and says whether that crossed the mark the middle
 * digits watch for. The points are a number (the original's were packed decimal).
 */
bool score_add_byte(uint8_t points)
{
    return score_add_points(points);
}

/*
 * @routine 0045:5A4 AddScoreWord
 * WHAT IT DOES: Adds up to 9999 points to the score, as AddScoreByte does.
 */
bool score_add_word(uint16_t points)
{
    return score_add_points(points);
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

/*
 * @routine 0046:303 BitOfIndex
 * @routine 0046:323 RecordEvent
 * WHAT IT DOES: Marks an event as having happened, in the bit set the save keeps: byte event / 8, bit event and 7.
 */
void record_event(uint8_t event)
{
    g.event_flags[(event >> 3) % sizeof g.event_flags] |= (uint8_t)(1u << (event & 7u));
}

/*
 * @routine 0046:303 BitOfIndex
 * WHAT IT DOES: Whether an event is marked in the bit set the save keeps (the byte and mask BitOfIndex gives, ANDed with the set).
 */
bool event_recorded(uint8_t event)
{
    return (g.event_flags[(event >> 3) % sizeof g.event_flags] & (1u << (event & 7u))) != 0;
}

/*
 * @routine 0046:319 RecordObjectEvent
 * WHAT IT DOES: If an object is one the save remembers, marks its event: bit 7 of the object's flags says it is; its event
 * field says which.
 */
bool record_object_event(unsigned slot)
{
    const Object *o = &g.objects[slot % OBJECT_SLOTS];

    if (!(o->scroll_band & OBJ_RECORDS_EVENT))
        return false;
    record_event(o->event_id);
    return true;
}
