/*
 * dev_keyframe.h: the recorded runs' keyframe start (tests/rondo/runs/README.md), a development aid beside the test mode
 * (dev_trace.h). Off unless RONDO_TRACE_KEYS names a run's keyframes (keys.gz, uncompressed). With RONDO_TRACE_START, the logic
 * frame of one of them, the test mode starts the game there: as that logic frame begins, the game's state is taken from the
 * keyframe's memory, and the run's pads are fed from that frame on.
 */
#ifndef RONDO_DEV_KEYFRAME_H
#define RONDO_DEV_KEYFRAME_H

#include <stdbool.h>
#include <stdint.h>

#ifdef RONDO_DEV
/* Sets g from the keyframe at logic frame `frame` of the run's keyframes (RONDO_TRACE_KEYS). Ends the run, naming why, when there is
   no such keyframe. */
void dev_keyframe_apply(uint32_t frame);
#else
static inline void dev_keyframe_apply(uint32_t frame) { (void)frame; }
#endif

#endif
