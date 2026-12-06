/*
 * vram.c: a VRAM list decoded into the pieces the game holds (src/data/vram_list.h), in the context loaded: the list runner's
 * reading of entries and command streams (data/video_tables.c vram_list_uploads, read/ copy) done once here, with each source
 * read from the banks as the context left them.
 *
 * Entry (six bytes): the source's bank, flags, the write address (two bytes), the source address (two bytes); flags bit 7: a word
 * copy, one more byte, the blocks of sixteen words (0 is 256); else a stream of commands at the source. Flags bit 0: an
 * address-add keeps its high byte whole. A bank byte of $FF ends the list. Banks $28 to $2F are lowered by $18 unless the idle
 * flag's bit 0 is set; bank 0 becomes $31 when it is. A source at $8000 to $9FFF lies in the runner's bank 4; at $A000 to $DFFF in
 * the entry's bank and on; elsewhere the runner skips the entry with a message, which here fails.
 *
 * Bank 0 is the one bank the game writes as it runs: SaveVramToRam keeps 512 tile words in it at $1C00 ($BC00 in the window),
 * which a list copies back. A word copy from there is a piece that takes its words from the kept copy. Every other byte of bank 0
 * is what the scenes' reads put there (the core's two fills prove it: a byte no read wrote shows), so a command stream or a word
 * copy is decoded from it (stage 6 secret's boss collapse lists copy words from $0EC4 and $11C4). The kept words' place ($1C00 to $1FFF) is the exception: StageLoad writes them after its scenes' reads (stages
 * with the secret bit, and the two that keep video memory), which the core's contexts do not model, so a stream reading
 * there as bytes fails, unless the unit says (tg_vram_bank0_rewritten) that every scene load of its context came after the
 * last StageLoad, so the bytes are the scenes' own, as the ending's are (gen_ending.c).
 *
 * The idle flag (zIdleFlag, $202F) is written by one place in the game, KernelStart's clear before it
 * idles (system/interrupt.c, 0043:0F9; the native game: system/start.c); nothing sets bit 0. So a list always runs with the bit clear:
 * its idle form is its busy form, and the banks the idle form would read ($31 for bank 0, $28 to $2F unlowered) are never read.
 */
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "tablegen.h"

#define LIST_END 0xFFu
#define STREAM_END 0xFFu
#define STREAM_ADDRESS_ADD 0xFEu
#define STREAM_ADDRESS 0xFDu
#define FLAG_WORDS 0x80u
#define FLAG_WHOLE_HIGH 0x01u
#define BANK_SHIFT_FIRST 0x28u
#define BANK_SHIFT_LIMIT 0x30u
#define BANK_SHIFT 0x18u
#define BANK_REPLACEMENT 0x31u
#define SOURCE_FIRST 0xA000u
#define SOURCE_LIMIT 0xE000u
#define RUNNER_FIRST 0x8000u
#define RUNNER_BANK 4u
#define BLOCK_WORDS 16u
#define MAP_WORDS 0x1000u
#define VRAM_ADDRESS_MASK 0x7FFFu
#define UPLOAD_WORDS_MAX (256u * BLOCK_WORDS)
#define KEPT_BANK 0u
#define KEPT_OFFSET 0x1C00u
#define KEPT_WORDS 0x200u
#define ENTRIES_MAX 64u                 /* a list's entries: more is a list that never ends */
#define STREAM_BYTES_MAX 0x4000u        /* a stream past its banks' 16 KB never ends */

typedef struct Piece {
    bool in_map, kept;
    unsigned at;                        /* the write address: a map entry below MAP_WORDS, else a tile word */
    unsigned count, kept_from;
    uint16_t *words;
} Piece;

typedef struct Decoded {
    Piece *pieces;
    unsigned count, room;
} Decoded;

static bool bank0_rewritten;

void tg_vram_bank0_rewritten(bool rewritten)
{
    bank0_rewritten = rewritten;
}

/* The byte at `offset` from the start of bank `bank`, the banks one after another as the runner's windows map them. */
static uint8_t bank_byte(unsigned bank, unsigned offset)
{
    unsigned b = bank + offset / BANK_BYTES;

    if (b >= DATA_BANKS)
        tg_fail("a VRAM list reads past the last bank");
    if (!bank0_rewritten && b == KEPT_BANK && offset % BANK_BYTES >= KEPT_OFFSET && offset % BANK_BYTES < KEPT_OFFSET + 2u * KEPT_WORDS)
        tg_fail("a VRAM list's command stream reads the kept video memory in bank 0 as bytes");
    return loaded_bank((uint8_t)b)[offset % BANK_BYTES];
}

/* `count` words from `words` (or, when `kept_from` is not UINT32_MAX, from the kept copy from that word) written from `*write_at`
   on, split as the runner's writes are: at the map's end, and at the end of video memory, where the address runs round. */
