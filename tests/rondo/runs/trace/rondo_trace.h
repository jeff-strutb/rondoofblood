/*
 * rondo_trace.h: the recorded runs' input and trace files, for the original (rondoplay trace) and for every port.
 *
 * A run is played by logic frame: the frames in which the game's logic runs (FrameInterrupt with zFrameBusy clear in
 * the original). Loading, lag and a platform's own timing do not count, so every port meets the same inputs at the same
 * moments of the game.
 *
 * NAME.input (tests/rondo/runs): what to feed.
 *   "RONDOINPUT1\n", u32 the backup memory's length and its bytes (what the game starts with; 0 for a fresh one),
 *   u32 the count of logic frames, then a u16 for each: the pad the game reads in that logic frame, bit 0 I, 1 II,
 *   2 Select, 3 Run, 4 Up, 5 Right, 6 Down, 7 Left (set: pressed); bit 15 the player takes no damage in that frame (the
 *   recording's invincibility: the original clears the player's OBJ_HIT_TAKEN as the frame's logic begins).
 *
 * NAME.trace (the original's in build/rondo/runs, gzip; a port's plain or gzip): what came of it.
 *   "RONDOTRACE1\n", one line of the value names (rondo_trace_fields.h's RT_NAME_LIST) joined by commas and "\n",
 *   then a record for each logic frame, as its logic ends: u32 the logic frame (0 the first), u16 its pad as above,
 *   then a u16 for each value.
 *
 * All numbers little-endian. tools/rondo/runcompare.py compares a port's trace with the original's.
 */
#ifndef RONDO_TRACE_H
#define RONDO_TRACE_H

#include <stdint.h>
#include <stdio.h>

#include "rondo_trace_fields.h"

#define RONDO_PAD_I        0x0001u
#define RONDO_PAD_II       0x0002u
#define RONDO_PAD_SELECT   0x0004u
#define RONDO_PAD_RUN      0x0008u
#define RONDO_PAD_UP       0x0010u
#define RONDO_PAD_RIGHT    0x0020u
#define RONDO_PAD_DOWN     0x0040u
#define RONDO_PAD_LEFT     0x0080u
#define RONDO_NO_DAMAGE    0x8000u

typedef struct RondoInput {
    uint8_t *backup;                    /* the backup memory the game starts with */
    uint32_t backup_len;
    uint16_t *pads;                     /* one for each logic frame */
    uint32_t frames;
} RondoInput;

/* Reads NAME.input. Returns 0, or -1 (with errno or a bad file). */
int rondo_input_load(const char *path, RondoInput *in);
/* The pad for logic frame n; past the end, nothing pressed. */
uint16_t rondo_input_pad(const RondoInput *in, uint32_t n);
void rondo_input_free(RondoInput *in);

typedef struct RondoTrace {
    FILE *f;
} RondoTrace;

/* Starts a trace at path (plain; runcompare.py reads it, or a gzip of it). Returns 0, or -1. */
int rondo_trace_open(RondoTrace *t, const char *path);
/* One logic frame, as its logic ends: values[RT_COUNT], each field's value (rondo_trace_fields.h says where each one
   is: RT_OBJ_X + slot, and so on). A port fills them from its own state, by what each field means. */
void rondo_trace_frame(RondoTrace *t, uint32_t n, uint16_t pad, const uint16_t values[RT_COUNT]);
void rondo_trace_close(RondoTrace *t);

#endif
