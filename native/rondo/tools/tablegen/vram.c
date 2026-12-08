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
/* The map the list runs under, set by tg_vram_map_size before the list is decoded: 64 x 64 everywhere after the boot mode (reference
   system/game_mode.c ModeBoot, ex_scrsiz 5); the title's list runs under 128 x 32 (menu/title_steps.c TitleSetUp, ex_scrsiz 3). A write
   below columns x rows is a map entry; at or above it, a word of a tile's pattern. */
static unsigned map_columns = 64u, map_rows = 64u;
#define MAP_WORDS (map_columns * map_rows)
#define VRAM_ADDRESS_MASK 0x7FFFu
#define UPLOAD_WORDS_MAX (256u * BLOCK_WORDS)
#define KEPT_BANK 0u
#define KEPT_OFFSET 0x1C00u
#define KEPT_WORDS 0x200u
#define ENTRIES_MAX 64u                 /* a list's entries: more is a list that never ends */
#define STREAM_BYTES_MAX 0x4000u        /* a stream past its banks' 16 KB never ends */

typedef struct Piece {
    bool in_map, kept;                  /* in_map: map entries (class decided per entry: see classify), else words of the tiles' patterns */
    unsigned at;                        /* the write address: a map entry below MAP_WORDS when in_map, else a tile word */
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

    /* the controller's address is 15 bits: a write address past $7FFF is the same place in the upper half, which mirrors the lower
       (nativepce docs/hardware-rules.md V-22); a list's one write at $84FC is the map entry $04FC */
    *write_at &= VRAM_ADDRESS_MASK;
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
        p->in_map = false;              /* set by classify() once the entry's whole stream is read */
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

static void commands(Decoded *d, unsigned bank, unsigned offset, unsigned flags, unsigned write_at, bool *uses_add, bool *uses_set)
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
            *uses_add = true;
            at += 3u;
        } else if (command == STREAM_ADDRESS) {
            kept_at = write_at = (unsigned)(B(1) | B(2) << 8);
            *uses_set = true;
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

/* What the pieces an entry wrote are. The original has one video memory: a word written below the map's end is a map entry (a tile
   and a palette) and the pattern word of the tile whose 16 words it lies in, and nothing in the list says which the author meant.
   The game keeps the two apart (src/video/video.c: the map grids, the tile store), so each piece goes to the one store its entry's
   own structure names:
   - A command stream that steps its write address with the address-add command ($FE) in the map's form (the entry's flags bit 0
     clear: the runner wraps the new address's high byte in the map's $0000 to $0FFF, vram_update.c vram_commands
     VRAM_COMMAND_ADDRESS_ADD) is a picture written row by row into the map: its pieces below the map's end are map entries. With
     bit 0 set the address add keeps the whole address (tile form), so the entry writes patterns wherever it lands.
   - A stream with no address command is one flat run from its write address; below the map's end it is the patterns of the tiles
     there (the tiles and sprite cells at those words), as it is above it. So is a stream whose only address command is the absolute
     one ($FD, which sets the address whole).
   - A word copy (flags bit 7) has no address command: below the map's end the only one is the title's list 0, which copies exactly
     the map's words from its first (menu/title_steps.c TitleSetUp runs it right after ex_scrsiz 3 sets the 128 x 32 map); that is
     the map. Any other word copy that writes below the map's end cannot be classed and stops the build.
   A stream using both address commands, and a map entry whose tile cannot be a tile of the pattern store (TILE_COUNT tiles:
   the controller's tile numbers end at $7FF), stop the build too: the structure and the words then disagree, and nothing here
   settles which is right. */
#define TILE_COUNT 2048u                /* the pattern store's tiles (src/video/video.h TILE_COUNT) */

static void classify(Decoded *d, unsigned first, const char *name, bool copy, unsigned flags, unsigned entry_at, bool uses_add, bool uses_set)
{
    bool map_form;

    if (copy) {
        unsigned words = 0;

        for (unsigned k = first; k < d->count; k++)
            words += d->pieces[k].count;
        map_form = entry_at == 0 && words == MAP_WORDS;
        for (unsigned k = first; k < d->count; k++)
            if (!map_form && d->pieces[k].at < MAP_WORDS)
                tg_fail("VRAM list %s: a word copy of %u words from %04X writes below the map's end and is not the whole map: it cannot be classed",
                        name, words, entry_at);
    } else {
        if (uses_add && uses_set)
            tg_fail("VRAM list %s: the stream at %04X uses both address commands: it cannot be classed", name, entry_at);
        map_form = uses_add && !(flags & FLAG_WHOLE_HIGH);
    }
    for (unsigned k = first; k < d->count; k++) {
        Piece *p = &d->pieces[k];

        if (p->at >= MAP_WORDS || !map_form)
            continue;
        if (p->kept)
            tg_fail("VRAM list %s: a piece of the kept video memory lies in the map", name);
        p->in_map = true;
        for (unsigned w = 0; w < p->count; w++)
            if ((p->words[w] & 0x0FFFu) >= TILE_COUNT)
                tg_fail("VRAM list %s: the map entry at %04X is %04X, a tile past the pattern store's %u: the entry's words are not map entries",
                        name, p->at + w, p->words[w], TILE_COUNT);
    }
}

static Decoded decode(const uint8_t *p, bool idle, const char *name)
{
    static uint16_t words[UPLOAD_WORDS_MAX];
    Decoded d = { 0 };
    unsigned entries = 0;

    while (p[0] != LIST_END) {
        unsigned bank = p[0], flags = p[1];
        unsigned write_at = (unsigned)(p[2] | p[3] << 8), address = (unsigned)(p[4] | p[5] << 8);
        unsigned src_bank, src_offset, first = d.count, entry_at = write_at;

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
            classify(&d, first, name, true, flags, entry_at, false, false);
            p += 7;
        } else {
            bool uses_add = false, uses_set = false;

            commands(&d, src_bank, src_offset, flags, write_at, &uses_add, &uses_set);
            classify(&d, first, name, false, flags, entry_at, uses_add, uses_set);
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

void tg_vram_map_size(unsigned columns, unsigned rows)
{
    map_columns = columns;
    map_rows = rows;
}

/* Each list name is decoded under one map shape: the piece classes (map entry, or tile word) depend on it, and a list used under two
   shapes that classify a piece differently stops the build. */
typedef struct Shape {
    char name[64];
    unsigned words;
} Shape;
static Shape *shapes;
static unsigned shape_count, shape_room;

static void shape_register(const char *name)
{
    for (unsigned i = 0; i < shape_count; i++)
        if (strcmp(shapes[i].name, name) == 0) {
            if (shapes[i].words != MAP_WORDS)
                tg_fail("VRAM list %s is decoded under maps of %u and %u words: a piece below one and above the other is classed differently",
                        name, shapes[i].words, MAP_WORDS);
            return;
        }
    if (shape_count == shape_room) {
        shape_room = shape_room ? 2u * shape_room : 64u;
        shapes = realloc(shapes, shape_room * sizeof *shapes);
        if (!shapes)
            tg_fail("out of memory");
    }
    snprintf(shapes[shape_count].name, sizeof shapes[shape_count].name, "%s", name);
    shapes[shape_count++].words = MAP_WORDS;
}

/* The stage route whose terrain the list being printed draws (tg_vram_terrain), or none: the map pieces of such a list carry the kind of each entry's tile. */
static bool terrain_set;
static unsigned terrain_stage;
static bool terrain_secret;

void tg_vram_terrain(unsigned stage, bool secret)
{
    terrain_set = true;
    terrain_stage = stage;
    terrain_secret = secret;
}

void tg_vram_terrain_end(void)
{
    terrain_set = false;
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
    if (terrain_set) {
        for (unsigned i = 0; i < d->count; i++) {
            if (d->pieces[i].in_map && !d->pieces[i].kept) {
                tg_print("static const uint8_t %s_%s_kinds_%u[] = {", name, variant, i);
                for (unsigned w = 0; w < d->pieces[i].count; w++)
                    tg_print("%s%u,", w % 16 == 0 ? "\n    " : " ", tg_terrain_kind(terrain_stage, terrain_secret, d->pieces[i].words[w] & 0x0FFFu));
                tg_print("\n};\n");
            } else if (d->pieces[i].in_map) {
                tg_fail("VRAM list %s: a terrain list has a map piece from the stage's kept video memory", name);
            }
        }
    }
    if (d->count) {
        tg_print("static const VramPiece %s_%s_pieces[] = {\n", name, variant);
        for (unsigned i = 0; i < d->count; i++) {
            const Piece *p = &d->pieces[i];
            unsigned column = p->in_map ? p->at % map_columns : 0, row = p->in_map ? p->at / map_columns : 0;
            unsigned tile = p->in_map ? 0 : p->at / 16u, word = p->in_map ? 0 : p->at % 16u;

            if (p->in_map && p->at / map_columns >= map_rows)
                tg_fail("a VRAM list's map run starts at entry %u, past the %u x %u map", p->at, map_columns, map_rows);
            tg_print("    { %u, %u, { %u, %u }, { %u, %u }, %u, %u, ", p->in_map, p->kept, column, row, tile, word, p->count, p->kept_from);
            if (p->kept)
                tg_print("NULL, NULL, NULL },\n");
            else if (p->in_map && terrain_set)
                tg_print("%s, NULL, %s_%s_kinds_%u },\n", printed[arrays[i]].name, name, variant, i);
            else if (p->in_map)
                tg_print("%s, NULL, NULL },\n", printed[arrays[i]].name);
            else
                tg_print("NULL, %s, NULL },\n", printed[arrays[i]].name);
        }
        tg_print("};\n");
        tg_print("static const VramPieces %s_%s = { %s_%s_pieces, %u };\n", name, variant, name, variant, d->count);
    } else {
        tg_print("static const VramPieces %s_%s = { NULL, 0 };\n", name, variant);
    }
    free(arrays);
}

/* A copy step's two sides lie inside what they address: a map side within the 4096 entries of the 64 x 64 map, a tile side within the
   pattern store's 2048 tiles (a count of 0 is 256).
   Classing a step's sides: the words $0000 to $0FFF are both the map's entries and the patterns of tiles $00 to $FF (one video memory),
   so a step's address below $1000 does not say which. A step with one side from $1000 up (pattern words, the store's tiles) and the
   other below it moves pattern words, not map entries: the original's copy runs the video controller's read and write ports over
   words, and a pattern word written into the map as an entry would name a tile from the pixels (the file menu's lists 0 and 1 and a
   stage's copy of 64 words end at $0FF0 and $0FC0 to $0FFF, the words of tile $FF and tiles $FC to $FF: the cursor's and the banner's
   glyphs, see menu/file_menu.c list_channel_start(7/6), reference system/channels.c). Such a step is printed with both sides as tile words;
   a step with both sides below $1000 is printed as map entries (lists 2 to 7). After this no step crosses the stores, and the build
   fails on one that would. */
void tg_check_copy_step(struct CopyStep *s, const char *what)
{
    unsigned count = s->count == 0 ? 256u : s->count;

    if (s->kind != COPY_STEP_COPY)
        return;
    if (s->from_tiles != s->to_tiles) {
        if (!s->from_tiles) {
            s->tile_from = tile_word_of(s->map_from.row * 64u + s->map_from.column);
            s->from_tiles = true;
        } else {
            s->tile_to = tile_word_of(s->map_to.row * 64u + s->map_to.column);
            s->to_tiles = true;
        }
    }
    if (s->from_tiles != s->to_tiles)
        tg_fail("%s: a copy step crosses the map and the tile store", what);
    if (!s->from_tiles && s->map_from.row * 64u + s->map_from.column + count > 64u * 64u)
        tg_fail("%s: a copy step reads %u map entries from (%u,%u), past the map", what, count, s->map_from.column, s->map_from.row);
    if (!s->to_tiles && s->map_to.row * 64u + s->map_to.column + count > 64u * 64u)
        tg_fail("%s: a copy step writes %u map entries from (%u,%u), past the map", what, count, s->map_to.column, s->map_to.row);
    if (s->from_tiles && s->tile_from.tile * 16u + s->tile_from.word + count > 2048u * 16u)
        tg_fail("%s: a copy step reads %u tile words from tile %u word %u, past the store", what, count, s->tile_from.tile, s->tile_from.word);
    if (s->to_tiles && s->tile_to.tile * 16u + s->tile_to.word + count > 2048u * 16u)
        tg_fail("%s: a copy step writes %u tile words from tile %u word %u, past the store", what, count, s->tile_to.tile, s->tile_to.word);
}

/* A menu text's map entries (menu/file_text.c write_map_rows): each pair of glyphs is six tiles from the tile place, and its entries name
   the six tiles before the place moved on, so the last pair's are the text's last six. They are tiles of the engine (0 to 2047) when the
   place and six tiles for each pair end within the store. */
void tg_check_text_tiles(const char *what, unsigned tile, unsigned codes)
{
    unsigned pairs = (codes + 1u) / 2u;

    if (tile + 6u * pairs > 2048u)
        tg_fail("%s: a text of %u glyphs from tile %u names tiles up to %u, past the engine's 2048", what, codes, tile, tile + 6u * pairs - 1u);
}

void tg_vram_list(const char *name, const uint8_t *entries)
{
    Decoded busy = { 0 };

    shape_register(name);
    if (entries)
        busy = decode(entries, false, name);
    print_pieces(name, "busy", &busy);
    tg_print("#define %s_idle %s_busy\n", name, name);       /* the idle flag's bit 0 is never set (the header) */
    release(&busy);
}
