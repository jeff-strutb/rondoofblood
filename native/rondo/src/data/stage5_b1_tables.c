/*
 * stage5_b1_tables.c: the readers of zStage 5's objects of the first part of stage05_objects_b (stage5_b1_tables.h), over the tables
 * as the game holds them (stage5_data.h, written by tools/tablegen).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_b1_tables.h"
#include "data/stage5_data.h"

/* An index the tables have no entry for: one no caller of the game passes (tools/tablegen gen_stage5.c). */
static void outside(const char *what, unsigned index)
{
    fprintf(stderr, "rondo: stage 5 has no %s %u\n", what, index);
    exit(1);
}

/* The kind a toss count starts: the counts are the phases of the phase table (0 to 2). */
uint8_t stage5_toss_kind(uint8_t count)
{
    if (count >= STAGE5_TOSS_PHASES)
        outside("toss count", count);
    return stage5_data.b1_toss_kinds[count];
}

uint8_t stage5_scatter_byte(uint8_t piece, unsigned k)
{
    if (piece >= STAGE5_SCATTER_PIECES)
        outside("scatter piece", piece);
    if (k >= 2u)
        outside("scatter byte", k);
    return stage5_data.b1_scatter[piece][k];
}

int16_t stage5_scatter_vx(uint8_t piece)
{
    if (piece >= STAGE5_SCATTER_PIECES)
        outside("scatter piece", piece);
    return stage5_data.b1_scatter_vxs[piece];
}

int16_t stage5_scatter_vy(uint8_t piece)
{
    if (piece >= STAGE5_SCATTER_PIECES)
        outside("scatter piece", piece);
    return stage5_data.b1_scatter_vys[piece];
}
