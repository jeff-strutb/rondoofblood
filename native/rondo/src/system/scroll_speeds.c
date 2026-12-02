/*
 * scroll_speeds.c: the layers' scroll speeds, which the stage camera takes each frame (src/rondo/system/layers.c ClearScrollSpeeds,
 * ScrollSpeedsFromBands, ScrollYFromLevelWord). Apart from layers.c so the units can link them alone.
 */
#include <string.h>

#include "system/layers.h"
#include "system/state.h"

/*
 * @routine 0255:067 ClearScrollSpeeds
 * WHAT IT DOES: Stops every layer's scroll: the eight X speeds and the eight Y speeds go to zero.
 */
void scroll_speeds_clear(void)
{
    memset(g.speed_x, 0, sizeof g.speed_x);
    memset(g.speed_y, 0, sizeof g.speed_y);
}

/*
 * @routine 0255:073 ScrollSpeedsFromBands
 * WHAT IT DOES: Sets each layer's scroll speed this frame to how far the game's wanted scroll is from the band's: X and Y, for all
 * eight entries (the low bytes' difference, as a byte).
 */
void scroll_speeds_from_bands(void)
{
    for (unsigned entry = 0; entry < SCROLL_ENTRIES; entry++) {
        g.speed_x[entry] = (uint8_t)(g.scroll_x_lo[entry] - g.band_bgx_lo[entry]);
        g.speed_y[entry] = (uint8_t)(g.scroll_y_lo[entry] - g.band_bgy_lo[entry]);
    }
}

/*
 * @routine 0255:122 ScrollYFromLevelWord
 * WHAT IT DOES: Takes the level's own scroll Y word as the scroll Y the game wants: entry 0's, low byte then high.
 */
void scroll_y_from_level_word(void)
{
    g.scroll_y_lo[0] = (uint8_t)g.level_y_word;
    g.scroll_y_hi[0] = (uint8_t)(g.level_y_word >> 8);
}
