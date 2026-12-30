/*
 * rooms.h: the rooms of a joined map: which part of the original's level each is, where it stands in the world, and the ways between
 * them.
 */
#ifndef RONDO_ROOMS_H
#define RONDO_ROOMS_H

#include <stdbool.h>
#include <stdint.h>

#include "data/stage_id.h"
#include "video/video.h"

/* Which part of the map a room is of: two rooms are in one picture only when they share one. The way under the street climbs beside it,
   where the street itself is. */
#define PART_ABOVE 0x01u
#define PART_BELOW 0x02u

#define MAP_PASSAGES 8                  /* the most of its ways across */
#define MAP_PORTCULLISES 2              /* the most of its own gates */
#define MAP_STAGES 3                    /* the most of the original's stages in one map */

#define ROOM_NONE 0xFF

typedef struct Room {
    uint8_t stage;                      /* which of the map's stages */
    uint8_t parts;
    uint8_t section;                    /* the stage's section the room is of */
    uint8_t events;                     /* whose event flags it shares: the original clears them only between some rooms */
    uint8_t entry;                      /* the entry it is made ready at */
    int level_x, level_y;               /* its first dot in the original's level */
    int width, height;
    int world_x, world_y;               /* where that dot stands in the world */
    int far_before;                     /* so far before its first dot its far scenery is still seen */
} Room;

/* A box of the world, from its first dots to one past its last. */
typedef struct WorldBox {
    int x0, y0, x1, y1;
} WorldBox;

/* A way across, from the room on the left to the one on the right: open ground, or a gate in the left one's wall. */
typedef struct Passage {
    uint8_t left, right;
    bool gated;
    bool shuts;                         /* the gate shuts behind him: what is past it does not let him back */
    int x;                              /* where the one room's ground ends and the other's begins to be his */
    int y0, y1;                         /* the player's own height, in the world, where the way is: elsewhere the rooms are walls to each other */
    int slope_x0, slope_x1;             /* where the picture's height goes over from the one's to the other's as he walks */
    WorldBox opening;                   /* what the gate opens in the wall */
} Passage;

/* A gate of the map's own inside a room, on the way to a fight: it stands open until he is through, and its bars come down behind him. */
typedef struct Portcullis {
    uint8_t room;
    WorldBox wall;                      /* the wall over the way through it */
    WorldBox opening;                   /* what the bars close */
    int through_x;                      /* from here on he is through */
} Portcullis;

/* A way up and down between two rooms one above the other: a stair, or a pit. */
typedef struct Drop {
    uint8_t upper, lower;
    int x0, x1;
    bool stair;
    int top, landing;                   /* a stair's: the player's own height where the picture is all the upper room's, and all the lower's */
} Drop;

/* Ground that the original left out between two rooms. */
typedef struct Ground {
    WorldBox box;
    uint8_t value;                      /* what the terrain's values say (object/terrain_grid.h) */
} Ground;

/* Scenery past a room's own edges, for the part of a wide picture the original never showed. It is all put together from the same room's
   own tiles: a piece is a rectangle of the level, in tiles, that shows what stands at another place of the level, again and again when
   it is larger than what it takes. */
typedef struct Piece {
    int16_t column, row;
    uint8_t columns, rows;
    int16_t from_column, from_row;
    uint8_t from_columns, from_rows;
} Piece;

typedef struct Fill {
    uint8_t room;
    uint8_t parts;                      /* the parts of the map it is seen in */
    bool still;                         /* all of it moves with the level; else it goes on in the room's bands, each at its own pace */
    int level_x, level_y;               /* its box in the room's level: past the room's own, or the whole room and more */
    int width, height;
    const Piece *pieces;
    unsigned count;
    const Blend *blend;                 /* how it is laid over what stands before it in the table; NULL: over all of its box */
    uint8_t over;                       /* the room it lies over, where the view only passes that one on the way between two others; or ROOM_NONE */
    bool in_front;                      /* it stands before everything in the rooms: what goes past its edge goes behind it */
} Fill;

