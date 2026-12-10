/*
 * dev_trace.h: the recorded runs' test mode (docs/rondo/VERIFY.md section 5), a development aid, not part of the game: off unless
 * RONDO_TRACE_INPUT names a run's input (tests/rondo/runs/NAME.input). Then the game reads the run's pad for each logic frame in
 * place of the keyboard and controllers, clears the player's hit taken as a logic frame with the no-damage bit begins, and writes
 * each logic frame's values to RONDO_TRACE_OUT (default rondo.trace) as its logic ends, for tools/rondo/runcompare.py. At the
 * input's end the trace is closed and the run ends. RONDO_TRACE_ENGINE_INPUT=FILE also writes the pads fed, by update, as the
 * engine's --input reads them, so that a build without the development aids can be given the same run. RONDO_TRACE_FAST=N plays
 * the run N times as fast, for watching it in a window: each of the engine's updates runs N of the game's and draws the last;
 * RONDO_TRACE_FAST=max as many as fit in most of an update's time (the whole of a long run in seconds).
 *
 * A logic frame is a frame whose logic starts afresh (system/frame.c: logic_at 0 and no wait running); the updates a wait inside
 * it takes belong to it and read its pad, as the original's late frames came inside its logic frame.
 */
#ifndef RONDO_DEV_TRACE_H
#define RONDO_DEV_TRACE_H

#include <stdbool.h>
#include <stdint.h>

#include "npce/npce.h"

#ifdef RONDO_DEV
/* True when RONDO_TRACE_INPUT is set and its input was read (read once; a bad file ends the run). */
bool dev_trace_enabled(void);
/* The update's input: the engine's, or in the test mode the run's pad for the logic frame in progress (or the next one) and
   nothing else pressed. */
const npce_input *dev_trace_input(const npce_input *engine);
/* A logic frame's logic begins: the run's no-damage bit clears the player's hit taken. */
void dev_trace_logic_begins(void);
/* A logic frame's logic has ended: its record is written. */
void dev_trace_logic_ends(void);
/* True while a logic frame of the run is in progress; *frame its number. */
bool dev_trace_frame(uint32_t *frame);
/* The test mode's save file: the run's own, which starts with none and lasts while the run plays (the save folder's file is neither
   read nor written). As npce_save_read and npce_save_write: the bytes read (-1 with no file yet), and 0 when written. */
int dev_trace_save_read(void *data, uint32_t size);
int dev_trace_save_write(const void *data, uint32_t size);
/* RONDO_TRACE_FAST: true when the test mode plays fast and the run goes on; then dev_trace_fast_more says whether another of the
   game's updates fits in this engine update's time. */
bool dev_trace_fast_start(void);
bool dev_trace_fast_more(void);
#else
static inline bool dev_trace_frame(uint32_t *frame) { (void)frame; return false; }
static inline bool dev_trace_enabled(void) { return false; }
static inline const npce_input *dev_trace_input(const npce_input *engine) { return engine; }
static inline void dev_trace_logic_begins(void) {}
static inline void dev_trace_logic_ends(void) {}
static inline int dev_trace_save_read(void *data, uint32_t size) { (void)data; (void)size; return -1; }
static inline int dev_trace_save_write(const void *data, uint32_t size) { (void)data; (void)size; return -1; }
static inline bool dev_trace_fast_start(void) { return false; }
static inline bool dev_trace_fast_more(void) { return false; }
#endif

#endif
