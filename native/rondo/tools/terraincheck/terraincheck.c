/*
 * terraincheck.c: a static proof that the port's generated stage terrain and stage map tiles are right for every cell of every stage.
 *
 * What it does. From the stage's data alone (the disc sectors the scenes read, in assets/data, and the resident kernel's scene tables)
 * it follows the ORIGINAL's logic, written here from the reference C (rondoofblood/src/rondo) and from nothing in tools/tablegen:
 *
 *   1. LoadSceneScript (reference system/disc_load.c scene_ops/scene_read, :982-1064) and StageLoad (system/stage_load.c :176): the
 *      scenes a stage start loads (the common scene 5 first, game_mode.c :723; the character's; the stage's two), reads placed at the
 *      op's address through the three windows of the banks the last bank-mapping op named.
 *   2. The stage overlay (bank 3 at $8000) and the camera overlay (bank 7 at $A000) hold the tables, found by reading the code of each
 *      overlay's own routines (ExpandStageLists, ExpandStageVramRuns, SelectBlockTables), not by the port's heuristics. Where the
 *      reference has the routine filed, refconst.h (gen_refconst.py, from the reference C) gives its constants and they must agree.
 *   3. ExpandStageVramRuns (reference system/stage_vram_runs.c expand_vram_runs): the screen map of a section ($3D00, 255 bytes cleared).
 *   4. The camera's block draw: ScreenMapAt (system/layers.c :262), BlockIndexForPlace (system/layer_columns.c :166), SelectBlockTables
 *      (system/vram_update.c select_block_tables), BitmapBitShifted (layers.c :408), CopyTileBlockToVram (vram_update.c :27): the map
 *      word the camera puts in the ring at the place of world cell (x, y), by the section's screen map byte, block index (row of blocks
 *      * 8 + column), the set's block number, the set's bank bit, and the block's sixteen words (row by row).
 *   5. ExpandStageLists (system/stage_lists.c expand_stage_lists) and TerrainTileRead (object/terrain.c :620-740): the stage's attribute
 *      buffer ($7D00, $300 bytes) and the value a tile has: the buffer's byte at (page * 256 + the tile's low byte), the page being the
 *      buffer's byte at the tile's bits 8-10, none (value 0) when the page has bit 7.
 *
 * Then it compares, for every section's layout L, every record R of the stage lists, and every one of the world's 512 x 512 cells:
 *   - the map word (tile and palette) with the port's camera data (gen/camera_data.c: block sets, blocks) read at the port's own layout
 *     (gen/system_lists_data.c: the VRAM runs' stores);
 *   - the terrain value with the port's real run-time (src/object/terrain_grid.c terrain_layout_load, terrain_record_load,
 *     terrain_value_at) over the generated gen/terrain_data.c.
 * and validates the expectation against real window dumps of the original (dumps/, made by make_dumps.py): the ring's map words, the
 * attribute buffer and the banks' bytes of a run of the original at several spots.
 *
 * Usage: terraincheck ASSETS_DIR DUMPS_DIR [-v]. Exit 0 only when every cell checked is equal and every validation matches.
 */
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/camera_data.h"
#include "data/system_lists_data.h"
#include "data/terrain_data.h"
#include "data/tile_script_data.h"
#include "data/tile_script_tables.h"
#include "object/terrain_grid.h"
#include "system/state.h"

#include "refconst.h"

State g;                                /* the port's state: terrain_grid.c reads g.stage (and the scroll in world_edge, not used here) */

#define WORLD 512                       /* cells across and down: 16 screens of 32 */
#define CELLS (WORLD * WORLD)
#define BANK_BYTES 8192u
#define BANK_COUNT 256u
#define TRACK_START 0x0F32u             /* disc_load.c record_disc_address: the track's first user sector */
#define SECTOR_BYTES 2048u
#define RAM_BASE_NOTE 0

/* cell flags (expected side) */
#define F_UNREADABLE 1u                 /* a table read at an address the stage's windows do not name ($C000 on) */
#define F_UNWRITTEN 2u                  /* a byte no scene load wrote */
#define F_STALE 4u                      /* the screen map's byte $FF: ExpandStageVramRuns clears $FF of the 256 bytes */
#define F_BADPAGE 8u                    /* an attribute page the buffer does not hold ($7D00 + page * 256 past the buffer) */

static const char *assets_dir;
static int verbose;
static const char *watch_name;          /* -w NAME X0 X1 Y0 Y1: print the cells (columns X0..X1, rows Y0..Y1) of that dump */
static unsigned watch_box[4];

static void die(const char *fmt, ...)
{
    va_list ap;

    fprintf(stderr, "terraincheck: ");
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    exit(2);
}

/* ---- the files ---- */

static size_t read_file(const char *path, uint8_t *buf, size_t max)
{
    FILE *f = fopen(path, "rb");
    size_t n;

    if (!f)
        die("cannot open %s", path);
    n = fread(buf, 1, max, f);
    fclose(f);
    return n;
}

/* ---- the resident kernel: $4000-$7FFF as the three boot blocks leave it (reference boot_program.c:237) ---- */

static uint8_t kernel[0x4000];

static void kernel_load(void)
{
    static const char *const part[3] = { "boot_resident_a.bin", "boot_resident_b.bin", "boot_resident_c.bin" };
    static const size_t bytes[3] = { 10u * SECTOR_BYTES, 12u * SECTOR_BYTES, 8u * SECTOR_BYTES };
    size_t at = 0;

    for (unsigned i = 0; i < 3; i++) {
        char path[4096];

        snprintf(path, sizeof path, "%s/data/%s", assets_dir, part[i]);
        if (read_file(path, kernel + at, bytes[i]) != bytes[i])
            die("%s is the wrong size", path);
        at += bytes[i];
    }
}

static unsigned kb(unsigned address)
{
    if (address < 0x4000u || address >= 0x8000u)
        die("a kernel read at $%04X", address);
    return kernel[address - 0x4000u];
}

/* ---- the scenes (reference system/disc_load.c; ram.h: SceneRecords $74D1, SceneReadDestinations $70F8, StageScenes $74B1/$74C2) ---- */

#define SCENE_RECORDS 0x74D1u
#define SCENE_DESTINATIONS 0x70F8u
#define STAGE_SCENES 0x74B1u
#define STAGE_SCENES_SECRET 0x74C2u
#define SCENE_COMMON 5u
#define OP_BANKS 0x00u
#define OP_GOTO 0xC0u
#define OP_CALL_TWO 0x80u
#define OP_COPY_TILES 0x81u
#define OP_CALL_BY_SCENE 0x82u
#define OP_CALL_ONE 0x83u
#define SCENE_TILE_BYTES 0x1400u
#define SCENE_OVERLAY_BANK 4u

