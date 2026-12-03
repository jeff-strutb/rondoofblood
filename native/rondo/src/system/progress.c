/*
 * progress.c: the score and the events the save remembers (src/rondo/system/progress.c), and the extra life.
 */
#include "audio/audio.h"
#include "system/progress.h"
#include "system/state.h"

#define SCORE_MARK_BITS 0xA0
#define SOUND_EXTRA_LIFE 0x52
#define STOCK_MAX 0x99

/* Two packed decimal digits and a carry, as the processor adds them in decimal mode. */
static uint8_t add_decimal(uint8_t a, uint8_t b, bool *carry)
{
    unsigned low = (a & 0x0Fu) + (b & 0x0Fu) + (*carry ? 1u : 0u);
    unsigned sum;

    if (low >= 0x0A)
        low += 0x06;
    sum = low + (a & 0xF0u) + (b & 0xF0u);
    if (sum >= 0xA0)
        sum += 0x60;
    *carry = (sum & 0xFF00u) != 0;
    return (uint8_t)sum;
}

/* The sum of `low` and `middle` points on the score; past 999999 every digit becomes 9. */
static bool add_points(uint8_t low, uint8_t middle)
{
    bool carry = false;
    uint8_t old_middle = g.score[1];

    g.score[0] = add_decimal(low, g.score[0], &carry);
    g.score[1] = add_decimal(middle, g.score[1], &carry);
    g.score[2] = add_decimal(0, g.score[2], &carry);
    if (carry) {
        g.score[0] = 0x99;
        g.score[1] = 0x99;
        g.score[2] = 0x99;
    }
    return ((old_middle ^ g.score[1]) & SCORE_MARK_BITS) != 0;
}

/*
 * @routine 0045:597 AddScoreByte
 * WHAT IT DOES: Adds up to 99 points to the score, which stops at 999999, and says whether that crossed the mark the middle
 * digits watch for.
 */
bool score_add_byte(uint8_t points_bcd)
{
    return add_points(points_bcd, 0);
}

/*
 * @routine 0045:5A4 AddScoreWord
 * WHAT IT DOES: Adds up to 9999 points to the score, as AddScoreByte does.
 */
bool score_add_word(uint16_t points_bcd)
{
    return add_points((uint8_t)points_bcd, (uint8_t)(points_bcd >> 8));
}

/*
 * @routine 0519:6EC GiveExtraLife
 * WHAT IT DOES: Plays sound $52 and adds one to the player's stock (BCD, at most 99). The stock blend that shows it is the
 * stage tick's, which compares the stock shown with the stock.
 */
void give_extra_life(void)
{
    bool carry = true;

    sound_play(SOUND_EXTRA_LIFE);
    g.stock = add_decimal(g.stock, 0, &carry);
    if (carry)
        g.stock = STOCK_MAX;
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
