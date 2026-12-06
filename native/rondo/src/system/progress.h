/*
 * progress.h: the score, the stock and the events the save remembers (src/rondo/system/progress.c, stock_display.c).
 */
#ifndef RONDO_PROGRESS_H
#define RONDO_PROGRESS_H

#include <stdbool.h>
#include <stdint.h>

/* @routine 0045:597 AddScoreByte: adds up to 99 points (BCD) to the score, which stops at 999999; true when that crossed the
   mark the middle digits watch for (bits 7 and 5 of the middle byte changed), which gives the player an extra life. */
bool score_add_byte(uint8_t points_bcd);
/* @routine 0045:5A4 AddScoreWord: the same for up to 9999 points (BCD, low byte first). */
bool score_add_word(uint16_t points_bcd);
/* The same for a number of points (up to 9999, as the score items' and pickups' tables give them as numbers). */
bool score_add_points(uint32_t points);
/* @routine 0519:6EC GiveExtraLife: sound $52 and one more in the stock (BCD, at most 99). The stock shown on screen follows it. */
void give_extra_life(void);
/* @routine 0046:323 RecordEvent: marks event `event` in the bit set the save keeps (an object so marked does not come back). */
void record_event(uint8_t event);
/* @routine 0046:303 BitOfIndex: whether event `event` is marked in that bit set. */
bool event_recorded(uint8_t event);
/* @routine 0046:319 RecordObjectEvent: if the object is one the save remembers (its flags' bit 7), marks its event; true when it did. */
bool record_object_event(unsigned slot);

#endif
