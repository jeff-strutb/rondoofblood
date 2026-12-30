/*
 * rooms.c: the joined maps (rooms.h). Stage 1 (the original's stages $02, $82 and $83): the burning field, the town's four rooms, one
 * above another, the street beyond them and the courtyard it leads to; and, under the street, the shaft and the bridge that the town's
 * lower hall leads to. The town's rows are 256 dots apart in the original's level and 224 in the world, the height the original shows of
 * each: the stairs then run on in one line from room to room. The others stand where the floor he walks out on goes on.
 */
#include <stddef.h>

#include "world/rooms.h"
#include "world/smoke.h"
#include "world/stage1_art.h"

enum { STAGE1_TOWN, STAGE1_COURTYARD, STAGE1_UNDER };

static const StageId stage1_stages[] = {
    [STAGE1_TOWN] = STAGE_ID_INIT(1, false, false, false),              /* $02 */
    [STAGE1_COURTYARD] = STAGE_ID_INIT(1, false, true, false),          /* $82 */
    [STAGE1_UNDER] = STAGE_ID_INIT(1, true, true, false),               /* $83 */
};

#define COUNT(table) (sizeof (table) / sizeof (table)[0])

#define ROW 224                         /* a room's height */
#define FIELD_JOIN 96                   /* the ground between two rooms that the original left out: the field's last and the town's first, */
#define COURT_JOIN 128                  /* and the street's last and the courtyard's first */
#define TOWN_X (1024 + FIELD_JOIN)
#define FIELD_Y (ROW - 8)               /* its floor is 8 dots lower on the screen than the town's: in the world the two are one */
#define STREET_X (TOWN_X + 1024)
#define COURTYARD_X (STREET_X + 1280 + COURT_JOIN)
#define COURTYARD_Y (ROW - 24)          /* its floor is 24 dots lower on the screen than the street's end */
#define SHAFT_HEIGHT (256 + ROW)

static const Room stage1_rooms[STAGE1_ROOMS] = {
    [ROOM_FIELD] = { STAGE1_TOWN, PART_ABOVE, 0, 0, 0, 0x000, 0x000, 1024, ROW, 0, FIELD_Y },
    [ROOM_TOWN_WEST] = { STAGE1_TOWN, PART_ABOVE, 1, 1, 1, 0x000, 0x100, 256, ROW, TOWN_X, ROW },
    [ROOM_TOWN_UPPER] = { STAGE1_TOWN, PART_ABOVE, 1, 1, 3, 0x000, 0x000, 1024, ROW, TOWN_X, 0 },
    [ROOM_TOWN_EAST] = { STAGE1_TOWN, PART_ABOVE, 1, 1, 5, 0x100, 0x100, 768, ROW, TOWN_X + 256, ROW },
    [ROOM_TOWN_LOWER] = { STAGE1_TOWN, PART_ABOVE | PART_BELOW, 1, 1, 7, 0x000, 0x200, 1024, ROW, TOWN_X, 2 * ROW },
    [ROOM_CORRIDOR] = { STAGE1_TOWN, PART_ABOVE, 2, 2, 2, 0x200, 0x100, 1280, ROW, STREET_X, ROW },
    [ROOM_COURTYARD] = { STAGE1_COURTYARD, PART_ABOVE, 0, 0, 0, 0x000, 0x000, 768, ROW, COURTYARD_X, COURTYARD_Y },
    [ROOM_SHAFT] = { STAGE1_UNDER, PART_BELOW, 0, 0, 0, 0x000, 0x000, 256, SHAFT_HEIGHT, STREET_X, ROW },
    [ROOM_BRIDGE] = { STAGE1_UNDER, PART_BELOW, 0, 1, 1, 0x100, 0x000, 512, ROW, STREET_X + 256, ROW },
};