static uint8_t bank[BANK_COUNT][BANK_BYTES];
static uint8_t written[BANK_COUNT][BANK_BYTES];
static uint8_t used[BANK_COUNT][BANK_BYTES];     /* the bytes the expected-data builders read (for the comparison with the original's banks) */
static unsigned origin[BANK_COUNT][4];  /* the disc sector (counted from the track's start) each 2 KB of a bank was read from */

static void scene_load(unsigned scene)
{
    unsigned record = SCENE_RECORDS + scene * 5u;
    unsigned first = (kb(record) | kb(record + 1u) << 8 | kb(record + 2u) << 16) - TRACK_START;
    unsigned list = kb(record + 3u) | kb(record + 4u) << 8;
    unsigned window[3] = { 0, 0, 0 };

    for (unsigned steps = 0; steps < 256u; steps++) {
        unsigned op = kb(list);

        if (op == OP_GOTO) {
            list = kb(list + 1u) | kb(list + 2u) << 8;
        } else if (op == OP_BANKS) {
            for (unsigned i = 0; i < 3; i++)
                window[i] = kb(list + 1u + i);
            list += 4u;
        } else if (op < 0x80u) {
            unsigned sector = first + kb(list + 1u), count = kb(list + 2u);
            unsigned destination = kb(SCENE_DESTINATIONS + 2u * op) | kb(SCENE_DESTINATIONS + 2u * op + 1u) << 8;
            char path[4096];
            static uint8_t data[256u * SECTOR_BYTES];
            size_t got;

            snprintf(path, sizeof path, "%s/data/s%05X_%02X.bin", assets_dir, sector, count);
            got = read_file(path, data, sizeof data);
            if (got != (size_t)count * SECTOR_BYTES)
                die("%s is not %u sectors", path, count);
            if (destination < 0x8000u)
                die("scene %u reads to $%04X, outside the three windows", scene, destination);
            for (size_t i = 0; i < got; i++) {
                unsigned place = destination - 0x8000u + (unsigned)i, w = place / BANK_BYTES;

                if (w > 2u)
                    break;                  /* past the third window: the read runs on into memory the stage does not use */
                bank[window[w]][place % BANK_BYTES] = data[i];
                written[window[w]][place % BANK_BYTES] = 1;
                origin[window[w]][(place % BANK_BYTES) / SECTOR_BYTES] = sector + (unsigned)(i / SECTOR_BYTES);
            }
            list += 3u;
        } else if (op == OP_COPY_TILES) {
            memcpy(bank[SCENE_OVERLAY_BANK], bank[window[2]], SCENE_TILE_BYTES);
            memset(written[SCENE_OVERLAY_BANK], 1, SCENE_TILE_BYTES);
            list += 1u;
        } else if (op == OP_CALL_TWO || op == OP_CALL_BY_SCENE || op == OP_CALL_ONE) {
            list += 1u;                     /* the scene overlay's call: it runs VRAM lists (see the notes: assumed to write no bank) */
        } else {
            return;
        }
    }
    die("scene %u's list does not end", scene);
}

/* The banks as StageLoad leaves them: the common scene (every stage start loads it first, game_mode.c), the character's scene unless it
   is the one loaded, the stage's two (stage_load.c :201-238). */
static void stage_load(unsigned number, bool secret, unsigned character, uint8_t fill, bool skip_character)
{
    unsigned base = kb((secret ? STAGE_SCENES_SECRET : STAGE_SCENES) + number);

    if (base == 0)
        die("stage %u%s has no scene", number, secret ? " (secret)" : "");
    memset(bank, fill, sizeof bank);
    memset(written, 0, sizeof written);
    memset(origin, 0, sizeof origin);
    scene_load(SCENE_COMMON);
    if (!skip_character)
        scene_load(character);
    scene_load(base + character);
    scene_load(base + 2u);
}

/* ---- the routes: the stage numbers the game runs (reference StageLoad tables; the same 24 the port's data holds) ---- */

typedef struct RouteDef {
    unsigned number;                    /* the disc's stage byte without bit 7: twice the level, plus 1 for the second route */
    bool secret;
} RouteDef;

static const RouteDef routes[] = {
    { 0, false }, { 2, false }, { 4, false }, { 5, false }, { 6, false }, { 7, false }, { 8, false }, { 9, false }, { 10, false },
    { 11, false }, { 12, false }, { 14, false }, { 16, false },
    { 2, true }, { 3, true }, { 4, true }, { 5, true }, { 6, true }, { 7, true }, { 8, true }, { 9, true }, { 10, true }, { 12, true },
    { 14, true },
};
#define ROUTE_COUNT (sizeof routes / sizeof routes[0])

/* ---- memory as the stage's code sees it: $8000-$9FFF the stage overlay (bank 3), $A000-$BFFF the camera overlay (bank 7) ---- */

#define BANK_STAGE 3u
#define BANK_CAMERA 7u
#define BANK_BLOCKS 0x0Bu               /* vram_update.c BLOCK_BANK_OFFSET: the block graphics, bank 0x0B + the bank bit, 32 bytes a block from $C000 */

typedef struct Reads {
    unsigned flags;
} Reads;

static unsigned read_cpu(unsigned address, unsigned *flags)
{
    unsigned b, off;

    address &= 0xFFFFu;
    if (address >= 0x8000u && address < 0xA000u) {
        b = BANK_STAGE;
        off = address - 0x8000u;
    } else if (address >= 0xA000u && address < 0xC000u) {
        b = BANK_CAMERA;
        off = address - 0xA000u;
    } else {
        *flags |= F_UNREADABLE;
        return 0;
    }
    if (!written[b][off])
        *flags |= F_UNWRITTEN;
    used[b][off] = 1;
    return bank[b][off];
}

static unsigned read_cpu16(unsigned address, unsigned *flags)
{
    return read_cpu(address, flags) | read_cpu(address + 1u, flags) << 8;
}

/* ---- the route's tables, found in the overlays' own code ---- */

typedef struct RouteTables {
    unsigned stage_sector, camera_sector;               /* the disc sectors the overlays' first 2 KB came from */
    unsigned records, runs;                             /* the tables of the stage lists' records and of the VRAM runs' lists ($8000-) */
    unsigned bitmaps, numbers;                          /* the block tables ($A000-) */
    unsigned record_count, run_count;                   /* the tables' lengths */
    unsigned lists, scripts, order;                     /* the section tables: a list byte, two script bytes, a next-section byte per section */
    unsigned sections;                                  /* the sections the stage has: the shortest of the three tables, each running to the next */
} RouteTables;

