/*
 * stage5_b1_tables.c: the readers of zStage 5's objects of the first part of stage05_objects_b (stage5_b1_tables.h), over the tables
 * as the game holds them (stage5_data.h, written by tools/tablegen).
 */
#include "data/stage5_b1_tables.h"
#include "data/stage5_data.h"
#include "system/fault.h"

/* The kind a toss count starts: the counts are the phases of the phase table (0 to 2). */
uint8_t stage5_toss_kind(uint8_t count)
{
    count = fault_index("stage5_toss_kind", "toss count", count, STAGE5_TOSS_PHASES);
    return stage5_data.b1_toss_kinds[count];
}

Stage5Scatter stage5_scatter(uint8_t piece)
{
    piece = fault_index("stage5_scatter", "scatter piece", piece, STAGE5_SCATTER_PIECES);
    return stage5_data.b1_scatter[piece];
}

int16_t stage5_scatter_vx(uint8_t piece)
{
    piece = fault_index("stage5_scatter_vx", "scatter piece", piece, STAGE5_SCATTER_PIECES);
    return stage5_data.b1_scatter_vxs[piece];
}

int16_t stage5_scatter_vy(uint8_t piece)
{
    piece = fault_index("stage5_scatter_vy", "scatter piece", piece, STAGE5_SCATTER_PIECES);
    return stage5_data.b1_scatter_vys[piece];
}
