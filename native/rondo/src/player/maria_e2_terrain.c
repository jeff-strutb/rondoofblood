/*
 * maria_e2_terrain.c: Maria's questions about the ground, from her overlay: reads of the map at points around her, the five
 * columns under her feet, the floor and the wall the camera asks about before it moves her, the footing, the ledge and ladder
 * checks, and her own probes of the marked columns.
 *
 * These are the twins of Richter's player_terrain.c: the same bodies with her tables, and these differences, each marked where it
 * is: three columns (not two) for what blocks and for the ledge; her wall probe starts its columns by her states; a lift past the
 * top of the map leaves her Y at 0 (his 2); her lift by a column leaves the depth as read (his clears it); her ledge's third
 * column counts only with the pad held.
 *
 * Positions are the object's pixel (object_px_x, object_px_y), relative to the screen. A point is read through the stage (stage_tile_read);
 * the probe columns' answers are kept in g.column_hit, g.column_row and g.column_x, as Richter's are.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "data/maria_tables.h"
#include "player/maria_e2.h"
#include "player/player_internal.h"
#include "world/world.h"

enum {
    COLUMNS = 5,                        /* the probe columns under her */
    FLOOR_COLUMNS = 3,                  /* the first three of them are the floor's */
    BLOCKED_COLUMNS = 3,                /* the first three are the ledge's (Richter's: two) */
    THIRD_COLUMN = 2,                   /* the one that counts for a ledge only with the pad */
    MARKED_COLUMNS = 3,                 /* the columns of her marked-floor probes */
    BELOW_FEET = 0x16,                  /* the columns read this far below her position */
    BELOW_LOW = 0x12,                   /* the low ledge's read */
    BELOW_CHECK = 0x0E,                 /* the solid-under check's and the floor's second read */
    BELOW_SOLES = 0x1E,                 /* straight under her feet */
    ABOVE_MARKED = 0xFC,                /* the marked-above probe's rows: 4 above her */
    BELOW_MARKED = 0x04,                /* the feet-marked probe's rows: 4 below her */
    TOP_OF_MAP_Y = 0x00,                /* where a lift above the top of the map leaves her Y (Richter's: 2) */

    WALL_BIT = 0x02,                    /* the tile's answer: a wall */
    WALL_COLUMNS = 6,                   /* the wall probe's points down her side */
    WALL_FIRST_STANDING = 0, WALL_FIRST_STATE_D = 2, WALL_FIRST_IN_AIR = 5,

    /* Her player states the wall probe tells apart (Richter's STATES end at 12; hers go on). */
    MARIA_STATE_AIR = 3, MARIA_STATE_FALL = 4, MARIA_STATE_D = 0x0D, MARIA_STATE_E = 0x0E, MARIA_STATE_F = 0x0F,

    TILE_SOLID = 0x01,                  /* a tile to stand on */
    TILE_MARKED = 0x02,                 /* the bit her marked-column probes look for */
    TILE_SLOPE = 0x80,                  /* the answer of a slope: counts as floor only for the first column */
    TILE_BLOCKS = 0x24,                 /* blocks her: a ledge's wall */
    TILE_BLOCK_ANY = 0x20,              /* a ledge whatever the pad says */
    TILE_FLOOR = 0x81,                  /* the bits of a floor */
    TILE_LADDER_BITS = 0x05,            /* the ladder check's: solid or ladder edge */

    PUSH_ON_FLOOR = 0x01,               /* g.player_push bit 0: the push carries her on the floor */
    PUSH_LIFTING = 0x20,                /* bit 5: the push lifts her */

    CAMERA_NO_LADDER = 0x01, CAMERA_LADDER = 0x18,
    LADDER_FIRST_REACH = 0x18, LADDER_STEP = 8, LADDER_LOWEST_Y = 0xB0
};

/* ---- reads of the map around her ---------------------------------------------------------------------------------------- */

/* What a read gives where nothing was read: no answer, the point's own bytes. */
static TerrainPoint nothing_read(uint8_t x, uint8_t row)
{
    TerrainPoint nothing = { 0, x, row };

    return nothing;
}

