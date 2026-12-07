/*
 * maria_hurt_tables.c: the readers of the hurt state's tables (maria_hurt_tables.h), over the tables as the game holds them
 * (maria_hurt_data.h, written by tools/tablegen/gen_maria_hurt.c). The two dispatch tables of the original hold the addresses of
 * its routines; the generator turned each into the choice it stands for, so no address is kept.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/maria_hurt_data.h"
#include "data/maria_hurt_tables.h"
#include "data/data_internal.h"

MariaHurtReaction maria_hurt_reaction(unsigned state)
{
    return maria_hurt_data.reactions[data_index(state, MARIA_HURT_STATES, __func__)];
}

MariaHurtStepKind maria_hurt_step_kind(unsigned step)
{
    return maria_hurt_data.step_kinds[data_index(step, MARIA_HURT_STEPS, __func__)];
}

/* By the state she was hit in, 0 to 17: a state past that ends the run. */
uint8_t maria_hurt_throw_kind(unsigned state)
{
    if (state >= MARIA_HURT_STATES) {
        fprintf(stderr, "rondo: Maria has no throw kind for state %u\n", state);
        exit(1);
    }
    return maria_hurt_data.throw_kinds[state];
}

uint16_t maria_knock_speed(unsigned side)
{
    return maria_hurt_data.knock_speeds[data_index(side, 2u, __func__)];
}

uint16_t maria_throw_speed_x(unsigned side)
{
    return maria_hurt_data.throw_speeds_x[data_index(side, 2u, __func__)];
}

uint16_t maria_thrown_land_speed_x(unsigned side)
{
    return maria_hurt_data.thrown_land_speeds_x[data_index(side, 2u, __func__)];
}