static void upload(Decoded *d, unsigned *write_at, const uint16_t *words, unsigned kept_from, unsigned count)
{
    unsigned done = 0;

    while (done < count) {
        unsigned left = count - done, n;
        Piece *p;

        if (*write_at < MAP_WORDS)
            n = left < MAP_WORDS - *write_at ? left : MAP_WORDS - *write_at;
        else
            n = left < VRAM_ADDRESS_MASK + 1u - *write_at ? left : VRAM_ADDRESS_MASK + 1u - *write_at;
        if (d->count == d->room) {
            d->room = d->room ? 2u * d->room : 16u;
            d->pieces = realloc(d->pieces, d->room * sizeof *d->pieces);
            if (!d->pieces)
                tg_fail("out of memory");
        }
        p = &d->pieces[d->count++];
        memset(p, 0, sizeof *p);
        p->in_map = *write_at < MAP_WORDS;
        p->at = *write_at;
        p->count = n;
        if (kept_from != UINT32_MAX) {
            p->kept = true;
            p->kept_from = kept_from + done;
        } else {
            p->words = malloc(n * sizeof *p->words);
            if (!p->words)
                tg_fail("out of memory");
            memcpy(p->words, words + done, n * sizeof *p->words);
        }
        *write_at = (*write_at + n) & VRAM_ADDRESS_MASK;
        done += n;
    }
}

/* The bank and offset an entry's source lies at. */
static void source_of(unsigned bank, unsigned address, unsigned *src_bank, unsigned *src_offset)
{
    if (address >= RUNNER_FIRST && address < SOURCE_FIRST) {
        *src_bank = RUNNER_BANK;
        *src_offset = address - RUNNER_FIRST;
    } else if (address >= SOURCE_FIRST && address < SOURCE_LIMIT) {
        *src_bank = bank;
        *src_offset = address - SOURCE_FIRST;
    } else {
        tg_fail("a VRAM list's source %04X lies outside its banks", address);
    }
}

static void commands(Decoded *d, unsigned bank, unsigned offset, unsigned flags, unsigned write_at)
{
    static uint16_t words[UPLOAD_WORDS_MAX];
    unsigned kept_at = write_at, at = offset;

#define B(i) bank_byte(bank, at + (i))
    for (;;) {
        unsigned command = B(0), count;

        if (at - offset > STREAM_BYTES_MAX)
            tg_fail("a VRAM list's command stream has no end");
        if (command == STREAM_END)
            return;
        if (command == 0) {
            count = B(1) ? B(1) : 256u;
            for (unsigned i = 0; i < count; i++)
                words[i] = (uint16_t)(B(3 + i) | B(2) << 8);
            upload(d, &write_at, words, UINT32_MAX, count);
            at += 3u + count;
        } else if (!(command & 0x80u)) {
            for (unsigned i = 0; i < command; i++)
                words[i] = (uint16_t)(B(1) | B(2) << 8);
            upload(d, &write_at, words, UINT32_MAX, command);
            at += 3u;
        } else if (command == STREAM_ADDRESS_ADD) {
            unsigned sum = (unsigned)(B(1) | B(2) << 8) + kept_at;

            write_at = (uint16_t)(flags & FLAG_WHOLE_HIGH ? sum : sum & 0x0FFFu);
            at += 3u;
        } else if (command == STREAM_ADDRESS) {
            kept_at = write_at = (unsigned)(B(1) | B(2) << 8);
            at += 3u;
        } else {
            count = command & 0x7Fu;
            for (unsigned i = 0; i < count; i++)
                words[i] = (uint16_t)(B(1 + 2 * i) | B(2 + 2 * i) << 8);
            upload(d, &write_at, words, UINT32_MAX, count);
            at += 1u + 2u * count;
        }
    }
#undef B
}

static Decoded decode(const uint8_t *p, bool idle)
{
    static uint16_t words[UPLOAD_WORDS_MAX];
    Decoded d = { 0 };
    unsigned entries = 0;

    while (p[0] != LIST_END) {
        unsigned bank = p[0], flags = p[1];
        unsigned write_at = (unsigned)(p[2] | p[3] << 8), address = (unsigned)(p[4] | p[5] << 8);
        unsigned src_bank, src_offset;

        if (++entries > ENTRIES_MAX)
            tg_fail("a VRAM list has no end within %u entries", ENTRIES_MAX);
        if (bank == 0 && idle)
            bank = BANK_REPLACEMENT;
        if (bank >= BANK_SHIFT_FIRST && bank < BANK_SHIFT_LIMIT && !idle)
            bank -= BANK_SHIFT;
        source_of(bank, address, &src_bank, &src_offset);
        if (flags & FLAG_WORDS) {
            unsigned count = (p[6] ? p[6] : 256u) * BLOCK_WORDS;

            if (src_bank == KEPT_BANK && !bank0_rewritten && src_offset >= KEPT_OFFSET && src_offset < KEPT_OFFSET + 2u * KEPT_WORDS) {
                if ((src_offset & 1u) || (src_offset - KEPT_OFFSET) / 2u + count > KEPT_WORDS)
                    tg_fail("a VRAM list copies bank 0 at %04X past the kept video memory", src_offset);
                upload(&d, &write_at, NULL, (src_offset - KEPT_OFFSET) / 2u, count);
            } else {                    /* bank 0 below the kept place is the scenes' bytes, as every other bank's: bank_byte */
                for (unsigned i = 0; i < count; i++)
                    words[i] = (uint16_t)(bank_byte(src_bank, src_offset + 2u * i) |
                                          bank_byte(src_bank, src_offset + 2u * i + 1u) << 8);
                upload(&d, &write_at, words, UINT32_MAX, count);
            }
            p += 7;
        } else {
            commands(&d, src_bank, src_offset, flags, write_at);
            p += 6;
        }
    }
    return d;
}

