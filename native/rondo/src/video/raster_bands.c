/*
 * raster_bands.c: RasterStart and the CopyBands routines (src/rondo/system/raster.c): at the frame's start the game's
 * scroll is copied to the bands this frame's raster effect uses. It touches only the game's state, so the unit harness
 * links this file alone.
 */
#include <stdio.h>
#include <stdlib.h>

#include "system/state.h"
#include "video/video.h"

/* The rows copied, from the entry's row down (the record's BAND_COPY_ROWS): each is the whole pixel of one axis of the game's scroll for
   one of the bands' (the original copied its low byte and its high byte in two rows, always together: every effect enters the list at
   a pixel's low byte, never between the pair). The one row alone is the first, band 7's X low byte, which only effect $0D enters. */
typedef enum Part { X_LOW, X_PIXEL, Y_PIXEL, WATER_LINE } Part;

typedef struct Copy {
    Part part;                          /* the pixel copied (the fraction is never copied), or the water line */
    uint8_t band;                       /* the entry copied and the band it goes to */
} Copy;

static const Copy copies[] = {
    { X_LOW, 7 },
    { X_PIXEL, 6 }, { Y_PIXEL, 6 },
    { X_PIXEL, 5 }, { Y_PIXEL, 5 },
    { X_PIXEL, 4 }, { Y_PIXEL, 4 },
    { X_PIXEL, 3 }, { Y_PIXEL, 3 },
    { WATER_LINE, 0 },                  /* the level's Y word's low byte to the water line */
    { X_PIXEL, 2 }, { Y_PIXEL, 2 },
    { X_PIXEL, 1 }, { Y_PIXEL, 1 }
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
        COPY_ROWS, 12, 12, 8, 12, 7, 1, 1, 1, 12, 12, COPY_ROWS, 1, 0, 5, 9, 1, 1, 9, 1, 1, 5, 9, COPY_ROWS, 9,
        COPY_ROWS, COPY_ROWS, COPY_ROWS, 7, COPY_ROWS, 5, 9
    };

    /* RasterEffects (disc sector 0x43 offset 0x4E9) holds 32 words, effects 0 to 31; the word after is code (01A2 F920) */
    if (effect >= 32) {
        fprintf(stderr, "rondo: bands_copy_start: raster effect %u, the table has 32\n", effect);
        exit(1);
    }
    for (unsigned row = first_row[effect]; row < COPY_ROWS; row++) {
        unsigned band = copies[row].band;

        switch (copies[row].part) {
        case X_LOW:
            /* the first row of the reference's BAND_COPY_ROWS: SCROLL->x_lo[7] to BANDS->bgx_lo[7], that byte alone */
            g.band_x[band] = scroll_with_px_in_screen(g.band_x[band], scroll_px_in_screen(g.scroll_x[band]));
            break;
        case X_PIXEL:
            g.band_x[band] = scroll_with_px(g.band_x[band], scroll_px(g.scroll_x[band]));
            break;
        case Y_PIXEL:
            g.band_y[band] = scroll_with_px(g.band_y[band], scroll_px(g.scroll_y[band]));
            break;
        case WATER_LINE:
            g.water_line = (uint8_t)g.level_y_word;
            break;
        }
    }
}
