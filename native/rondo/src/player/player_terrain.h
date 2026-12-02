/*
 * player_terrain.h: Richter's questions about the ground: the five columns under him, the wall and the floor the camera asks
 * about before it moves him, the footing, the ledge and the ladder checks, and the reads of the map at points around him.
 *
 * A point of the map is read through the stage (stage_tile_read below). What a read gives is the tile's answer (the attribute
 * of the tile, 0 where it has none, $81 where a slope handler adjusted the row) and where in the tile the point lies. The
 * original left those two in two bytes of scratch RAM; here they are the read's result.
 */
#ifndef RONDO_PLAYER_TERRAIN_H
#define RONDO_PLAYER_TERRAIN_H

#include <stdbool.h>
#include <stdint.h>

/* What a read of the map at a point gives. Where no read was made (the point lies off the map) `answer` is 0 and `across` and
   `down` are the point's own X and Y low bytes, as the original left them. */
typedef struct TerrainPoint {
    uint8_t answer;                     /* the tile's attribute: bit 0 solid, bit 1 wall or spike, bit 2 ladder edge, bit 5 ledge, $80 slope */
    uint8_t across;                     /* how many pixels into the tile the point lies, sideways (0 to 7) */
    uint8_t down;                       /* how many pixels into the tile the point lies, down (0 to 7), as a slope handler moved it */
} TerrainPoint;

/* ---- wanted from others ------------------------------------------------------------------------------------------- */

/* wanted (n-object, object/terrain.c): StageTileRead (the stage overlay's read at $8006): the map at the point (x, y), both
   relative to the screen (the scroll is added inside it). `answer` is what the original left in A, `across` what it left in
   zTemp00 (the pixel into the tile), `down` what it left in zTemp02 (the row in the tile, after the tile's handler). The
   original's points were 16-bit (zTemp00-01 and zTemp02-03). For the 13 overlays of probe_tile_read below it is that. */
TerrainPoint stage_tile_read(uint16_t x, uint16_t y);

/* wanted (n-data, the stage's loaded attribute data; the original's SaveBuffer): which attribute page serves the tiles of block
   `block` (0 to 7: bits 8 to 10 of a map entry): its number, or a byte with bit 7 set when the block has none. */
uint8_t stage_tile_block_page(unsigned block);
/* wanted (n-data): byte `index` of attribute page `page` (the original's RAM at ($7D + page) * 256 + index). */
uint8_t stage_tile_attribute(uint8_t page, uint8_t index);

/* ---- the camera's contract (object/camera.c: PlayerWall, PlayerFloor, PlayerMoved) -------------------------------------- */

typedef struct PlayerWallProbe {
    bool wall;                          /* a wall holds him on that side (found by the probe, or pushed against) */
    bool barred;                        /* g.may_leave_top is 1: the probe answers "1" and looks at nothing */
    uint8_t depth;                      /* with `wall`: how deep the wall is, in pixels (zTemp00 of the original) */
} PlayerWallProbe;

/* @routine 01BC:36E RichterWall (the overlay's $A021; PlayerWall in the camera): does he run into a wall on `side` (0 right, 1 left).
   The camera's first test is `.wall`; its test after it pushed him back from a wall (the original's "A is not 0") is
   `.wall || .barred`. */
PlayerWallProbe player_wall(uint8_t side);

/* @routine 01BC:3C1 RichterFloor (the overlay's $A024; PlayerFloor in the camera): reads the five columns, and if a floor is under
   him lifts him out of it (never above the top of the map, where Y becomes 2). True when he stands on a floor and is not being
   pushed up through it: the camera's test (the original's "A is not 0"). */
bool player_floor(void);

/* @routine 01BC:323 RichterReadColumns (the overlay's $A006; PlayerMoved in the camera, and the first step of every state's ground
   check): reads the five columns of terrain under him ($16 below his position) into g.column_hit, g.column_row and g.column_x. */
void player_read_columns(void);

/* @routine 01BC:31D RichterReadColumnsHigh: the same read $0B below him. Nothing in the record calls it. */
void player_read_columns_high(void);

/* ---- reads around him ----------------------------------------------------------------------------------------------- */

/* @routine 01BB:6F9 RichterColumnOffset: how far across the probe column `column` (0 to 4) lies from his X, by the way he
   faces. A signed byte (add it to X with wrap). */
uint8_t player_column_offset(unsigned column);

/* @routine 01BB:6DD RichterReadBelow: the map at X `x` and his Y low byte plus `dy`; nothing when the sum passes 255. */
TerrainPoint player_read_below(uint8_t x, uint8_t dy);
/* @routine 01BB:6D2 RichterReadAbove: the map at X `x` and his Y low byte plus `dy` (a signed byte, usually negative); nothing
   when the add does not carry, which is a row above the top of the map. */