#define ANY_HEIGHT -0x4000, 0x4000
#define FLOOR_Y (ROW + 0xB8)            /* the town's floors at its ends, the street's and the courtyard's, all one in the world */
#define TOWER_WIDTH 64                  /* a gatehouse is so wide, */
#define TOWER_WALL (ROW - 16 - BARS_HEIGHT - 8)     /* and its wall so high over the arch in it */
#define BRIDGE_TOWER_WIDTH 96
#define DOOR 64                         /* a gate's height */
#define HALL_FLOOR (2 * ROW + 0xD0)
#define BRIDGE_FLOOR (ROW + 0x80)
#define REACHES 48                      /* how far above and below a gate's own height the way through it is his: a jump in it is in it */

static const Passage stage1_passages[] = {
    [PASSAGE_FIELD_TOWN] = { ROOM_FIELD, ROOM_TOWN_WEST, false, false, 1024 + FIELD_JOIN / 2, ANY_HEIGHT, 1024 - 32, TOWN_X + 32, { 0, 0, 0, 0 } },
    [PASSAGE_TOWN_STREET] = { ROOM_TOWN_EAST, ROOM_CORRIDOR, true, false, STREET_X, ANY_HEIGHT, STREET_X, STREET_X,
      { STREET_X - 16, FLOOR_Y - DOOR, STREET_X + 8, FLOOR_Y } },
    [PASSAGE_STREET_COURTYARD] = { ROOM_CORRIDOR, ROOM_COURTYARD, false, true, COURTYARD_X, ANY_HEIGHT, COURTYARD_X - COURT_JOIN - 64, COURTYARD_X + 64,
      { COURTYARD_X - 16, FLOOR_Y - BARS_HEIGHT, COURTYARD_X, FLOOR_Y } },
    [PASSAGE_HALL_SHAFT] = { ROOM_TOWN_LOWER, ROOM_SHAFT, true, false, STREET_X, HALL_FLOOR - DOOR - REACHES, HALL_FLOOR + REACHES, STREET_X - 64, STREET_X + 64,
      { STREET_X - 16, HALL_FLOOR - DOOR, STREET_X + 8, HALL_FLOOR } },
    [PASSAGE_SHAFT_BRIDGE] = { ROOM_SHAFT, ROOM_BRIDGE, true, true, STREET_X + 256, BRIDGE_FLOOR - DOOR - REACHES, BRIDGE_FLOOR, STREET_X + 256, STREET_X + 256,
      { STREET_X + 240, BRIDGE_FLOOR - DOOR, STREET_X + 256, BRIDGE_FLOOR } },
};

#define STANDS 22                       /* his own place is so far above the ground he stands on */

_Static_assert(COUNT(stage1_passages) <= MAP_PASSAGES, "the map has more ways across than are kept");

static const Drop stage1_drops[] = {
    { ROOM_TOWN_UPPER, ROOM_TOWN_WEST, TOWN_X + 40, TOWN_X + 200, true, 0xB0 - STANDS, ROW + 0x40 - STANDS },
    { ROOM_TOWN_UPPER, ROOM_TOWN_EAST, TOWN_X + 800, TOWN_X + 950, true, 0xB0 - STANDS, ROW + 0x40 - STANDS },
    { ROOM_TOWN_EAST, ROOM_TOWN_LOWER, TOWN_X + 0x140, TOWN_X + 0x1E0, false, 0, 0 },
};

static const Ground stage1_grounds[] = {
    { { 1024, FLOOR_Y + 8, TOWN_X, FLOOR_Y + 32 }, GROUND_SOLID },
    { { COURTYARD_X - COURT_JOIN, FLOOR_Y, COURTYARD_X, FLOOR_Y + 32 }, GROUND_SOLID },
    { { COURTYARD_X - TOWER_WIDTH, -ROW, COURTYARD_X, FLOOR_Y - BARS_HEIGHT }, GROUND_SOLID },     /* the gatehouse's wall, over the way through it */
};

/* ---- the scenery past the rooms' edges ----
   Where the original's own wall closes a room, with its doorway, it is the join. Elsewhere one room's art goes over into the next one's:
   fires, skies and floors into each other, and a building of the one to a broken end in the other. */
