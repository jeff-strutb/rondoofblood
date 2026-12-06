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

/* A kind 4 companion's offsets from him: across and down, in pixels. */
typedef struct PlayerCompanionPlace {
    int8_t across, down;
} PlayerCompanionPlace;

/* Kind 6's two timers by its slot: the first goes to the animation timer (ANIMATION_TIMER), the second to the object's anim_timer. */
typedef struct PlayerKind6Timers {
    uint8_t animation_timer;
    uint8_t timer;
} PlayerKind6Timers;

/* Each table is read by what it holds. A table has as many elements as the game can ask for (player_object_data.h says why for
   each); an index past them ends the run with a message naming the table. */

/* RichterCompanionPlaces: a kind 4 companion's offsets from him, by the pair's number: (slot less 1) plus the state's place. */
PlayerCompanionPlace player_object_companion_place(unsigned pair);
uint8_t player_object_companion_state_place(unsigned state);    /* RichterCompanionPlaceByState: the state's part of the pair's number */
uint8_t player_object_kind3_edge_screen(unsigned facing);       /* RichterKind3EdgeScreens: the X screen kind 3 is emptied at, by facing */
uint8_t player_object_kind3_animation(unsigned nibble);         /* RichterKind3Animations: by the high nibble of its count */
int8_t player_object_kind3_top_speed(unsigned facing);          /* RichterKind3TopSpeeds: the X speed's high byte it eases to */
/* RichterKind6Timers: kind 6's two timers by its slot less 4, taken in seven bits as the original's (slot less 4) << 1 in a byte. */
PlayerKind6Timers player_object_kind6_timers(unsigned slot_less_4);
uint8_t player_object_kind7_frame(unsigned state);              /* RichterKind7Frames: kind 7's frame, by his state */
int8_t player_object_kind11_wobble(unsigned index);             /* RichterKind11Wobble: the angle's step, by facing plus the wobble step */
uint8_t player_object_kind11_wobble_step(unsigned speed_high);  /* RichterKind11WobbleSteps: the wobble step by the speed's high byte */
uint8_t player_object_kind11_angle(unsigned slot);              /* RichterKind11Angles: the starting angle, by slot */
uint8_t player_object_kind6_angle(unsigned slot);               /* RichterKind6Angles */
uint8_t player_object_kind8_delay(unsigned slot);               /* RichterKind8Delays: kind 8's delay (and count), by slot */
uint8_t player_object_kind15_frame(unsigned index);             /* RichterKind15Frames */
uint8_t player_object_kind17_attribute(unsigned index);         /* RichterKind17Attributes: the sprite attribute */
uint8_t player_object_kind18_sound(unsigned side);              /* RichterKind18Sounds: the sound by the side it crosses to */
uint8_t player_object_kind20_angle(unsigned slot);              /* RichterKind20Angles: the starting angle, by slot */
int16_t player_object_kind3_ease(unsigned facing);              /* RichterKind3Eases: kind 3's X speed step, by facing */
int16_t player_object_kind5_speed_y(unsigned slot_less_5);      /* RichterKind5SpeedsY: kind 5's Y speed */
int16_t player_object_bounce_speed_x(unsigned facing);          /* RichterBounceSpeedsX: the X speed of a bounce */
int16_t player_object_kind4_wall_reach(unsigned facing);        /* RichterKind4WallReach: how far across kind 4 looks for a wall */
int16_t player_object_kind12_across(unsigned facing);           /* RichterKind12Across: kind $0C's offset across */
int16_t player_object_kind12_drop(unsigned slot_less_5);        /* RichterKind12Drops: kind $0C's offset down */
int16_t player_object_kind13_reach_a(unsigned facing);          /* RichterKind13ReachA: kind $0D's offset across in his state $0B */
int16_t player_object_kind13_reach_b(unsigned facing);          /* RichterKind13ReachB: the same in his state $0C */
int16_t player_object_kind19_pull(unsigned facing);             /* RichterKind19Pulls: kind $13's X speed step */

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
