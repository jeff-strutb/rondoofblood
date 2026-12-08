/*
 * player_hurt_tables.c: the hurt state's two dispatch tables and the stage start's table of demo records (player_hurt_tables.h),
 * over the tables as the game holds them (player_hurt_data.h, written by tools/tablegen/gen_player_hurt.c). This file knows no
 * address and no place on the disc.
 *
 * The two dispatch tables held the addresses of the original's routines (src/rondo/object/richter_hurt.c, the tags of its
 * routines); the generator turned each address into the choice it stands for, so the game code never sees an address.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/player_hurt_data.h"
#include "data/player_hurt_tables.h"
#include "system/dev_state.h"
#include "data/data_internal.h"

/* The saved state keeps the demo's pointer as a place in this table. */
STATE_TARGET(player_hurt_data);

HurtReaction player_hurt_reaction(unsigned state)
{
    return player_hurt_data.reactions[data_index(state, PLAYER_HURT_STATES, __func__)];
}

HurtStepKind player_hurt_step_kind(unsigned step)
{
    return player_hurt_data.step_kinds[data_index(step, PLAYER_HURT_STEPS, __func__)];
}

DemoPadRecord player_stage_demo_pad(unsigned program)
{
    DemoPadRecord none = { 0, 0 };
    PlayerDemoRun run;

    if (program >= PLAYER_STAGE_PROGRAMS) {
        fprintf(stderr, "player: no stage program %u\n", program);
        exit(1);
    }
    run = player_hurt_data.demo_runs[program];
    if (run.count == 0)
        return none;
    return (DemoPadRecord){ &player_hurt_data.demo_pairs[run.first], run.count };
}

/* Which stage program (the index into the 23 ResetStageVariables copies above) a stage runs: the program whose overlay sector lies
   in the sectors the stage's second scene reads (stages.csv and the scene's reads in the package's manifest). -1: the stage has no
   program (stages 1, 3, 13 and 15 and the secret stages 1, 11 and 13 are scenes of the screens, not stages). The secret stage 12's
   second scene ($4E) reads the program at $13E9, whose StageStart calls its copy at 13ED:0CB (program 23). */
int player_stage_program(StageId stage)
{
    /* by level, then the route (the first, the second); the places no stage is are -1 */
    static const signed char main_stage[9][2] = { { 0, -1 }, { 1, -1 }, { 4, 6 }, { 8, 10 }, { 12, 14 }, { 16, 18 }, { 19, -1 }, { 20, -1 }, { 22, -1 } };
    static const signed char secret_stage[8][2] = { { 0, -1 }, { 2, 3 }, { 5, 7 }, { 9, 11 }, { 13, 15 }, { 17, -1 }, { 23, -1 }, { 21, -1 } };
    unsigned route = stage.route_second ? 1u : 0u;

    if (stage.secret)
        return stage.level < 8 ? secret_stage[stage.level][route] : -1;
    return stage.level < 9 ? main_stage[stage.level][route] : -1;
}
