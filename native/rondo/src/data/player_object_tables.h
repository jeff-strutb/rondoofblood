/*
 * player_object_tables.h: the tables of the objects Richter owns (slots 1 to 15: his whip, what he throws, his crashes, the
 * pieces of his death), as typed readers.
 *
 * They were in the same 16 KB overlay as Richter's own tables (data/player_tables.h) and are generated at build time as typed
 * arrays (player_object_data.h, written by tools/tablegen/gen_player_object.c) that player_object_tables.c indexes; the code
 * asks for a table by what it is. Each table's comment names the record's symbol (src/rondo/include/ram.h). The tables the two files share (the death
 * pieces' speeds and offsets, the companions' places, the whip's animations, the charge pads, the hitboxes) are in
 * data/player_tables.h and are not repeated here.
 */
#ifndef RONDO_PLAYER_OBJECT_TABLES_H
#define RONDO_PLAYER_OBJECT_TABLES_H

#include <stdint.h>

#include "data/player_tables.h"

typedef enum PlayerObjectTable {
    /* bytes */
    POT_COMPANION_PLACES,               /* RichterCompanionPlaces: a kind 4 companion's (across, down) offsets from him, signed */
    POT_COMPANION_PLACE_BY_STATE,       /* RichterCompanionPlaceByState: where in the places, by his state (13) */
    POT_KIND3_EDGE_SCREENS,             /* RichterKind3EdgeScreens: the X high byte kind 3 is emptied at, by facing */
    POT_KIND3_ANIMATIONS,               /* RichterKind3Animations: by the high nibble of its count (16) */
    POT_KIND3_TOP_SPEEDS,               /* RichterKind3TopSpeeds: the X speed's high byte it eases to, by facing */
    POT_KIND6_TIMERS,                   /* RichterKind6Timers: two bytes by slot less 4 */
    POT_KIND7_FRAMES,                   /* RichterKind7Frames: kind 7's frame, by his state (13) */
    POT_KIND11_WOBBLE,                  /* RichterKind11Wobble: the angle's step, by facing plus OBJ_WORK_J (8) */
    POT_KIND11_WOBBLE_STEPS,            /* RichterKind11WobbleSteps: OBJ_WORK_J by the speed's high byte */
    POT_KIND11_ANGLES,                  /* RichterKind11Angles: the starting angle, by slot */
    POT_KIND6_ANGLES,                   /* RichterKind6Angles: kind 6's starting angle, by slot */
    POT_KIND8_DELAYS,                   /* RichterKind8Delays: kind 8's delay (and count), by slot */
    POT_KIND15_FRAMES,                  /* RichterKind15Frames: kind $0F's frame (4) */
    POT_KIND17_ATTRIBUTES,              /* RichterKind17Attributes: kind $11's sprite attribute (2) */
    POT_KIND18_SOUNDS,                  /* RichterKind18Sounds: kind $12's sound by the side it crosses to (2) */
    POT_KIND20_ANGLES,                  /* RichterKind20Angles: kind $14's starting angle, by slot */
    POT_BYTE_TABLES,
    /* words (low byte first; an element is two bytes) */
    POT_KIND3_EASES = 0x100,            /* RichterKind3Eases: kind 3's X speed step, by facing */
    POT_KIND5_SPEEDS_Y,                 /* RichterKind5SpeedsY: kind 5's Y speed, by slot less 5 */
    POT_BOUNCE_SPEEDS_X,                /* RichterBounceSpeedsX: the X speed of a bounce, by facing */
    POT_KIND4_WALL_REACH,               /* RichterKind4WallReach: how far across kind 4 looks for a wall, by facing */
    POT_KIND12_ACROSS,                  /* RichterKind12Across: kind $0C's offset across, by facing */
    POT_KIND12_DROPS,                   /* RichterKind12Drops: kind $0C's offset down, by slot less 5 */
    POT_KIND13_REACH_A,                 /* RichterKind13ReachA: kind $0D's offset across in his state $0B, by facing */
    POT_KIND13_REACH_B,                 /* RichterKind13ReachB: the same in his state $0C */
    POT_KIND19_PULLS,                   /* RichterKind19Pulls: kind $13's X speed step, by facing */
    POT_WORD_TABLES
} PlayerObjectTable;

/* Element `index` of a table of bytes or of words (the enum says which). A table has as many elements as the game can ask for
   (player_object_data.h says why for each); an index past them ends the run with a message. */
uint8_t player_object_table8(PlayerObjectTable table, unsigned index);
uint16_t player_object_table16(PlayerObjectTable table, unsigned index);

/* Kind 3's X speed after a deflection (8.8), by facing (RichterKind3DeflectSpeeds: the byte of both halves of the speed). */
int16_t player_object_kind3_deflect_speed(unsigned facing);
/* The place kind 6 (and kind $10) takes by its slot less 4 (RichterKind6Places: X and Y whole), the index masked to 0 to 63 as the
   original's (slot less 4) << 2 in a byte was. */
uint16_t player_object_kind6_place_x(unsigned index);
uint16_t player_object_kind6_place_y(unsigned index);
/* The place a kind $0E rain drop starts at, by its place 0 to 15 (RichterKind14Drops: Y and X whole). */
uint16_t player_object_kind14_drop_y(unsigned place);
uint16_t player_object_kind14_drop_x(unsigned place);

/* The list of animation `animation` of these objects (RichterObjectAnimations, a word each): steps of (frames to show, frame), to
   and with the first of $FF (stops) or $FE (starts over); see player_tables.h. A byte: the animations the objects start have
   lists, no other does and one asked for ends the run with a message. */
PlayerAnimList player_object_animation_list(unsigned animation);

/* One piece of kind $0D's blade: its Y offset, its X offset and its hitbox number. */
typedef struct Kind13Piece {
    uint16_t down;
    uint16_t across;
    uint8_t hitbox;
} Kind13Piece;

/* RichterKind13Lists: the pieces of kind $0D for element `index` (its frame less $6E, masked to 0 to $7F): `count` of them,
   at least 1. Only the frames the blade shows have one; another ends the run with a message. */
typedef struct Kind13List {
    const Kind13Piece *pieces;
    unsigned count;
} Kind13List;
Kind13List player_object_kind13_list(unsigned index);

#endif
