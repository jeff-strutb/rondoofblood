/*
 * dev_record.h: the lockstep record (a development aid beside RONDO_DEV_TRACE, not part of the game: off unless
 * RONDO_DEV_RECORD=FILE is in the environment). Each update writes what paltrace's "record" writes for a frame of the
 * original: the objects' fields and the globals at their places in a work-RAM image, the sprite list as SAT words, and the
 * sound calls made in the update. tools/rondo/lockstep compares the two.
 */
#ifndef RONDO_DEV_RECORD_H
#define RONDO_DEV_RECORD_H

#include <stdbool.h>
#include <stdint.h>

enum {
    DEV_RECORD_SOUND = 1,               /* SoundCommand */
    DEV_RECORD_TRACK_ONCE = 2,          /* CdPlayOnce */
    DEV_RECORD_TRACK_REPEAT = 3,        /* CdPlayRepeat */
    DEV_RECORD_ADPCM_LOAD = 4,          /* AdpcmLoad */
    DEV_RECORD_VOICE = 5                /* AdpcmPlayFromDisc */
};

/* Who last wrote the glyph buffer the original keeps at $3B40 (the stage mask buffer's place): the three menu writers, whose buffers
   are private to their files. The record writes that buffer's bytes at $3B40 instead of the mask buffer's while the game is in a
   menu mode (dev_record.c). No game logic reads this. */
typedef enum { DEV_GLYPH_NONE = 0, DEV_GLYPH_TITLE, DEV_GLYPH_FILE, DEV_GLYPH_SCENE } DevRecordGlyph;

#ifdef RONDO_DEV
void dev_record_glyph_writer(DevRecordGlyph who);

/* A cutscene or ending script placed a list-playing object in `slot` with the kind `kind`; `holds` says the script's list number had bit 7
   (the native object keeps that bit apart from its start argument, where the original's byte held it). The record adds the bit back
   to that slot's start argument for as long as the slot holds that kind. */
void dev_record_list_object(unsigned slot, bool holds, uint8_t kind);

/* A sound call of this update, as the original's routine took it at its entry. */
void dev_record_event(uint8_t kind, uint8_t value);
/* The update's record, once its logic and its sprite list are done. */
void dev_record_frame(void);
#else
static inline void dev_record_glyph_writer(DevRecordGlyph who) { (void)who; }
static inline void dev_record_list_object(unsigned slot, bool holds, uint8_t kind) { (void)slot; (void)holds; (void)kind; }
static inline void dev_record_event(uint8_t kind, uint8_t value) { (void)kind; (void)value; }
static inline void dev_record_frame(void) {}
#endif

#endif
