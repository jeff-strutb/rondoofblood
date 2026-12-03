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

#include "data/data.h"

/* The slot's place in the file and the progress copied in (the character, the continues, the $14 bytes of StagesReached
   and StagesVisited), then the file written. */
static bool save_slot_progress(unsigned offset)
{
    uint8_t *slot = g.save_file.bytes + offset;

    slot[SAVE_CHARACTER] = g.progress_character;
    slot[SAVE_CONTINUES] = (uint8_t)g.continues;
    slot[SAVE_CONTINUES + 1] = (uint8_t)(g.continues >> 8);
    for (unsigned i = 0; i < SAVE_STAGE_BYTES; i++) {
        slot[SAVE_STAGES_REACHED + i] = g.stages_reached[i];
        slot[SAVE_STAGES_VISITED + i] = g.stages_visited[i];
    }
    return save_write();
}

/*
 * @routine 0045:3D7 SaveProgress
 * WHAT IT DOES: The file read, the character, the continues, the stages reached and the stages visited copied into the slot
 * in use, and the file written.
 */
bool save_progress(void)
{
    (void)save_read();
    return save_slot_progress(save_slot_offset(g.save_slot % SAVE_SLOTS));
}

/* A packed-decimal add of two bytes and a carry: the sum and its carry (the processor's decimal mode). */
static uint8_t add_decimal(uint8_t a, uint8_t b, unsigned *carry)
{
    unsigned low = (a & 0x0Fu) + (b & 0x0Fu) + *carry;
    unsigned total;

    if (low >= 0x0A)
        low += 0x06;
    total = low + (a & 0xF0u) + (b & 0xF0u);
    if (total >= 0xA0)
        total += 0x60;
    *carry = total > 0xFF;
    return (uint8_t)total;
}

/*
 * @routine 0045:3E1 SaveScore
 * WHAT IT DOES: As SaveProgress, and first adds the stage's score to the slot's total, in BCD, stopping at 999999.
 */
bool save_score(void)
{
    unsigned offset = save_slot_offset(g.save_slot % SAVE_SLOTS);
    uint8_t *total;
    unsigned carry = 0;

    (void)save_read();
    total = g.save_file.bytes + offset + SAVE_SCORE_TOTAL;
    total[0] = add_decimal(g.score_add[0], total[0], &carry);
    total[1] = add_decimal(g.score_add[1], total[1], &carry);
    total[2] = add_decimal(0, total[2], &carry);
    if (carry) {
        total[0] = 0x99;
        total[1] = 0x99;
        total[2] = 0x99;
    }
    return save_slot_progress(offset);
}
