/*
 * player_hurt_data.h: the hurt state's dispatch tables and the stage programs' demo records as the game holds them: the schema of
 * gen/player_hurt_data.c, which tools/tablegen/gen_player_hurt.c writes from the disc. data/player_hurt_tables.c reads them for the
 * rest of the game (player_hurt_tables.h says what each is).
 *
 * The reactions are by the state he was hit in (0 to 12: player_data.h) and the step kinds by the step of the hurt state (0 to 11:
 * the twelve words of the step table); player_hurt_tables.c takes the index modulo the table's length, as the original's reader did.
 * The demo records are the pairs of every stage program, one after another, each program's `first` and `count` into them.
 */
#ifndef RONDO_PLAYER_HURT_DATA_H
#define RONDO_PLAYER_HURT_DATA_H

#include <stdint.h>

#include "data/player_hurt_tables.h"

#define PLAYER_HURT_STATES 13
#define PLAYER_HURT_STEPS 12
#define PLAYER_DEMO_PAIRS 4552

typedef struct PlayerDemoRun {
    uint16_t first, count;
} PlayerDemoRun;

typedef struct PlayerHurtData {
    HurtReaction reactions[PLAYER_HURT_STATES];                     /* by the state he was hit in */
    HurtStepKind step_kinds[PLAYER_HURT_STEPS];                     /* by the step of the hurt state */
    PlayerDemoRun demo_runs[PLAYER_STAGE_PROGRAMS];                 /* by stage program */
    DemoPadPair demo_pairs[PLAYER_DEMO_PAIRS];
} PlayerHurtData;

extern const PlayerHurtData player_hurt_data;

#endif
