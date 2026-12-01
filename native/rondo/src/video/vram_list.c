/*
 * vram_list.c: the VRAM lists and command streams of the scene overlays (src/rondo/system/vram_update.c, the 00C5 build):
 * a list of entries, each a tile bank, a video memory address and a source, either a block of words copied or a stream of
 * commands that write words, repeat one, and move the write address. Natively the lists are bytes in the scene's windows
 * (system/scene.h) and the words go to video memory (video.h); nothing is written to a port.
 *
 * Entry (six bytes): the source's bank, flags, the write address (two bytes), the source address (two bytes); flags bit 7
 * set: a word copy, with one more byte, the number of blocks of sixteen words (0 is 256); else a stream of commands at the
 * source. Flags bit 0: an address-add command keeps its high byte whole. The list ends at a bank byte of $FF.
 * Stream commands: $FF end; $FE add the two bytes to the last address set and write there (the high byte masked to four
 * bits unless the flags' bit 0); $FD set the write address and the kept address; $00 pairs: a count (0 is 256), a fixed
 * high byte, then that many low bytes; $01 to $7F repeat: that count of one word (low, high); $80 to $FC: the count less
 * $80 of words (low, high each), inline.
 */
#include <stdio.h>
#include <stdlib.h>

#include "system/scene.h"
#include "system/state.h"
#include "video/video.h"

#define LIST_END 0xFF
#define STREAM_END 0xFF
#define STREAM_ADDRESS_ADD 0xFE
#define STREAM_ADDRESS 0xFD
#define FLAG_WORDS 0x80
#define FLAG_WHOLE_HIGH 0x01
#define BANK_SHIFT_FIRST 0x28           /* banks from here to the next limit are lowered unless the idle flag's bit 0 is set */
#define BANK_SHIFT_LIMIT 0x30
#define BANK_SHIFT 0x18
#define BANK_REPLACEMENT 0x31           /* bank 0, when the idle flag's bit 0 is set */
#define SOURCE_FIRST (40u * 1024u)            /* the source address lies in the two windows above the scene's first */
#define SOURCE_LIMIT (56u * 1024u)
#define BLOCK_WORDS 16u

static uint16_t write_at;               /* the video memory's write address now */
static uint16_t kept_at;                /* the last address a list or stream set */

static void put_word(uint8_t low, uint8_t high)
{
    uint16_t word = (uint16_t)(low | high << 8);

    vram_write(write_at, &word, 1);
    write_at = (uint16_t)((write_at + 1) & (VRAM_WORDS - 1));
}

/* One stream of commands from `p`, with the entry's flags. */
static void run_commands(const uint8_t *p, uint8_t flags)
{
    for (;;) {
        uint8_t command = p[0];
        unsigned count;

        if (command == STREAM_END)
            return;
        if (command == 0) {                         /* pairs */
            count = p[1] ? p[1] : 256;
            for (unsigned i = 0; i < count; i++)
                put_word(p[3 + i], p[2]);
            p += 3 + count;
        } else if (!(command & 0x80)) {             /* a word repeated */
            for (unsigned i = 0; i < command; i++)
                put_word(p[1], p[2]);
            p += 3;
        } else if (command == STREAM_ADDRESS_ADD) {
            unsigned sum = (unsigned)(p[1] | p[2] << 8) + kept_at;

            write_at = (uint16_t)(flags & FLAG_WHOLE_HIGH ? sum : sum & 0x0FFF);
            p += 3;
        } else if (command == STREAM_ADDRESS) {
            kept_at = write_at = (uint16_t)(p[1] | p[2] << 8);
            p += 3;
        } else {                                    /* inline words */
            count = command & 0x7F;
            for (unsigned i = 0; i < count; i++)
                put_word(p[1 + 2 * i], p[2 + 2 * i]);
            p += 1 + 2 * count;
        }
    }
}

/* The source address of an entry in the banks its bank byte names, or NULL where it lies outside them. */
static VramResolve resolver;

