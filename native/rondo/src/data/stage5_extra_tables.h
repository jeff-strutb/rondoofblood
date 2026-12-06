/*
 * stage5_extra_tables.h: the tables of stage 5's objects' overlay (sector 0939) its kinds $27 and $2D read, held in
 * data/stage5_data.h. A frame list is a FrameList for object_play_list.
 */
#ifndef RONDO_STAGE5_EXTRA_TABLES_H
#define RONDO_STAGE5_EXTRA_TABLES_H

#include <stdint.h>

#include "data/frame_list.h"

typedef struct Stage5ExtraBox {
    uint8_t dx, dy, half_w, half_h;
} Stage5ExtraBox;

/* @routine 093C:3FF: a throw's speeds by its kind of throw (0 or 1) and facing, and its list by its kind of throw */
int16_t stage5_throw_vx(unsigned kind, unsigned facing_left);
int16_t stage5_throw_vy(unsigned kind, unsigned facing_left);
FrameList stage5_throw_list(unsigned kind);
/* @routine 093D:6A4: the hitbox by the slot before's frame less $27 (0 to $13) */
Stage5ExtraBox stage5_follower_box(unsigned n);

#endif
