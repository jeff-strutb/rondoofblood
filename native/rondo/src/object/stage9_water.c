/*
 * stage9_water.c: stage 9's ripple columns (kinds $31 and $33). The player standing on the water bumps the columns
 * under him and sinks 2 pixels; a column first bumped is drawn pressed, and drawn raised again 8 frames after its bumps stop. Written
 * from the reference C (src/rondo: calls_b43.c, calls_b45.c, calls_b37.c, stage_loose_s_c.c, leaf_b2.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "data/stage9_tables.h"
#include "object/stage9.h"
#include "object/terrain_grid.h"
#include "player/player.h"
#include "data/video_tables.h"
#include "system/dev_state.h"
#include "video/video.h"

#define RIPPLE_COLUMNS_MAX 24u
#define RISE_COUNT 0x08
#define MAP_SIZE 64u                    /* the map's columns and rows */

/* A set of columns, with its three counters by column. */
typedef struct RippleSet {
    bool second;
    uint8_t columns;                    /* 23 or 20 */
    uint8_t half, width;                /* the player is on it from its X less `half`, for `width` pixels */
    uint8_t bumps[RIPPLE_COLUMNS_MAX];  /* bumps this frame */
    uint8_t raised[RIPPLE_COLUMNS_MAX]; /* drawn pressed (set at its first bump) */
    uint8_t timers[RIPPLE_COLUMNS_MAX]; /* frames, after the bumps stop, before it is drawn raised again */
} RippleSet;

static RippleSet ripple_a = { false, 0x17, 0x58, 0xB8, { 0 }, { 0 }, { 0 } };
STATE_KEEP(ripple_a);
static RippleSet ripple_b = { true, 0x14, 0x4C, 0x98, { 0 }, { 0 }, { 0 } };
STATE_KEEP(ripple_b);

/*
 * @routine 0ECB:4D7 ColumnPoint0ECB, 0ECB:788 ColumnPointB0ECB
 * @routine 0ECB:558 ScreenTileAddress0ECB
 * @routine 0ECB:595 DrawColumnCell0ECB
 * @routine 0ECB:4C1 ColumnUp0ECB, 0ECB:4AB ColumnDown0ECB, 0ECB:772 ColumnUpB0ECB, 0ECB:75C ColumnDownB0ECB
 * WHAT IT DOES: The column's point from the object, the scroll added, as a map cell (X and Y over 8, 64 by 64); its cell's map words
 * written down the map column from there.
 */
static void draw_column(const RippleSet *set, unsigned slot, unsigned column, bool up)
{
    const Object *o = &g.objects[slot];
    uint16_t words[STAGE9_RIPPLE_CELLS_MAX];
    uint8_t kinds[STAGE9_RIPPLE_CELLS_MAX];
    unsigned n = stage9_ripple_cells(set->second, up, column, words, kinds, STAGE9_RIPPLE_CELLS_MAX);
    int x = object_px_x(o) + stage9_ripple_dx(set->second, column) + scroll_px(g.scroll_x[0]);
    int y = object_px_y(o) + stage9_ripple_dy(set->second, column) + scroll_px(g.scroll_y[0]);
    unsigned map_column = (x >> 3) & (MAP_SIZE - 1u);
    unsigned map_row = (y & 0x01FFu) >> 3;
    /* the same column in the stage's world: the object's point from the scroll's edge, which the readers place in the stage the same way */
    int world_column = terrain_cell_of(terrain_world_x(object_px_x(o) + stage9_ripple_dx(set->second, column)));
    int world_row = terrain_cell_of(terrain_world_y(object_px_y(o) + stage9_ripple_dy(set->second, column)));

    for (unsigned i = 0; i < n; i++) {
        MapPlace at = { map_column, (map_row + i) & (MAP_SIZE - 1u) };

        map_put(at.column, at.row, map_entry_from_word(words[i]));
        terrain_world_cell(world_column, world_row + (int)i, kinds[i]);
    }
}

