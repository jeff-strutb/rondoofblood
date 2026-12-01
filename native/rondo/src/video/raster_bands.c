/*
 * raster_bands.c: RasterStart and the CopyBands routines (src/rondo/system/raster.c): at the frame's start the game's
 * scroll is copied to the bands this frame's raster effect uses. It touches only the game's state, so the unit harness
 * links this file alone.
 */
#include "system/state.h"
#include "video/video.h"

/* The rows copied, from the entry's row down (the record's BAND_COPY_ROWS): each is one byte of the game's scroll for
   one of the bands'. */
typedef struct Copy {
    const uint8_t *from;
    uint8_t *to;
} Copy;

static const Copy copies[] = {
    { &g.scroll_x_lo[7], &g.band_bgx_lo[7] },
    { &g.scroll_x_lo[6], &g.band_bgx_lo[6] }, { &g.scroll_x_hi[6], &g.band_bgx_hi[6] },
    { &g.scroll_y_lo[6], &g.band_bgy_lo[6] }, { &g.scroll_y_hi[6], &g.band_bgy_hi[6] },
    { &g.scroll_x_lo[5], &g.band_bgx_lo[5] }, { &g.scroll_x_hi[5], &g.band_bgx_hi[5] },
    { &g.scroll_y_lo[5], &g.band_bgy_lo[5] }, { &g.scroll_y_hi[5], &g.band_bgy_hi[5] },
    { &g.scroll_x_lo[4], &g.band_bgx_lo[4] }, { &g.scroll_x_hi[4], &g.band_bgx_hi[4] },
    { &g.scroll_y_lo[4], &g.band_bgy_lo[4] }, { &g.scroll_y_hi[4], &g.band_bgy_hi[4] },
    { &g.scroll_x_lo[3], &g.band_bgx_lo[3] }, { &g.scroll_x_hi[3], &g.band_bgx_hi[3] },
    { &g.scroll_y_lo[3], &g.band_bgy_lo[3] }, { &g.scroll_y_hi[3], &g.band_bgy_hi[3] },
    { (const uint8_t *)&g.level_y_word, &g.water_line },       /* the level's Y word's low byte to the water line */
    { &g.scroll_x_lo[2], &g.band_bgx_lo[2] }, { &g.scroll_x_hi[2], &g.band_bgx_hi[2] },
    { &g.scroll_y_lo[2], &g.band_bgy_lo[2] }, { &g.scroll_y_hi[2], &g.band_bgy_hi[2] },
    { &g.scroll_x_lo[1], &g.band_bgx_lo[1] }, { &g.scroll_x_hi[1], &g.band_bgx_hi[1] },
    { &g.scroll_y_lo[1], &g.band_bgy_lo[1] }, { &g.scroll_y_hi[1], &g.band_bgy_hi[1] }
};
#define COPY_ROWS ((unsigned)(sizeof copies / sizeof copies[0]))

/*
 * @routine 0043:3FC RasterStart
 * @routine 0043:444 CopyBands7Down
 * @routine 0043:44A CopyBands6Down
 * @routine 0043:47A CopyBands4Down
 * @routine 0043:492 CopyBands3Down
 * @routine 0043:49E CopyBandsYFrom3
 * @routine 0043:4AA CopyBandsWaterDown
 * @routine 0043:4C8 CopyBand1
 * @routine 0043:4E0 CopyNoBands
 * WHAT IT DOES: At the frame's start, copies the game's scroll to the bands this frame's effect uses: each effect
 * starts at a row of the list (the seven routines are the starts) and copies down to band 1.
 */
void bands_copy_start(uint8_t effect)
{
    static const uint8_t first_row[32] = {
        COPY_ROWS, 22, 22, 15, 22, 13, 1, 1, 1, 22, 22, COPY_ROWS, 1, 0, 9, 17, 1, 1, 17, 1, 1, 9, 17, COPY_ROWS, 17,
        COPY_ROWS, COPY_ROWS, COPY_ROWS, 13, COPY_ROWS, 9, 17
    };

    if (effect >= 32)
        return;                         /* a number past the table jumps into code bytes in the original: no effect is that */
    for (unsigned row = first_row[effect]; row < COPY_ROWS; row++)
        *copies[row].to = *copies[row].from;
}
