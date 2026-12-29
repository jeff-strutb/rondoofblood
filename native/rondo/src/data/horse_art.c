/*
 * horse_art.c: the prologue's horses as the disc has them (data.h): the cells of one frame of their gallop that hold the near one's body.
 */
#include "data/data.h"
#include "data/data_internal.h"

#define PROLOGUE_ART "data/s00165_0C.bin"       /* the prologue's sprites */
#define PROLOGUE_ART_BYTES 24576u
#define CELL_BYTES 128u                         /* 16 rows of each of four planes, a word a row, the leftmost dot in bit 15 */

static const uint16_t body_places[HORSE_BODY_CELLS] = { 0x2080, 0x2180, 0x2800, 0x2880, 0x2900, 0x2980 };

void horse_body_cell(unsigned cell, uint8_t dots[CELL_DOTS * CELL_DOTS])
{
    static uint8_t file[PROLOGUE_ART_BYTES];
    static bool loaded;
    const uint8_t *art = file + body_places[data_index(cell, HORSE_BODY_CELLS, "horse_body_cell")];

    if (!loaded && asset_load(PROLOGUE_ART, file, sizeof file) != sizeof file)
        fault_fatal(PROLOGUE_ART, "is not whole: run tools/extract_assets.py on your disc and System Card again");
    loaded = true;
    for (unsigned y = 0; y < CELL_DOTS; y++)
        for (unsigned x = 0; x < CELL_DOTS; x++) {
            unsigned dot = 0;

            for (unsigned plane = 0; plane < 4u; plane++) {
                const uint8_t *word = art + plane * CELL_BYTES / 4u + y * 2u;

                dot |= ((unsigned)((word[0] | word[1] << 8) >> (15u - x)) & 1u) << plane;
            }
            dots[y * CELL_DOTS + x] = (uint8_t)dot;
        }
}