/*
 * @routine 0ECB:429 RippleUnderPlayer0ECB, 0ECB:6DA RippleUnderPlayerB0ECB
 * WHAT IT DOES: The player on firm footing, falling or still above Y low $80, both on the first screen: the column under him and the
 * ones either side (the one before only from the first, the two after only short of the last) are bumped, and he sinks 2 pixels.
 */
static void ripple_under_player(RippleSet *set, unsigned slot)
{
    const Object *o = &g.objects[slot];
    Object *player = &g.objects[PLAYER_SLOT];
    uint8_t column;

    if ((g.column_hit[0] | g.column_hit[1] | g.column_hit[2]) == 0)
        return;
    if (object_px_y_in_screen(player) >= 0x80u)
        return;
    if (object_px_y(player) >= 0x100u || object_px_y(o) >= 0x100u || object_px_x(o) >= 0x100u)
        return;
    column = (uint8_t)(object_px_x_in_screen(player) - object_px_x_in_screen(o) + set->half);
    if (column >= set->width)
        return;
    column >>= 3;
    set->bumps[column]++;
    /* B: the player's Y screen and fraction are his own run-time state; he sinks 2 within the screen. */
    object_add_px_y_in_screen(player, 2);
    if (column > 0)
        set->bumps[column - 1u]++;
    column++;
    if (column >= set->columns)
        return;
    set->bumps[column]++;
    column++;
    if (column >= set->columns)
        return;
    set->bumps[column]++;
}

/*
 * @routine 0ECB:477 StepColumns0ECB, 0ECB:728 StepColumnsB0ECB
 * @routine 0ECB:484 ColumnStep0ECB, 0ECB:735 ColumnStepB0ECB
 * WHAT IT DOES: Each column: first bumped, drawn pressed with a count of 8; pressed and no longer bumped, its count runs down and at 0
 * it is drawn raised. Its bumps are cleared.
 */
static void step_columns(RippleSet *set, unsigned slot)
{
    for (unsigned column = 0; column < set->columns; column++) {
        if (set->raised[column] == 0) {
            if (set->bumps[column] != 0) {
                draw_column(set, slot, column, true);
                set->timers[column] = RISE_COUNT;
                set->raised[column]++;
            }
        } else if (set->bumps[column] == 0 && --set->timers[column] == 0) {
            draw_column(set, slot, column, false);
            set->raised[column] = 0;
        }
        set->bumps[column] = 0;
    }
}

/*
 * @routine 0EBA:419 CallD400InBank12_0EBA, 0ECB:400 OnToD409_0ECB, 0ECB:409 RunRipple0ECB
 * WHAT IT DOES: Kind $31. In state 0, on, its 24 bumps and pressed marks cleared; then the ripple under the player and the columns'
 * steps.
 * WAITS: no.
 */
void stage9_kind_31(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        o->state++;
        for (unsigned i = 0; i < RIPPLE_COLUMNS_MAX; i++) {
            ripple_a.raised[i] = 0;
            ripple_a.bumps[i] = 0;
        }
        return;
    }
    ripple_under_player(&ripple_a, slot);
    step_columns(&ripple_a, slot);
}

/*
 * @routine 0EBA:42B CallD403InBank12_0EBA, 0ECB:403 OnToD6BA0ECB, 0ECB:6BA RunRippleB0ECB
 * WHAT IT DOES: Kind $33. In state 0 its record, its 20 bumps and pressed marks cleared; then as kind $31 with its own columns.
 * WAITS: no.
 */
void stage9_kind_33(unsigned slot)
{
    Object *o = &g.objects[slot];

    if (o->state == 0) {
        (void)object_load_record(slot);
        for (unsigned i = 0; i < ripple_b.columns; i++) {
            ripple_b.raised[i] = 0;
            ripple_b.bumps[i] = 0;
        }
        return;
    }
    ripple_under_player(&ripple_b, slot);
    step_columns(&ripple_b, slot);
}
