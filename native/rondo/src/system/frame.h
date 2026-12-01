/*
 * frame.h: one update, which is one frame of the original (docs/rondo/native/FRAME.md sections 1 and 2).
 */
#ifndef RONDO_FRAME_H
#define RONDO_FRAME_H

#include <stdbool.h>

#include "npce/npce.h"

/* update: the vertical blank's game work, then the frame's logic or the running wait's end, then the frame's end. */
void frame_update(const npce_input *input);
/* The vertical blank's work, which frame_update calls first: the frame's count, the pad and the video half. */
void frame_start(const npce_input *input);
/* True while a wait runs (the original's LateFrame frames): the frame's logic does not run. */
bool frame_waiting(void);
/* Forgets any running wait (game_start calls it). */
void frame_reset(void);

#endif
