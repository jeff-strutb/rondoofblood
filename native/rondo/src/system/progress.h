/*
 * progress.h: the score, the stock and the events the save remembers (src/rondo/system/progress.c, stock_display.c).
 */
#ifndef RONDO_PROGRESS_H
#define RONDO_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

/* @routine 0045:597 AddScoreByte: adds points (a number) to the score, which stops at 999999; true when that moved the thousands
   digit between the classes of the mark (see progress.c), which gives the player an extra life. The same for a number of points (up to 9999, as the score items' and pickups' tables give them as numbers). */
bool score_add_points(uint32_t points);
/* @routine 0519:6EC GiveExtraLife: sound $52, one more in the stock (a number, at most 99), and the stock blend (stock_blend) at once. */
void give_extra_life(void);
/* @routine 12CF:597 StockUpWithSound12CF: one more in the stock (at most 99) and sound $52, with no blend: the tally's. */
void stock_up(void);
/* @routine 0046:323 RecordEvent: marks event `event` in the bit set the save keeps (an object so marked does not come back). */
void record_event(uint8_t event);
/* @routine 0046:303 BitOfIndex: whether event `event` is marked in that bit set. */
bool event_recorded(uint8_t event);
/* @routine 0046:319 RecordObjectEvent: if the object is one the save remembers (its flags' bit 7), marks its event; true when it did. */
bool record_object_event(unsigned slot);

#endif