/* The default: the source in the game's banks, `bank` (already lowered as the list loop does) and the next, the address in the
   two windows above the scene's first. A scene's own resolver calls this for what is not in its image. */
const uint8_t *vram_source_in_banks(uint8_t bank, uint16_t address)
{
    uint8_t first = bank;

    if (address < SOURCE_FIRST || address >= SOURCE_LIMIT)
        return 0;
    return data_bank(first) + (address - SOURCE_FIRST);
}

static const uint8_t *source_of(uint8_t bank, uint16_t address)
{
    return resolver ? resolver(bank, address) : vram_source_in_banks(bank, address);
}

/*
 * @routine 00C5:169 VramListRun
 * @routine 00C5:1CD VramCommandsFetch
 * @routine 00C5:201 VramCommandsNext
 * @routine 00C5:20E VramCommandsRepeat
 * @routine 00C5:22B VramCommandsPairs
 * @routine 00C5:247 VramCommandsAddressAdd
 * @routine 00C5:266 VramCommandsAddress
 * @routine 00C5:27F CopyWordsToVdc
 * WHAT IT DOES: Runs a VRAM list: each entry maps its tile bank, sets the video memory's write address, and copies words
 * or runs a stream of commands, until the list's end.
 * HOW: The routines of the command loop are the cases of run_commands; the bank byte is lowered by $18 from $28 up
 * to $30 unless the idle flag's bit 0 is set, and a zero one becomes $31 when it is.
 */
void vram_list_run(const uint8_t *list)
{
    const uint8_t *p = list;

    while (p[0] != LIST_END) {
        uint8_t bank = p[0];
        uint8_t flags = p[1];
        const uint8_t *source;

        if (bank == 0 && (g.idle_flag & 1))
            bank = BANK_REPLACEMENT;
        if (bank >= BANK_SHIFT_FIRST && bank < BANK_SHIFT_LIMIT && !(g.idle_flag & 1))
            bank = (uint8_t)(bank - BANK_SHIFT);
        kept_at = write_at = (uint16_t)(p[2] | p[3] << 8);
        source = source_of(bank, (uint16_t)(p[4] | p[5] << 8));
        if (getenv("RONDO_DEV_TRACE")) {         /* a development aid: each entry, and whether its source holds anything */
            unsigned set = 0;

            for (unsigned i = 0; source && i < 32; i++)
                set += source[i] != 0;
            fprintf(stderr, "trace: vram list entry bank %02X flags %02X to %04X from %02X%02X: %s, %u of the first 32 bytes non-zero\n",
                    (unsigned)bank, (unsigned)flags, (unsigned)write_at, (unsigned)p[5], (unsigned)p[4],
                    source ? "resolved" : "NOT resolved", set);
        }
        if (!source) {
            fprintf(stderr, "rondo: a VRAM list's source (%02X%02X) lies outside its banks\n", p[5], p[4]);
            p += (flags & FLAG_WORDS) ? 7 : 6;
            continue;
        }
        if (flags & FLAG_WORDS) {
            unsigned blocks = p[6] ? p[6] : 256;

            for (unsigned i = 0; i < blocks * BLOCK_WORDS; i++)
                put_word(source[2 * i], source[2 * i + 1]);
            p += 7;
        } else {
            run_commands(source, flags);
            p += 6;
        }
    }
}

/*
 * @routine 00C5:151 VramListFromIndex
 * WHAT IT DOES: Runs the VRAM list whose number is `number`: the overlay's table of lists (words, each an address in the
 * scene's windows) gives its pointer.
 */
void vram_list_run_with(const uint8_t *list, VramResolve resolve)
{
    resolver = resolve;
    vram_list_run(list);
    resolver = 0;
}

void vram_list_from_table(const uint8_t *table, uint8_t number)
{
    const uint8_t *list = scene_at((uint16_t)(table[2 * number] | table[2 * number + 1] << 8));

    if (list)
        vram_list_run(list);
}
