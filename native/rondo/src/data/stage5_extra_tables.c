/*
 * stage5_extra_tables.c: the readers of stage 5's kinds $27 and $2D's tables (stage5_extra_tables.h), over the tables as the game
 * holds them (stage5_data.h, written by tools/tablegen).
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage5_data.h"
#include "data/stage5_extra_tables.h"
#include "data/data_internal.h"

/* A kind of throw no maker of kind $27 gives (tools/tablegen gen_stage5.c throw_kind_reached). */
static unsigned throw_kind(unsigned kind)
{
    if (kind >= STAGE5_EXTRA_THROWS) {
        fprintf(stderr, "rondo: stage 5 has no kind of throw %u\n", kind);
        exit(1);
    }
    return kind;
}

/* Eight bytes a kind and four a facing: the kind of throw (0 or 1) and the facing (a bit). */
int16_t stage5_throw_vx(unsigned kind, unsigned facing_left)
{
    return stage5_data.extra_throws[throw_kind(kind)][data_index(facing_left, 2u, __func__)].vx;
}

int16_t stage5_throw_vy(unsigned kind, unsigned facing_left)
{
    return stage5_data.extra_throws[throw_kind(kind)][data_index(facing_left, 2u, __func__)].vy;
}

FrameList stage5_throw_list(unsigned kind)
{
    FrameList list = stage5_data.extra_throw_lists[throw_kind(kind)];

    if (!list) {
        fprintf(stderr, "rondo: stage 5 has no throw list %u\n", kind);
        exit(1);
    }
    return list;
}

/* Four bytes a box at four times the number, in a byte; the caller keeps the number to 0 to $13. */
Stage5ExtraBox stage5_follower_box(unsigned n)
{
    if (n >= STAGE5_EXTRA_BOXES) {
        fprintf(stderr, "rondo: stage 5 has no follower box %u\n", n);
        exit(1);
    }
    return stage5_data.extra_follower_boxes[n];
}