#define SIDE 224                        /* wider than the picture's margin at its widest */
#define SLIDE 512                       /* what the view passes on its way from room to room */

/* The upper street ends at a corner post, high over the field on the left and over the street below on the right: past it is the burning
   sky, which on the right darkens down into the street's own. */
static const Piece upper_left[] = { { -28, 0, 28, 28, 32, 0, 4, 12 } };
static const Piece upper_right[] = { { 128, 0, 28, 28, 32, 0, 4, 12 } };
/* Between the field and the town the view passes the foot of the upper street: the town's own sky is there, not the windows of the street. */
static const Piece upper_foot[] = { { 0, 31, 4, 1, 0, 33, 4, 1 } };
/* The field goes on to the left, behind the horses, and to the right up to the town. The burning city behind it passes slower than the field
   does, and the original drew no more of it than its own screen came to see: a wide picture sees past both its ends. */
#define FIELD_CITY 80                   /* it is so many tiles long */
static const Piece field_far[] = {
    { -28, 0, 28, 8, 18, 0, 28, 8 }, { FIELD_CITY, 0, 16, 8, 48, 0, 16, 8 },
    { -28, 8, 28, 20, 12, 8, 4, 20 }, { 128, 8, 12, 20, 100, 8, 4, 20 },
};
/* Out of the field into the town: the field's hill and grass go on behind the first house of the town, which burns. It stands higher than the
   ones after it: the ridge, which is further off than the house and passes at half its pace, and the place where the one's sky goes over
   into the other's are both behind its wall. Its end towards the field and its top are broken away (smoke.h), and the paving before it breaks
   up in the grass. */
static const Piece field_under[] = { { -28, 28, 168, 1, 100, 27, 4, 1 } };
static const Piece town_fire[] = { { -12, 31, 12, 1, 0, 33, 4, 1 }, { -12, 32, 12, 8, 0, 32, 4, 8 } };
static const Piece burning_house[] = { { -8, 33, 8, 8, 0, 41, 4, 4 }, { -8, 41, 8, 13, 0, 41, 4, 13 }, { -8, 54, 8, 2, 0, 54, 4, 2 } };
static const Piece town_paving[] = { { -6, 56, 6, 4, 0, 56, 4, 4 } };
static const int16_t house_edge[] = {     /* brick by brick, a course of two lines at a time */
    -43, -41, -43, -43, -45, -45, -47, -45, -48, -48, -52, -50, -51, -51, -54, -54,
    -59, -59, -57, -57, -59, -57, -60, -60, -57, -55, -58, -58, -60, -58, -55, -53,
    -60, -58, -55, -55, -55, -55, -60, -60, -55, -53, -53, -53, -55, -55, -52, -52,
    -61, -59, -61, -59, -63, -63, -58, -56, -58, -56, -63, -61, -63, -63, -60, -60,
    -63, -61, -61, -61, -60, -58, -60, -60, -53, -53, -60, -60, -60, -58, -61, -61,
    -61, -61, -60, -58, -59, -57, -60, -60,
};
static const int16_t paving_edge[] = { -28, -28, -36, -40, -34, -44, -38, -48 };
/* Where the town's sky and its burning roof line begin: behind the smoke and the flames drawn there (smoke.h), line by line. */
static const int16_t fire_edge[] = {
    -38, -39, -39, -40, -40, -41, -41, -42, -42, -43, -43, -44, -44, -45, -45, -46, -46, -47, -47, -48, -48, -49, -49, -50, -50, -50, -51, -51,
    -51, -51, -51, -51, -49, -46, -50, -45,
};
static const Blend fire_blend = { .backdrop = true, .edge = fire_edge, .edge_lines = 2, .edge_count = COUNT(fire_edge), .edge_y = 248 };
static const Blend house_blend = { .edge = house_edge, .edge_lines = 2, .edge_count = COUNT(house_edge), .edge_y = 272,
                                   .crest = house_crest, .crest_dots = HOUSE_CREST_DOTS, .crest_count = HOUSE_CREST_COUNT, .crest_x = HOUSE_CREST_X };
