/*
 * raster_bands.c: RasterStart and the CopyBands routines (src/rondo/system/raster.c): at the frame's start the game's
 * scroll is copied to the bands this frame's raster effect uses. It touches only the game's state, so the unit harness
 * links this file alone.
 */
#include "system/state.h"
#include "video/video.h"

/* The rows copied, from the entry's row down (the record's BAND_COPY_ROWS): each is one byte of the game's scroll for
   one of the bands'. */
typedef enum Part { X_LOW, X_HIGH, Y_LOW, Y_HIGH, WATER_LINE } Part;

typedef struct Copy {
    Part part;                          /* the byte of the pixel copied (the fraction is never copied), or the water line */
    uint8_t band;                       /* the entry copied and the band it goes to */
} Copy;

static const Copy copies[] = {
    { X_LOW, 7 },
    { X_LOW, 6 }, { X_HIGH, 6 }, { Y_LOW, 6 }, { Y_HIGH, 6 },
    { X_LOW, 5 }, { X_HIGH, 5 }, { Y_LOW, 5 }, { Y_HIGH, 5 },
    { X_LOW, 4 }, { X_HIGH, 4 }, { Y_LOW, 4 }, { Y_HIGH, 4 },
    { X_LOW, 3 }, { X_HIGH, 3 }, { Y_LOW, 3 }, { Y_HIGH, 3 },
    { WATER_LINE, 0 },                  /* the level's Y word's low byte to the water line */
    { X_LOW, 2 }, { X_HIGH, 2 }, { Y_LOW, 2 }, { Y_HIGH, 2 },
    { X_LOW, 1 }, { X_HIGH, 1 }, { Y_LOW, 1 }, { Y_HIGH, 1 }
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
    for (unsigned row = first_row[effect]; row < COPY_ROWS; row++) {
        unsigned band = copies[row].band;

        switch (copies[row].part) {
        case X_LOW:
            g.band_x[band] = scroll_with_low(g.band_x[band], scroll_low(g.scroll_x[band]));
            break;
        case X_HIGH:
            g.band_x[band] = scroll_with_high(g.band_x[band], scroll_high(g.scroll_x[band]));
            break;
        case Y_LOW:
            g.band_y[band] = scroll_with_low(g.band_y[band], scroll_low(g.scroll_y[band]));
            break;
        case Y_HIGH:
            g.band_y[band] = scroll_with_high(g.band_y[band], scroll_high(g.scroll_y[band]));
            break;
        case WATER_LINE:
            g.water_line = (uint8_t)g.level_y_word;
            break;
        }
    }
}
