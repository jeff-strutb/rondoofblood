/*
 * save.h: the backup file (src/rondo/system/disc_load.c BackupRead, BackupWrite, BackupFormat), as the one native save.
 */
#ifndef RONDO_SAVE_H
#define RONDO_SAVE_H

#include <stdbool.h>
#include <stdint.h>

/* @routine 0048:424 BackupRead: the save file into g.save_file; false when there is none (the original's "not formatted":
   the file is then made, as BackupFormat did, with every byte zero in g, and written on the next save_write). */
bool save_read(void);
/* @routine 0048:443 BackupWrite: g.save_file, written. false when the engine refuses the write. */
bool save_write(void);

/* @routine 0045:3D7 SaveProgress: the working bytes (the character, the continues, the stages reached and visited) into the slot g.save_slot
   of the file, and the file written. false when the write was refused. */
bool save_progress(void);
/* @routine 0045:3E1 SaveScore: as save_progress, with the stage's score (g.score_add, BCD) first added to the slot's total,
   stopping at 999999. */
bool save_score(void);

/* The stage code's marks over bytes of the file, by the typed fields they are (see save.c): $2C to $33 set to `value`; $4C cleared; $6B to $6E cleared. */
void save_rush_marks_set(uint8_t value);
void save_gate_mark_clear(void);
void save_block_marks_clear(void);

#endif