static int find_pattern(const uint8_t *hay, unsigned length, const int *pattern, unsigned plen, unsigned *at)
{
    int found = 0;

    for (unsigned i = 0; i + plen <= length; i++) {
        unsigned k = 0;

        while (k < plen && (pattern[k] < 0 || hay[i + k] == (unsigned)pattern[k]))
            k++;
        if (k == plen) {
            if (found == 0)
                *at = i;
            found++;
        }
    }
    return found;
}

/* The code of ExpandStageLists / ExpandStageVramRuns (reference stage_lists.c:23-35, stage_vram_runs.c:21-27) as the overlay holds it:
   TAI of zeros over the buffer, LDA zField82, ASL, TAY, LDA table,Y STA zTemp00, LDA table+1,Y STA zTemp01. The table is the operand. */
static unsigned table_of_routine(const int *clear, unsigned clear_len, const char *what)
{
    int pattern[40];
    unsigned n = 0, at, table;
    const int tail[] = { 0xA5, 0x82, 0x0A, 0xA8, 0xB9, -1, -1, 0x85, 0x00, 0xB9, -1, -1, 0x85, 0x01 };

    for (unsigned i = 0; i < clear_len; i++)
        pattern[n++] = clear[i];
    for (unsigned i = 0; i < sizeof tail / sizeof tail[0]; i++)
        pattern[n++] = tail[i];
    if (find_pattern(bank[BANK_STAGE], BANK_BYTES, pattern, n, &at) != 1)
        die("the stage overlay does not hold exactly one %s", what);
    for (unsigned i = 0; i < n; i++)
        if (!written[BANK_STAGE][at + i])
            die("%s reads a byte no load wrote", what);
    table = bank[BANK_STAGE][at + clear_len + 5] | bank[BANK_STAGE][at + clear_len + 6] << 8;
    if ((unsigned)(bank[BANK_STAGE][at + clear_len + 10] | bank[BANK_STAGE][at + clear_len + 11] << 8) != table + 1u)
        die("%s: the second table word is not the first plus one", what);
    return table;
}

static void tables_find(RouteTables *t, unsigned number, bool secret)
{
    static const int clear_lists[] = { 0xF3, 0x03, 0x40, 0x00, 0x7D, 0x00, 0x03 };   /* TAI $4003, $7D00, $0300 */
    static const int clear_runs[] = { 0xF3, 0x03, 0x40, 0x00, 0x3D, 0xFF, 0x00 };    /* TAI $4003, $3D00, $00FF */
    /* SelectBlockTables (vram_update.c select_block_tables): PHA, STZ, three times ASL A ROL, CLC, ADC #first low, STA zTemp0C, LDA zTemp0D,
       ADC #first high, STA zTemp0D, PLA, STZ zTemp05, LDY #6, ASL A ROL zTemp05 DEY BNE, CLC, ADC #second low, STA zTemp04, LDA zTemp05,
       ADC #second high, STA zTemp05, RTS */
    static const int select[] = { 0x48, 0x64, 0x0D, 0x0A, 0x26, 0x0D, 0x0A, 0x26, 0x0D, 0x0A, 0x26, 0x0D, 0x18, 0x69, -1, 0x85, 0x0C, 0xA5, 0x0D,
                                  0x69, -1, 0x85, 0x0D, 0x68, 0x64, 0x05, 0xA0, 0x06, 0x0A, 0x26, 0x05, 0x88, 0xD0, 0xFA, 0x18, 0x69, -1, 0x85,
                                  0x04, 0xA5, 0x05, 0x69, -1, 0x85, 0x05, 0x60 };
    /* StartStageLists (reference system/stage_start.c StartStageListsAt): LDX zField82, LDA lists,X, JSR, JSR, LDA zField82, ASL, CLC,
       ADC zCharacter, TAX, LDA scripts,X. StageSectionNext (system/stage_flow.c StageSectionNextAt): INC zField82, LDA zField82, TAY,
       LDA order,Y, STA zField83, RTS. */
    static const int start[] = { 0xA6, 0x82, 0xBD, -1, -1, 0x20, -1, -1, 0x20, -1, -1, 0xA5, 0x82, 0x0A, 0x18, 0x65, -1, 0xAA, 0xBD, -1, -1 };
    static const int next[] = { 0xE6, 0x82, 0xA5, 0x82, 0xA8, 0xB9, -1, -1, 0x85, 0x83, 0x60 };
    unsigned at;

    t->stage_sector = origin[BANK_STAGE][0];
    t->camera_sector = origin[BANK_CAMERA][0];
    t->records = table_of_routine(clear_lists, sizeof clear_lists / sizeof clear_lists[0], "ExpandStageLists");
    t->runs = table_of_routine(clear_runs, sizeof clear_runs / sizeof clear_runs[0], "ExpandStageVramRuns");
    if (find_pattern(bank[BANK_CAMERA], BANK_BYTES, select, sizeof select / sizeof select[0], &at) != 1)
        die("stage %u%s: the camera overlay does not hold exactly one SelectBlockTables", number, secret ? " secret" : "");
    t->bitmaps = bank[BANK_CAMERA][at + 14] | bank[BANK_CAMERA][at + 20] << 8;
    t->numbers = bank[BANK_CAMERA][at + 36] | bank[BANK_CAMERA][at + 42] << 8;
    for (unsigned i = 0; i < sizeof select / sizeof select[0]; i++)
        if (!written[BANK_CAMERA][at + i])
            die("SelectBlockTables reads a byte no load wrote");
    if (t->runs <= t->records || ((t->runs - t->records) & 1u) != 0)
        die("stage %u%s: the VRAM runs' table does not follow the records' table", number, secret ? " secret" : "");
    t->record_count = (t->runs - t->records) / 2u;
    if (find_pattern(bank[BANK_STAGE], BANK_BYTES, start, sizeof start / sizeof start[0], &at) != 1)
        die("stage %u%s: the stage overlay does not hold exactly one StartStageLists", number, secret ? " secret" : "");
    t->lists = bank[BANK_STAGE][at + 3] | bank[BANK_STAGE][at + 4] << 8;
    t->scripts = bank[BANK_STAGE][at + 19] | bank[BANK_STAGE][at + 20] << 8;
    if (find_pattern(bank[BANK_STAGE], BANK_BYTES, next, sizeof next / sizeof next[0], &at) != 1)
        die("stage %u%s: the stage overlay does not hold exactly one StageSectionNext", number, secret ? " secret" : "");
    t->order = bank[BANK_STAGE][at + 6] | bank[BANK_STAGE][at + 7] << 8;
    if (!(t->lists < t->scripts && t->scripts < t->order && t->order < t->records))
        die("stage %u%s: the section tables are not in order", number, secret ? " secret" : "");
    t->sections = t->scripts - t->lists;
    if ((t->order - t->scripts) / 2u < t->sections)
        t->sections = (t->order - t->scripts) / 2u;
    if (t->records - t->order < t->sections)
        t->sections = t->records - t->order;
    /* the runs' table: its words point at the lists, the first of which lies where the table ends */
    {
        unsigned flags = 0, n = 0x7FFFu;

        for (unsigned i = 0; i < n; i++) {
            unsigned w = read_cpu16(t->runs + 2u * i, &flags), room = w >= t->runs ? (w - t->runs) / 2u : 0;

            if (w < t->runs || w >= 0xA000u) {
                if (i < n)
                    n = i;                  /* the table has ended: this word is the next table's */
                break;
            }
            if (room < n)
                n = room;
        }
        if (flags != 0)
            die("the VRAM runs' table reads a byte no load wrote");
        t->run_count = n;
    }
}

