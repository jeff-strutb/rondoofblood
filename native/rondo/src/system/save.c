/*
 * save.c: BackupRead and BackupWrite over npce_save_* (decision 6: the file the original kept, by name, with a check value after it; no
 * compatibility with the console's 2 KB format). BackupFormat and BackupFailed have no native form: a missing file reads as zero bytes,
 * and a refused write is reported to the caller, which goes on.
 */
#include <string.h>

#include "npce/npce.h"
#include "data/data.h"
#include "system/dev_trace.h"
#include "system/fault.h"
#include "system/save.h"
#include "system/state.h"

#define SAVE_NAME "rondo"

/* The file on disk is the $90 bytes of the original's file and then a check value over them: the CRC-32 of the IEEE 802.3 (reflected
   polynomial $EDB88320, start value and final exclusive-or $FFFFFFFF), four bytes, low byte first. The engine's saves have no
   integrity check of their own (nativepce docs/api.md section 8: a save is a file by its name, with no header and no card file
   system), and the original's file had the card's, which BackupRead answered as 2 when it failed. */
#define SAVE_CHECK_BYTES 4u
#define SAVE_DISK_BYTES (SAVE_FILE_BYTES + SAVE_CHECK_BYTES)

static uint32_t save_check(const uint8_t *bytes, unsigned count)
{
    uint32_t crc = 0xFFFFFFFFu;

    for (unsigned i = 0; i < count; i++) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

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

void save_slot_unpack(SaveSlot *slot, const uint8_t *in)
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
 * WHAT IT DOES: Reads the backup file into the game's copy. With no file there, the copy is zero (a formatted file) and the answer is
 * SAVE_READ_NONE. A file that is not SAVE_DISK_BYTES long, or whose last four bytes are not the check value of the first $90, is the
 * reference's bad file (its bm_read answer 2, the card's checksum failing): the bytes that were there (up to $90) are unpacked, the rest
 * is zero, and the answer is SAVE_READ_BAD. A file written before the check value was added is $90 bytes, so it reads as bad.
 */
SaveRead save_read(void)
{
    uint8_t bytes[SAVE_DISK_BYTES + 1];
    /* the test mode (dev_trace.h) plays a recorded run, which starts with no saves: its own file, not the save folder's */
    int got = dev_trace_enabled() ? dev_trace_save_read(bytes, sizeof bytes) : npce_save_read(SAVE_NAME, bytes, sizeof bytes);
    SaveRead result = SAVE_READ_OK;

    if (got < 0) {
        memset(&g.save_file, 0, sizeof g.save_file);
        return SAVE_READ_NONE;
    }
    if (got != (int)SAVE_DISK_BYTES ||
        save_check(bytes, SAVE_FILE_BYTES) != (uint32_t)(bytes[SAVE_FILE_BYTES] | bytes[SAVE_FILE_BYTES + 1] << 8 | bytes[SAVE_FILE_BYTES + 2] << 16 |
                                                         (uint32_t)bytes[SAVE_FILE_BYTES + 3] << 24)) {
        result = SAVE_READ_BAD;
        if (got > (int)SAVE_FILE_BYTES)
            got = (int)SAVE_FILE_BYTES;
        memset(bytes + got, 0, SAVE_FILE_BYTES - (unsigned)got);
    }
    for (unsigned slot = 0; slot < SAVE_SLOTS; slot++)
        save_slot_unpack(&g.save_file.slots[slot], bytes + slot * SAVE_SLOT_BYTES);
    return result;
}

/*
 * @routine 0048:443 BackupWrite
 * WHAT IT DOES: Writes the game's copy of the file back.
 */
bool save_write(void)
{
    uint8_t bytes[SAVE_DISK_BYTES];
    uint32_t check;

    memset(bytes, 0, sizeof bytes);
    for (unsigned slot = 0; slot < SAVE_SLOTS; slot++)
        slot_pack(&g.save_file.slots[slot], bytes + slot * SAVE_SLOT_BYTES);
    check = save_check(bytes, SAVE_FILE_BYTES);
    for (unsigned i = 0; i < SAVE_CHECK_BYTES; i++)
        bytes[SAVE_FILE_BYTES + i] = (uint8_t)(check >> (8u * i));
    if (dev_trace_enabled())            /* a recorded run leaves the player's saves as they were */
        return dev_trace_save_write(bytes, sizeof bytes) == 0;
    return npce_save_write(SAVE_NAME, bytes, sizeof bytes) == 0;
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

/* The slot in use. No slot chosen, or a slot number past SAVE_SLOTS (3, state.h), is a fault and gives slot 0: the original's file
   has those three slots and no wrap. */
static SaveSlot *slot_in_use(void)
{
    if (!g.save_slot.chosen) {
        fault("slot_in_use", "save slot, none chosen", SAVE_SLOTS, SAVE_SLOTS);
        return &g.save_file.slots[0];
    }
    return &g.save_file.slots[fault_index("slot_in_use", "save slot", g.save_slot.index, SAVE_SLOTS)];
}

/*
 * @routine 0045:3D7 SaveProgress
 * WHAT IT DOES: The file read, the character, the continues, the stages reached and the stages visited copied into the slot
 * in use, and the file written.
 */
bool save_progress(void)
{
    (void)save_read();
    return save_slot_progress(slot_in_use());
}

/*
 * @routine 0045:3E1 SaveScore
 * WHAT IT DOES: As SaveProgress, and first adds the stage's score to the slot's total, stopping at 999999.
 */
bool save_score(void)
{
    SaveSlot *slot = slot_in_use();
    uint32_t sum;

    (void)save_read();
    /* the original added in decimal mode and a carry out of the last byte set every digit to 9: the sum, held at 999999 */
    sum = slot->score_total + g.score_add;
    slot->score_total = sum > 999999u ? 999999u : sum;
    return save_slot_progress(slot);
}