static const Blend paving_blend = { .edge = paving_edge, .edge_lines = 4, .edge_count = COUNT(paving_edge), .edge_y = 448 };
/* The rock the town stands on: left of the lower hall, over it where the shaft is climbed beside it, and under its floor. */
static const Piece hall_left[] = { { -28, 64, 28, 28, 0, 64, 4, 4 } };
static const Piece hall_over[] = { { 64, 36, 64, 28, 124, 64, 4, 4 } };
static const Piece hall_under[] = { { 64, 92, 64, 2, 0, 66, 4, 2 }, { 64, 94, 64, 2, 0, 64, 4, 2 } };
static const Piece shaft_right[] = {
    { 32, 28, 2, 28, 30, 0, 2, 4 }, { 34, 28, 26, 28, 28, 0, 4, 4 }, { 32, 56, 28, 4, 24, 56, 4, 4 },
};
/* The sky over the street, where the courtyard's view is higher. */
static const Piece street_over[] = { { 64, 4, 160, 28, 216, 32, 1, 1 } };
static const Blend street_over_blend = { .backdrop = true, .fade_from = 0x100 - 176, .fade_to = 0x100 - 24, .fade_down = true };
/* Between the street and the courtyard stands a gatehouse of the courtyard's own stone. The burning street goes on to it on the one side, the
   night begins behind it on the other, and each keeps the pace of its own distances. */
static const Piece street_sky[] = { { 224, 28, 16, 28, 216, 32, 1, 1 } };
static const Piece street_on[] = { { 224, 55, 16, 5, 206, 55, 8, 5 } };
static const Blend street_blend = { .map_goes_on = true };
/* The courtyard's sky and the wall far behind it hardly move, and the original drew no more of them than its own screen came to see. */
static const Piece court_far[] = {
    { 40, 38, 40, 6, 8, 38, 8, 6 }, { -32, 38, 32, 6, 8, 38, 8, 6 },
    { 48, 44, 32, 4, 8, 44, 8, 4 }, { -32, 44, 32, 4, 8, 44, 8, 4 },
};
static const Piece court_under[] = { { 0, 28, 128, 2, 2, 26, 8, 2 }, { 0, 30, 128, 1, 5, 26, 8, 1 } };
/* The bridge's last pier is half a one: the other half is at its beginning, and the bridge goes on from it. The far shore's trees go on to
   the right, and the haze over the sea to the left. */
static const Piece bridge_on[] = {
    { 96, 16, 32, 8, 32, 16, 32, 8 }, { 80, 24, 40, 3, 72, 24, 8, 3 }, { 0, 24, 32, 3, 32, 24, 8, 3 },
};
/* A gatehouse, its first column at `at`: brick at its corners, a barred window in its wall, and a ledge; and under it the dark archway
   through it, as high as the original's own gates. */
#define GATE_WALL(at) \
    { (at), 0, 1, 16, 44, 18, 1, 8 }, { (at) + 1, 0, 1, 16, 44, 18, 1, 8 }, { (at) + 6, 0, 1, 16, 44, 18, 1, 8 }, { (at) + 7, 0, 1, 16, 44, 18, 1, 8 }, \
    { (at) + 3, 6, 2, 4, 53, 22, 2, 4 }, { (at) + 2, 0, 4, 15, 56, 21, 4, 2 }, { (at) + 2, 15, 4, 1, 56, 18, 4, 1 }, { (at), 16, 8, 1, 56, 19, 4, 1 }
#define GATE_ARCH(at) \
    { (at), 17, 2, 2, 45, 18, 2, 2 }, { (at) + 2, 17, 4, 2, 47, 18, 2, 2 }, { (at) + 6, 17, 2, 2, 49, 18, 2, 2 }, \
    { (at), 19, 1, 7, 45, 20, 1, 1 }, { (at) + 1, 19, 6, 7, 46, 20, 1, 1 }, { (at) + 7, 19, 1, 7, 50, 20, 1, 1 }