/* the reference's own constants, where it has the overlay's routines filed: the sector of the @routine tag is the overlay's own sector plus
   the routine's offset in it (lists: +2, runs: +1, SelectBlockTables: +1) */
static int refconst_check(const RouteTables *t, unsigned number, bool secret, int *checked)
{
    int bad = 0;

    *checked = 0;
    for (unsigned i = 0; i < sizeof ref_consts / sizeof ref_consts[0]; i++) {
        const RefConst *r = &ref_consts[i];

        if (r->kind == REF_START && r->sector == t->stage_sector + 1u) {
            (*checked)++;
            if (t->lists != r->a || t->scripts != r->b) {
                printf("  REFERENCE MISMATCH stage %02X%s: lists/scripts tables $%04X/$%04X, reference %s says $%04X/$%04X\n", number, secret ? "s" : "",
                       t->lists, t->scripts, r->source, r->a, r->b);
                bad++;
            }
        } else if (r->kind == REF_ORDER && r->sector == t->stage_sector) {
            (*checked)++;
            if (t->order != r->a) {
                printf("  REFERENCE MISMATCH stage %02X%s: order table $%04X, reference %s says $%04X\n", number, secret ? "s" : "", t->order,
                       r->source, r->a);
                bad++;
            }
        } else if (r->kind == REF_LISTS && r->sector == t->stage_sector + 2u) {
            (*checked)++;
            if (t->records != r->a) {
                printf("  REFERENCE MISMATCH stage %02X%s: records table $%04X, reference %s says $%04X\n", number, secret ? "s" : "", t->records,
                       r->source, r->a);
                bad++;
            }
        } else if (r->kind == REF_RUNS && r->sector == t->stage_sector + 1u) {
            (*checked)++;
            if (t->runs != r->a) {
                printf("  REFERENCE MISMATCH stage %02X%s: VRAM runs table $%04X, reference %s says $%04X\n", number, secret ? "s" : "", t->runs,
                       r->source, r->a);
                bad++;
            }
        } else if (r->kind == REF_SELECT && r->sector == t->camera_sector + 1u) {
            (*checked)++;
            if (t->bitmaps != r->a || t->numbers != r->b) {
                printf("  REFERENCE MISMATCH stage %02X%s: block tables $%04X/$%04X, reference %s says $%04X/$%04X\n", number, secret ? "s" : "",
                       t->bitmaps, t->numbers, r->source, r->a, r->b);
                bad++;
            }
        }
    }
    return bad;
}

/* ---- the expected data of one context ---- */

typedef struct Layout {
    uint8_t map[256];                   /* the screen map ($3D00): row * 16 + column */
    bool stale_last;                    /* its byte $FF was not stored by the list (the expansion clears $FF bytes, not 256) */
    uint16_t *word;                     /* CELLS: the map word of each world cell (tile bits 0-11, palette bits 12-15) */
    uint8_t *flag;                      /* CELLS: F_ flags of the cell's reads */
} Layout;

typedef struct Record {
    uint8_t buffer[0x300];              /* the attribute buffer ($7D00) */
    unsigned flags;                     /* the reads' flags of building it */
    uint8_t value[2048];                /* by the tile's bits 0-10 */
    uint8_t value_flag[2048];
} Record;

typedef struct Expected {
    RouteTables t;
    Layout layout[16];
    Record record[16];
    bool layout_ok[16], record_ok[16];  /* the table's word names a list that parses (the others are neighbouring bytes of the table) */
    unsigned layouts, records;
} Expected;

static void layout_free(Layout *l)
{
    free(l->word);
    free(l->flag);
    l->word = NULL;
    l->flag = NULL;
}

/* ExpandStageVramRuns's lists (stage_vram_runs.c expand_vram_runs :21-52) */
static bool runs_build(const RouteTables *t, unsigned section, Layout *l)
{
    unsigned flags = 0, p = read_cpu16(t->runs + 2u * section, &flags), y = 0, x, value;
    bool stored[256] = { false };

    memset(l->map, 0, sizeof l->map);
    for (unsigned guard = 0; guard < 4096u; guard++) {
        x = read_cpu(p + y, &flags);
        y++;
        do {
            value = read_cpu(p + y, &flags);
            y++;
            if (value == 0xFFu)
                goto done;
            l->map[x & 0xFFu] = (uint8_t)(value & 0x7Fu);
            stored[x & 0xFFu] = true;
            x++;
        } while ((value & 0x80u) == 0);
    }
    return false;                       /* the list does not end */
done:
    if (flags != 0)
        return false;                   /* it reads past the overlay or a byte no load wrote */
    l->stale_last = !stored[255];
    return true;
}

