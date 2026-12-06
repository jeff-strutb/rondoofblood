/*
 * stage10_tables.c: the tables of stage 10's objects' overlay (stage10_tables.h), at the addresses the original's code read them at,
 * in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage10_tables.h"

#define BURST_NEXT_KINDS 0xD2B3u        /* BurstAfterHitsThenBecomeKind101F's table: $93, then $84 seven times */
#define SHIFT_LIMITS 0xD145u            /* ShiftAwayFromPlayer101F's: 0, 2, 4 */
#define SHIFT_FIRST_SCRIPTS 0xD148u     /* $0A and $10 */

uint8_t stage10_burst_next_kind(unsigned pick)
{
    return overlay_bytes(BURST_NEXT_KINDS)[pick & 7u];
}

uint8_t stage10_shift_limit(unsigned row) { return overlay_bytes(SHIFT_LIMITS)[row & 0xFFu]; }
uint8_t stage10_shift_first_script(unsigned arg) { return overlay_bytes(SHIFT_FIRST_SCRIPTS)[arg & 0xFFu]; }
