/*
 * dev_trace.h: the recorded runs' test mode (docs/rondo/VERIFY.md section 5), a development aid, not part of the game: off unless
 * RONDO_TRACE_INPUT names a run's input (tests/rondo/runs/NAME.input). Then the game reads the run's pad for each logic frame in
 * place of the keyboard and controllers, clears the player's hit taken as a logic frame with the no-damage bit begins, and writes
 * each logic frame's values to RONDO_TRACE_OUT (default rondo.trace) as its logic ends, for tools/rondo/runcompare.py. At the
 * input's end the trace is closed and the run ends.
 *
 * A logic frame is a frame whose logic starts afresh (system/frame.c: logic_at 0 and no wait running); the updates a wait inside
 * it takes belong to it and read its pad, as the original's late frames came inside its logic frame.
 */
#ifndef RONDO_DEV_TRACE_H
#define RONDO_DEV_TRACE_H

#include <stdbool.h>

#include "npce/npce.h"

/* True when RONDO_TRACE_INPUT is set and its input was read (read once; a bad file ends the run). */
bool dev_trace_enabled(void);
/* The update's input: the engine's, or in the test mode the run's pad for the logic frame in progress (or the next one) and
   nothing else pressed. */
const npce_input *dev_trace_input(const npce_input *engine);
/* A logic frame's logic begins: the run's no-damage bit clears the player's hit taken. */
void dev_trace_logic_begins(void);
/* A logic frame's logic has ended: its record is written. */
void dev_trace_logic_ends(void);

#endif
