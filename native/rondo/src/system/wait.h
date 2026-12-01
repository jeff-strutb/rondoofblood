/*
 * wait.h: the game's waits (docs/rondo/native/FRAME.md section 3). A routine that can wait returns a WaitRun. WAIT_ON:
 * it has begun or is running a wait, and its caller returns WAIT_ON up to the mode handler too. The next time the wait
 * has run out, the mode handler is called again, and each routine on the chain is entered from its top and goes on from
 * its own resume point (a `static` of its file, 0 on entry, never a local across a wait).
 */
#ifndef RONDO_WAIT_H
#define RONDO_WAIT_H

#include <stdbool.h>

typedef enum { WAIT_DONE = 0, WAIT_ON } WaitRun;

/* The running routine waits `frames` updates (1: the original's wait for the next vertical blank). Returns WAIT_ON, for
   the caller to return. */
WaitRun wait_frames(unsigned frames);

#endif
