/*
 * player_terrain.c: Richter's questions about the ground, from his overlay: reads of the map at points around him, the five
 * columns under his feet, the floor and the wall the camera asks about before it moves him, the footing, the ledge and ladder
 * checks.
 *
 * Positions are the object's: the pixel's low byte along X, the whole pixel along Y, relative to the screen. A point is read through the stage (stage_tile_read);
 * what a read gives is the tile's answer and where in the tile the point lies (TerrainPoint). The probe columns' answers are kept
 * in g.column_hit, g.column_row and g.column_x (the original's RichterColumnHit, RichterColumnRow, RichterColumnX): the floor
 * checks and the state handlers read them after player_read_columns.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "player/player_internal.h"
#include "player/player_terrain.h"
#include "world/world.h"

enum {
    COLUMNS = 5,                        /* the probe columns under him */
    FLOOR_COLUMNS = 3,                  /* the first three of them are the floor's */
    BLOCKED_COLUMNS = 2,                /* the first two are the ledge's */
    BELOW_FEET = 0x16,                  /* the columns read this far below his position */
    BELOW_LOW = 0x12,                   /* the low ledge's read */
    BELOW_CHECK = 0x0E,                 /* the solid-under check's and the floor's second read */
    BELOW_SOLES = 0x1E,                 /* straight under his feet */
    FIRST_SCREEN_LAST_ROW = 0xFF,       /* the last row of the first screen down; a row past it is off that screen */
    TOP_OF_MAP_Y = 0x02,                /* where a lift above the top of the map leaves his Y */

    WALL_BIT = 0x02,                    /* the tile's answer: a wall */
    WALL_COLUMNS = 6,                   /* the wall probe's points down his side */
    WALL_FIRST_STANDING = 0, WALL_FIRST_CROUCHING = 3, WALL_FIRST_IN_AIR = 5,

    TILE_SOLID = 0x01,                  /* a tile to stand on */
    TILE_SLOPE = 0x80,                  /* the answer of a slope: counts as floor only for the first column */
    TILE_BLOCKS = 0x24,                 /* blocks him: a ledge's wall */
    TILE_BLOCK_ANY = 0x20,              /* a ledge whatever the pad says */
    TILE_FLOOR = 0x81,                  /* the bits of a floor */
    TILE_LADDER_BITS = 0x05,            /* the ladder check's: solid or ladder edge */

    PUSH_ON_FLOOR = 0x01,               /* g.player_push bit 0: the push carries him on the floor */
    PUSH_LIFTING = 0x20,                /* bit 5: the push lifts him */

    CAMERA_NO_LADDER = 0x01, CAMERA_LADDER = 0x18,
    LADDER_FIRST_REACH = 0x18, LADDER_STEP = 8, LADDER_LOWEST_Y = 0xB0
};

/* ---- reads of the map around him ---------------------------------------------------------------------------------------- */

/* What a read gives where nothing was read: no answer, the point's own bytes. */
static TerrainPoint nothing_read(uint8_t x, uint8_t row)
{
    TerrainPoint nothing = { 0, x, row };

    return nothing;
}

/*
 * @routine 01BB:6DD RichterReadBelow
 * WHAT IT DOES: Reads the terrain at X `x` and his Y low byte plus `dy`, on the first screen down: a row past it (the sum passes
 * 255) reads as nothing.
 * WAITS: no.
 */
TerrainPoint player_read_below(uint8_t x, uint8_t dy)
{
    /* player_terrain.c RichterReadBelow: the row is his Y's low byte plus dy; when the add carries (a sum past 255) nothing is read. */
    unsigned sum = (unsigned)object_px_y_in_screen(richter()) + dy;
    uint8_t row = (uint8_t)sum;

    if (world_way_down())               /* the ground goes on under the screen */
        return stage_tile_read(x, (uint16_t)(object_px_y(richter()) + dy));
    if (object_above_screen(richter()) && world_goes_on_above()) {      /* he has jumped over its top: only a stair's ground is there */
        if (object_px_y_signed(richter()) + dy < 0 && !world_way_up())
            return nothing_read(x, row);
        return stage_tile_read(x, (uint16_t)(object_px_y(richter()) + dy));
    }
    if (sum > FIRST_SCREEN_LAST_ROW)
        return nothing_read(x, row);
    return stage_tile_read(x, row);
}