typedef enum DrawingLaid {
    DRAWN_UNDER,                        /* under the rooms' own backgrounds, with the scenery past their edges */
    DRAWN_ON,                           /* on them, behind all that is in the rooms */
    DRAWN_IN_FRONT                      /* before all that is in them, and the scenery that stands there */
} DrawingLaid;

/* A picture drawn for a joined map, in the colours of one of its rooms, over the scenery it is laid with. */
typedef struct Drawing {
    uint8_t room;
    uint8_t parts;                      /* the parts of the map it is seen in */
    int level_x, level_y, width, height;
    uint8_t frames, hold;               /* its frames one after another, each for so many pictures; 1: it does not move */
    const char *const *rows;            /* frame by frame, `height` rows each: a letter for each dot, '.' where nothing is */
    const uint8_t *colours;             /* what the letters from 'a' on stand for: the room's background palette in the high four bits, and the
                                           colour in it in the low; or the colours in the sprite palette, where one is given */
    const uint8_t *(*sprite_dots)(void);        /* in place of the rows: dots of a sprite palette, row by row, 0 where nothing is */
    uint8_t sprite_palette;
    const uint16_t *(*made)(void);      /* in place of both: a background colour for each dot, 0 where nothing is */
    uint8_t laid;                       /* DrawingLaid */
} Drawing;

/* An enemy that stands in a room besides those of the original's records. */
typedef struct Dweller {
    uint8_t room, kind;
    int level_x, level_y;
} Dweller;

typedef struct RoomMap {
    const StageId *stages;
    unsigned stage_count;
    const Room *rooms;
    unsigned count;
    const Passage *passages;
    unsigned passage_count;
    const Portcullis *portcullises;
    unsigned portcullis_count;
    const Drop *drops;
    unsigned drop_count;
    const Ground *grounds;
    unsigned ground_count;
    const Fill *fills;
    unsigned fill_count;
    const Drawing *drawings;
    unsigned drawing_count;
    const Dweller *dwellers;
    unsigned dweller_count;
} RoomMap;

enum { ROOM_FIELD, ROOM_TOWN_WEST, ROOM_TOWN_UPPER, ROOM_TOWN_EAST, ROOM_TOWN_LOWER, ROOM_CORRIDOR, ROOM_COURTYARD, ROOM_SHAFT, ROOM_BRIDGE,
       STAGE1_ROOMS };

/* The ways across it, in the table's order. */
enum { PASSAGE_FIELD_TOWN, PASSAGE_TOWN_STREET, PASSAGE_STREET_COURTYARD, PASSAGE_HALL_SHAFT, PASSAGE_SHAFT_BRIDGE };

/* The map's own gates, in its table's order. */
enum { PORTCULLIS_STREET, PORTCULLIS_FIGHT };

#define BARS_HEIGHT 64                  /* the courtyard's gates, as high as the original's own, and the bars in them (stage1_art.c) */
#define GATE_WIDTH 40                   /* a gate from its one side to its other, and so wide is the way under it */
#define GATE_BAR 12                     /* its portcullis, seen from the side as he is */
#define COURT_WIDTH 768
#define COURT_BEFORE 32                 /* the yard goes on so far before its first dot, up to the gate that parts it from the street */
#define COURT_FIGHT_X (COURT_WIDTH - 256)       /* the screen the original shuts him in for the fight: the gates stand on either side of it */
#define GROUND_SOLID 0x03               /* what the terrain's values say of a wall or a floor (object/terrain_grid.h) */

/* The map the stage belongs to; NULL when it is not joined. */
const RoomMap *room_map_of(StageId stage);
/* The room entry `entry` of the stage's record starts the player in; -1 none. */
int room_of_entry(const RoomMap *map, StageId stage, uint8_t entry);

#endif
