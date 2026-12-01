/*
 * save.h: the backup file (src/rondo/system/disc_load.c BackupRead, BackupWrite, BackupFormat), as the one native save.
 */
#ifndef RONDO_SAVE_H
#define RONDO_SAVE_H

#include <stdbool.h>

/* @routine 0048:424 BackupRead: the save file into g.save_file; false when there is none (the original's "not formatted":
   the file is then made, as BackupFormat did, with every byte zero in g, and written on the next save_write). */
bool save_read(void);
/* @routine 0048:443 BackupWrite: g.save_file, written. false when the engine refuses the write. */
bool save_write(void);

#endif