/*
 * @routine 01BB:6D2 RichterReadAbove
 * WHAT IT DOES: Reads the terrain at X `x` and his Y low byte plus `dy`, a row that may lie above the map: when the add does not
 * carry the row is above the top and reads as nothing.
 * WAITS: no.
 */
TerrainPoint player_read_above(uint8_t x, uint8_t dy)
{
    /* RichterReadAbove: the Y high byte of the point is $FF plus the add's carry; only zero (the add carried) is read. */
    unsigned sum = (unsigned)object_px_y_in_screen(richter()) + dy;
    uint8_t row = (uint8_t)sum;

    if (world_way_up())                 /* and over it */
        return stage_tile_read(x, (uint16_t)(object_px_y(richter()) + dy - 0x100));
    if (sum <= FIRST_SCREEN_LAST_ROW)
        return nothing_read(x, row);
    return stage_tile_read(x, row);
}

/*
 * @routine 01BB:6EA RichterReadOnScreen
 * WHAT IT DOES: Reads the terrain at X `x` and his Y plus `dy`, the high byte of Y taken from his own, with the add's carry.
 * WAITS: no.
 */
TerrainPoint player_read_on_screen(uint8_t x, uint8_t dy)
{
    const Object *o = richter();
    unsigned y = (unsigned)object_px_y(o) + dy;

    return stage_tile_read(x, (uint16_t)y);
}

/*
 * @routine 01BB:6F4 RichterReadIfOnPage
 * WHAT IT DOES: Reads the terrain at a point unless the Y high byte just added is not zero. It is the wall probe's read; there
 * it is the `if` of player_wall's loop.
 * WAITS: no.
 */
static TerrainPoint read_if_on_page(uint8_t x, uint16_t y)
{
    if (y > FIRST_SCREEN_LAST_ROW)   /* RichterReadIfOnPage: the point's Y high byte is not zero */
        return nothing_read(x, (uint8_t)y);
    return stage_tile_read(x, y);
}

/*
 * @routine 01BB:6F9 RichterColumnOffset
 * WHAT IT DOES: Gives how far across a probe's column lies from his X, by column and by the way he faces.
 * WAITS: no.
 */
int8_t player_column_offset(unsigned column)
{
    return player_column_offset_at(column * 2 + richter()->facing_left);
}

/* One column's point read `below` rows under him: its offset from his X, then the read. */
static TerrainPoint column_point(unsigned column, uint8_t below)
{
    /* RichterReadColumns (read_five_columns): the point's X is the byte OBJ_X_LO plus the column's offset, wrapping in the byte; the
     * read is of the screen's own 256 columns. */
    uint8_t x = (uint8_t)(object_px_x_in_screen(richter()) + player_column_offset(column));

    return player_read_below(x, below);
}

/*
 * @routine 01BA:248 RichterReadUnderFeet
 * WHAT IT DOES: Reads the terrain straight under his feet, $1E below his position, at his own X.
 * WAITS: no.
 */
TerrainPoint player_read_under_feet(void)
{
    return player_read_below(object_px_x_in_screen(richter()), BELOW_SOLES);
}

/* ---- the five columns ------------------------------------------------------------------------------------------------- */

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
 * @routine 01BC:323 RichterReadColumns
 * WHAT IT DOES: Reads the five columns of terrain under Richter, for what the floor checks look at: the step the overlay makes
 * after he has moved. Each column's answer, how far down into its tile it read and how far across go to g.column_hit,
 * g.column_row and g.column_x.
 * WAITS: no.
 */
void player_read_columns(void)
{
    read_five_columns(BELOW_FEET);
}

/* ---- the wall --------------------------------------------------------------------------------------------------------- */

/*
 * @routine 01BC:367 RichterWallPushed
 * WHAT IT DOES: The wall probe's answer when a push holds him against that side: a wall as deep as the push says
 * (g.player_push_depth).
 * WAITS: no.
 */
static PlayerWallProbe wall_pushed(void)
{
    PlayerWallProbe probe = { true, false, g.player_push_depth };

    return probe;
}

