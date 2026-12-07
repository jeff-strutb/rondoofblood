/*
 * scroll_speeds.c: the layers' scroll speeds, which the stage camera takes each frame (src/rondo/system/layers.c ClearScrollSpeeds,
 * ScrollSpeedsFromBands, ScrollYFromLevelWord). Apart from layers.c so the units can link them alone.
 */
#include <string.h>

#include "system/layers.h"
#include "system/state.h"

/*
 * @routine 0255:067 ClearScrollSpeeds
 * @routine 10C5:3F7 ClearScrollSpeedsB
 * @routine 12D5:3F0 ClearScrollSpeedsC
 * @routine 024D:0C5 StageScrollSpeedsOff
 * @routine 10BD:0C5 MapThenFade10BD
 * @routine 0A8D:66A StepField82Table0A8D
 * @routine 0BED:66A StepField82Table0BED
 * @routine 0D4D:66A StepField82Table0D4D
 * @routine 12CD:0C5 StageScrollSpeedsOff12CD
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
        g.speed_x[entry] = (int8_t)(scroll_px_in_screen(g.scroll_x[entry]) - scroll_px_in_screen(g.band_x[entry]));
        g.speed_y[entry] = (int8_t)(scroll_px_in_screen(g.scroll_y[entry]) - scroll_px_in_screen(g.band_y[entry]));
    }
}

/*
 * @routine 0255:122 ScrollYFromLevelWord
 * WHAT IT DOES: Takes the level's own scroll Y word as the scroll Y the game wants: entry 0's pixel (its fraction stays).
 */
void scroll_y_from_level_word(void)
{
    g.scroll_y[0] = scroll_with_px(g.scroll_y[0], g.level_y_word);
}