/* ExpandStageLists's records (stage_lists.c expand_stage_lists :23-83) */
static bool record_build(const RouteTables *t, unsigned section, Record *r)
{
    unsigned flags = 0, p = read_cpu16(t->records + 2u * section, &flags), step = 8, dest = 0;
    bool dest_set = false;

    memset(r->buffer, 0, sizeof r->buffer);
    for (unsigned i = 0; i < 8; i++)
        r->buffer[i] = (uint8_t)read_cpu(p + i, &flags);
    for (unsigned guard = 0; guard < 8192u; guard++) {
        unsigned kind;

        p = (p + step) & 0xFFFFu;
        kind = read_cpu(p, &flags);
        if (kind == 0) {
            dest = read_cpu16(p + 1u, &flags);
            dest_set = true;
            step = 3;
            continue;
        }
        if (kind == 0xFFu)
            goto done;
        if (!dest_set)
            return false;               /* a store before the record names a place: the table's word does not name a record */
        {
            unsigned value = read_cpu(p + 1u, &flags);

            for (unsigned i = 0; i < kind; i++) {
                unsigned a = (dest + i) & 0xFFFFu;

                if (a < 0x7D00u || a >= 0x7D00u + sizeof r->buffer)
                    return false;       /* a store outside the buffer: not a record of the stage lists */
                r->buffer[a - 0x7D00u] = (uint8_t)value;
            }
            dest = (dest + kind) & 0xFFFFu;
        }
        step = 2;
    }
    return false;
done:
    r->flags = flags;
    /* the value of each tile (TerrainTileRead object/terrain.c :654-683): the buffer's byte at the tile's bits 8-10 is the page; bit 7 of it:
       no attributes (the answer 0); else the byte at $7D00 + page * 256 + the tile's low byte */
    for (unsigned tile = 0; tile < 2048u; tile++) {
        unsigned page = r->buffer[(tile >> 8) & 7u], a;
        unsigned tf = 0;

        r->value_flag[tile] = 0;
        if (page & 0x80u) {
            r->value[tile] = 0;
            continue;
        }
        a = 0x7D00u + page * 256u + (tile & 0xFFu);
        if (a < 0x7D00u + sizeof r->buffer) {
            r->value[tile] = r->buffer[a - 0x7D00u];
        } else {
            r->value[tile] = (uint8_t)read_cpu(a, &tf);     /* past the buffer the read is of the window's own memory ($8000: the stage overlay) */
            r->value_flag[tile] = (uint8_t)(F_BADPAGE | tf);
        }
    }
    return flags == 0;
}

/* The map word of every cell of a layout (the camera's block draw; see the file's note, item 4) */
static void layout_cells(const RouteTables *t, Layout *l)
{
    l->word = malloc(CELLS * sizeof *l->word);
    l->flag = malloc(CELLS);
    if (!l->word || !l->flag)
        die("out of memory");
    for (unsigned sr = 0; sr < 16u; sr++)
        for (unsigned sc = 0; sc < 16u; sc++) {
            unsigned index = sr * 16u + sc, m = l->map[index], extra = (index == 255u && l->stale_last) ? F_STALE : 0;

            for (unsigned bi = 0; bi < 64u; bi++) {
                unsigned flags = extra, number, byte, bit, source;

                number = read_cpu((t->numbers + 64u * m + bi) & 0xFFFFu, &flags);
                byte = read_cpu((t->bitmaps + 8u * m + (bi >> 3)) & 0xFFFFu, &flags);
                bit = (byte >> (bi & 7u)) & 1u;
                source = (BANK_BLOCKS + bit);
                for (unsigned w = 0; w < 16u; w++) {
                    unsigned wf = flags, off = number * 32u + w * 2u;
                    unsigned cx = sc * 32u + (bi & 7u) * 4u + (w & 3u), cy = sr * 32u + (bi >> 3) * 4u + (w >> 2);
                    unsigned word;

                    if (!written[source][off] || !written[source][off + 1u])
                        wf |= F_UNWRITTEN;
                    used[source][off] = used[source][off + 1u] = 1;
                    word = bank[source][off] | bank[source][off + 1u] << 8;
                    l->word[cy * WORLD + cx] = (uint16_t)word;
                    l->flag[cy * WORLD + cx] = (uint8_t)wf;
                }
            }
        }
}

static void expected_build(Expected *e, unsigned number, bool secret)
{
    tables_find(&e->t, number, secret);
    e->layouts = e->t.run_count;
    if (e->t.sections < e->layouts)
        e->layouts = e->t.sections;             /* the layouts past the stage's sections are neighbouring bytes, not layouts the game starts */
    e->records = e->t.record_count;
    if (e->layouts > 16u || e->records > 16u)
        die("stage %u%s: %u layouts, %u records", number, secret ? " secret" : "", e->layouts, e->records);
    for (unsigned s = 0; s < e->layouts; s++) {
        e->layout_ok[s] = runs_build(&e->t, s, &e->layout[s]);
        if (e->layout_ok[s])
            layout_cells(&e->t, &e->layout[s]);
    }
    for (unsigned s = 0; s < e->records; s++)
        e->record_ok[s] = record_build(&e->t, s, &e->record[s]);
}

static void expected_free(Expected *e)
{
    for (unsigned s = 0; s < e->layouts; s++)
        layout_free(&e->layout[s]);
}

/* ---- the port ---- */

static const TerrainRoute *port_terrain(unsigned number, bool secret)
{
    for (unsigned i = 0; i < TERRAIN_ROUTES; i++) {
        StageId s = terrain_routes[i].stage;

        if (s.level == number / 2u && s.route_second == (number % 2u != 0) && s.secret == secret)
            return &terrain_routes[i];
    }
    return NULL;
}

static const CameraStage *port_camera(unsigned number, bool secret)
{
    for (unsigned i = 0; i < CAMERA_STAGES; i++) {
        StageId s = camera_stages[i].stage;

        if (s.level == number / 2u && s.route_second == (number % 2u != 0) && s.secret == secret)
            return &camera_stages[i];
    }
    return NULL;
}

static const SystemSections *port_sections(unsigned number, bool secret)
{
    for (unsigned i = 0; i < SYSTEM_LISTS_ROUTES; i++) {
        StageId s = system_sections[i].stage;

        if (s.level == number / 2u && s.route_second == (number % 2u != 0) && s.secret == secret)
            return &system_sections[i];
    }
    return NULL;
}

/* ---- the report ---- */

typedef struct Group {
    unsigned layout, record;
    const char *cause;
    unsigned expected, port;            /* the values compared (a tile word or a terrain value) */
    unsigned aux;                       /* the screen's map byte the cell's block came from */
    unsigned count, first_x, first_y, min_x, max_x, min_y, max_y;
} Group;

#define GROUPS_MAX 4096
typedef struct Report {
    Group group[GROUPS_MAX];
    unsigned groups;
    unsigned long checked, equal, unequal, skipped;
    unsigned long lost_groups;          /* unequal cells past the group table's end */
} Report;

static FILE *cells_out;                 /* every unequal cell, one line each (-c FILE) */
static unsigned cur_number;
static bool cur_secret;
static const char *cur_what;

