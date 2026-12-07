/*
 * save.c: BackupRead and BackupWrite over npce_save_* (decision 6: the file the original kept, by name; no compatibility
 * with the console's 2 KB format). BackupFormat and BackupFailed have no native form: a missing file reads as zero bytes,
 * and a refused write is reported to the caller, which goes on.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "npce/npce.h"
#include "data/data.h"
#include "system/save.h"
#include "system/state.h"

#define SAVE_NAME "rondo"

/* One slot's disk bytes (the original's $30) made from the typed slot, and the typed slot read from them. The continues and the score total
   are numbers in the struct and packed decimal bytes (low byte first) on the disk. */
static void slot_pack(const SaveSlot *slot, uint8_t *out)
{
    out[0x00] = slot->character_bits;
    memcpy(out + 0x01, slot->reached, SAVE_STAGE_BYTES);
    memcpy(out + 0x0B, slot->visited, SAVE_STAGE_BYTES);
    memcpy(out + 0x15, slot->name, sizeof slot->name);
    out[0x1D] = decimal_pair(slot->continues, 0);
    out[0x1E] = decimal_pair(slot->continues, 1);
    out[0x1F] = decimal_pair(slot->score_total, 0);
    out[0x20] = decimal_pair(slot->score_total, 1);
    out[0x21] = decimal_pair(slot->score_total, 2);
    out[0x22] = slot->bought[0];
    out[0x23] = slot->bought[1];
    out[0x24] = slot->intro_seen;
    out[0x25] = slot->bonus_seen;
    memcpy(out + 0x26, slot->spare, sizeof slot->spare);
}

static void slot_unpack(SaveSlot *slot, const uint8_t *in)
{
    slot->character_bits = in[0x00];
    memcpy(slot->reached, in + 0x01, SAVE_STAGE_BYTES);
    memcpy(slot->visited, in + 0x0B, SAVE_STAGE_BYTES);
    memcpy(slot->name, in + 0x15, sizeof slot->name);
    slot->continues = (uint16_t)decimal_number(in[0x1D]) + 100u * decimal_number(in[0x1E]);
    slot->score_total = decimal_number(in[0x1F]) + 100u * decimal_number(in[0x20]) + 10000u * decimal_number(in[0x21]);
    slot->bought[0] = in[0x22];
    slot->bought[1] = in[0x23];
    slot->intro_seen = in[0x24];
    slot->bonus_seen = in[0x25];
    memcpy(slot->spare, in + 0x26, sizeof slot->spare);
}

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
        memset(&g.save_file, 0, sizeof g.save_file);
        return false;
    }
    for (unsigned slot = 0; slot < SAVE_SLOTS; slot++)
        slot_unpack(&g.save_file.slots[slot], bytes + slot * SAVE_SLOT_BYTES);
    return true;
}

/*
 * @routine 0048:443 BackupWrite
 * WHAT IT DOES: Writes the game's copy of the file back.
 */
bool save_write(void)
{
    uint8_t bytes[SAVE_FILE_BYTES];

    memset(bytes, 0, sizeof bytes);
    for (unsigned slot = 0; slot < SAVE_SLOTS; slot++)
        slot_pack(&g.save_file.slots[slot], bytes + slot * SAVE_SLOT_BYTES);
    return npce_save_write(SAVE_NAME, bytes, sizeof bytes) == 0;
}

/* Stage code of the original wrote marks over bytes of the file by their offsets ($2C to $33, $4C, $6B to $6E: SaveBuffer plus an offset). On
   the disk those bytes are these slots' fields, so the typed file names them: $2C to $2F the last four of slot 0's unnamed bytes, $30 slot 1's
   first byte and $31 to $33 its first three stage bytes; $4C slot 1's name's last tile; $6B to $6E slot 2's first four visited bytes. */
void save_rush_marks_set(uint8_t value)
{
    SaveSlot *first = &g.save_file.slots[0];
    SaveSlot *second = &g.save_file.slots[1];

    for (unsigned i = 6; i < 10; i++)
        first->spare[i] = value;
    second->character_bits = value;
    for (unsigned i = 0; i < 3; i++)
        second->reached[i] = value;
}

void save_gate_mark_clear(void)
{
    g.save_file.slots[1].name[7] = 0;
}

void save_block_marks_clear(void)
{
    for (unsigned i = 0; i < 4; i++)
        g.save_file.slots[2].visited[i] = 0;
}

/* The slot's progress copied in (the character, the continues, the $14 stage bytes of StagesReached and StagesVisited), then the file
   written. A slot's place on the disk is its index times $30 (SAVE_SLOT_BYTES). */
static bool save_slot_progress(SaveSlot *slot)
{
    slot->character_bits = g.progress_character;
    slot->continues = g.continues;
    memcpy(slot->reached, g.stages_reached, SAVE_STAGE_BYTES);
    memcpy(slot->visited, g.stages_visited, SAVE_STAGE_BYTES);
    return save_write();
}

/* The slot in use. A slot number past SAVE_SLOTS (3, state.h) stops the run: the original's file has those three slots and no wrap. */
static SaveSlot *slot_in_use(const char *routine)
{
    if (g.save_slot < 0 || g.save_slot >= SAVE_SLOTS) {
        fprintf(stderr, "rondo: %s: save slot %d is not one of the %u slots\n", routine, (int)g.save_slot, (unsigned)SAVE_SLOTS);
        exit(1);
    }
    return &g.save_file.slots[g.save_slot];
}

/*
 * @routine 0045:3D7 SaveProgress
 * WHAT IT DOES: The file read, the character, the continues, the stages reached and the stages visited copied into the slot
 * in use, and the file written.
 */
bool save_progress(void)
{
    (void)save_read();
    return save_slot_progress(slot_in_use("save_progress"));
}

/*
 * @routine 0045:3E1 SaveScore
 * WHAT IT DOES: As SaveProgress, and first adds the stage's score to the slot's total, stopping at 999999.
 */
bool save_score(void)
{
    SaveSlot *slot = slot_in_use("save_score");
    uint32_t sum;

    (void)save_read();
    /* the original added in decimal mode and a carry out of the last byte set every digit to 9: the sum, held at 999999 */
    sum = slot->score_total + g.score_add;
    slot->score_total = sum > 999999u ? 999999u : sum;
    return save_slot_progress(slot);
}