/*
 * @routine 01E0:20E MariaReadBelow
 * WHAT IT DOES: Reads the terrain at X `x` and her Y low byte plus `dy`, on the first screen down: a row past it (the sum passes
 * 255) reads as nothing.
 * WAITS: no.
 */
TerrainPoint maria_read_below(uint8_t x, uint8_t dy)
{
    unsigned sum = (unsigned)object_px_y_in_screen(richter()) + dy;
    uint8_t row = (uint8_t)sum;

    if (world_way_down())               /* the ground goes on under the screen */
        return stage_tile_read(x, (uint16_t)(object_px_y(richter()) + dy));
    if (object_above_screen(richter()) && world_goes_on_above()) {      /* he has jumped over its top: only a stair's ground is there */
        if (object_px_y_signed(richter()) + dy < 0 && !world_way_up())
            return nothing_read(x, row);
        return stage_tile_read(x, (uint16_t)(object_px_y(richter()) + dy));
    }
    if (sum > 0xFF)
        return nothing_read(x, row);
    return stage_tile_read(x, row);
}

/*
 * @routine 01E0:1F9 MariaReadAbove
 * WHAT IT DOES: Reads the terrain at X `x` and her Y low byte plus `dy`, a row that may lie above the map: when the add does not
 * carry the row is above the top and reads as nothing.
 * WAITS: no.
 */
TerrainPoint maria_read_above(uint8_t x, uint8_t dy)
{
    unsigned sum = (unsigned)object_px_y_in_screen(richter()) + dy;
    uint8_t row = (uint8_t)sum;

    if (world_way_up())                 /* and over it */
        return stage_tile_read(x, (uint16_t)(object_px_y(richter()) + dy - 0x100));
    if (sum <= 0xFF)
        return nothing_read(x, row);
    return stage_tile_read(x, row);
}

/*
 * @routine 01E0:204 MariaReadOnScreen
 * WHAT IT DOES: Reads the terrain at X `x` and her Y plus `dy`, the high byte of Y taken from her own, with the add's carry.
 * WAITS: no.
 */
TerrainPoint maria_read_on_screen(uint8_t x, uint8_t dy)
{
    const Object *o = richter();
    unsigned y = object_px_y(o) + dy;

    return stage_tile_read(x, (uint16_t)y);
}

/*
 * @routine 01E0:21B MariaReadIfOnPage
 * WHAT IT DOES: Reads the terrain at a point unless the Y high byte just added is not zero. It is the wall probe's read; there
 * it is the `if` of maria_wall's loop.
 * WAITS: no.
 */
static TerrainPoint read_if_on_page(uint8_t x, uint16_t y)
{
    if (y > 0xFF)
        return nothing_read(x, (uint8_t)y);
    return stage_tile_read(x, y);
}

/*
 * @routine 01E0:220 MariaColumnOffset
 * WHAT IT DOES: Gives how far across a probe's column lies from her X, by column and by the way she faces.
 * WAITS: no.
 */
int8_t maria_column_offset(unsigned column)
{
    return maria_column_across(column, richter()->facing_left);
}

/* One column's point read `below` rows under her: its offset from her X, then the read. */
static TerrainPoint column_point(unsigned column, uint8_t below)
{
    uint8_t x = (uint8_t)(object_px_x_in_screen(richter()) + maria_column_offset(column));

    return maria_read_below(x, below);
}

/*
 * @routine 01DE:1E2 MariaReadUnderFeet
 * WHAT IT DOES: Reads the terrain straight under her feet, $1E below her position, at her own X.
 * WAITS: no.
 */
TerrainPoint maria_read_under_feet(void)
{
    return maria_read_below(object_px_x_in_screen(richter()), BELOW_SOLES);
}

/* ---- the five columns -------------------------------------------------------------------------------------------------- */

static void read_five_columns(uint8_t below)
{
    unsigned column;

    for (column = 0; column < COLUMNS; column++) {
        TerrainPoint point = column_point(column, below);

        g.column_hit[column] = point.answer;
        g.column_row[column] = point.down;
        g.column_x[column] = point.across;
    }
}