static void report_add(Report *r, unsigned layout, unsigned record, const char *cause, unsigned aux, unsigned expected, unsigned port, unsigned x, unsigned y)
{
    Group *gp = NULL;

    if (cells_out)
        fprintf(cells_out, "%s stage %02X%s section %u record %u column %u row %u expected %04X port %04X mapbyte %02X cause \"%s\"\n", cur_what, cur_number,
                cur_secret ? " secret" : "", layout, record, x, y, expected, port, aux, cause);

    for (unsigned i = 0; i < r->groups; i++) {
        Group *c = &r->group[i];

        if (c->layout == layout && c->record == record && c->cause == cause && c->aux == aux) {
            gp = c;
            break;
        }
    }
    r->unequal++;
    if (!gp) {
        if (r->groups == GROUPS_MAX) {
            r->lost_groups++;
            return;
        }
        gp = &r->group[r->groups++];
        *gp = (Group){ layout, record, cause, expected, port, aux, 0, x, y, x, x, y, y };
    }
    gp->count++;
    if (x < gp->min_x) gp->min_x = x;
    if (x > gp->max_x) gp->max_x = x;
    if (y < gp->min_y) gp->min_y = y;
    if (y > gp->max_y) gp->max_y = y;
}

static void report_print(const Report *r, const char *what, unsigned number, bool secret, bool hex)
{
    for (unsigned i = 0; i < r->groups; i++) {
        const Group *gp = &r->group[i];

        printf("    UNEQUAL %s: stage %02X%s section %u record %u screen map byte $%02X: %u cells, cause \"%s\"; columns %u-%u rows %u-%u, first (column %u, row %u) expected %s%0*X port %s%0*X\n",
               what, number, secret ? " secret" : "", gp->layout, gp->record, gp->aux, gp->count, gp->cause, gp->min_x, gp->max_x, gp->min_y, gp->max_y,
               gp->first_x, gp->first_y, hex ? "$" : "", hex ? 4 : 2, gp->expected, hex ? "$" : "", hex ? 4 : 2, gp->port);
    }
    if (r->lost_groups)
        printf("    (%lu more unequal cells in groups past the table)\n", r->lost_groups);
}

/* ---- the comparison of one route ---- */

typedef struct Totals {
    unsigned long tile_checked, tile_equal, terr_checked, terr_equal, undetermined, skipped_cells;
    unsigned long unequal_tile, unequal_terr;
    unsigned routes_bad;
    unsigned long past_tile_groups, past_tile_cells, past_terr_groups, past_terr_cells;   /* the named expectation below */
} Totals;

/* The named expectation (the owner rules on it): screens whose map byte is past the block sets the original's tables hold. The original reads
   non-block bytes past the tables for them, the port is blank. Exactly this set is expected: stage 0C and secret 0C (8C) sections 1 and 2 map $06,
   secret 08 (88) section 0 map $05. They are printed every run on their own line and are not counted among the unequal cells; the totals are
   pinned (PAST_*) so the run still fails if the set changes. */
enum { PAST_TILE_GROUPS = 5, PAST_TILE_CELLS = 5120, PAST_TERR_GROUPS = 12, PAST_TERR_CELLS = 612 };

static bool past_table_known(unsigned number, bool secret, const Group *gp)
{
    if (strstr(gp->cause, "past the port's block sets") == NULL && strstr(gp->cause, "no block set for the screen's map byte") == NULL)
        return false;
    if (number == 0x0C && gp->aux == 0x06 && (gp->layout == 1 || gp->layout == 2))
        return true;                                                /* stage 0C and secret 0C (8C): sections 1 and 2, map $06 */
    if (number == 0x08 && secret && gp->aux == 0x05 && gp->layout == 0)
        return true;                                                /* secret 08 (88): section 0, map $05 */
    return false;
}

static void split_past_table(Report *r, unsigned number, bool secret, bool tile, Totals *tot)
{
    unsigned keep = 0;

    for (unsigned i = 0; i < r->groups; i++) {
        const Group *gp = &r->group[i];

        if (past_table_known(number, secret, gp)) {
            printf("    EXPECTED past-the-table (%s): stage %02X%s section %u record %u screen map byte $%02X: %u cells; screen map byte past block sets: original reads non-block bytes; port blank\n",
                   tile ? "map tile" : "terrain", number, secret ? " secret" : "", gp->layout, gp->record, gp->aux, gp->count);
            r->unequal -= gp->count;
            if (tile) {
                tot->past_tile_groups++;
                tot->past_tile_cells += gp->count;
            } else {
                tot->past_terr_groups++;
                tot->past_terr_cells += gp->count;
            }
        } else
            r->group[keep++] = *gp;
    }
    r->groups = keep;
}

/* The port's map word of the cell (x, y) of its layout, or -1 where the port holds no block set for the screen's map byte. */
static int port_word(const CameraStage *cam, const uint8_t port_map[256], unsigned x, unsigned y)
{
    unsigned m = port_map[(y >> 5) * 16u + (x >> 5)], bi = ((y >> 2) & 7u) * 8u + ((x >> 2) & 7u);
    const CameraBlockSet *set;
    unsigned bit, number;
    npce_map_entry e;

    if (m >= cam->block_set_count)
        return -1;
    set = &cam->block_sets[m];
    bit = (set->bank_bits[bi >> 3] >> (bi & 7u)) & 1u;
    number = set->numbers[bi];
    e = cam->banks[bit]->block[number][(y & 3u) * 4u + (x & 3u)];
    return (int)(e.tile | (unsigned)e.palette << 12);
}

