/*
 * save.h: the backup file (src/rondo/system/disc_load.c BackupRead, BackupWrite, BackupFormat), as the one native save.
 */
#ifndef RONDO_SAVE_H
#define RONDO_SAVE_H

#include <stdbool.h>
#include <stdint.h>

/* The answer of save_read: the reference's bm_read answers 0 (read), 1 (no file) and 2 (bad file: the checksum fails; here, a file
   that is not the file's size plus its check value, or whose check value does not match: save.c). */
typedef enum SaveRead {
    SAVE_READ_OK,
    SAVE_READ_NONE,
    SAVE_READ_BAD
} SaveRead;

/* @routine 0048:424 BackupRead: the save file into g.save_file. NONE: the copy is zero (the original's "not formatted"; the file is made
   by save_write). BAD: what was read is in the copy, the rest zero. */
SaveRead save_read(void);
/* @routine 0048:443 BackupWrite: g.save_file, written. false when the engine refuses the write. */
bool save_write(void);

/* @routine 0045:3D7 SaveProgress: the working bytes (the character, the continues, the stages reached and visited) into the slot g.save_slot
   of the file, and the file written. false when the write was refused. */
bool save_progress(void);
/* @routine 0045:3E1 SaveScore: as save_progress, with the stage's score (g.score_add, BCD) first added to the slot's total,
   stopping at 999999. */
bool save_score(void);
/* A slot of the file from its SAVE_SLOT_BYTES bytes as the disk and the original's copy at $7D00 hold them (packed decimal made
   numbers). */
struct SaveSlot;
void save_slot_unpack(struct SaveSlot *slot, const uint8_t *bytes);

#endif