/* He goes through the first one: its wall stands before him, and so does the stone of the arch (stage1_art.c). */
static const Piece court_gate_wall[] = { GATE_WALL(-TOWER_WIDTH / 8) };
static const Piece court_gate_way[] = { GATE_ARCH(-TOWER_WIDTH / 8) };
/* Where the courtyard and the bridge end for him the original has only its screen's edge: there stands another gatehouse, whose gate nobody
   opens, and on the bridge a tower of the same stone as the one it leads out of. */
static const Piece court_tower[] = { { 96, 26, 8, 2, 2, 26, 6, 2 }, GATE_WALL(96), GATE_ARCH(96) };
static const Piece bridge_tower[] = {
    { 96, 16, 2, 12, 30, 20, 2, 2 }, { 106, 0, 2, 28, 30, 20, 2, 2 }, { 96, 0, 4, 8, 28, 0, 4, 4 }, { 96, 8, 4, 8, 30, 8, 1, 1 }, { 98, 0, 8, 28, 28, 0, 4, 4 },
};

#define PIECES(table) table, COUNT(table), NULL, ROOM_NONE, false
#define OVER(table, room) table, COUNT(table), NULL, room, false
#define BLENDED(table, blend) table, COUNT(table), &(blend), ROOM_NONE, false
#define IN_FRONT(table) table, COUNT(table), NULL, ROOM_NONE, true

static const Fill stage1_fills[] = {
    { ROOM_TOWN_UPPER, PART_ABOVE, true, -SIDE, 0, SIDE, ROW, PIECES(upper_left) },
    { ROOM_TOWN_WEST, PART_ABOVE, true, 0, 0xF8, 32, 8, OVER(upper_foot, ROOM_TOWN_UPPER) },
    { ROOM_FIELD, PART_ABOVE, false, -SIDE, 0, SIDE + 1024 + FIELD_JOIN, ROW, PIECES(field_far) },
    { ROOM_FIELD, PART_ABOVE, true, -SIDE, ROW, SIDE + 1024 + FIELD_JOIN, 8, PIECES(field_under) },
    { ROOM_TOWN_UPPER, PART_ABOVE, true, 0x400, 0, SIDE, ROW, PIECES(upper_right) },
    { ROOM_TOWN_WEST, PART_ABOVE, true, -FIELD_JOIN, 0x100 - 8, FIELD_JOIN, 64 + 8, BLENDED(town_fire, fire_blend) },
    { ROOM_TOWN_WEST, PART_ABOVE, true, -FIELD_JOIN, 0x100, FIELD_JOIN, ROW, BLENDED(burning_house, house_blend) },
    { ROOM_TOWN_WEST, PART_ABOVE, true, -FIELD_JOIN, 0x100, FIELD_JOIN, ROW, BLENDED(town_paving, paving_blend) },
    { ROOM_TOWN_LOWER, PART_ABOVE | PART_BELOW, true, -SIDE, 0x200, SIDE, ROW, PIECES(hall_left) },
    { ROOM_TOWN_LOWER, PART_BELOW, true, 0x400 - SLIDE, 0x200 - ROW, SLIDE, ROW, PIECES(hall_over) },
    { ROOM_TOWN_LOWER, PART_BELOW, true, 0x400 - SLIDE, 0x200 + ROW, SLIDE, 256 - ROW, PIECES(hall_under) },
    { ROOM_SHAFT, PART_BELOW, true, 0x100, ROW, SIDE, SHAFT_HEIGHT - ROW, PIECES(shaft_right) },
    { ROOM_BRIDGE, PART_BELOW, false, 0x100, 0, 512 + SIDE, ROW, PIECES(bridge_on) },
    { ROOM_CORRIDOR, PART_ABOVE, true, 0x200, 0x100 - ROW, 1280, ROW, BLENDED(street_over, street_over_blend) },
    { ROOM_CORRIDOR, PART_ABOVE, true, 0x700, 0x100 - 24, COURT_JOIN, ROW + 24, PIECES(street_sky) },
    { ROOM_CORRIDOR, PART_ABOVE, false, 0x700, 0x100, COURT_JOIN, ROW, BLENDED(street_on, street_blend) },
    { ROOM_COURTYARD, PART_ABOVE, true, -TOWER_WIDTH, TOWER_WALL, TOWER_WIDTH, BARS_HEIGHT + 8, PIECES(court_gate_way) },
    { ROOM_COURTYARD, PART_ABOVE, true, -TOWER_WIDTH, 0, TOWER_WIDTH, TOWER_WALL, IN_FRONT(court_gate_wall) },
    { ROOM_COURTYARD, PART_ABOVE, false, 0, 0, 768 + SIDE, ROW, PIECES(court_far) },
    { ROOM_COURTYARD, PART_ABOVE, true, 0, ROW, 768 + SIDE, 24, PIECES(court_under) },
    { ROOM_COURTYARD, PART_ABOVE, true, 768, 0, TOWER_WIDTH, ROW, IN_FRONT(court_tower) },
    { ROOM_BRIDGE, PART_BELOW, true, 768, 0, BRIDGE_TOWER_WIDTH, ROW, IN_FRONT(bridge_tower) },
};