/*
 * @routine 01E0:63F MariaReadColumns
 * WHAT IT DOES: Reads the five columns of terrain under Maria, for what the floor checks look at: the step the overlay makes after
 * she has moved. Each column's answer, how far down into its tile it read and how far across go to g.column_hit, g.column_row and
 * g.column_x.
 * WAITS: no.
 */
void maria_read_columns(void)
{
    read_five_columns(BELOW_FEET);
}

/* ---- the wall ----------------------------------------------------------------------------------------------------------- */

/*
 * @routine 01E0:683 MariaWallPushed
 * WHAT IT DOES: The wall probe's answer when a push holds her against that side: a wall as deep as the push says
 * (g.player_push_depth).
 * WAITS: no.
 */
static PlayerWallProbe wall_pushed(void)
{
    PlayerWallProbe probe = { true, false, g.player_push_depth };

    return probe;
}

/* The column the wall probe starts at by her state: in the air (3, 4) and in her states $0E and $0F the 5th, in her state $0D the
   3rd, else the first. (Richter's: the air 5th, crouching 3rd.) */
static unsigned wall_first_column(uint8_t state)
{
    if (state == MARIA_STATE_AIR || state == MARIA_STATE_FALL || state == MARIA_STATE_F || state == MARIA_STATE_E)
        return WALL_FIRST_IN_AIR;
    if (state == MARIA_STATE_D)
        return WALL_FIRST_STATE_D;
    return WALL_FIRST_STANDING;
}

/*
 * @routine 01E0:68A MariaWall
 * WHAT IT DOES: Asks whether Maria runs into a wall on one side (0 right, 1 left), and how deep: what pushes her that way counts
 * as a wall, and otherwise up to six points down her side are read, the first at 0 normally, 2 in her state $0D, 5 in the air,
 * falling or in her states $0E and $0F, each at the reach by side from her X and at her Y plus the column's height; a point's
 * answer with bit 1 is a wall, as deep as it read into its tile. With g.may_leave_top 1 it answers "barred" and reads nothing.
 * WAITS: no.
 */
PlayerWallProbe maria_wall(uint8_t side)
{
    const Object *o = richter();
    PlayerWallProbe probe = { false, false, 0 };
    uint8_t x;
    unsigned column;

    if (g.may_leave_top == 1) {
        probe.barred = true;
        return probe;
    }
    if (g.player_push & maria_wall_push_bits(side))
        return wall_pushed();
    x = (uint8_t)(object_px_x_in_screen(o) + maria_wall_reach(side));
    for (column = wall_first_column(o->state); column < WALL_COLUMNS; column++) {
        int16_t lift = maria_wall_lift(column);
        uint16_t y = (uint16_t)((object_above_screen(o) && world_goes_on_above() ? 0 : object_px_y(o)) + lift);  /* over the screen's top the walls go on */
        TerrainPoint point = read_if_on_page(x, y);

        if (point.answer & WALL_BIT) {
            probe.wall = true;
            probe.depth = point.across;
            return probe;
        }
    }
    return probe;
}

/* ---- the floor ---------------------------------------------------------------------------------------------------------- */

/* A floor was found: the push's floor bit comes off, and its lift bit too unless the push is carrying her up. */
static void floor_clears_push(void)
{
    g.player_push &= (uint8_t)~PUSH_ON_FLOOR;
    if (g.push_floor_depth >= 0 && g.push_y < 0)
        return;
    g.player_push &= (uint8_t)~PUSH_LIFTING;
}

/*
 * @routine 01E0:5D8 MariaFloorOddScreen
 * WHAT IT DOES: The floor check's answer on an odd screen across: a floor at the first column, its depth cleared, as the floor
 * check finds one. Part of maria_floor_check.
 * WAITS: no.
 */
static void floor_odd_screen(void)
{
    g.column_row[0] = 0;
    floor_clears_push();
}

/*
 * @routine 01E0:5DE MariaFloorCheck
 * WHAT IT DOES: Says whether the columns read have a floor under Maria, and at which: on odd screens across, always at the
 * first, with its depth cleared. Otherwise bits $81 of the first three columns, but bit 7 alone (a slope) counts only for the
 * first. A push that was already carrying her on the floor counts too, and gives its depth (g.push_floor_depth) to the first
 * column. With no floor the push's floor and lift bits come off.
 * WAITS: no.
 */