TerrainPoint player_read_above(uint8_t x, uint8_t dy);
/* @routine 01BB:6EA RichterReadOnScreen: the map at X `x` and his full Y plus `dy` (an unsigned byte); always read. */
TerrainPoint player_read_on_screen(uint8_t x, uint8_t dy);
/* @routine 01BA:248 RichterReadUnderFeet: the map under his feet, $1E below his position, at his own X. */
TerrainPoint player_read_under_feet(void);

/* ---- the floor ------------------------------------------------------------------------------------------------------ */

/* @routine 01BC:2C2 RichterFloorCheck (with RichterFloorOddScreen 01BC:2BC): after player_read_columns, is there a floor under him,
   and at which column (*column, 0 to 2; may be NULL). On an odd screen across a floor is always found at column 0 with its depth
   cleared; a push that carries him on the floor counts too. Clears the push's floor and lift bits in g.player_push as it goes. */
bool player_floor_check(uint8_t *column);
/* @routine 01BA:22F RichterSolidUnderColumn: does column `column`, $0E below him, hold a solid tile (bit 0 and not bit 7). */
bool player_solid_under_column(unsigned column);
/* @routine 01BC:085 RichterHasNoFooting: after player_read_columns: no floor found, or the floor's column is solid $0E below him.
   True means he falls. */
bool player_has_no_footing(void);
/* @routine 01BC:280 RichterLiftByColumn: lifts him out of the floor by how deep column `column` read (g.column_row, signed),
   not above the top of the map (Y 2), and clears that depth. */
void player_lift_by_column(unsigned column);
/* @routine 01BC:27A RichterLandOnFloor: if there is a floor under him (player_floor_check), lifts him out of it
   (player_lift_by_column). True when there was a floor. */
bool player_land_on_floor(void);

/* ---- the pad's questions -------------------------------------------------------------------------------------------- */

/* @routine 01BC:068 RichterUpHeld: the direction the record calls up is held (pad bit 6: crouch). */
bool player_up_held(void);
/* @routine 01BC:07E RichterJumpPressed: the jump button was newly pressed (pad bit 0). */
bool player_jump_pressed(void);
/* @routine 01BC:06F RichterJumpOrClimb: jump was pressed and he may act on it: with the up direction held only if the ladder check
   finds a way down. Clears the latched buttons (g.forced_press_b) when pressed. */
bool player_jump_or_climb(void);

/* ---- ledges and the ladder ------------------------------------------------------------------------------------------ */

typedef enum LedgeKind { LEDGE_NONE, LEDGE_LOW, LEDGE_HIGH } LedgeKind;
typedef struct Ledge {
    LedgeKind kind;                     /* none; a low ledge (the original's zTemp01 0), or a high one (zTemp01 1) */
    uint8_t column;                     /* the column the ledge was found at (the original's X) */
    uint8_t edge_x;                     /* a low ledge: how far into its tile that column read sideways (zTemp00); else 0 */
} Ledge;

/* @routine 01BC:241 RichterLedgeCheck (with RichterLedgeLow 01BC:250 and RichterLedgeHigh 01BC:264): after player_read_columns, does a
   low or a high column in front of him give him a ledge to take hold of; none while a push holds him on the floor. */
Ledge player_ledge_check(void);

/* @routine 01BC:093 RichterLadderCheck (with RichterLadderPoint 01BC:0F2): is there something to climb down from here: looks down
   from $18 below him, a tile at a time, for the first solid tile and then at the point 8 above it. True when there is a way. */
bool player_ladder_check(void);

/* ---- the stage's probe boxes (player_probe_boxes.c) and the tile read of 13 overlays (player_tile_probe.c) ------------ */

#define PROBE_COLUMNS 4
/* One column of a probe box: where it lies from the object's position (16-bit offsets, two's complement), or that it is absent. */
typedef struct ProbeColumn {
    bool present;
    uint16_t dx;
    uint16_t dy;
} ProbeColumn;
/* One probe: four columns. A stage's table is an array of these indexed by the probe number (the original's table of words
   pointing at 16 bytes: per column X low, X high ($80: absent), Y low, Y high). */
typedef struct ProbeBox {
    ProbeColumn column[PROBE_COLUMNS];
} ProbeBox;

/* Reads the map at the four columns of probe `probe` of the stage's table around object `object` into g.tile_hit, g.tile_depth_x
   and g.tile_depth_y (the 13 ProbeBoxes* routines; tagged in player_probe_boxes.c). */
void terrain_probe_boxes(const ProbeBox *probes, unsigned probe, unsigned object);
/* The 13 ProbeBoxesFlagged* routines: terrain_probe_boxes, then a second look 8 pixels above each column that found floor. */
void terrain_probe_boxes_flagged(const ProbeBox *probes, unsigned probe, unsigned object);

/* @routine 05C0:191 ProbeTileRead9991: the map at the point (x, y), for the stages of those 13 overlays: see stage_tile_read. */
TerrainPoint probe_tile_read(uint16_t x, uint16_t y);

#endif
