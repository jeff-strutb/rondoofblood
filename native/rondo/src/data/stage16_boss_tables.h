/*
 * stage16_boss_tables.h: the tables of stage 16's boss (kind $24, the record's ChannelByFrame18DB at $B153 in the objects' overlay,
 * sector 18D9), held in data/stage16_boss_data.h. A frame list is a FrameList for object_play_list; a reader says which routine
 * reads the table.
 */
#ifndef RONDO_DATA_STAGE16_BOSS_TABLES_H
#define RONDO_DATA_STAGE16_BOSS_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

typedef enum Stage16BossList {
    S16B_LIST_LOOK,                     /* $B24F @routine 18DB:22A ListThenSpawn26_18DB */
    S16B_LIST_SPIT,                     /* $B377 @routine 18DB:34E ListSpitThenStart18DB */
    S16B_LIST_SPIT_AGAIN,               /* $B422 @routine 18DB:3F9 ListWithChecksThenSpawn18DB */
    S16B_LIST_LEAP,                     /* $B4E0 @routine 18DB:4CA ListThenWait18DB */
    S16B_LIST_SINK,                     /* $B695 @routine 18DB:648 SinkThenTurn18DB */
    S16B_LIST_PACE,                     /* $B6E9 @routine 18DB:6AA ChecksListThenNextState18DB and @routine 18DC:100 */
    S16B_LIST_HOP_RISE,                 /* $B7CE @routine 18DB:735 HopThenFall18DB, substate 0 */
    S16B_LIST_HOP_FALL,                 /* $B7D5 and its other substate */
    S16B_LIST_THROW_FIRST,              /* $B8AB @routine 18DC:082 ListThenSpawn27_18DC */
    S16B_LIST_THROW_SECOND,             /* $B969 @routine 18DC:139 ListThenLaunch27_18DC */
    S16B_LIST_DYING,                    /* $BA04 @routine 18DC:1DE ListThenTwoScripts18DC */
    S16B_LIST_BURST,                    /* $BA73 @routine 18DC:249 ListSoundThenSpawn30_18DC */
    S16B_LISTS
} Stage16BossList;
FrameList stage16_boss_list(Stage16BossList list);

/* @routine 18DB:153 ChannelByFrame18DB: the list channel 4's list by the frame less $52 (a byte: the table's bytes go on into the
   overlay's code past its fourteen). */
uint8_t stage16_boss_channel(unsigned frame_less_52);

/* @routine 18DB:71B HealthByFirstHit18DB: the table at $A27D, a time by the hit (a byte; the hit is 5 or more). */
uint8_t stage16_boss_hit_time(unsigned hit);

/* @routine 18DB:2DE CountThenDrop26_18DB: its X low by a random 0 to 7. */
uint8_t stage16_boss_drop_x(unsigned pick);

/* @routine 18DB:327 CountThenSound91_18DB: the substate it goes to by its cycle count's low four bits. */
uint8_t stage16_boss_after_cue(unsigned count);

/* @routine 18DB:483 LaunchByFacing18DB: its X speed by its facing. */
int16_t stage16_boss_launch_vx(unsigned facing_left);

/* @routine 18DB:6AA ChecksListThenNextState18DB: the state by its cycle count's low four bits. */
uint8_t stage16_boss_cycle_state(unsigned count);

/* @routine 18DB:735 HopThenFall18DB: its hop's X speed by its facing; @routine 18DC:100 WalkInsideScreen18DC: its walk's. */
int16_t stage16_boss_hop_vx(unsigned facing_left);
int16_t stage16_boss_walk_vx(unsigned facing_left);

/* @routine 18DC:039 ChooseByEdge18DC: the substate it goes to by its choice count's low three bits. */
uint8_t stage16_boss_choice(unsigned count);

#endif