bool maria_floor_check(uint8_t *column)
{
    unsigned c;

    if (column != NULL)
        *column = 0;
    if (object_x_screen(richter()) & 1) {
        floor_odd_screen();
        return true;
    }
    for (c = 0; c < FLOOR_COLUMNS; c++) {
        uint8_t hit = (uint8_t)(g.column_hit[c] & TILE_FLOOR);

        if (hit != 0 && (!(hit & TILE_SLOPE) || c == 0)) {
            if (column != NULL)
                *column = (uint8_t)c;
            floor_clears_push();
            return true;
        }
    }
    if (g.player_push & PUSH_ON_FLOOR) {
        g.column_row[0] = g.push_floor_depth;
        return true;
    }
    g.player_push &= (uint8_t)~PUSH_ON_FLOOR;
    g.player_push &= (uint8_t)~PUSH_LIFTING;
    return false;
}

/*
 * @routine 01DE:1C9 MariaSolidUnderColumn
 * WHAT IT DOES: Says whether one column of terrain, $0E below Maria, is solid: bit 0 of its answer, unless bit 7 (a slope) is
 * set.
 * WAITS: no.
 */
bool maria_solid_under_column(unsigned column)
{
    uint8_t answer = (uint8_t)(column_point(column, BELOW_CHECK).answer & TILE_FLOOR);

    return answer != 0 && !(answer & TILE_SLOPE);
}

/*
 * @routine 01E0:390 MariaHasNoFooting
 * WHAT IT DOES: Says whether Maria has nothing to stand on: no floor found, or the column the floor was found at is solid $0E
 * below her (she is down inside it). She falls when it is true.
 * WAITS: no.
 */
bool maria_has_no_footing(void)
{
    uint8_t column;

    if (!maria_floor_check(&column))
        return true;
    return maria_solid_under_column(column);
}

/* Her Y less how deep a column read (a signed byte); a Y above the top of the map becomes TOP_OF_MAP_Y. True when it was. */
static bool lift_out_of_floor(uint8_t depth)
{
    Object *o = richter();
    int16_t y = (int16_t)(object_px_y(o) - (int16_t)(int8_t)depth);

    if (y < 0 && !world_goes_on_above()) {
        object_set_px_y(o, TOP_OF_MAP_Y);
        return true;
    }
    object_set_px_y(o, y);
    return false;
}

/*
 * @routine 01E0:5A4 MariaLiftByColumn
 * WHAT IT DOES: Lifts Maria out of the floor by how deep this column read, and not above the top of the map, where her Y is put at
 * 0. Unlike Richter's, the depth (g.column_row, signed) is left as it was read.
 * WAITS: no.
 */
void maria_lift_by_column(unsigned column)
{
    lift_out_of_floor(g.column_row[column]);
}

/*
 * @routine 01E0:59E MariaLandOnFloor
 * WHAT IT DOES: If there is a floor under her, lifts her out of it.
 * WAITS: no.
 */
bool maria_land_on_floor(void)
{
    uint8_t column;

    if (!maria_floor_check(&column))
        return false;
    maria_lift_by_column(column);
    return true;
}

/*
 * @routine 01E0:6E5 MariaFloor
 * WHAT IT DOES: Asks whether Maria stands on a floor, and lifts her out of it by how deep the column read, but not above the top
 * of the map (her Y becomes 0 there; Richter's becomes 2). It reads the columns and checks the floor; with a floor, the column is
 * read once more $0E below her, and if that is solid (not a slope) she is not lifted and it is no floor. A push that lifts her from
 * below does not count as floor. With g.may_leave_top not zero it is no floor at once.
 * WAITS: no.
 */
bool maria_floor(void)
{
    uint8_t column, solid;
    TerrainPoint under;

    if (g.may_leave_top != 0)
        return false;
    maria_read_columns();
    if (!maria_floor_check(&column))
        return false;
    under = column_point(column, BELOW_CHECK);
    solid = (uint8_t)(under.answer & TILE_FLOOR);
    if (solid != 0 && !(solid & TILE_SLOPE))
        return false;
    if (lift_out_of_floor(g.column_row[column]))
        return true;
    return (g.player_push & PUSH_LIFTING) == 0;
}

