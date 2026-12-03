/*
 * dev_record.h: the lockstep record (a development aid beside RONDO_DEV_TRACE, not part of the game: off unless
 * RONDO_DEV_RECORD=FILE is in the environment). Each update writes what paltrace's "record" writes for a frame of the
 * original: the objects' fields and the globals at their places in a work-RAM image, the sprite list as SAT words, and the
 * sound calls made in the update. tools/rondo/lockstep compares the two.
 */
#ifndef RONDO_DEV_RECORD_H
#define RONDO_DEV_RECORD_H

#include <stdint.h>

enum {
    DEV_RECORD_SOUND = 1,               /* SoundCommand */
    DEV_RECORD_TRACK_ONCE = 2,          /* CdPlayOnce */
    DEV_RECORD_TRACK_REPEAT = 3,        /* CdPlayRepeat */
    DEV_RECORD_ADPCM_LOAD = 4,          /* AdpcmLoad */
    DEV_RECORD_VOICE = 5                /* AdpcmPlayFromDisc */
};

/* A sound call of this update, as the original's routine took it at its entry. */
void dev_record_event(uint8_t kind, uint8_t value);
/* The update's record, once its logic and its sprite list are done. */
void dev_record_frame(void);

#endif
