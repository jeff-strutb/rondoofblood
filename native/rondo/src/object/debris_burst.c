/*
 * debris_burst.c: the common burst of debris the stage overlays start when something breaks (src/rondo/object/debris_burst.c): up
 * to six kind $9A objects at one object's place, each with the burst's timer and its own number. The same bytes lie in Richter's
 * overlay and in the stages'; this is the one function.
 */
#include "object/item_views.h"
#include "object/object.h"

#define DEBRIS_KIND 0x9A
#define DEBRIS_PIECES 6u
#define DEBRIS_FIRST_SLOT 0x30u         /* FindFreeSlotFrom30 */
#define DEBRIS_END_SLOT 0x40u

void start_debris_burst(unsigned slot, unsigned timer);

/*
 * @routine 025A:10B StartDebrisBurst
 * @routine 01BA:6D0 RichterStartDebrisBurst
 * WHAT IT DOES: Starts up to six kind $9A objects at this object's place, each in the first free slot from $30, each given the
 * timer (its place 0) and its own number 0 to 5 (its place 1); stops at the first search that finds no slot.
 * WAITS: no.
 */
void start_debris_burst(unsigned slot, unsigned timer)
{
    for (unsigned number = 0; number < DEBRIS_PIECES; number++) {
        int to = object_find_free(DEBRIS_FIRST_SLOT, DEBRIS_END_SLOT);
        Object *piece;

        if (to < 0)
            return;
        piece = &g.objects[to];
        ITEM_TIMER(piece) = (uint8_t)timer;
        object_start_at_place(DEBRIS_KIND, slot, (unsigned)to);
        ITEM_FRAME(piece) = (uint8_t)number;
    }
}