/* ---- the pad's questions ----------------------------------------------------------------------------------------------- */

/*
 * @routine 01E0:373 MariaUpHeld
 * WHAT IT DOES: Says whether the direction the record calls up is held (bit 6 of the pad: the one that crouches her).
 * WAITS: no.
 */
bool maria_up_held(void)
{
    return (g.pad_held & PAD_UP_HELD) != 0;
}

/*
 * @routine 01E0:389 MariaJumpPressed
 * WHAT IT DOES: Says whether the jump button was newly pressed (bit 0 of the pad's new presses).
 * WAITS: no.
 */
bool maria_jump_pressed(void)
{
    return (g.pad_pressed & PAD_JUMP_BIT) != 0;
}

/* ---- the ladder and the ledges ---------------------------------------------------------------------------------------- */

/*
 * @routine 01E0:39E MariaLadderCheck
 * @routine 01E0:3FD MariaLadderPoint
 * WHAT IT DOES: Says whether there is something to climb down from here: looks downward from $18 below her, a tile at a time (8
 * pixels), for the first solid tile (bit 0) with the first look not already solid; then reads the point 8 above that tile, and
 * there is a way down when it holds neither bit 0 nor bit 2. The section's camera mode settles it in two cases (mode 1: no, mode
 * $18: yes); with her Y not on the first screen, or $B0 or lower on it, or the reach running past the first screen, it is no.
 * The point's Y is her own plus the reach (MariaLadderPoint), at her X.
 * WAITS: no.
 */
bool maria_ladder_check(void)
{
    const Object *o = richter();
    unsigned reach = LADDER_FIRST_REACH;
    bool first = true;
    TerrainPoint point;

    if (g.camera_mode == CAMERA_NO_LADDER)
        return false;
    if (g.camera_mode == CAMERA_LADDER)
        return true;
    if (object_px_y(o) >= 0x100 || object_px_y_in_screen(o) >= LADDER_LOWEST_Y)
        return false;
    for (;;) {
        unsigned y = object_px_y_in_screen(o) + reach;

        if (y > 0xFF)
            return false;
        point = stage_tile_read(object_px_x_in_screen(o), (uint16_t)y);
        if (point.answer & TILE_SOLID) {
            if (first)
                return false;
            break;
        }
        reach += LADDER_STEP;
        if (reach > 0xFF)
            return false;
        first = false;
    }
    point = stage_tile_read(object_px_x_in_screen(o), (uint16_t)(object_px_y_in_screen(o) + reach - LADDER_STEP));
    return (point.answer & TILE_LADDER_BITS) == 0;
}

/*
 * @routine 01E0:5C9 MariaColumnsBlocked
 * WHAT IT DOES: Says which of the first three columns read holds a blocking tile (bits $24 of g.column_hit), or -1.
 * WAITS: no.
 */
static int columns_blocked(void)
{
    int column;

    for (column = 0; column < BLOCKED_COLUMNS; column++) {
        if (g.column_hit[column] & TILE_BLOCKS)
            return column;
    }
    return -1;
}

/*
 * @routine 01E0:61B MariaLowColumnsBlocked
 * WHAT IT DOES: Reads the three columns lowest under Maria ($12 below her) and says which of them blocks (bits $24 of its
 * answer), or -1. The last column read is returned in `*point` (the blocking one when there is one).
 * WAITS: no.
 */
int maria_low_columns_blocked(TerrainPoint *point)
{
    int column;

    for (column = 0; column < BLOCKED_COLUMNS; column++) {
        *point = column_point((unsigned)column, BELOW_LOW);
        if (point->answer & TILE_BLOCKS)
            return column;
    }
    return -1;
}

/* A blocking column counts when its bit $20 is set, except the third (her compare with 2 ends equal there), or else when the pad
   holds the direction `pad_bit`. */
