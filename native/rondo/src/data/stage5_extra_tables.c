/*
 * stage5_extra_tables.c: the readers of stage 5's kinds $27 and $2D's tables (stage5_extra_tables.h), over the tables as the game
 * holds them (stage5_data.h, written by tools/tablegen).
 */
#include "data/stage5_data.h"
#include "data/stage5_extra_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

/* Eight bytes a kind and four a facing: the kind of throw (0 or 1) and the facing (a bit). A kind of throw no maker of kind $27
   gives (tools/tablegen gen_stage5.c throw_kind_reached) is a fault, and the first kind's. */
int16_t stage5_throw_vx(unsigned kind, unsigned facing_left)
{
    return stage5_data.extra_throws[fault_index("stage5_throw_vx", "kind of throw", kind, STAGE5_EXTRA_THROWS)][data_index(facing_left, 2u, __func__)].vx;
}

int16_t stage5_throw_vy(unsigned kind, unsigned facing_left)
{
    return stage5_data.extra_throws[fault_index("stage5_throw_vy", "kind of throw", kind, STAGE5_EXTRA_THROWS)][data_index(facing_left, 2u, __func__)].vy;
}

FrameList stage5_throw_list(unsigned kind)
{
    FrameList list = stage5_data.extra_throw_lists[fault_index("stage5_throw_list", "kind of throw", kind, STAGE5_EXTRA_THROWS)];

    if (!list) {
        fault("stage5_throw_list", "throw list", kind, STAGE5_EXTRA_THROWS);
        list = no_list;
    }
    return list;
}

/* Four bytes a box at four times the number, in a byte; the caller keeps the number to 0 to $13. */
Stage5ExtraBox stage5_follower_box(unsigned n)
{
    n = fault_index("stage5_follower_box", "number", n, STAGE5_EXTRA_BOXES);
    return stage5_data.extra_follower_boxes[n];
}