static void release(Decoded *d)
{
    for (unsigned i = 0; i < d->count; i++)
        free(d->pieces[i].words);
    free(d->pieces);
}

/* The runs of words printed so far in this emit, to print each content once: two pieces with the same words share one array. */
typedef struct Printed {
    bool in_map;
    unsigned count;
    const uint16_t *words;              /* a copy, owned here */
    char name[48];
} Printed;
static Printed *printed;
static unsigned printed_count, printed_room;

void tg_vram_reset(void)
{
    for (unsigned i = 0; i < printed_count; i++)
        free((void *)printed[i].words);
    printed_count = 0;
}

/* The array holding a piece's words, as its place in `printed`: one printed before with the same words, or `fresh`, printed now. */
static unsigned array_for(const Piece *p, const char *fresh)
{
    Printed *e;
    uint16_t *copy;

    for (unsigned i = 0; i < printed_count; i++)
        if (printed[i].in_map == p->in_map && printed[i].count == p->count &&
            memcmp(printed[i].words, p->words, p->count * sizeof *p->words) == 0)
            return i;
    if (p->in_map) {
        tg_print("static const npce_map_entry %s[] = {", fresh);
        for (unsigned w = 0; w < p->count; w++)
            tg_print("%s{ 0x%03X, %u },", w % 8 == 0 ? "\n    " : " ", p->words[w] & 0x0FFFu, p->words[w] >> 12);
    } else {
        tg_print("static const uint16_t %s[] = {", fresh);
        for (unsigned w = 0; w < p->count; w++)
            tg_print("%s0x%04X,", w % 12 == 0 ? "\n    " : " ", p->words[w]);
    }
    tg_print("\n};\n");
    if (printed_count == printed_room) {
        printed_room = printed_room ? 2u * printed_room : 64u;
        printed = realloc(printed, printed_room * sizeof *printed);
        if (!printed)
            tg_fail("out of memory");
    }
    copy = malloc(p->count * sizeof *copy);
    if (!copy)
        tg_fail("out of memory");
    memcpy(copy, p->words, p->count * sizeof *copy);
    e = &printed[printed_count++];
    e->in_map = p->in_map;
    e->count = p->count;
    e->words = copy;
    snprintf(e->name, sizeof e->name, "%s", fresh);
    return printed_count - 1u;
}

static void print_pieces(const char *name, const char *variant, const Decoded *d)
{
    unsigned *arrays = calloc(d->count ? d->count : 1u, sizeof *arrays);
    char fresh[48];

    if (!arrays)
        tg_fail("out of memory");
    for (unsigned i = 0; i < d->count; i++)
        if (!d->pieces[i].kept) {
            snprintf(fresh, sizeof fresh, "%s_%s_%u", name, variant, i);
            arrays[i] = array_for(&d->pieces[i], fresh);
        }
    if (d->count) {
        tg_print("static const VramPiece %s_%s_pieces[] = {\n", name, variant);
        for (unsigned i = 0; i < d->count; i++) {
            const Piece *p = &d->pieces[i];
            unsigned map_entry = p->in_map ? p->at : 0, tile = p->in_map ? 0 : p->at / 16u, word = p->in_map ? 0 : p->at % 16u;

            tg_print("    { %u, %u, %u, { %u, %u }, %u, %u, ", p->in_map, p->kept, map_entry, tile, word, p->count, p->kept_from);
            if (p->kept)
                tg_print("NULL, NULL },\n");
            else if (p->in_map)
                tg_print("%s, NULL },\n", printed[arrays[i]].name);
            else
                tg_print("NULL, %s },\n", printed[arrays[i]].name);
        }
        tg_print("};\n");
        tg_print("static const VramPieces %s_%s = { %s_%s_pieces, %u };\n", name, variant, name, variant, d->count);
    } else {
        tg_print("static const VramPieces %s_%s = { NULL, 0 };\n", name, variant);
    }
    free(arrays);
}

void tg_vram_list(const char *name, const uint8_t *entries)
{
    Decoded busy = { 0 };

    if (entries)
        busy = decode(entries, false);
    print_pieces(name, "busy", &busy);
    tg_print("#define %s_idle %s_busy\n", name, name);       /* the idle flag's bit 0 is never set (the header) */
    release(&busy);
}
