/*
 * unit_video.c: the units of the stage 5 video area that touch only the game's state (native/rondo/src/video/
 * raster_bands.c) against the record's src/rondo/system/raster.c. Record side only; the native adapter is in
 * unit_video_native.c.
 *
 * RasterStart: the game's scroll is copied to the bands the frame's effect uses. The case gives the effect (0 to 31) and
 * a junk value from which every scroll byte and every band byte is staged distinct (so a byte copied from the wrong
 * place, or one not copied, differs). compare_state compares every field of g.
 *
 * To wire in (the harness's): `video_units` and `video_unit_count` in harness.h and run.c next to math_units; this file,
 * unit_video_native.c and native/rondo/src/video/raster_bands.c in build.py's lists. cases/video/video.cases.
 */
#include "access.h"
#include "harness.h"

void native_bands_copy_start(const uint32_t *in, uint32_t *out);
void abi_RasterStart(void);

static void stage_bands_copy_start(const uint32_t *in)
{
    uint8_t junk = (uint8_t)in[1];

    WR8(RASTERST->effect_now, (uint8_t)in[0]);
    for (unsigned i = 0; i < 8; i++) {
        WR8(SCROLL->x_lo[i], (uint8_t)(junk + 1 + i));
        WR8(SCROLL->x_hi[i], (uint8_t)(junk + 17 + i));
        WR8(SCROLL->y_lo[i], (uint8_t)(junk + 33 + i));
        WR8(SCROLL->y_hi[i], (uint8_t)(junk + 49 + i));
    }
    for (unsigned i = 0; i < 9; i++) {
        WR8(BANDS->bgx_lo[i], (uint8_t)(junk + 97 + i));
        WR8(BANDS->bgx_hi[i], (uint8_t)(junk + 113 + i));
        WR8(BANDS->bgy_lo[i], (uint8_t)(junk + 129 + i));
        WR8(BANDS->bgy_hi[i], (uint8_t)(junk + 145 + i));
    }
    WR8(LEVELW->y.lo, (uint8_t)(junk + 200));
    WR8(SCROLLLIM->raster_water_line, (uint8_t)(junk + 77));
}

static const Unit raster_start_unit = {
    "RasterStart", "RasterStart (0043:3FC)", "bands_copy_start", 2, { { "effect", 31 }, { "junk", 0xFF } },
    0, { 0 }, 1, 0, stage_bands_copy_start, abi_RasterStart, 0, native_bands_copy_start
};

const Unit *const video_units[] = { &raster_start_unit };
const unsigned video_unit_count = sizeof video_units / sizeof video_units[0];
