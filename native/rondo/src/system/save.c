/*
 * save.c: BackupRead and BackupWrite over npce_save_* (decision 6: the file the original kept, by name; no compatibility
 * with the console's 2 KB format). BackupFormat and BackupFailed have no native form: a missing file reads as zero bytes,
 * and a refused write is reported to the caller, which goes on.
 */
#include <string.h>

#include "npce/npce.h"
#include "system/save.h"
#include "system/state.h"

#define SAVE_NAME "rondo"

/*
 * @routine 0048:424 BackupRead
 * @routine 0048:47A BackupFormat
 * WHAT IT DOES: Reads the backup file into the game's copy. With no file there, the copy is zero (a formatted file).
 */
bool save_read(void)
{
    uint8_t bytes[SAVE_FILE_BYTES];
    int got = npce_save_read(SAVE_NAME, bytes, sizeof bytes);

    if (got != (int)sizeof bytes) {
        memset(g.save_file.bytes, 0, sizeof g.save_file.bytes);
        return false;
    }
    memcpy(g.save_file.bytes, bytes, sizeof bytes);
    return true;
}

/*
 * @routine 0048:443 BackupWrite
 * WHAT IT DOES: Writes the game's copy of the file back.
 */
bool save_write(void)
{
    return npce_save_write(SAVE_NAME, g.save_file.bytes, sizeof g.save_file.bytes) == 0;
}