static void compare_route(unsigned number, bool secret, const Expected *e, Totals *tot, int *route_bad)
{
    const TerrainRoute *pt = port_terrain(number, secret);
    const CameraStage *pc = port_camera(number, secret);
    const SystemSections *ps = port_sections(number, secret);
    static Report tile_report, terr_report;

    cur_number = number;
    cur_secret = secret;

    memset(&tile_report, 0, sizeof tile_report);
    memset(&terr_report, 0, sizeof terr_report);
    if (!pt || !pc || !ps)
        die("the port has no data for stage %u%s", number, secret ? " (secret)" : "");

    cur_what = "map-tile";
    /* the map tiles: the port's camera data at the port's layout of each section */
    for (unsigned s = 0; s < e->layouts; s++) {
        uint8_t port_map[256];
        const Layout *l = &e->layout[s];
        unsigned long cells = 0, equal = 0, undet = 0;

        if (!e->layout_ok[s]) {
            if (s < ps->vram_count && ps->vram_runs[s].present) {
                printf("  layout %u: the port holds VRAM runs for it, the table's word does not name a list that parses\n", s);
                *route_bad = 1;
            }
            continue;
        }
        if (s >= ps->vram_count || !ps->vram_runs[s].present) {
            printf("  layout %u: the port holds no VRAM runs for it; %u cells not compared\n", s, CELLS);
            tot->skipped_cells += CELLS;
            continue;
        }
        memset(port_map, 0, sizeof port_map);
        if (ps->vram_runs[s].present)
            for (unsigned i = 0; i < ps->vram_runs[s].count; i++)
                port_map[ps->vram_runs[s].stores[i].row * 16u + ps->vram_runs[s].stores[i].column] = ps->vram_runs[s].stores[i].value;
        for (unsigned y = 0; y < WORLD; y++)
            for (unsigned x = 0; x < WORLD; x++) {
                unsigned f = l->flag[y * WORLD + x], expected = l->word[y * WORLD + x];
                int pw = port_word(pc, port_map, x, y);
                unsigned screen = (y >> 5) * 16u + (x >> 5);

                if ((f & ~F_STALE) != 0) {
                    undet++;
                    continue;
                }
                cells++;
                if (pw >= 0 && (unsigned)pw == expected) {
                    equal++;
                } else {
                    const char *cause = l->map[screen] != port_map[screen] ? "the screen map byte differs"
                                      : pw < 0 ? "the port has no block set for the screen's map byte"
                                      : "the block's tile word differs";
                    report_add(&tile_report, s, 0, cause, l->map[screen], expected, pw < 0 ? 0xFFFFu : (unsigned)pw, x, y);
                }
            }
        tot->tile_checked += cells;
        tot->tile_equal += equal;
        tot->undetermined += undet;
        if (undet)
            printf("  layout %u: %lu cells hold a read the stage's data does not determine (flags: unwritten byte, address outside the windows)\n", s, undet);
    }
    split_past_table(&tile_report, number, secret, true, tot);
    tot->unequal_tile += tile_report.unequal;
    report_print(&tile_report, "map tile", number, secret, true);

    cur_what = "terrain";
    /* the terrain values: the port's own run-time over its generated tables, every record of the stage lists on every layout */
    g.stage = STAGE_ID(number / 2u, number % 2u != 0, secret, false);
    for (unsigned s = 0; s < e->layouts; s++) {
        if (!e->layout_ok[s])
            continue;
        if (s >= pt->section_count) {
            printf("  layout %u: the port has no section %u (%u sections); %u cells x %u records not compared\n", s, s, pt->section_count, CELLS, e->records);
            tot->skipped_cells += (unsigned long)CELLS * e->records;
            continue;
        }
        terrain_layout_load(s);
        for (unsigned r = 0; r < e->records; r++) {
            const Layout *l = &e->layout[s];
            const Record *rec = &e->record[r];
            unsigned long cells = 0, equal = 0;

            if (!e->record_ok[r]) {
                if (r < pt->record_count && pt->records[r].present) {
                    printf("  the port holds record %u of the stage lists, the table's word does not name a record that parses\n", r);
                    *route_bad = 1;
                }
                continue;
            }
            if (r >= pt->record_count || !pt->records[r].present) {
                if (s == 0) {
                    int same = -1;

                    for (unsigned k = 0; k < r && same < 0; k++)
                        if (e->record_ok[k] && memcmp(e->record[k].buffer, rec->buffer, sizeof rec->buffer) == 0)
                            same = (int)k;
                    printf("  record %u parses in the stage's table but the port holds no such record (%u records); %u cells x %u layouts not compared%s",
                           r, pt->record_count, CELLS, e->layouts, r < e->layouts ? " -- a section starts with it" : "");
                    if (same >= 0)
                        printf("; its attribute buffer is byte-identical to record %d, which is compared\n", same);
                    else
                        printf("; its attribute buffer differs from every earlier record\n");
                }
                tot->skipped_cells += CELLS;
                continue;
            }
            terrain_record_load(r);
            for (unsigned y = 0; y < WORLD; y++)
                for (unsigned x = 0; x < WORLD; x++) {
                    unsigned tile = l->word[y * WORLD + x] & 0x7FFu, f = l->flag[y * WORLD + x] | rec->value_flag[tile];
                    unsigned expected = rec->value[tile], got;

                    if ((f & ~F_STALE) != 0)
                        continue;
                    got = terrain_value_at((int)(x * 8u), (int)(y * 8u));
                    cells++;
                    if (got == expected) {
                        equal++;
                    } else {
                        unsigned screen = (y >> 5) * 16u + (x >> 5);
                        const char *cause = l->map[screen] >= pt->set_count ? "the map byte is past the port's block sets (it reads the screen as empty)"
                                          : "the value of the tile differs";
                        report_add(&terr_report, s, r, cause, l->map[screen], expected, got, x, y);
                    }
                }
            tot->terr_checked += cells;
            tot->terr_equal += equal;
        }
    }
    split_past_table(&terr_report, number, secret, false, tot);
    tot->unequal_terr += terr_report.unequal;
    report_print(&terr_report, "terrain value", number, secret, false);
    if (tile_report.unequal || terr_report.unequal)
        *route_bad = 1;
}

/* ---- the validation against the original's real window dumps ---- */

#include "validate.inc"

/* ---- main ---- */

static bool same_expected(const Expected *a, const Expected *b)
{
    if (a->layouts != b->layouts || a->records != b->records || memcmp(&a->t, &b->t, sizeof a->t) != 0)
        return false;
    for (unsigned s = 0; s < a->layouts; s++) {
        if (a->layout_ok[s] != b->layout_ok[s])
            return false;
        if (!a->layout_ok[s])
            continue;
        if (memcmp(a->layout[s].map, b->layout[s].map, 256) != 0 || a->layout[s].stale_last != b->layout[s].stale_last
            || memcmp(a->layout[s].word, b->layout[s].word, CELLS * sizeof(uint16_t)) != 0 || memcmp(a->layout[s].flag, b->layout[s].flag, CELLS) != 0)
            return false;
    }
    for (unsigned s = 0; s < a->records; s++)
        if (a->record_ok[s] != b->record_ok[s] || (a->record_ok[s] && (memcmp(a->record[s].buffer, b->record[s].buffer, sizeof a->record[s].buffer) != 0
            || memcmp(a->record[s].value, b->record[s].value, sizeof a->record[s].value) != 0)))
            return false;
    return true;
}

