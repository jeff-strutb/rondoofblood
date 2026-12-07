/*
 * chain_tables.h: the tables of the chain, the head that drags nine links (object/chain.c), in each stage overlay that has one:
 * stage 7's (sectors 0BFD and 0BFE, the record's stage07_*) and stage 8's (sectors 0D5B and 0D5C, the record's stage08_*). The
 * overlay names which copy; each reader says which routine reads it. They are read over the tables as the game holds them
 * (chain_data.h, written by tools/tablegen).
 */
#ifndef RONDO_CHAIN_TABLES_H
#define RONDO_CHAIN_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/object_tables.h"

/* The head's sway rows by row number, each a phase step and a cosine scale (ScaleByLinkRow0BFD, ScaleByRecordWords0D5B). */
typedef struct ChainSwayRow {
    uint16_t phase_step;
    uint16_t scale;
} ChainSwayRow;
ChainSwayRow chain_sway_row(ObjectTablesStage stage, unsigned row);
/* The head's four waits and its sixteen-step pattern of states (NextStateOnTimer0BFD, NextStateByPattern0D5B). */
uint8_t chain_wait(ObjectTablesStage stage, unsigned pick);
uint8_t chain_next_state(ObjectTablesStage stage, unsigned step);
/* The speed's targets and steps by the ease (EaseWorkFToTarget0BFD, EaseWorkFToTarget0D5B). */
uint8_t chain_speed_target(ObjectTablesStage stage, unsigned ease);
uint16_t chain_speed_step(ObjectTablesStage stage, unsigned ease);
/* A link's place in the trail, its turn's frames and target, its launch when the chain collapses, and the flicker's two frames
   (AimLinkFromBuffer0BFE, WorkIByStep0BFE, TurnToTargetByK0BFE, LaunchByStep0BFE, FlickerThenBecomeL0BFE, and stage 8's copies). */
uint8_t chain_link_trail_place(ObjectTablesStage stage, unsigned link);
uint8_t chain_link_turn_frames(ObjectTablesStage stage, unsigned link);
uint8_t chain_link_turn_target(ObjectTablesStage stage, unsigned link);
typedef struct ChainLaunch {
    int16_t vx, vy;
} ChainLaunch;
ChainLaunch chain_link_launch(ObjectTablesStage stage, unsigned link);
uint8_t chain_link_flicker_frame(ObjectTablesStage stage, unsigned bit);
/* The collapse's eight piece counts (PieceOnCount0BFE, SpawnKind9COnBeat0D5B). */
#define CHAIN_PIECE_COUNTS 8
uint8_t chain_piece_count(ObjectTablesStage stage, unsigned index);
/* The shot's own list, and the list the head plays while it fires it (ShotFromOwner0BFE, LaunchWhenOwnerAnimEnds0D5C). */
FrameList chain_shot_list(ObjectTablesStage stage);
FrameList chain_firing_list(ObjectTablesStage stage);

#endif