static bool column_counts(uint8_t answer, int column, uint8_t pad_bit)
{
    if ((answer & TILE_BLOCK_ANY) != 0 && column != THIRD_COLUMN)
        return true;
    return (g.pad_held & pad_bit) != 0;
}

/*
 * @routine 01E0:574 MariaLedgeLow
 * WHAT IT DOES: The ledge check's low half: the three low columns read; the first that blocks counts as a low ledge when its bit
 * $20 is set (not for the third column) or the direction held for an item is held (pad bit 4); else none, and the high half is
 * looked at.
 * WAITS: no.
 */
static bool ledge_low(Ledge *ledge)
{
    TerrainPoint point;
    int column = maria_low_columns_blocked(&point);

    if (column < 0)
        return false;
    if (!column_counts(point.answer, column, PAD_DOWN_HELD))
        return false;
    ledge->kind = LEDGE_LOW;
    ledge->column = (uint8_t)column;
    ledge->edge_x = point.across;
    return true;
}

/*
 * @routine 01E0:588 MariaLedgeHigh
 * WHAT IT DOES: The ledge check's high half: the first three columns read; the first that blocks counts as a high ledge when its
 * bit $20 is set (not for the third column) or the up direction is held (pad bit 6).
 * WAITS: no.
 */
static bool ledge_high(Ledge *ledge)
{
    int column = columns_blocked();

    if (column < 0)
        return false;
    if (!column_counts(g.column_hit[column], column, PAD_UP_HELD))
        return false;
    ledge->kind = LEDGE_HIGH;
    ledge->column = (uint8_t)column;
    return true;
}

/*
 * @routine 01E0:565 MariaLedgeCheck
 * WHAT IT DOES: Says whether a low or a high column in front of her gives her a ledge to take hold of, unless a push holds her on
 * the floor. The low half is looked at first.
 * WAITS: no.
 */
Ledge maria_ledge_check(void)
{
    Ledge ledge = { LEDGE_NONE, 0, 0 };

    if (g.player_push & PUSH_ON_FLOOR)
        return ledge;
    if (!ledge_low(&ledge))
        ledge_high(&ledge);
    return ledge;
}

/* ---- her own marked-column probes --------------------------------------------------------------------------------------- */

/* The first of her three columns whose read `rows` from her has the tile's bit 2, or -1. Above her (`above`) each column's offset
   is first nudged a pixel toward her middle (toward zero), and a row above the top of the map reads as nothing. */
static int marked_column(bool above, uint8_t rows)
{
    int column;

    for (column = 0; column < MARKED_COLUMNS; column++) {
        int8_t offset = maria_column_offset((unsigned)column);
        uint8_t x;
        TerrainPoint point;

        if (above && offset != 0)
            offset = (int8_t)(offset < 0 ? offset + 1 : offset - 1);
        x = (uint8_t)(object_px_x_in_screen(richter()) + offset);
        point = above ? maria_read_above(x, rows) : maria_read_below(x, rows);
        if (point.answer & TILE_MARKED)
            return column;
    }
    return -1;
}

/*
 * @routine 01E0:325 MariaMarkedAbove
 * WHAT IT DOES: Reads her three columns four rows above her, each a pixel nearer her middle, and says whether one has the tile's
 * bit $02.
 * WAITS: no.
 */
bool maria_marked_above(void)
{
    return marked_column(true, ABOVE_MARKED) >= 0;
}

/*
 * @routine 01E0:34B MariaFeetMarked
 * WHAT IT DOES: Reads her three columns four rows below her and notes in g.feet_on_mark whether one has the tile's bit $02 (1),
 * or none does (0). Gives the same answer.
 * WAITS: no.
 */
bool maria_feet_marked(void)
{
    g.feet_on_mark = false;
    if (marked_column(false, BELOW_MARKED) < 0)
        return false;
    g.feet_on_mark = true;
    return true;
}

/*
 * @routine 01E0:36F MariaUpOrMarkedAbove
 * WHAT IT DOES: Says whether a column above her has the tile's bit $02, or else whether up is held.
 * WAITS: no.
 */
bool maria_up_or_marked_above(void)
{
    return maria_marked_above() || maria_up_held();
}
