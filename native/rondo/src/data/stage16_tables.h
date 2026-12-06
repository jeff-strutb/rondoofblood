/*
 * stage16_tables.h: the tables of stage 16's objects' overlay (sector 18D9) its own kinds read, held in data/stage16_data.h. A frame
 * list is a FrameList for object_play_list; a reader says which routine reads the table.
 */
#ifndef RONDO_DATA_STAGE16_TABLES_H
#define RONDO_DATA_STAGE16_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

typedef enum Stage16List {
    S16_LIST_EMITTER_RISE,              /* $BB3C @routine 18DC:2D0 CheckedJump18DC2D0, state 1 */
    S16_LIST_EMITTER_FLY,               /* $BBB1 and its state 2 */
    S16_LIST_FLIGHT,                    /* $BC38 @routine 18DC:407 FlightBeyond18DC */
    S16_LIST_FLIGHT_SECOND,             /* $BC79 @routine 18DC:44D FlightSecondBeyond18DC */
    S16_LIST_WAVER,                     /* $BD3C @routine 18DC:4EE Waver18DC */
    S16_LIST_GLOW,                      /* $BD6B @routine 18DC:54D LoadThenList18DC_54D */
    S16_LIST_GLOW_FIRST,                /* $BD98 @routine 18DC:576 ListBeyond18DC */
    S16_LIST_GLOW_SECOND,               /* $BE2C @routine 18DC:5AF ListSecondBeyond18DC */
    S16_LIST_FLICKER,                   /* $BE8B @routine 18DC:66E HoldThenFlicker18DC */
    S16_LIST_DART,                      /* $BEFF @routine 18DC:6A2 LoadAngleByArg18DC */
    S16_LIST_HOPPER,                    /* $BF8F @routine 18DC:710 LoadAimByFacing18DC */
    S16_LIST_SPURT,                     /* $C00A @routine 18DC:794 LoadRandomUp18DC */
    S16_LISTS
} Stage16List;
FrameList stage16_list(Stage16List list);

typedef struct Stage16Box {
    uint8_t dx, dy, half_w, half_h;
} Stage16Box;

/* @routine 18DC:27D ShieldOfLeader18DC: the shield's hitbox by its start argument (four bytes a box: half width, half height, dx, dy). */
Stage16Box stage16_shield_box(unsigned start_arg);

/* @routine 18DC:2D0 CheckedJump18DC2D0, state 0: the high byte of its X speed by its facing, and of its Y speed by its slot less $30
   (a byte). State 1: its X speed (a word) by its facing, doubled. State 2: the word its X speed grows by a frame, by its facing. */
int16_t stage16_emitter_first_vx(unsigned facing_left);
int16_t stage16_emitter_first_vy(unsigned slot_less_30);
int16_t stage16_emitter_vx(unsigned facing_left);
int16_t stage16_emitter_pull(unsigned facing_left);

/* @routine 18DC:3C2 LoadScatterByArg18DC: the high byte of its first X speed by its facing. Its later states (@routine 18DC:407
   FlightBeyond18DC) and kind $2D's state 1 grow its X speed by the word of the emitter's (stage16_emitter_pull) and by
   stage16_flight_second_pull (the word at $BF3F, by its facing, doubled). */
int16_t stage16_scatter_first_vx(unsigned facing_left);
int16_t stage16_flight_second_pull(unsigned facing_left);

/* @routine 18DC:5AF ListSecondBeyond18DC: the list channel 5's list by the object's frame less $73, and the hitbox (dx, dy, half
   width, half height) by its frame less $7F (0 to 4). */
uint8_t stage16_glow_list_number(unsigned frame_less_73);
Stage16Box stage16_glow_box(unsigned frame_less_7f);

/* @routine 18DC:64B LoadSoundByArg18DC: the frames before it flickers, by its start argument. */
uint8_t stage16_flicker_delay(unsigned start_arg);

/* @routine 18DC:486 LoadWaver18DC: the high byte of its X speed by its facing; its first heading by the index (its slot less $30, plus
   four for each facing, plus 8 when the player is close and low). @routine 18DC:4EE Waver18DC: the heading it turns toward, by its
   facing. */
int16_t stage16_waver_first_vx(unsigned facing_left);
uint8_t stage16_waver_heading(unsigned index);
uint8_t stage16_waver_aim(unsigned facing_left);

/* @routine 18DC:6A2 LoadAngleByArg18DC: the high byte of its X speed by its facing, and its angle by four for each facing plus its
   start argument. */
int16_t stage16_dart_first_vx(unsigned facing_left);
uint8_t stage16_dart_angle(unsigned index);

/* @routine 18DC:710 LoadAimByFacing18DC: the high byte of its first X speed by its facing, and its X speed (a word) by its facing,
   doubled. */
int16_t stage16_hopper_first_vx(unsigned facing_left);
int16_t stage16_hopper_vx(unsigned facing_left);

/* @routine 18DC:794 LoadRandomUp18DC: its X speed (a word) by the byte index (eight bytes for each facing, then two for a random pick). */
int16_t stage16_spurt_vx(unsigned index);

/* @routine 18DD:017 LoadOrbiter18DD: by its slot less $11 (a byte): its first angle, its X and Y (the pair at twice the index), and the
   side of slot $10 (1 left of it, 0 right) it may stay on. */
uint8_t stage16_orbiter_angle(unsigned index);
uint8_t stage16_orbiter_x(unsigned index);
uint8_t stage16_orbiter_y(unsigned index);
uint8_t stage16_orbiter_side(unsigned index);

/* @routine 18DD:0D1 BubbleAtRandom18DD: its list by its start argument (0 to 3). */
FrameList stage16_bubble_list(unsigned start_arg);

#endif