/*
 * @routine 01BC:36E RichterWall
 * WHAT IT DOES: Asks whether Richter runs into a wall on one side (0 right, 1 left), and how deep: what pushes him that way counts
 * as a wall, and otherwise up to six points down his side are read, the first at 0 standing, 3 crouching, 5 in the air or
 * falling, each at the reach by side from his X and at his Y plus the column's height; a point's answer with bit 1 is a wall, as
 * deep as it read into its tile. With g.may_leave_top 1 it answers "barred" and reads nothing.
 * WAITS: no.
 */
PlayerWallProbe player_wall(uint8_t side)
{
    const Object *o = richter();
    PlayerWallProbe probe = { false, false, 0 };
    uint8_t x;
    unsigned column;

    if (g.may_leave_top == 1) {
        probe.barred = true;
        return probe;
    }
    if (g.player_push & player_wall_push_bit(side))
        return wall_pushed();
    x = (uint8_t)(object_px_x_in_screen(o) + player_wall_reach(side));
    if (o->state == STATE_AIR || o->state == STATE_FALL)
        column = WALL_FIRST_IN_AIR;
    else if (o->state == STATE_CROUCH)
        column = WALL_FIRST_CROUCHING;
    else
        column = WALL_FIRST_STANDING;
    for (; column < WALL_COLUMNS; column++) {
        int16_t lift = player_wall_lift(column);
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

/* ---- the floor --------------------------------------------------------------------------------------------------------- */

/* A floor was found: the push's floor bit comes off, and its lift bit too unless the push is carrying him up. */
static void floor_clears_push(void)
{
    g.player_push &= (uint8_t)~PUSH_ON_FLOOR;
    if (g.push_floor_depth >= 0 && g.push_y < 0)
        return;
    g.player_push &= (uint8_t)~PUSH_LIFTING;
}

/*
 * @routine 01BC:2BC RichterFloorOddScreen
 * WHAT IT DOES: The floor check's answer on an odd screen across: a floor at the first column, its depth cleared, as the floor
 * check finds one. Part of player_floor_check.
 * WAITS: no.
 */
static void floor_odd_screen(void)
{
    g.column_row[0] = 0;
    floor_clears_push();
}

/*
 * @routine 01BC:2C2 RichterFloorCheck
 * WHAT IT DOES: Says whether the columns read have a floor under Richter, and at which: on odd screens across, always at the
 * first, with its depth cleared. Otherwise bits $81 of the first three columns, but bit 7 alone (a slope) counts only for the
 * first. A push that was already carrying him on the floor counts too, and gives its depth (g.push_floor_depth) to the first
 * column. With no floor the push's floor and lift bits come off.
 * WAITS: no.
 */
bool player_floor_check(uint8_t *column)
{
    uint8_t found = 0;
    unsigned c;

    if (column != NULL)
        *column = 0;
    if (object_x_screen(richter()) % 2 != 0) {    /* an odd screen across */
        floor_odd_screen();
        return true;
    }
    for (c = 0; c < FLOOR_COLUMNS; c++) {
        uint8_t hit = (uint8_t)(g.column_hit[c] & TILE_FLOOR);

        if (hit != 0 && (!(hit & TILE_SLOPE) || c == 0)) {
            found = 1;
            if (column != NULL)
                *column = (uint8_t)c;
            floor_clears_push();
            break;
        }
    }
    if (found)
        return true;
    if (g.player_push & PUSH_ON_FLOOR) {
        g.column_row[0] = g.push_floor_depth;
        return true;
    }
    g.player_push &= (uint8_t)~PUSH_ON_FLOOR;
    g.player_push &= (uint8_t)~PUSH_LIFTING;
    return false;
}

/*
 * @routine 01BA:22F RichterSolidUnderColumn
 * WHAT IT DOES: Says whether one column of terrain, $0E below Richter, is solid: bit 0 of its answer, unless bit 7 (a slope) is
 * set.
 * WAITS: no.
 */
bool player_solid_under_column(unsigned column)
{
    uint8_t answer = (uint8_t)(column_point(column, BELOW_CHECK).answer & TILE_FLOOR);

    return answer != 0 && !(answer & TILE_SLOPE);
}

/*
 * @routine 01BC:085 RichterHasNoFooting
 * WHAT IT DOES: Says whether Richter has nothing to stand on: no floor found, or the column the floor was found at is solid
 * $0E below him (he is down inside it). He falls when it is true.
 * WAITS: no.
 */
bool player_has_no_footing(void)
{
    uint8_t column;

    if (!player_floor_check(&column))
        return true;
    return player_solid_under_column(column);
}

/* His Y less how deep a column read (a signed byte); a Y above the top of the map becomes 2. True when it was. */
static bool lift_out_of_floor(uint8_t depth)
{
    Object *o = richter();
    /* RichterLiftByColumn: the depth is signed (a negative one sign-extends into the high byte of the subtract); a result below zero
     * is above the top of the map. */
    int16_t y = (int16_t)(object_px_y(o) - (int16_t)(int8_t)depth);

    if (y < 0 && !world_goes_on_above()) {
        object_set_px_y(o, TOP_OF_MAP_Y);
        return true;
    }
    object_set_px_y(o, y);
    return false;
}

/*
 * @routine 01BC:280 RichterLiftByColumn
 * WHAT IT DOES: Lifts him out of the floor by how deep this column read, and not above the top of the map. The depth (g.column_row,
 * signed) is cleared.
 * WAITS: no.
 */
void player_lift_by_column(unsigned column)
{
    lift_out_of_floor(g.column_row[column]);
    g.column_row[column] = 0;
}

/*
 * @routine 01BC:27A RichterLandOnFloor
 * WHAT IT DOES: If there is a floor under him, lifts him out of it.
 * WAITS: no.
 */
bool player_land_on_floor(void)
{
    uint8_t column;

    if (!player_floor_check(&column))
        return false;
    player_lift_by_column(column);
    return true;
}

/*
 * @routine 01BC:3C1 RichterFloor
 * WHAT IT DOES: Asks whether Richter stands on a floor, and lifts him out of it by how deep the column read, but not above the top
 * of the map. It reads the columns and checks the floor; with a floor, the column is read once more $0E below him, and if that is
 * solid (not a slope) he is not lifted and it is no floor. A push that lifts him from below does not count as floor. With
 * g.may_leave_top not zero it is no floor at once.
 * WAITS: no.
 */
bool player_floor(void)
{
    uint8_t column, solid;
    TerrainPoint under;

    if (g.may_leave_top != 0)
        return false;
    player_read_columns();
    if (!player_floor_check(&column))
        return false;
    under = column_point(column, BELOW_CHECK);
    solid = (uint8_t)(under.answer & TILE_FLOOR);
    if (solid != 0 && !(solid & TILE_SLOPE))
        return false;
    if (lift_out_of_floor(g.column_row[column]))
        return true;
    return (g.player_push & PUSH_LIFTING) == 0;
}

/* ---- the pad's questions --------------------------------------------------------------------------------------------- */

/*
 * @routine 01BC:068 RichterUpHeld
 * WHAT IT DOES: Says whether the direction the record calls up is held (bit 6 of the pad: the one that crouches him).
 * WAITS: no.
 */
bool player_up_held(void)
{
    return (g.pad_held & PAD_UP_HELD) != 0;
}

/*
 * @routine 01BC:07E RichterJumpPressed
 * WHAT IT DOES: Says whether the jump button was newly pressed (bit 0 of the pad's new presses).
 * WAITS: no.
 */
bool player_jump_pressed(void)
{
    return (g.pad_pressed & PAD_JUMP_BIT) != 0;
}

/* ---- the ladder and the ledges ------------------------------------------------------------------------------------------ */

/*
 * @routine 01BC:093 RichterLadderCheck
 * @routine 01BC:0F2 RichterLadderPoint
 * WHAT IT DOES: Says whether there is something to climb down from here: looks downward from $18 below him, a tile at a time (8
 * pixels), for the first solid tile (bit 0) with the first look not already solid; then reads the point 8 above that tile, and
 * there is a way down when it holds neither bit 0 nor bit 2. The section's camera mode settles it in two cases (mode 1: no, mode
 * $18: yes); with his Y not on the first screen, or $B0 or lower on it, or the reach running past the first screen, it is no.
 * The point's Y is his own plus the reach (RichterLadderPoint), at his X.
 * WAITS: no.
 */
bool player_ladder_check(void)
{
    const Object *o = richter();
    unsigned reach = LADDER_FIRST_REACH;
    bool first = true;
    TerrainPoint point;

    if (g.camera_mode == CAMERA_NO_LADDER)
        return false;
    if (g.camera_mode == CAMERA_LADDER)
        return true;
    if (object_px_y(o) > FIRST_SCREEN_LAST_ROW || object_px_y_in_screen(o) >= LADDER_LOWEST_Y)
        return false;
    for (;;) {
        unsigned y = object_px_y_in_screen(o) + reach;

        if (y > FIRST_SCREEN_LAST_ROW)   /* RichterLadderCheck: the point's Y high byte (the add's carry) is not zero */
            return false;
        point = stage_tile_read(object_px_x_in_screen(o), (uint16_t)y);
        if (point.answer & TILE_SOLID) {
            if (first)
                return false;
            break;
        }
        reach += LADDER_STEP;
        if (reach > FIRST_SCREEN_LAST_ROW)   /* the reach's add carried */
            return false;
        first = false;
    }
    point = stage_tile_read(object_px_x_in_screen(o), (uint16_t)(object_px_y_in_screen(o) + reach - LADDER_STEP));
    return (point.answer & TILE_LADDER_BITS) == 0;
}

/*
 * @routine 01BC:06F RichterJumpOrClimb
 * WHAT IT DOES: Says whether jump was pressed and he may act on it: with the up direction held, only if there is a way down
 * (player_ladder_check). The latched buttons (g.forced_press_b) clear when it was pressed.
 * WAITS: no.
 */
bool player_jump_or_climb(void)
{
    if (!player_jump_pressed())
        return false;
    g.forced_press_b = 0;
    if (g.pad_held & PAD_UP_HELD)
        return player_ladder_check();
    return true;
}

/*
 * @routine 01BC:2AD RichterColumnsBlocked
 * WHAT IT DOES: Says which of the first two columns read holds a blocking tile (bits $24 of g.column_hit), or -1.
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
 * @routine 01BC:2FF RichterLowColumnsBlocked
 * WHAT IT DOES: Reads the two columns lowest under Richter ($12 below him) and says which of them blocks (bits $24 of its
 * answer), or -1. The blocking column's read is returned in `*point`.
 * WAITS: no.
 */
static int low_columns_blocked(TerrainPoint *point)
{
    int column;

    for (column = 0; column < BLOCKED_COLUMNS; column++) {
        *point = column_point((unsigned)column, BELOW_LOW);
        if (point->answer & TILE_BLOCKS)
            return column;
    }
    return -1;
}

/*
 * @routine 01BC:250 RichterLedgeLow
 * WHAT IT DOES: The ledge check's low half: the two low columns read; the first that blocks counts as a low ledge when its bit $20
 * is set or the direction held for an item is held (pad bit 4); else none, and the high half is looked at.
 * WAITS: no.
 */
static bool ledge_low(Ledge *ledge)
{
    TerrainPoint point;
    int column = low_columns_blocked(&point);

    if (column < 0)
        return false;
    if ((point.answer & TILE_BLOCK_ANY) == 0 && !(g.pad_held & PAD_DOWN_HELD))
        return false;
    ledge->kind = LEDGE_LOW;
    ledge->column = (uint8_t)column;
    ledge->edge_x = point.across;
    return true;
}

/*
 * @routine 01BC:264 RichterLedgeHigh
 * WHAT IT DOES: The ledge check's high half: the first two columns read; the first that blocks counts as a high ledge when its
 * bit $20 is set or the up direction is held (pad bit 6).
 * WAITS: no.
 */
static bool ledge_high(Ledge *ledge)
{
    int column = columns_blocked();

    if (column < 0)
        return false;
    if ((g.column_hit[column] & TILE_BLOCK_ANY) == 0 && !(g.pad_held & PAD_UP_HELD))
        return false;
    ledge->kind = LEDGE_HIGH;
    ledge->column = (uint8_t)column;
    return true;
}

/*
 * @routine 01BC:241 RichterLedgeCheck
 * WHAT IT DOES: Says whether a low or a high column in front of him gives him a ledge to take hold of, unless a push holds him on
 * the floor. The low half is looked at first.
 * WAITS: no.
 */
Ledge player_ledge_check(void)
{
    Ledge ledge = { LEDGE_NONE, 0, 0 };

    if (g.player_push & PUSH_ON_FLOOR)
        return ledge;
    if (!ledge_low(&ledge))
        ledge_high(&ledge);
    return ledge;
}