int main(int argc, char **argv)
{
    static Expected main_e, other_e;
    Totals tot;
    const char *dumps_dir;
    int bad = 0, validated_bad;

    if (argc < 3)
        die("usage: terraincheck ASSETS_DIR DUMPS_DIR [-v]");
    assets_dir = argv[1];
    dumps_dir = argv[2];
    for (int a = 3; a < argc; a++) {
        if (strcmp(argv[a], "-v") == 0)
            verbose = 1;
        else if (strcmp(argv[a], "-c") == 0 && a + 1 < argc) {
            cells_out = fopen(argv[++a], "w");
            if (!cells_out)
                die("cannot write %s", argv[a]);
        } else if (strcmp(argv[a], "-w") == 0 && a + 5 < argc) {
            watch_name = argv[++a];
            for (unsigned k = 0; k < 4; k++)
                watch_box[k] = (unsigned)strtoul(argv[++a], NULL, 0);
        } else
            die("unknown argument %s", argv[a]);
    }
    memset(&tot, 0, sizeof tot);
    kernel_load();
    printf("terraincheck: %zu routes, world %d x %d cells, assets %s\n", ROUTE_COUNT, WORLD, WORLD, assets_dir);
    for (unsigned i = 0; i < ROUTE_COUNT; i++) {
        unsigned number = routes[i].number;
        bool secret = routes[i].secret;
        int route_bad = 0, checked, ref_bad;
        unsigned long t0 = tot.tile_checked, t1 = tot.tile_equal, r0 = tot.terr_checked, r1 = tot.terr_equal;
        static const struct { unsigned character; uint8_t fill; bool skip; } contexts[] = {
            { 0, 0x00, false }, { 1, 0x00, false }, { 0, 0xA5, false }, { 1, 0xA5, false }, { 0, 0x00, true }, { 1, 0xA5, true },
        };

        printf("stage %02X%s:\n", number, secret ? " secret" : "");
        stage_load(number, secret, contexts[0].character, contexts[0].fill, contexts[0].skip);
        expected_build(&main_e, number, secret);
        printf("  overlay sector $%03X camera $%03X: records table $%04X (%u), VRAM runs table $%04X (%u lists), %u sections (lists $%04X scripts $%04X order $%04X), block tables bitmaps $%04X numbers $%04X (%u sets by their spacing)\n",
               main_e.t.stage_sector, main_e.t.camera_sector, main_e.t.records, main_e.records, main_e.t.runs, main_e.t.run_count, main_e.layouts, main_e.t.lists, main_e.t.scripts, main_e.t.order, main_e.t.bitmaps,
               main_e.t.numbers, (main_e.t.bitmaps - main_e.t.numbers) / 64u);
        printf("  section order bytes (zField83 by section, the entry record a section starts in):");
        for (unsigned k = 0; k < main_e.t.sections; k++)
            printf(" %02X", bank[BANK_STAGE][main_e.t.order - 0x8000u + k]);
        printf("\n");
        {
            unsigned stale = 0, ok = 0;

            for (unsigned k = 0; k < main_e.layouts; k++)
                if (main_e.layout_ok[k]) {
                    ok++;
                    stale += main_e.layout[k].stale_last;
                }
            if (stale)
                printf("  screen map byte $FF (world screen 15,15) is not stored by the list in %u of %u layouts: the original keeps what was there (not determined by stage data); the checker takes it as 0\n", stale, ok);
        }
        ref_bad = refconst_check(&main_e.t, number, secret, &checked);
        printf("  tables agree with the reference's own constants: %d of %d checked\n", checked - ref_bad, checked);
        if (ref_bad)
            route_bad = 1;
        /* the other contexts (the other character, the banks' other fill, no character scene): the expectation is the same to the byte */
        for (unsigned c = 1; c < sizeof contexts / sizeof contexts[0]; c++) {
            stage_load(number, secret, contexts[c].character, contexts[c].fill, contexts[c].skip);
            expected_build(&other_e, number, secret);
            if (!same_expected(&main_e, &other_e)) {
                printf("  CONTEXT DIFFERS: character %u fill %02X%s gives other tables or cells than the first context\n", contexts[c].character,
                       contexts[c].fill, contexts[c].skip ? " no character scene" : "");
                route_bad = 1;
            }
            expected_free(&other_e);
        }
        stage_load(number, secret, contexts[0].character, contexts[0].fill, contexts[0].skip);
        compare_route(number, secret, &main_e, &tot, &route_bad);
        printf("  map tiles: %lu cells checked, %lu equal; terrain: %lu cells checked, %lu equal%s\n", tot.tile_checked - t0, tot.tile_equal - t1,
               tot.terr_checked - r0, tot.terr_equal - r1, route_bad ? "  ** DIFFERENCES **" : "");
        if (route_bad) {
            bad = 1;
            tot.routes_bad++;
        }
        expected_free(&main_e);
    }
    printf("\nTOTAL map tiles: %lu cells checked, %lu equal, %lu unequal; terrain values: %lu checked, %lu equal, %lu unequal; %lu cells with an undetermined read; %lu cells not compared (the port holds no such section or record)\n",
           tot.tile_checked, tot.tile_equal, tot.unequal_tile, tot.terr_checked, tot.terr_equal, tot.unequal_terr, tot.undetermined, tot.skipped_cells);
    printf("PAST-THE-TABLE EXPECTATION (screen map byte past block sets: original reads non-block bytes; port blank): map tiles %lu cells in %lu screens (expected %d in %d), terrain %lu cells in %lu groups (expected %d in %d): %s\n",
           tot.past_tile_cells, tot.past_tile_groups, PAST_TILE_CELLS, PAST_TILE_GROUPS, tot.past_terr_cells, tot.past_terr_groups, PAST_TERR_CELLS, PAST_TERR_GROUPS,
           (tot.past_tile_cells == PAST_TILE_CELLS && tot.past_tile_groups == PAST_TILE_GROUPS && tot.past_terr_cells == PAST_TERR_CELLS && tot.past_terr_groups == PAST_TERR_GROUPS)
               ? "exactly the known set" : "THE SET CHANGED");
    if (tot.past_tile_cells != PAST_TILE_CELLS || tot.past_tile_groups != PAST_TILE_GROUPS || tot.past_terr_cells != PAST_TERR_CELLS || tot.past_terr_groups != PAST_TERR_GROUPS)
        bad = 1;
    validated_bad = validate_all(dumps_dir);
    if (validated_bad)
        bad = 1;
    if (tot.undetermined)
        bad = 1;
    printf("%s\n", bad ? "terraincheck: FAILED" : "terraincheck: all equal");
    return bad ? 1 : 0;
}
