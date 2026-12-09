/*
 * dev_padmap.h: the lockstep pad (system/dev_padmap.c), a development aid, not part of the game: off unless RONDO_DEV_PADMAP=FILE
 * is in the environment. The file gives the first pad as the original's logic read it, by the state the logic began from;
 * tools/rondo/lockstep writes it from the original's record.
 */
#ifndef RONDO_DEV_PADMAP_H
#define RONDO_DEV_PADMAP_H

#include <stdbool.h>
#include <stdint.h>

#ifdef RONDO_DEV
/* The pad the file gives for the state this frame's logic begins from, into *pad; false (and *pad as it was) when the file is
   not set or has no line for that state. */
bool dev_padmap_find(uint8_t *pad);
#else
static inline bool dev_padmap_find(uint8_t *pad) { (void)pad; return false; }
#endif

#endif