/* The field's skeletons. The original makes one out of sight ahead of him after every 64 to 128 dots that he walks on, for as long as he
   walks on: these stand where it would have had them, by the middle of those, and there are no more of them. */
#define SKELETON 0x22
#define FIELD_STANDS 0xB0
static const Dweller stage1_dwellers[] = {
    { ROOM_FIELD, SKELETON, 320, FIELD_STANDS }, { ROOM_FIELD, SKELETON, 400, FIELD_STANDS }, { ROOM_FIELD, SKELETON, 528, FIELD_STANDS },
    { ROOM_FIELD, SKELETON, 592, FIELD_STANDS }, { ROOM_FIELD, SKELETON, 688, FIELD_STANDS }, { ROOM_FIELD, SKELETON, 768, FIELD_STANDS },
    { ROOM_FIELD, SKELETON, 896, FIELD_STANDS }, { ROOM_FIELD, SKELETON, 960, FIELD_STANDS },
};

static const RoomMap stage1_map = { stage1_stages, COUNT(stage1_stages), stage1_rooms, STAGE1_ROOMS, stage1_passages,
                                    COUNT(stage1_passages), stage1_drops, COUNT(stage1_drops), stage1_grounds, COUNT(stage1_grounds),
                                    stage1_fills, COUNT(stage1_fills), stage1_drawings, STAGE1_DRAWINGS, stage1_dwellers, COUNT(stage1_dwellers) };

const RoomMap *room_map_of(StageId stage)
{
    for (unsigned i = 0; i < COUNT(stage1_stages); i++)
        if (stage_equal(stage, stage1_stages[i]))
            return &stage1_map;
    return NULL;
}

int room_of_entry(const RoomMap *map, StageId stage, uint8_t entry)
{
    static const uint8_t town[] = { ROOM_FIELD, ROOM_TOWN_WEST, ROOM_CORRIDOR, ROOM_TOWN_UPPER, ROOM_TOWN_WEST, ROOM_TOWN_EAST,
                                    ROOM_TOWN_UPPER, ROOM_TOWN_LOWER, ROOM_TOWN_EAST };
    static const uint8_t courtyard[] = { ROOM_COURTYARD };
    static const uint8_t under[] = { ROOM_SHAFT, ROOM_BRIDGE };
    static const struct {
        const uint8_t *rooms;
        unsigned count;
    } by_stage[] = { [STAGE1_TOWN] = { town, COUNT(town) }, [STAGE1_COURTYARD] = { courtyard, COUNT(courtyard) },
                     [STAGE1_UNDER] = { under, COUNT(under) } };

    if (map != &stage1_map)
        return -1;
    for (unsigned i = 0; i < COUNT(stage1_stages); i++)
        if (stage_equal(stage, stage1_stages[i]))
            return entry < by_stage[i].count ? by_stage[i].rooms[entry] : -1;
    return -1;
}
