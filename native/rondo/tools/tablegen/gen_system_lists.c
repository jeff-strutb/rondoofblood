/*
 * gen_system_lists.c: the stage's palette-effect lists, video-memory lists, copy lists and section records
 * (src/data/system_lists_data.h), read with the extraction readers (read/data/system_tables.c) and the stage overlay's own words.
 *
 * Context. The stage's effect code and its tables are in bank 4, whose first 5 KB the stage scene's tile copy writes and whose pointer
 * words ($9400 up) the CHARACTER's scene wrote (scene 0 for Richter, 1 for Maria; no stage scene writes bank 4 from $1400 up), so
 * what the low-numbered lists are differs by character. The unit therefore loads StageLoad of each route (tg_load_stage) for BOTH
 * characters itself, with the core's fill, and prints both in one text: its text is the same whatever character the core passes.
 * The section records are in bank 3 (the stage overlay, which the stage scene fills whole); they do not depend on the character, and
 * the unit fails when the two characters' decoded records differ.
 *
 * Banks $10 and $11 (the video-memory lists' sources from $A000): no stage scene writes them; ten scenes do, each the whole region and
 * each with its own bytes (the writer_scenes below, gen_tally.c). The stage's lists are decoded under the common scene (5) only,
 * because it is the last of them loaded whenever a stage's list can run: every start of a stage loads scene 5 right before it
 * (reference system/game_mode.c: ModeAttract's demo :440, ModeStageLoadContinue :658, ModeStageLoad :723, ModeScreen :1575 and
 * ModeEnding :1671 each call LoadSceneScript(SCENE_COMMON) before StageEnter or StageLoad), the stage's own loads (StageEnter,
 * system/stage_load.c) are the character's scene and the stage's two, no writer, and a stage mode's loads (ModeStage :1063 to :1100:
 * the boss scene $5E, no writer; the screens' scenes $02, $0A, $0C, $0E and the clear scenes $58 and $5A) leave for mode 9, whose
 * ModeScreen loads scene 5 again before any stage. StageClearedNext (:1161) and ModeDead's retry (:1450) enter a stage with no
 * scene load, so scene 5 is still the last writer. What another writer's bytes make of a list's entries is not a list of the game
 * (list $6C of the continue screen, read under each of the other nine writers, holds for one character or both words with
 * tile fields past $7FF where scene 5's holds map entries), so those decodes are not made; the runtime stops if a stage's list is asked for
 * under another writer (data/system_lists_tables.c system_vram_list).
 *
 * Frame windows. FrameInterrupt maps MPR6 to the base's bank $0C before it calls the effect code (src/rondo/system/interrupt.c
 * map_from_base(MPR6, 0x0C)), and the packed palette loader (0251:4BF) reads its blocks through the MPRs as they are: a blocks
 * pointer from $C000 reads bank $0C (effect_at).
 *
 * Domains (METHOD rule 2: tables of list pointers hold ONLY the entries the game reaches). For each route and character the unit
 * collects the numbers the game can start, by kind, from every start site of the stage's code, and prints only those lists:
 *   kinds of start, by the callers: a script slot of kind 1 plays an effect list (stage_effects.c effect_list), 2 a fade list, 4 a
 *     colour entry; kind 3 (shade) is started by no site, and kind 5 (script_slot_start_sole, the flash) reads the flash tables of
 *     gen_system.c. A list channel of kind 2 (or any kind but 1 and 3) runs one video-memory list; kind 3 steps a copy list; kind 1
 *     (a list of video-memory lists) is started by no site (every list_channel_start of src/object, src/system, src/hud and
 *     src/player gives kind 2 or 3, and the stream's handlers 2 and 3 give 2 and 3), so the channel-list table ($9800) is not read.
 *   a number below $80 names the character's table ($9400 for effect lists, $9406 for colours, $9802 for video-memory lists); from
 *     $80 the stage's own (layout_*). A fade list below $80 would name the colour table (the pointers are equal, checked): none is
 *     started.
 *   the code that runs in a route is what its dispatch can reach (src/object/stageN.c dispatch, by the call graph of the functions it
 *     names), plus the common code of src/system, src/hud and src/player; each start site below says which it is.
 * Numbers that are not constants are taken from the game's own tables, over the domain of their reader: the HUD's wave and sequence
 * tables (gen_hud.c's domains), the loop's cue table (CUE_COUNT 10), the section lists and scripts (the route's sections), the stream
 * records (handlers 1, 2, 3 by arg_a), the player's and Maria's tables (gen_player.c, gen_maria_input.c, gen_maria.c domains), the
 * secret pickup's numbers, and each object's own tables. Where a list number comes from a frame (a boss's list per frame), the
 * frames are those of the object's frame lists and the frames its code sets directly.
 *
 * Section records: the section index and the entry number are bytes without a bound of their own; the stage's tables give their
 * length: the records of the stage lists run to the VRAM runs table (the next table of the overlay's block), the VRAM runs' words
 * to the lowest record address, and the entry words to the lowest entry address. The generator checks that the two section counts
 * are the same, that every section's entry in the order table is inside the entries, that the object stream's sections are inside
 * the entries, and that the sections the game's code names (stage 6's 3, stage 8's 2, stage 9's 4) are inside them.
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "data/continue_tables.h"
#include "data/data.h"
#include "data/data_internal.h"
#include "data/hud_tables.h"
#include "data/maria_input_tables.h"
#include "data/maria_tables.h"
#include "data/object_tables.h"
#include "data/player_tables.h"
#include "data/secret_pickup_tables.h"
#include "data/stage10s_tables.h"
#include "data/stage12_more_tables.h"
#include "data/stage12s_tables.h"
#include "data/stage14s_tables.h"
#include "data/stage16_boss_tables.h"
#include "data/stage16_tables.h"
#include "data/stage2_b_tables.h"
#include "data/stage2s_tables.h"
#include "data/stage4_s4_tables.h"
#include "data/stage4s_tables.h"
#include "data/stage6s_tables.h"
#include "data/stage7s_tables.h"
#include "data/stage8_tables.h"
#include "data/gate_tables.h"
#include "data/system_tables.h"
#include "tablegen.h"

#define ROUTES 24u
#define NUMBERS 128u
#define BANK_WINDOW 0x2000u
#define WINDOW_FIRST 0x8000u
#define SECOND_FIRST 0xA000u
#define EFFECT_BANK 4
#define SECOND_BANK 7
#define THIRD_BANK 0x0C
#define THIRD_FIRST 0xC000u
#define STAGE_BANK 3
#define POINTER_LIST 0x9400u
#define POINTER_FADE 0x9402u
#define POINTER_SHADE 0x9404u
#define POINTER_COLOUR 0x9406u
#define LIST_NEGATIVE 0x89C3u
#define COLOUR_BYTES 4u
#define PALETTES_MAX 63u                /* kind 1's cursor indexes the list at (cursor << 2) + 2 in a byte */
#define FADE_MAX 255u
#define BLOCKS_MAX 256u
#define BUFFER_BYTES 0x300u
#define ATTRIBUTE_PAGE_BYTES 256u        /* the terrain attribute pages the buffer holds, three of them */
#define BUFFER_ADDRESS 0x7D00u
#define HEADER_BYTES 8u
#define RECORD_STEPS_MAX 4096u
#define COPY_STEPS_MAX 256u
#define ENTRY_BYTES 14u
#define STREAM_SECTIONS_MAX 64u
#define STREAM_RECORDS_MAX 1024u
#define STREAM_END 0xFFFFu
#define RECORD_BYTES 10u
#define HANDLER_SPAWN_IF_FREE 0u
#define HANDLER_START_SCRIPT 1u
#define HANDLER_START_LIST_KIND2 2u
#define HANDLER_START_LIST_KIND3 3u
#define HANDLER_SPAWN_IF_OTHER 5u
#define CUE_COUNT 10u                   /* object/loop.c: the loop's cue table's scripts */
#define FRAME_PAIRS 128u
#define WRITERS 10u                     /* the scenes that write banks $10 and $11's bytes (see the context note): the runtime tells their loads apart */
#define COMMON_SCENE 5u                 /* the writer every stage's lists run under (see the context note) */
#define MARIA_FRAMES 0x60u              /* her frames: below the table of hitbox indexes that follows the sound table */

/* The scenes that write the bytes of banks $10 and $11 some lists read (the tally's glyph writers, gen_tally.c): no stage load writes
   them, so what a list uploads is what the last of these scenes loaded left. The unit decodes each list under each, in the
   order of this table (src/data/system_lists_tables.c system_lists_scene_loaded picks by the scene). */
static const uint8_t writer_scenes[WRITERS] = { 0x02, 0x05, 0x06, 0x08, 0x0A, 0x0C, 0x0E, 0x58, 0x5A, 0x5C };

void loaded_fill(uint8_t value);        /* read/data/loaded.c */

typedef struct Layout {
    unsigned fade_negative, colour_negative, vram_second, copy_lists;
} Layout;

/* The operands of each stage's effect sector, as src/data/system_tables.c effect_normal and effect_secret hold them (read on the disc
   for all 24; the same table the extraction reader read/data/system_tables.c uses). */
static const Layout layout_normal[17] = {
    [0] = { 0x89E5u, 0x8A0Du, 0x901Fu, 0x901Fu },
    [2] = { 0x89DBu, 0x89DDu, 0x9349u, 0x9349u },
    [4] = { 0x89E3u, 0x89E3u, 0x9236u, 0x91F2u },
    [5] = { 0x89D7u, 0x89D7u, 0x8E90u, 0x8DECu },
    [6] = { 0x89D9u, 0x89D9u, 0x8E5Du, 0x8E25u },
    [7] = { 0x89C7u, 0x89C7u, 0x8CA7u, 0x8CA7u },
    [8] = { 0x89D1u, 0x89D1u, 0x8D9Cu, 0x8D0Cu },
    [9] = { 0x89DFu, 0x89DFu, 0x8FBBu, 0x8FBBu },
    [10] = { 0x89D9u, 0x89D9u, 0x8F58u, 0x8F58u },
    [11] = { 0x89D1u, 0x89D1u, 0x9089u, 0x9049u },
    [12] = { 0x8A0Bu, 0x8A0Bu, 0x8FBBu, 0x8F7Bu },
    [14] = { 0x89E1u, 0x89E1u, 0x917Eu, 0x8F06u },
    [16] = { 0x89F3u, 0x89F3u, 0x92F6u, 0x92F6u }
};
static const Layout layout_secret[15] = {
    [2] = { 0x89E5u, 0x89E5u, 0x8E4Bu, 0x8E4Bu },
    [3] = { 0x89E7u, 0x89E7u, 0x8E95u, 0x8E95u },
    [4] = { 0x89E9u, 0x89E9u, 0x901Eu, 0x901Eu },
    [5] = { 0x89E5u, 0x89E5u, 0x9020u, 0x8FEAu },
    [6] = { 0x8A01u, 0x8A01u, 0x8DE0u, 0x8DD8u },
    [7] = { 0x89E5u, 0x89E5u, 0x8E4Bu, 0x8E4Bu },
    [8] = { 0x89E5u, 0x89E5u, 0x8D36u, 0x8D2Eu },
    [9] = { 0x89E5u, 0x89E5u, 0x8D2Eu, 0x8D2Eu },
    [10] = { 0x8A25u, 0x8A25u, 0x8E56u, 0x8E56u },
    [12] = { 0x8A0Bu, 0x8A0Bu, 0x8FBBu, 0x8F7Bu },
    [14] = { 0x89F3u, 0x89F3u, 0x8FEBu, 0x8FEBu }
};

typedef struct Route {
    unsigned stage;
    bool secret;
    ObjectOverlay overlay;              /* the copy of the objects' overlay object/loop.c objects_stage_bind binds (gen_object.c) */
} Route;

static const Route routes[ROUTES] = {
    { 0, false, OVERLAY_SECTOR_0259 }, { 2, false, OVERLAY_SECTOR_0519 }, { 4, false, OVERLAY_SECTOR_07D9 },
    { 5, false, OVERLAY_SECTOR_0939 }, { 6, false, OVERLAY_SECTOR_0A99 }, { 7, false, OVERLAY_SECTOR_0BF9 },
    { 8, false, OVERLAY_SECTOR_0D59 }, { 9, false, OVERLAY_SECTOR_0EB9 }, { 10, false, OVERLAY_SECTOR_1019 },
    { 11, false, OVERLAY_SECTOR_1179 }, { 12, false, OVERLAY_SECTOR_12D9 }, { 14, false, OVERLAY_SECTOR_1619 },
    { 16, false, OVERLAY_SECTOR_18D9 },
    { 2, true, OVERLAY_SECTOR_05C9 }, { 3, true, OVERLAY_SECTOR_0729 }, { 4, true, OVERLAY_SECTOR_0889 },
    { 5, true, OVERLAY_SECTOR_09E9 }, { 6, true, OVERLAY_SECTOR_0B49 }, { 7, true, OVERLAY_SECTOR_0CA9 },
    { 8, true, OVERLAY_SECTOR_0E09 }, { 9, true, OVERLAY_SECTOR_0F69 }, { 10, true, OVERLAY_SECTOR_10C9 },
    { 12, true, OVERLAY_SECTOR_13F9 }, { 14, true, OVERLAY_SECTOR_16C9 },
};

/* The routes by index, for the sites below. */
enum {
    R_1, R_2, R_4, R_5, R_6, R_7, R_8, R_9, R_10, R_11, R_12, R_14, R_16,
    S_2, S_3, S_4, S_5, S_6, S_7, S_8, S_9, S_10, S_12, S_14
};

/* The boss rush's lists: after stage $0C's StageLoad its boss rush asks for scene $5E (object/stage12_more.c, system/stage_modes.c),
   which reads the sectors of the secret stage 12's third scene over the stage's banks, its effect code's tables among them; the
   effect code goes on reading its lists by number through them (EffectList0251). So they are decoded in that context, with the secret
   stage 12's tables, for the numbers the secret stage 12 starts (from the scene on the objects are its: system/stage_load.c
   stage_boss_scene_loaded) and the effect slots' numbers stage $0C's starts (a script slot it started before the scene goes on by
   its number). Its list channels' lists are the secret stage 12's alone: stage $0C's last, $A9 (rush_next), is a list run once, long
   done when the rush's last state asks for the scene. It is printed after the routes (SYSTEM_LISTS_BOSS_ROUTE); the section records
   stay the routes' alone. */
#define LIST_ROUTES (ROUTES + 1u)
#define BOSS_ROUTE ROUTES
#define BOSS_SCENE 0x5Eu
static const Route boss_route = { 12, true, OVERLAY_SECTOR_13F9 };

static uint8_t the_fill;

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    the_fill = fill;
}

/* ---- a text buffer, for what must be the same for both characters ---- */
typedef struct Buf {
    char *text;
    size_t len, cap;
} Buf;

static void bprint(Buf *b, const char *fmt, ...)
{
    va_list ap;
    int n;

    for (;;) {
        size_t room = b->cap - b->len;

        va_start(ap, fmt);
        n = vsnprintf(b->text ? b->text + b->len : NULL, room, fmt, ap);
        va_end(ap);
        if (n < 0)
            tg_fail("a print failed");
        if ((size_t)n < room)
            break;
        b->cap = (b->cap + (size_t)n + 1) * 2;
        b->text = realloc(b->text, b->cap);
        if (!b->text)
            tg_fail("out of memory");
    }
    b->len += (size_t)n;
}

static void bfree(Buf *b)
{
    free(b->text);
    *b = (Buf){ 0 };
}

/* ---- the effect banks ---- */

/* The bytes of the effect banks by the address the original's pointers hold, to the end of their bank; NULL outside them. */
static const uint8_t *effect_at(unsigned address, unsigned *room)
{
    if (address >= WINDOW_FIRST && address - WINDOW_FIRST < BANK_WINDOW) {
        *room = BANK_WINDOW - (address - WINDOW_FIRST);
        return loaded_bank(EFFECT_BANK) + (address - WINDOW_FIRST);
    }
    if (address >= SECOND_FIRST && address - SECOND_FIRST < BANK_WINDOW) {
        *room = BANK_WINDOW - (address - SECOND_FIRST);
        return loaded_bank(SECOND_BANK) + (address - SECOND_FIRST);
    }
    if (address >= THIRD_FIRST && address - THIRD_FIRST < BANK_WINDOW) {
        *room = BANK_WINDOW - (address - THIRD_FIRST);
        return loaded_bank(THIRD_BANK) + (address - THIRD_FIRST);
    }
    return NULL;
}

/* The same for a pointer a reader gave: which bank it lies in, and the bytes left in it. Fails outside the effect banks (the reader's
   stand-in for a read outside them). */
static unsigned room_of(const uint8_t *p, const char *what)
{
    const uint8_t *b4 = loaded_bank(EFFECT_BANK), *b7 = loaded_bank(SECOND_BANK);

    if (p >= b4 && p < b4 + BANK_WINDOW)
        return (unsigned)(b4 + BANK_WINDOW - p);
    if (p >= b7 && p < b7 + BANK_WINDOW)
        return (unsigned)(b7 + BANK_WINDOW - p);
    tg_fail("%s lies outside the effect banks (%02X%02X)", what, 0, 0);
    return 0;
}

static unsigned word_at(unsigned address)
{
    unsigned room;
    const uint8_t *p = effect_at(address, &room);

    if (!p || room < 2)
        tg_fail("the word at %04X is outside the effect banks", address);
    return (unsigned)(p[0] | p[1] << 8);
}

/* The number of words of the table at `table` before the lowest address any of its words names at or after it (the data follows the
   table); `limit` words at most. */
static unsigned words_to_data(unsigned table, unsigned limit, unsigned *lowest)
{
    unsigned low = 0xFFFFu, n = 0;

    while (n < limit && table + 2u * n < low) {
        unsigned v = word_at(table + 2u * n);

        if (v >= table && v < low)
            low = v;
        n++;
    }
    *lowest = low;
    return n;
}

/* A packed palette's blocks, as nine-bit colour words, for the entry's pointer word at `entry`. */
/* The blocks a packed palette's pointer word names, in the frame's windows (effect_at: the extraction reader knows only the first
   two). */
static const uint8_t *blocks_at(const uint8_t *entry_pointer_bytes, unsigned *room, const char *what)
{
    unsigned address = (unsigned)(entry_pointer_bytes[0] | entry_pointer_bytes[1] << 8);
    const uint8_t *blocks = effect_at(address, room);

    if (!blocks)
        tg_fail("%s lies outside the frame's windows (%04X)", what, address);
    return blocks;
}

static void print_blocks(const char *name, const uint8_t *entry_pointer_bytes)
{
    unsigned room;
    const uint8_t *blocks = blocks_at(entry_pointer_bytes, &room, name);
    unsigned count = (unsigned)blocks[0] + 1u;

    if (count > BLOCKS_MAX || 1u + 9u * count > room)
        tg_fail("packed blocks of %u blocks run past their bank", count);
    tg_print("static const uint16_t %s[] = {", name);
    for (unsigned b = 0; b < count; b++)
        for (unsigned i = 0; i < 8; i++) {
            const uint8_t *block = blocks + 1 + 9 * b;

            tg_print("%s0x%03X,", (b * 8 + i) % 8 == 0 ? "\n    " : " ", (unsigned)(block[1 + i] | ((block[0] >> (7 - i)) & 1u) << 8));
        }
    tg_print("\n};\n");
}

static unsigned blocks_of(const uint8_t *entry_pointer_bytes)
{
    unsigned room;

    return (unsigned)blocks_at(entry_pointer_bytes, &room, "packed blocks")[0] + 1u;
}

/* Entries of packed palettes (kind 1: from the list's byte 2, four bytes each, to the first with a low byte $FF; kind 3 the same from
   byte 1), printed as `name`'s palettes; returns how many. */
static unsigned print_palettes(const char *name, const uint8_t *list, unsigned room, unsigned first, unsigned limit)
{
    unsigned count = 0;

    while (first + 4u * count < room && list[first + 4u * count] != 0xFFu) {
        if (count == limit)
            tg_fail("the list %s has more than %u entries", name, limit);
        if (first + 4u * count + 4u > room)
            tg_fail("the list %s runs past its bank", name);
        count++;
    }
    if (first + 4u * count >= room)
        tg_fail("the list %s has no end in its bank", name);
    for (unsigned k = 0; k < count; k++) {
        char array[96];

        snprintf(array, sizeof array, "%s_blocks_%u", name, k);
        print_blocks(array, list + first + 4u * k + 2u);
    }
    if (count) {
        tg_print("static const PackedPalette %s_palettes[] = {\n", name);
        for (unsigned k = 0; k < count; k++) {
            const uint8_t *e = list + first + 4u * k;

            tg_print("    { 0x%04X, %u, %s_blocks_%u },\n", (unsigned)(e[0] | e[1] << 8), blocks_of(e + 2), name, k);
        }
        tg_print("};\n");
    }
    return count;
}

static void print_effect_list(const char *name, uint8_t number)
{
    const uint8_t *list = stage_effect_list(number);
    unsigned room = room_of(list, "an effect list"), count;
    char pal[110];

    snprintf(pal, sizeof pal, "%s_palettes", name);
    if (room < 2)
        tg_fail("effect list %02X runs past its bank", number);
    count = print_palettes(name, list, room, 2, PALETTES_MAX);
    tg_print("static const EffectPaletteList %s = { 0x%02X, %s, 0x%02X, %u, %s };\n\n", name, list[0], (list[1] & 0x80u) != 0 ? "true" : "false", list[1] & 0x7Fu, count,
             count ? pal : "NULL");
}

static void print_fade_list(const char *name, uint8_t number)
{
    const uint8_t *list = stage_effect_fade_list(number);
    unsigned room = room_of(list, "a fade list"), count = 0;
    char first[110];

    snprintf(first, sizeof first, "%s_firsts", name);

    if (room < 1)
        tg_fail("fade list %02X runs past its bank", number);
    while (1u + 2u * count < room && list[1u + 2u * count] != 0xFFu) {
        if (count == FADE_MAX)
            tg_fail("fade list %02X has more than %u entries", number, FADE_MAX);
        if (1u + 2u * count + 2u > room)
            tg_fail("fade list %02X runs past its bank", number);
        count++;
    }
    if (1u + 2u * count >= room)
        tg_fail("fade list %02X has no end in its bank", number);
    if (count) {
        tg_print("static const uint16_t %s_firsts[] = {", name);
        for (unsigned k = 0; k < count; k++)
            tg_print("%s0x%04X,", k % 8 == 0 ? "\n    " : " ", (unsigned)(list[1u + 2u * k] | list[2u + 2u * k] << 8));
        tg_print("\n};\n");
    }
    tg_print("static const EffectFadeList %s = { 0x%02X, %u, %s };\n\n", name, list[0], count, count ? first : "NULL");
}

static void print_colour(const char *name, uint8_t number)
{
    const uint8_t *e = stage_effect_colour(number);
    unsigned room = room_of(e, "a colour entry");

    if (room < COLOUR_BYTES)
        tg_fail("colour entry %02X runs past its bank", number);
    tg_print("static const EffectColour %s = { 0x%04X, 0x%04X };\n", name, (unsigned)(e[0] | e[1] << 8), (unsigned)(e[2] | e[3] << 8));
}

/* ---- the numbers a route starts ---- */

typedef struct Reach {
    bool e1[256], e2[256], e4[256];     /* script slot kinds 1, 2, 4: effect list, fade list, colour entry */
    bool vram[256];                     /* list channel kind 2: video-memory list */
    bool copy[NUMBERS];                 /* list channel kind 3: copy list */
} Reach;

static Reach *reach;
static unsigned reach_character;

static void effect1(unsigned n) { reach->e1[n & 0xFFu] = true; }
static void effect2(unsigned n) { reach->e2[n & 0xFFu] = true; }
static void effect4(unsigned n) { reach->e4[n & 0xFFu] = true; }
static void vram(unsigned n) { reach->vram[n & 0xFFu] = true; }
static void copy_list(unsigned n)
{
    if (n >= NUMBERS)
        tg_fail("a copy list %02X is not below %u", n, NUMBERS);
    reach->copy[n] = true;
}

/* The frames of a frame list (pairs of a hold and a frame, a hold of 0 ending it, FRAME_PAIRS at most). */
static void frames_of(const uint8_t *list, bool frames[256])
{
    for (unsigned i = 0; i < FRAME_PAIRS && list[2u * i] != 0; i++)
        frames[list[2u * i + 1u]] = true;
}

/* A list number the stage's frames name: base + frame - 1, in a byte, for each frame of `frames` (the callers' arithmetic is a byte's). */
static void vram_by_frame(const bool frames[256], unsigned base_less_one)
{
    for (unsigned f = 0; f < 256u; f++)
        if (frames[f])
            vram(f + base_less_one);
}

/* The route's section count (see emit_sections: the records of the stage lists, up to the VRAM runs table). */
static unsigned sections_of(const Route *r)
{
    StageTables t = stage_tables((uint8_t)(r->stage | (r->secret ? 0x80u : 0u)));

    if (t.records >= t.vram_runs || (t.vram_runs - t.records) % 2u)
        tg_fail("the stage overlay's record tables are not in order");
    return (t.vram_runs - t.records) / 2u;
}

/* The records of the route's object stream: every record of every section (object/stream.c; the unit's walk of the stream). */
typedef void (*RecordFn)(const StreamRecord *rec);

static void for_each_record(const Route *r, RecordFn fn)
{
    object_tables_overlay(r->overlay);
    for (unsigned s = 0; s < STREAM_SECTIONS_MAX; s++) {
        StreamSection sec = stream_section(s);

        if (sec.pointer == STREAM_END)
            return;
        for (unsigned i = 0; i < STREAM_RECORDS_MAX; i++) {
            StreamRecord rec = stream_record((uint16_t)(sec.pointer + RECORD_BYTES * i));

            if (rec.position == STREAM_END)
                break;
            if (i + 1u == STREAM_RECORDS_MAX)
                tg_fail("a stream section has no end");
            fn(&rec);
        }
    }
    tg_fail("the object stream has no last section within %u", STREAM_SECTIONS_MAX);
}

/* object/stream.c run_record: handler 1 starts a script slot of kind 1 with arg_a, handler 2 a list channel of kind 2, 3 of kind 3. */
static void stream_numbers(const StreamRecord *rec)
{
    if (rec->handler == HANDLER_START_SCRIPT)
        effect1(rec->arg_a);
    else if (rec->handler == HANDLER_START_LIST_KIND2)
        vram(rec->arg_a);
    else if (rec->handler == HANDLER_START_LIST_KIND3)
        copy_list(rec->arg_a);
}

/* The start arguments of the gates ($19) and of stage 9's route doors ($32) the stream spawns. The dispatch takes the kind's low seven
   bits (object/stage1.c dispatch: ((kind - 1) & 0x7F) + 1). */
static bool gate_sides[2];
static bool gate_arg_high[16];          /* the high nibble of a gate's or route door's start argument */
static bool route_door_wanted;

static void stream_doors(const StreamRecord *rec)
{
    unsigned kind = rec->kind & 0x7Fu;

    if (rec->handler != HANDLER_SPAWN_IF_FREE && rec->handler != HANDLER_SPAWN_IF_OTHER)
        return;
    if (kind == 0x19u) {
        gate_sides[rec->start_arg & 1u] = true;
        gate_arg_high[rec->start_arg >> 4] = true;
    } else if (kind == 0x32u && route_door_wanted) {
        gate_arg_high[rec->start_arg >> 4] = true;
    }
}

/* ---- the code every route runs: system/, hud/, player/ and the gate ---- */

static void common_numbers(const Route *r, unsigned ch)
{
    uint8_t stage = (uint8_t)(r->stage | (r->secret ? 0x80u : 0u));
    unsigned sections = sections_of(r);

    /* system/stage_play.c stage_sub_play: SLOW_TIMER_SCRIPT 9 (kind 1); system/stage_tally.c tally_board: BOARD_SCRIPT $16 (kind 1) */
    effect1(9);
    effect1(0x16);
    /* menu/continue_screen.c (mode 7, entered from the death of any stage; the stage overlay's effect step and list channel run its slots,
       as the original's ModeDead left the stage overlay mapped: reference menu/continue_screen.c): MESSAGE_SCRIPT $0D (kind 1, in
       start_richter and start_maria), then MENU_SCRIPT $0E (kind 1) and $0E plus the choice for the choice 0 to 2 (the menu's three rows,
       CONTINUE_CURSOR_ROWS; continue_menu adds the choice to MENU_SCRIPT), the cursor's blink scripts (kind 4: continue_blink_script of
       the steps 0 to CONTINUE_BLINK_STEPS - 1), and MENU_LIST $6C (list channel 0, kind 2) */
    effect1(0x0D);
    for (unsigned choice = 0; choice < 3u; choice++)
        effect1(0x0Eu + choice);
    for (unsigned step = 0; step < CONTINUE_BLINK_STEPS; step++)
        effect4(continue_blink_script(step));
    vram(0x6C);
    /* system/stage_start.c stage_lists_start: the section's list (kind 2) and script (kind 1, for the character), for each section */
    for (unsigned s = 0; s < sections; s++) {
        vram(stage_section_list(stage, s));
        effect1(stage_section_script(stage, s, ch));
    }
    /* system/stage_start.c stage_spawn_rows01: LIST_FOR_PAIR $65; system/stage_substeps.c door_walk_out: DOOR_LIST $66 (kind 2) */
    vram(0x65);
    vram(0x66);
    /* object/loop.c objects_run_with: kind 4, loop_cue_script(overlay, index) for the cue index 0 to CUE_COUNT - 1 */
    object_tables_overlay(r->overlay);
    for (unsigned i = 0; i < CUE_COUNT; i++)
        effect4(loop_cue_script(r->overlay, (uint8_t)i));
    /* hud/stage_tick.c stage_script_by_wave: kind 4, hud_wave_script(x), x = the wave counter's low three bits (8 entries) */
    for (unsigned i = 0; i < 8u; i++)
        effect4(hud_wave_script(i));
    /* hud/stage_sequence.c stage_sequence_step: kind 4 scripts and a kind 2 list for each of the 13 steps (an even count below $1A, halved);
       a list of 0 starts none, one with bit 7 is LIST_BASE $64 plus the sequence flag (0 or 1) */
    for (unsigned step = 0; step < SEQUENCE_STEPS; step++) {
        unsigned list = hud_sequence_list(step);

        effect4(hud_sequence_first_script(step));
        effect4(hud_sequence_second_script(step));
        if (list == 0)
            continue;
        if (list & 0x80u) {
            vram(0x64);
            vram(0x65);
        } else {
            vram(list);
        }
    }
    /* object/stream.c: the route's own records */
    for_each_record(r, stream_numbers);
    /* object/gate.c gate_door_touched and gate_frame (every route's dispatch has kind $19; stage 9's route door, kind $32, starts the
       same list): the gate's frame is its first frame (by side) plus its step 0 to STEPS_OPEN - 1 (3), its list the frame plus the side's
       offset, in a byte; the door's list is its start argument's high nibble, as bits 4 to 6, with bit 7 (a high nibble of 0 or $F starts none) */
    memset(gate_sides, 0, sizeof gate_sides);
    memset(gate_arg_high, 0, sizeof gate_arg_high);
    route_door_wanted = !r->secret && r->stage == 9;
    for_each_record(r, stream_doors);
    for (unsigned side = 0; side < 2u; side++)
        if (gate_sides[side])
            for (unsigned step = 0; step < 4u; step++)
                vram((unsigned)(uint8_t)(gate_first_frame(side) + step) + gate_list_offset(side));
    for (unsigned h = 1; h < 15u; h++)
        if (gate_arg_high[h])
            vram(h | 0x80u);
}

/* ---- the player's and Maria's own code: only the running character's ---- */

static void richter_numbers(void)
{
    /* player/player_start.c: LEAP_LIST $60 (kind 2) with LEAP_SCRIPT 1 and LEAP_SCRIPT_UNLESS_HELD $0B (kind 1) */
    vram(0x60);
    effect1(1);
    effect1(0x0B);
    /* player/player_hurt.c: EFFECT_10_SCRIPT $0A, EFFECT_20_SCRIPT 1, EFFECT_40_SCRIPT $17 */
    effect1(0x0A);
    effect1(1);
    effect1(0x17);
    /* player/player_objects.c COMPANION_END_SCRIPT 8; player_air.c SCRIPT_DEBRIS 8, SCRIPT_HURT_FALL_END $0C, SCRIPT_FLICKER_END 9 */
    effect1(8);
    effect1(0x0C);
    effect1(9);
    /* player/player_state.c: SCRIPT_BLINK_START 0, SCRIPT_BLINK_HIT 1, SCRIPT_HIT 8, SCRIPT_END 9, and the potion's six marks' scripts */
    effect1(0);
    effect1(1);
    for (unsigned i = 0; i < 6u; i++)
        effect1(player_table8(PT_INVINCIBLE_SCRIPTS, i));
    /* player/player_state.c player_animation_sound: kind 2, the table by the frame, a byte (256 entries) */
    for (unsigned f = 0; f < 256u; f++)
        vram(player_table8(PT_ANIMATION_SOUNDS, f));
    /* player/player_items.c: the item in hand is 0 to 8; the crash starts its list and script when not 0 (items 0 to 8); a thrown item's
       first use (items 2 to 5, use_thrown_item) starts its list and script without that test; items 6 and 8 start ITEM_SIX_LIST $54 with
       script 7 and ITEM_EIGHT_LIST $53 with script $15 */
    for (unsigned item = 0; item < 9u; item++) {
        if (player_table8(PT_ITEM_CRASH_LISTS, item) != 0)
            vram(player_table8(PT_ITEM_CRASH_LISTS, item));
        if (player_table8(PT_ITEM_CRASH_SCRIPTS, item) != 0)
            effect1(player_table8(PT_ITEM_CRASH_SCRIPTS, item));
    }
    for (unsigned item = 2; item <= 5u; item++) {
        vram(player_table8(PT_ITEM_USE_LISTS, item));
        effect1(player_table8(PT_ITEM_USE_SCRIPTS, item));
    }
    vram(0x54);
    effect1(7);
    vram(0x53);
    effect1(0x15);
}

static void maria_numbers(void)
{
    /* player/maria_frame.c: SCRIPT_END 9, SCRIPT_HIT 8; maria_ground.c BURST_SCRIPT 8; maria_attack.c CRASH_SCRIPT $1B;
       maria_hurt.c EFFECT_10_SCRIPT $0A, EFFECT_20_SCRIPT 1, EFFECT_40_SCRIPT $1C; maria_death.c SCRIPT_DEATH_LEAP $0B, SCRIPT_HELD 1,
       SCRIPT_DEATH_FALL 8, SCRIPT_DEATH_DOWN 2; maria_state.c SCRIPT_HOLD_START 0, SCRIPT_HELD_HIT 1, SCRIPT_END 9;
       maria_objects_slots.c COMPANION_END_SCRIPT 8 */
    static const uint8_t scripts[] = { 9, 8, 0x1B, 0x0A, 1, 0x1C, 0x0B, 2, 0 };

    for (unsigned i = 0; i < sizeof scripts; i++)
        effect1(scripts[i]);
    /* player/maria_twins.c: the potion's six marks' scripts */
    for (unsigned i = 0; i < 6u; i++)
        effect1(maria_input_table8(MIT_INVINCIBLE_SCRIPTS, i));
    /* player/maria_frame.c maria_animation_sound: kind 2, the table by the frame, a byte. Her frames are below $60: her animation lists'
       frames end at $57, and the table's own bytes end there: the bytes from $60 on are the next table (MT_ANIMATION_HITBOX_INDEX, hitbox
       index by frame: 0 for frame 0, then 1 to 8) and, from $A8, the hitboxes of four bytes, which are not list numbers. */
    for (unsigned f = 0; f < MARIA_FRAMES; f++)
        vram(maria_table8(MT_ANIMATION_SOUNDS, f));
    /* player/maria_input.c: the crash (items 0 to 8) and the throw (items 2 to 8) start their list and script when not 0 */
    for (unsigned item = 0; item < 9u; item++) {
        if (maria_input_table8(MIT_ITEM_CRASH_LISTS, item) != 0)
            vram(maria_input_table8(MIT_ITEM_CRASH_LISTS, item));
        if (maria_input_table8(MIT_ITEM_CRASH_SCRIPTS, item) != 0)
            effect1(maria_input_table8(MIT_ITEM_CRASH_SCRIPTS, item));
    }
    for (unsigned item = 2; item < 9u; item++) {
        if (maria_input_table8(MIT_ITEM_USE_LISTS, item) != 0)
            vram(maria_input_table8(MIT_ITEM_USE_LISTS, item));
        if (maria_input_table8(MIT_ITEM_USE_SCRIPTS, item) != 0)
            effect1(maria_input_table8(MIT_ITEM_USE_SCRIPTS, item));
    }
}

/* ---- the secret stages' pickup (object/secret_pickup.c), in the routes whose dispatch holds it ---- */
static void pickup_numbers(const Route *r)
{
    const SecretPickup *p = secret_pickup_of(r->overlay);

    if (!p)
        return;
    vram(p->list);
    effect1(p->start_script);
    for (unsigned i = 0; i < 6u; i++)           /* FIRST_ROUND */
        effect1(p->first_scripts + i);
    for (unsigned i = 0; i < 8u; i++)           /* SECOND_ROUND */
        effect1(p->second_scripts + i);
}

/* ---- each route's own start sites ---- */

static bool frame_set[256];

static void frame_clear(void) { memset(frame_set, 0, sizeof frame_set); }

static void route_numbers(unsigned n, const Route *r)
{
    unsigned sections = sections_of(r);

    object_tables_overlay(r->overlay);
    switch (n) {
    case R_1:
        /* object/stage1_sequence.c: state_0 kind 2 $84, kind 1 $8E; state_5 kind 2 $81; state_9 kind 2 (fade) $80 */
        vram(0x84); effect1(0x8E); vram(0x81); effect2(0x80);
        /* object/stage1_end.c kind $2B: kind 1 $82, fades $81, $82, $83; kind $2D: kind 1 $8F + (wave & 1) */
        effect1(0x82); effect2(0x81); effect2(0x82); effect2(0x83); effect1(0x8F); effect1(0x90);
        /* object/stage1_boss.c: random scripts (pick & 3), the marks' scripts (8), kind 1 $84 and $86; list $83 */
        for (unsigned i = 0; i < 4u; i++)
            effect1(boss_random_script(i));
        for (unsigned i = 0; i < 8u; i++)
            effect1(boss_mark_script(i));
        effect1(0x84); effect1(0x86); vram(0x83);
        /* object/stage1_kinds.c object_kind_25 $82; stage1_boss_death.c $83, $85, $86 */
        vram(0x82); vram(0x83); vram(0x85); vram(0x86);
        break;
    case R_2:
        /* object/stage2_b_water.c kind $34: kind 4, flicker_script(wave & 15) | $80 and the one after (+1) */
        for (unsigned i = 0; i < 16u; i++) {
            effect4(flicker_script(i) | 0x80u);
            effect4((flicker_script(i) | 0x80u) + 1u);
        }
        /* object/stage2_b_kinds.c kind $2A: kind 1, door_script(row), row = 2 * (section + 1) + character, for each section */
        for (unsigned s = 0; s < sections; s++)
            for (unsigned c = 0; c < 2u; c++)
                if (c == reach_character)
                    effect1(door_script((uint8_t)(((s + 1u) << 1) + c)));
        break;
    case R_4:
        /* object/stage4_a.c kind $44: kind 4, $80 + (phase & 1); object/stage4_s4.c kind $3D: kind 1 $82, kind $32: the torch scripts */
        effect4(0x80); effect4(0x81); effect1(0x82);
        effect1(stage4_torch_script(0)); effect1(stage4_torch_script(1));
        break;
    case R_5:
        /* object/stage5_d.c: list $84; object/stage5_a.c: kind 1 SCRIPT_VANISH $88 and SCRIPT_BANNER $86, copy list 0 (kind 3) */
        vram(0x84); effect1(0x88); effect1(0x86); copy_list(0);
        break;
    case R_6:
        /* object/stage6_b_kinds.c kind $46: MARK_LIST $87 (kind 2) */
        vram(0x87);
        break;
    case R_7:
        /* object/stage7_walls.c kind $2F: SECRET_LIST $85 */
        vram(0x85);
        break;
    case R_8:
        break;
    case R_9:
        /* object/stage9_message.c kind $4A: MESSAGE_SCRIPT $8D (kind 1) */
        effect1(0x8D);
        break;
    case R_10:
        /* object/stage10_g3.c: DOOR_LIST_ID $86, DOOR_SECOND_LIST_ID $87, DOOR_SCRIPT_ID $8A; stage10_g4.c SPILL_SCRIPT $81;
           stage10_kinds.c: WAKE_LIST $83, WAKE_SCRIPT $87, FINAL_LIST $88, FINAL_SCRIPT $82 */
        vram(0x86); vram(0x87); effect1(0x8A); effect1(0x81); vram(0x83); effect1(0x87); vram(0x88); effect1(0x82);
        break;
    case R_11:
        /* object/stage11_misc.c kind $3B: kind 3, ((scroll X low >> 1) & 7); stage11_more_boss.c BOSS_DROP_LIST $83 (kind 2) */
        for (unsigned i = 0; i < 8u; i++)
            copy_list(i);
        vram(0x83);
        break;
    case R_12:
        /* object/stage12_lead.c dead_scripts: $8B + n, n < 4; stage12_more.c: $86, $8A, $87, $88, $86, rush_next list $A9 (kind 2),
           stage12_rush_script(boss), boss 0 to 4; stage12_walker.c: lists $83 and $84, scripts $8F; object/stage12s_kinds.c kind $21
           (reached from this dispatch): kind 1 $89 and a kind 3 list (scroll X low >> 1) & 7 */
        for (unsigned i = 0; i < 4u; i++)
            effect1(0x8B + i);
        effect1(0x86); effect1(0x8A); effect1(0x87); effect1(0x88); vram(0xA9);
        for (unsigned b = 0; b < 5u; b++)
            if (stage12_rush_script(b) != 0)
                effect1(stage12_rush_script(b));
        vram(0x83); vram(0x84); effect1(0x8F);
        effect1(0x89);
        for (unsigned i = 0; i < 8u; i++)
            copy_list(i);
        break;
    case R_14:
        /* object/stage14_spawn.c kind $2B: SPAWNER_LIST $8D; stage14_blocks.c: SINK_LIST_BASE $85 + ((start_arg >> 2) & 3);
           stage14_stage.c kind $29: kind 3, $03 + ((scroll X low >> 3) & $0F) */
        vram(0x8D);
        for (unsigned i = 0; i < 4u; i++)
            vram(0x85 + i);
        for (unsigned i = 0; i < 16u; i++)
            copy_list(3 + i);
        break;
    case R_16:
        /* object/stage16_shade.c DONE_SCRIPT $85; stage16_boss.c: scripts $82, $83, $86, $84, $85, $87, $86, $88, lists $81, $82, $8F;
           stage16_kinds.c: GLOW_LIST_START $87, HOPPER_LIST_START $8E */
        effect1(0x85); effect1(0x82); effect1(0x83); effect1(0x86); effect1(0x84); effect1(0x87); effect1(0x88);
        vram(0x81); vram(0x82); vram(0x8F); vram(0x87); vram(0x8E);
        /* stage16_kinds.c glow_second: stage16_glow_list_number(frame - $73) for each frame of its list; stage16_kind_2c (the dart):
           (frame - $6B) / 4 + $88 for each frame of its list */
        frame_clear();
        frames_of(stage16_list(S16_LIST_GLOW_SECOND), frame_set);
        for (unsigned f = 0; f < 256u; f++)
            if (frame_set[f])
                vram(stage16_glow_list_number((unsigned)(uint8_t)(f - 0x73u)));
        frame_clear();
        frames_of(stage16_list(S16_LIST_DART), frame_set);
        for (unsigned f = 0; f < 256u; f++)
            if (frame_set[f])
                vram((unsigned)(uint8_t)((uint8_t)(f - 0x6Bu) / 4u) + 0x88u);
        /* stage16_boss.c stage16_kind_24: stage16_boss_channel(frame - FRAME_CUE_FIRST) for the frames from FRAME_CUE_FIRST of its
           lists and of the frames its code sets */
        frame_clear();
        for (unsigned l = 0; l < S16B_LISTS; l++)
            frames_of(stage16_boss_list((Stage16BossList)l), frame_set);
        {
            static const uint8_t direct[] = { 0, 1, 0x11, 0x59 };           /* stage16_boss.c: o->frame = ... */

            for (unsigned i = 0; i < sizeof direct; i++)
                frame_set[direct[i]] = true;
        }
        for (unsigned f = 0x52; f < 256u; f++)
            if (frame_set[f])
                vram(stage16_boss_channel((unsigned)(uint8_t)(f - 0x52u)));
        break;
    case S_2:
        /* object/stage2s_boss.c: list $81 + stage2s_boss_frame_list(frame - 1) when not 0, for each frame of its lists and set directly */
        frame_clear();
        for (unsigned l = 0; l < BOSS_LISTS; l++)
            frames_of(stage2s_boss_list((Stage2sBossList)l), frame_set);
        frame_set[5] = true;
        for (unsigned f = 1; f < 256u; f++)
            if (frame_set[f] && stage2s_boss_frame_list((uint8_t)(f - 1u)) != 0)
                vram(stage2s_boss_frame_list((uint8_t)(f - 1u)) + 0x81u);
        break;
    case S_3:
        /* object/stage3s_kinds.c kind $21: kind 1 $91; list $AE + (scroll Y low & $0F) */
        effect1(0x91);
        for (unsigned i = 0; i < 16u; i++)
            vram(0xAE + i);
        break;
    case S_4:
        /* object/stage4s_kinds.c: list $83, script $92; stage4s_boss.c: list frame - 1 + $85 for each frame of its lists and set directly */
        vram(0x83); effect1(0x92);
        frame_clear();
        for (unsigned l = 0; l < 11u; l++)
            frames_of(stage4s_boss_list(l), frame_set);
        {
            static const uint8_t direct[] = { 0, 0x20, 0x1F, 0x0A, 0x0C, 0x21, 8, 0x0B, 7 };

            for (unsigned i = 0; i < sizeof direct; i++)
                frame_set[direct[i]] = true;
        }
        vram_by_frame(frame_set, 0x84);
        break;
    case S_5:
        /* object/stage5s_boss.c spit_scripts: kind 4, $80 + i, i < $16 */
        for (unsigned i = 0; i < 0x16u; i++)
            effect4(0x80 + i);
        break;
    case S_6:
        /* object/stage6s_kinds.c kind $23: kind 3 list 0; stage6s_boss.c: wake script for each wake step up to the frame $FF's,
           collapse scripts 0 to 2, list frame - 1 + $83 for each frame of its lists and set directly (wake frames too) */
        copy_list(0);
        frame_clear();
        for (unsigned step = 0; step < 64u && stage6s_boss_wake_frame(step) != 0xFF; step++) {
            effect1(stage6s_boss_wake_script(step));
            frame_set[stage6s_boss_wake_frame(step)] = true;
        }
        for (unsigned i = 0; i < 3u; i++)
            effect1(stage6s_boss_collapse_script(i));
        for (unsigned l = 0; l < S6B_LISTS; l++)
            frames_of(stage6s_boss_list((Stage6sBossList)l), frame_set);
        {
            static const uint8_t direct[] = { 0x2D, 2, 0x19 };

            for (unsigned i = 0; i < sizeof direct; i++)
                frame_set[direct[i]] = true;
        }
        vram_by_frame(frame_set, 0x82);
        break;
    case S_7:
        /* object/stage7s_boss.c: list $81 + stage7s_boss_frame_list(frame) when not 0, frames of its lists and set directly (1, 0) */
        frame_clear();
        for (unsigned l = 0; l < S7B_LISTS; l++)
            frames_of(stage7s_boss_list((Stage7sBossList)l), frame_set);
        frame_set[1] = true;
        frame_set[0] = true;
        for (unsigned f = 0; f < 256u; f++)
            if (frame_set[f] && stage7s_boss_frame_list((uint8_t)f) != 0)
                vram(stage7s_boss_frame_list((uint8_t)f) + 0x81u);
        break;
    case S_8:
        /* object/stage8s_boss.c: lists $82, $83, $84 */
        vram(0x82); vram(0x83); vram(0x84);
        break;
    case S_9:
        break;
    case S_10:
        /* object/stage10s_boss.c: scripts $83 + n (n < $16), $98 + n (n < 8), $B0, $AF, $82; list $81 + cue, cue = stage10s_boss_cue(
           frame - 1) when not 0 for the frames of its lists and set directly; stage10s_kinds.c kind $2C: list $9C */
        for (unsigned i = 0; i < 0x16u; i++)
            effect1(0x83 + i);
        for (unsigned i = 0; i < 8u; i++)
            effect1(0x98 + i);
        effect1(0xB0); effect1(0xAF); effect1(0x82);
        vram(0x9C);
        frame_clear();
        for (unsigned l = 0; l < S10B_LISTS; l++)
            frames_of(stage10s_boss_list((Stage10sBossList)l), frame_set);
        {
            static const uint8_t direct[] = { 0x1D, 0x98, 0x9C };

            for (unsigned i = 0; i < sizeof direct; i++)
                frame_set[direct[i]] = true;
        }
        for (unsigned f = 1; f < 256u; f++)
            if (frame_set[f] && stage10s_boss_cue((uint8_t)(f - 1u)) != 0)
                vram(stage10s_boss_cue((uint8_t)(f - 1u)) + 0x81u);
        break;
    case S_12:
        /* object/stage12s_boss.c: kind 1 $90; list frame - 1 + $86 for each frame (not 0) of its lists; stage12s_kinds.c kind $21:
           kind 1 $89, kind 3 list (scroll X low >> 1) & 7 */
        effect1(0x90); effect1(0x89);
        for (unsigned i = 0; i < 8u; i++)
            copy_list(i);
        frame_clear();
        for (unsigned l = 0; l < S12B_LISTS; l++)
            frames_of(stage12s_boss_list((Stage12sBossList)l), frame_set);
        frame_set[0] = false;
        vram_by_frame(frame_set, 0x85);
        break;
    case S_14:
        /* object/stage14s_boss.c: scripts $82, the cries' scripts (5), $96, $97 */
        effect1(0x82); effect1(0x96); effect1(0x97);
        for (unsigned i = 0; i < 5u; i++)
            effect1(stage14s_boss_cry_script(i));
        break;
    default:
        break;
    }
}

/* ---- the lengths of the tables, to check the numbers against ---- */
typedef struct Extents {
    unsigned list_low, list_high, fade_high, vram_high;
} Extents;

static Extents extents_of(const Layout *l, unsigned character)
{
    Extents e;
    unsigned list_p = word_at(POINTER_LIST), fade_p = word_at(POINTER_FADE), shade_p = word_at(POINTER_SHADE);
    unsigned colour_p = word_at(POINTER_COLOUR), next = fade_p < shade_p ? fade_p : shade_p, lowest;

    if (colour_p < next)
        next = colour_p;
    /* a fade list below $80 would be read from the colour table: none is started (see the header) */
    if (fade_p != colour_p || shade_p != colour_p)
        tg_fail("character %u: the fade or shade pointer is not the colour table's", character);
    if (next <= list_p || (next - list_p) % 2u)
        tg_fail("character %u: the list table ends at %04X, before it starts at %04X", character, next, list_p);
    e.list_low = (next - list_p) / 2u;
    if (l->fade_negative < LIST_NEGATIVE || (l->fade_negative - LIST_NEGATIVE) % 2u)
        tg_fail("the stage's tables are not in order");
    e.list_high = (l->fade_negative - LIST_NEGATIVE) / 2u;
    e.fade_high = words_to_data(l->fade_negative, (l->colour_negative - l->fade_negative) / 2u, &lowest);
    e.vram_high = words_to_data(l->vram_second, NUMBERS, &lowest);
    return e;
}

/* ---- copy lists ---- */

static void print_copy_list(const char *name, uint8_t number)
{
    unsigned place = stage_copy_list_start(number), n = 0;
    CopyStep steps[COPY_STEPS_MAX];
    unsigned places[COPY_STEPS_MAX];

    for (;;) {
        unsigned room;
        CopyStep s;

        if (n == COPY_STEPS_MAX)
            tg_fail("copy list %02X has no end within %u steps", number, COPY_STEPS_MAX);
        if (!effect_at(place, &room) || room < 6)
            tg_fail("copy list %02X reads outside the effect banks at %04X", number, place);
        s = stage_copy_step((uint16_t)place, SCREEN_MAP_COLUMNS);   /* the kind 3 lists run under the 64 x 64 map */
        tg_check_copy_step(&s, "stage copy list");
        places[n] = place;
        steps[n++] = s;
        if (s.kind == COPY_STEP_END || s.kind == COPY_STEP_RESTART)
            break;
        place = s.next;
    }
    tg_print("static const SystemCopyStep %s_steps[] = {\n", name);
    for (unsigned i = 0; i < n; i++) {
        const CopyStep *s = &steps[i];

        tg_print("    { %d, %u, %d, %d, { %u, %u }, { %u, %u }, { %u, %u }, { %u, %u }, %u },\n", (int)s->kind, s->hold, s->from_tiles, s->to_tiles,
                 s->tile_from.tile, s->tile_from.word, s->tile_to.tile, s->tile_to.word, s->from_tiles ? 0u : s->map_from.column,
                 s->from_tiles ? 0u : s->map_from.row, s->to_tiles ? 0u : s->map_to.column, s->to_tiles ? 0u : s->map_to.row, s->count);
    }
    tg_print("};\n");
    /* each step's address in the original, for the development aids (dev_keyframe.c), which take a channel's place (the address) to the step */
    tg_print("#ifdef RONDO_DEV\nstatic const uint16_t %s_addresses[] = {", name);
    for (unsigned i = 0; i < n; i++)
        tg_print("%s0x%04X,", i % 8 == 0 ? "\n    " : " ", places[i]);
    tg_print("\n};\n#endif\n");
}

/* ---- one route's lists for character `ch` (the stage loaded for it) ---- */
typedef struct Taken {
    Extents e;
    Reach r;
} Taken;

/* `given`: the numbers, already taken (the boss rush's); NULL: the route's own, taken here. */
static void emit_effects(unsigned n, unsigned ch, const Route *r, Taken *taken, const Reach *given)
{
    const Layout *l = r->secret ? &layout_secret[r->stage] : &layout_normal[r->stage];
    Extents e = extents_of(l, ch);
    unsigned copy_words = 0, copy_lowest;
    char name[96];

    taken->e = e;
    if (given) {
        taken->r = *given;
    } else {
        memset(&taken->r, 0, sizeof taken->r);
        reach = &taken->r;
        reach_character = ch;
        common_numbers(r, ch);
        if (ch == 0)
            richter_numbers();
        else
            maria_numbers();
        pickup_numbers(r);
        route_numbers(n, r);
        reach = NULL;
    }

    for (unsigned k = 0; k < 256u; k++) {
        if (taken->r.e1[k]) {
            if (k < 0x80u ? k >= e.list_low : k - 0x80u >= e.list_high)
                tg_fail("route %u starts effect list %02X, past its table's %u and %u lists", n, k, e.list_low, e.list_high);
            snprintf(name, sizeof name, "fx_c%u_r%u_list_%02X", ch, n, k);
            print_effect_list(name, (uint8_t)k);
        }
        if (taken->r.e2[k]) {
            if (k < 0x80u || k - 0x80u >= e.fade_high)
                tg_fail("route %u starts fade list %02X, past its table's %u lists", n, k, e.fade_high);
            snprintf(name, sizeof name, "fx_c%u_r%u_fade_%02X", ch, n, k);
            print_fade_list(name, (uint8_t)k);
        }
        if (taken->r.e4[k]) {
            snprintf(name, sizeof name, "fx_c%u_r%u_colour_%02X", ch, n, k);
            print_colour(name, (uint8_t)k);
        }
        if (taken->r.vram[k]) {
            if (k >= 0x80u && k - 0x80u >= e.vram_high)
                tg_fail("route %u starts video-memory list %02X, past its table's %u lists", n, k, e.vram_high);
        }
    }
    if (l->copy_lists < l->vram_second)
        copy_words = words_to_data(l->copy_lists, (l->vram_second - l->copy_lists) / 2u, &copy_lowest);
    for (unsigned k = 0; k < NUMBERS; k++) {
        if (!taken->r.copy[k])
            continue;
        if (k >= copy_words)
            tg_fail("route %u%s starts copy list %02X, past the table's %u lists", r->stage, r->secret ? "s" : "", k, copy_words);
        snprintf(name, sizeof name, "fx_c%u_r%u_copy_%02X", ch, n, k);
        print_copy_list(name, (uint8_t)k);
    }
}

/* ---- the context of the lists ---- */

static uint8_t snap[DATA_BANKS][BANK_BYTES];

/* StageLoad's loads with the common scene loaded first (tablegen.c tg_load_stage's body, the scene between its fill and the three
   scenes). */
static void load_context(const Route *r, unsigned ch)
{
    uint8_t base = stage_scene_base(r->stage, r->secret);

    loaded_fill(the_fill);
    tg_load_scene(COMMON_SCENE);
    tg_load_scene(ch);
    tg_load_scene((unsigned)(base + ch));
    tg_load_scene((unsigned)(base + 2u));
    stage_effect_select((uint8_t)(r->stage | (r->secret ? 0x80u : 0u)));
}

/* The boss rush's context: stage $0C's StageLoad, then scene $5E; the tables are the secret stage 12's. */
static void load_boss_context(unsigned ch)
{
    load_context(&routes[R_12], ch);
    tg_load_scene(BOSS_SCENE);
    stage_effect_select((uint8_t)(boss_route.stage | 0x80u));
}

/* The boss rush's domain: the secret stage 12's numbers (`own`), and the effect slots' numbers of stage $0C (`before`). */
static Reach boss_reach(const Reach *before, const Reach *own)
{
    Reach x = *own;

    for (unsigned k = 0; k < 256u; k++) {
        x.e1[k] = x.e1[k] || before->e1[k];
        x.e2[k] = x.e2[k] || before->e2[k];
        x.e4[k] = x.e4[k] || before->e4[k];
    }
    return x;
}

static void take_snapshot(void)
{
    for (unsigned b = 0; b < DATA_BANKS; b++)
        memcpy(snap[b], loaded_bank((uint8_t)b), BANK_BYTES);
}

static void restore_snapshot(void)
{
    for (unsigned b = 0; b < DATA_BANKS; b++)
        loaded_bank_put((uint8_t)b, 0, snap[b], BANK_BYTES);
}

/* The video-memory lists that draw the stage's own terrain (the others are pictures of the screens a list channel shows, such as the
   continue screen's list $6C, which is drawn over the whole map by the menu and is no part of a stage's terrain): stage 14's four
   lists of its sinking block's picture, started by object/stage14_blocks.c from list $85 on (SINK_LIST_BASE). */
static bool terrain_list(const Route *r, unsigned list)
{
    return r->stage == 14 && !r->secret && list >= 0x85u && list <= 0x88u;
}

/* The video-memory lists of the route, decoded in the context above: the one the game runs them in (see the context note). */
static void emit_vram(unsigned n, unsigned ch, const Route *r, const Reach *x)
{
    char name[96];

    restore_snapshot();
    for (unsigned k = 0; k < 256u; k++) {
        if (!x->vram[k])
            continue;
        snprintf(name, sizeof name, "fx_c%u_r%u_vram_%02X", ch, n, k);
        if (terrain_list(r, k))
            tg_vram_terrain(r->stage, r->secret);
        tg_vram_list(name, stage_vram_list((uint8_t)k).entries);
        tg_vram_terrain_end();
        tg_print("static const VramPieceList %s = { &%s_busy, &%s_idle };\n", name, name, name);
    }
    (void)r;
}

/* ---- the stage overlay's section records (bank 3) ---- */

static const uint8_t *stage_at(unsigned address, unsigned *room)
{
    if (address < WINDOW_FIRST || address - WINDOW_FIRST >= BANK_WINDOW)
        return NULL;
    *room = BANK_WINDOW - (address - WINDOW_FIRST);
    return loaded_bank(STAGE_BANK) + (address - WINDOW_FIRST);
}

static unsigned stage_word(unsigned address)
{
    unsigned room;
    const uint8_t *p = stage_at(address, &room);

    if (!p || room < 2)
        tg_fail("the stage overlay's word at %04X is outside its window", address);
    return (unsigned)(p[0] | p[1] << 8);
}

/* The words of the stage overlay's table at `table` before the lowest address at or after it that any word names; `limit` at most. */
static unsigned stage_words_to_data(unsigned table, unsigned limit)
{
    unsigned low = 0xFFFFu, n = 0;

    while (n < limit && table + 2u * n < low) {
        unsigned v = stage_word(table + 2u * n);

        if (v >= table && v < low)
            low = v;
        n++;
    }
    return n;
}

typedef struct Sections {
    unsigned count, entries;
} Sections;

/* The record `index` of the table at `table`: its place in the window, or NULL when the word names none. */
static const uint8_t *record_of(unsigned table, unsigned index, unsigned *room)
{
    return stage_at(stage_word(table + 2u * index), room);
}

/* Section `section`'s record of the stage lists (ExpandStageLists, system_tables.c stage_lists_expand): the eight header bytes, then the
   runs of one value, as the stores that land inside the 0x300-byte buffer (a store the original's `destination + i < sizeof` drops is
   dropped here; the arithmetic is unsigned and wraps as the original's does). Prints the runs array and returns how many runs. */
static unsigned lists_record(Buf *b, unsigned n, unsigned section, const uint8_t *p, unsigned room, uint8_t *buffer)
{
    unsigned destination = 0, step = HEADER_BYTES, steps = 0, runs = 0, used = 0;
    uint8_t block_pages[HEADER_BYTES];      /* the page table (the first eight bytes of page 0) as the runs leave it */

    if (room < HEADER_BYTES)
        tg_fail("a record of the stage lists runs past the overlay");
    used = HEADER_BYTES;
    memcpy(block_pages, p, HEADER_BYTES);
    if (buffer) {                           /* the attribute buffer as ExpandStageLists leaves it: cleared, the header, then the runs */
        memset(buffer, 0, BUFFER_BYTES);
        memcpy(buffer, p, HEADER_BYTES);
    }
    bprint(b, "static const StageListRun sec_r%u_lists_%u_runs[] = {\n", n, section);
    for (;;) {
        const uint8_t *q;

        if (++steps > RECORD_STEPS_MAX)
            tg_fail("a record of the stage lists has no end");
        if (used >= room)
            tg_fail("a record of the stage lists runs past the overlay");
        q = p + used;
        if (q[0] == 0) {
            if (used + 3u > room)
                tg_fail("a record of the stage lists runs past the overlay");
            destination = (unsigned)(q[1] | q[2] << 8) - BUFFER_ADDRESS;
            step = 3;
        } else if (q[0] == 0xFFu) {
            break;
        } else {
            unsigned first = 0, count = 0;

            if (used + 2u > room)
                tg_fail("a record of the stage lists runs past the overlay");
            for (unsigned i = 0; i < q[0]; i++) {
                unsigned index = destination + i;

                if (index < BUFFER_BYTES) {
                    if (buffer)
                        buffer[index] = q[1];
                    if (index < HEADER_BYTES)
                        block_pages[index] = q[1];
                    if (count == 0)
                        first = index;
                    else if (index != first + count)
                        tg_fail("a run of the stage lists stores in two pieces");
                    count++;
                }
            }
            /* a run is printed a page of attributes at a time: page, first index in it, count, value */
            for (unsigned done = 0; done < count;) {
                unsigned index = first + done, room_in_page = ATTRIBUTE_PAGE_BYTES - index % ATTRIBUTE_PAGE_BYTES;
                unsigned n_here = count - done < room_in_page ? count - done : room_in_page;

                bprint(b, "    { %u, %u, %u, 0x%02X },\n", index / ATTRIBUTE_PAGE_BYTES, index % ATTRIBUTE_PAGE_BYTES, n_here, q[1]);
                runs++;
                done += n_here;
            }
            destination += q[0];
            step = 2;
        }
        used += step;
    }
    /* the terrain reader takes a block's page from the table: a page of $80 or more means none, else it must be one of the buffer's pages */
    for (unsigned i = 0; i < HEADER_BYTES; i++)
        if (!(block_pages[i] & 0x80u) && block_pages[i] >= BUFFER_BYTES / ATTRIBUTE_PAGE_BYTES)
            tg_fail("stage lists record %u section %u: block %u names the attribute page %u, past the buffer's %u", n, section, i,
                    block_pages[i], BUFFER_BYTES / ATTRIBUTE_PAGE_BYTES);
    if (runs == 0)
        bprint(b, "    { 0, 0, 0, 0 },\n");
    bprint(b, "};\n");
    return runs;
}

/* Section `section`'s record of VRAM runs (stage_start.c stage_vram_runs_expand): the stores in order. */
static unsigned vram_record(Buf *b, unsigned n, unsigned section, const uint8_t *p, unsigned room, TgStores *out)
{
    unsigned y = 0, stores = 0, steps = 0;

    bprint(b, "static const StageVramStore sec_r%u_vram_%u_stores[] = {\n", n, section);
    for (;;) {
        unsigned x;
        bool last;

        if (y >= room)
            tg_fail("a record of VRAM runs runs past the overlay");
        x = p[y++];
        do {
            uint8_t value;

            if (++steps > RECORD_STEPS_MAX)
                tg_fail("a record of VRAM runs has no end");
            if (y >= room)
                tg_fail("a record of VRAM runs runs past the overlay");
            value = p[y++];
            if (value == 0xFFu) {
                if (out)
                    out->count = stores;
                if (stores == 0)
                    bprint(b, "    { 0, 0, 0 },\n");
                bprint(b, "};\n");
                return stores;
            }
            bprint(b, "    { %u, %u, 0x%02X },\n", (x & 0xFFu) >> 4, x & 0x0Fu, value & 0x7Fu);
            if (out) {
                if (stores >= TG_STORES_MAX)
                    tg_fail("a record of VRAM runs has more than %u stores", TG_STORES_MAX);
                out->row[stores] = (uint8_t)((x & 0xFFu) >> 4);
                out->column[stores] = (uint8_t)(x & 0x0Fu);
                out->value[stores] = (uint8_t)(value & 0x7Fu);
            }
            stores++;
            x++;
            last = (value & 0x80u) != 0;
        } while (!last);
    }
}

/* The section numbers the stages' code names. */
static const struct { unsigned stage; unsigned section; bool started; } section_constants[] = {
    { 6, 3, true },      /* object/stage6_b_kinds.c SECTION_BUILT (the section it leaves the stage on) */
    { 6, 2, true },      /* SECTION_PLAYED */
    { 8, 2, true },      /* object/stage8_section.c SECTION_BUILT, and stage8_section_by_side's */
    { 9, 4, false },     /* object/stage9_bell.c BELL_SECTION: only its lists are expanded */
    { 9, 2, true },      /* object/stage9_kinds.c DOOR_SECTION */
    { 9, 3, true },      /* ROUTE_DOOR_CATCH_SECTION */
    { 11, 3, true },     /* object/stage11_misc.c DOOR_SECTION */
    { 4, 3, false },     /* object/stage4_a.c: section 3's lists expanded, then section 2 */
    { 4, 2, true },
};

/* The entry numbers the stage's code gives (g.section_entry written as a constant): each is an entry record's index. The entry
   numbers that come from data are the order table's, the entry words, and the object stream (checked against the entries), and the
   door routes' (stage_substeps.c: the route byte's high bits; the stage's gate and door tables, which are by entrance). */
static const struct { unsigned stage; bool secret; unsigned entry; } entry_constants[] = {
    { 6, false, 5 },     /* object/stage6_b_platform.c NEXT_ENTRY */
    { 7, false, 0x0B },  /* object/stage7_blocks.c CARRY_ENTRY */
    { 7, false, 0x0E },  /* object/stage7_walls.c ENTRY_AFTER_FADE */
    { 9, false, 9 },     /* object/stage9_kinds.c DOOR_ENTRY_AFTER */
    { 4, false, 9 },     /* object/stage4_a.c: entry_after_screen 9 */
    { 14, false, 8 },    /* object/stage14_stage.c EXIT_ENTRY_AFTER */
};

/* The section records of route `n` (stage byte `stage`), printed into `b`. */
typedef struct Counts {
    unsigned lists, vram, entries, sections;
} Counts;

/* The stage's counts of lists, VRAM runs, entries and sections (the first three of the overlay's tables, as the notes in the body say). */
static Counts count_stage(unsigned n, const Route *r)
{
    uint8_t stage = (uint8_t)(r->stage | (r->secret ? 0x80u : 0u));
    StageTables t = stage_tables(stage);
    unsigned lists, vram, entries, sections;

    if (t.lists >= t.scripts || t.scripts >= t.order || t.order >= t.records || t.records >= t.vram_runs || t.vram_runs >= t.entries)
        tg_fail("the stage overlay's tables of route %u are not in order", n);
    /* The tables' lengths: the stage's tables are padded (stage 1's list table has 8 bytes for 3 sections, its script table 2), so the
       sections are counted by the VRAM runs: one record a section, the words running to the lowest record address. */
    if ((t.vram_runs - t.records) % 2u)
        tg_fail("route %u: the stage lists' record table is not whole words", n);
    lists = (t.vram_runs - t.records) / 2u;
    vram = stage_words_to_data(t.vram_runs, (t.entries - t.vram_runs) / 2u);
    entries = stage_words_to_data(t.entries, 255u);
    /* The sections the stage has: the shortest of its three tables by section (the list table a byte, the script table two, the order
       table a byte, each running to the next table). The tables are padded or carry spare entries in some stages (stage 1's list
       and order tables have eight bytes and its script table two; stage 4's script table has twelve for four sections), so no one
       of them alone is the count. */
    if ((t.order - t.scripts) % 2u)
        tg_fail("route %u: the script table is not whole sections", n);
    sections = t.scripts - t.lists;
    if ((t.order - t.scripts) / 2u < sections)
        sections = (t.order - t.scripts) / 2u;
    if (t.records - t.order < sections)
        sections = t.records - t.order;
    /* The entries: the words of the table, and every entry a section's order byte names (a stage's last entry word may be the zero
       word of a section with no record: stage 12's third section names entry 2, whose word is 0, "no record") and every entry the
       stage's code names. A record's word that is zero or outside the overlay is "no record", as the original's reader gave. */
    for (unsigned s = 0; s < sections; s++) {
        if (stage_section_list(stage, s) == 0)
            tg_fail("route %u: section %u has no list", n, s);
        if (stage_section_order(stage, s) + 1u > entries)
            entries = stage_section_order(stage, s) + 1u;
    }
    for (unsigned i = 0; i < sizeof entry_constants / sizeof entry_constants[0]; i++)
        if (entry_constants[i].stage == r->stage && entry_constants[i].secret == r->secret) {
            if (entry_constants[i].entry + 1u > entries)
                entries = entry_constants[i].entry + 1u;
            if (entry_constants[i].entry >= 255u)
                tg_fail("an entry number past the table");
        }
    return (Counts){ lists, vram, entries, sections };
}


/* The route's section records as the terrain generator reads them (tablegen.h TgSystemRoute): the attribute buffer each record of the
   stage lists leaves, and each section's VRAM run stores. The valid records are the sections and the records the stage's code names
   (section_constants). The caller loads nothing: this loads the stage's context itself. */
void tg_system_route(unsigned stage, bool secret, unsigned character, uint8_t fill, TgSystemRoute *out)
{
    unsigned n = 0;

    while (n < ROUTES && !(routes[n].stage == stage && routes[n].secret == secret))
        n++;
    if (n == ROUTES)
        tg_fail("tg_system_route: no route for stage %u%s", stage, secret ? " (secret)" : "");
    {
        const Route *r = &routes[n];
        uint8_t stage_byte = (uint8_t)(r->stage | (r->secret ? 0x80u : 0u));
        StageTables t;
        Counts c;
        Buf scratch = { 0 };

        the_fill = fill;
        load_context(r, character);
        t = stage_tables(stage_byte);
        c = count_stage(n, r);
        memset(out, 0, sizeof *out);
        if (c.lists > TG_RECORDS_MAX)
            tg_fail("route %u has %u records of the stage lists, the terrain generator holds %u", n, c.lists, (unsigned)TG_RECORDS_MAX);
        out->sections = c.sections;
        out->lists = c.lists;
        for (unsigned s = 0; s < c.lists; s++) {
            unsigned room;
            const uint8_t *p = record_of(t.records, s, &room);

            out->valid[s] = s < c.sections;
            if (p) {
                out->present[s] = true;
                (void)lists_record(&scratch, n, s, p, room, out->buffer[s]);
            }
            if (s < c.vram) {
                p = record_of(t.vram_runs, s, &room);
                if (p) {
                    out->has_stores[s] = true;
                    (void)vram_record(&scratch, n, s, p, room, &out->stores[s]);
                }
            }
        }
        for (unsigned i = 0; i < sizeof section_constants / sizeof section_constants[0]; i++)
            if (section_constants[i].stage == r->stage && !r->secret)
                out->valid[section_constants[i].section] = true;
        for (unsigned s = 0; s < c.lists; s++)
            if (out->valid[s] && !out->present[s])
                tg_fail("route %u: record %u of the stage lists is one the game uses and it has none", n, s);
        bfree(&scratch);
    }
}

bool tg_system_entry(unsigned stage, bool secret, unsigned character, uint8_t fill, unsigned entry, uint8_t out[14])
{
    unsigned n = 0;
    const Route *r;
    StageTables t;
    unsigned room;
    const uint8_t *p;

    while (n < ROUTES && !(routes[n].stage == stage && routes[n].secret == secret))
        n++;
    if (n == ROUTES)
        tg_fail("tg_system_entry: no route for stage %u%s", stage, secret ? " (secret)" : "");
    r = &routes[n];
    the_fill = fill;
    load_context(r, character);
    t = stage_tables((uint8_t)(r->stage | (r->secret ? 0x80u : 0u)));
    p = record_of(t.entries, entry, &room);
    if (!p)
        return false;
    if (room < ENTRY_BYTES)
        tg_fail("an entry record of route %u runs past the overlay", n);
    memcpy(out, p, ENTRY_BYTES);
    return true;
}

/* The entries of a stage's overlay: the object stream's table holds a section for every one of them (gen_object.c). */
unsigned tg_system_entry_count(unsigned stage, bool secret)
{
    for (unsigned n = 0; n < ROUTES; n++)
        if (routes[n].stage == stage && routes[n].secret == secret)
            return count_stage(n, &routes[n]).entries;
    tg_fail("tg_system_entry_count: no route for stage %u", stage);
    return 0;
}

static void emit_sections(Buf *b, unsigned n, const Route *r)
{
    uint8_t stage = (uint8_t)(r->stage | (r->secret ? 0x80u : 0u));
    StageTables t = stage_tables(stage);
    Counts c = count_stage(n, r);
    unsigned lists = c.lists, vram = c.vram, entries = c.entries, sections = c.sections, streams = 0, room;
    const uint8_t *p;

    /* Every section has both records; a record of the stage lists past the sections is one the game's code asks for by number:
       stage 9's bell expands section 4's (object/stage9_bell.c BELL_SECTION), which has no VRAM runs. */
    if (lists < sections || vram < sections || vram > lists)
        tg_fail("route %u: %u sections, %u records of stage lists, %u of VRAM runs", n, sections, lists, vram);
    /* the stream's sections lie inside the entries */
    object_tables_overlay(r->overlay);
    while (streams < STREAM_SECTIONS_MAX && stream_section(streams).pointer != STREAM_END)
        streams++;
    if (streams > entries)
        tg_fail("route %u: the object stream has %u sections, the entries %u", n, streams, entries);
    /* the section numbers the stage's code gives (g.section_index written as a constant, or a record expanded by number): each is
       inside the records of the stage lists, and inside the VRAM runs when the stage is started on it */
    for (unsigned i = 0; i < sizeof section_constants / sizeof section_constants[0]; i++)
        if (section_constants[i].stage == r->stage && !r->secret) {
            if (section_constants[i].section >= lists)
                tg_fail("route %u: a section the stage's code names (%u) is past its %u records", n, section_constants[i].section, lists);
            if (section_constants[i].started && section_constants[i].section >= vram)
                tg_fail("route %u: a section the stage starts on (%u) is past its %u VRAM runs", n, section_constants[i].section, vram);
        }

    if (!r->secret && r->stage == 8)
        for (unsigned side = 0; side < 2u; side++)      /* object/stage8_section.c: g.section_index = stage8_section_by_side(side) */
            if (stage8_section_by_side(side) >= vram)
                tg_fail("route %u: stage 8's section %u by side %u is past its %u VRAM runs", n, stage8_section_by_side(side), side, vram);
    for (unsigned s = 0; s < lists; s++) {
        p = record_of(t.records, s, &room);
        if (p)
            (void)lists_record(b, n, s, p, room, NULL);
    }
    bprint(b, "static const StageListsRecord sec_r%u_lists[] = {\n", n);
    for (unsigned s = 0; s < lists; s++) {
        p = record_of(t.records, s, &room);
        if (!p) {
            bprint(b, "    { false, { 0 }, NULL, 0 },\n");
            continue;
        }
        bprint(b, "    { true, {");
        for (unsigned i = 0; i < HEADER_BYTES; i++)
            bprint(b, " 0x%02X,", p[i]);
        bprint(b, " }, sec_r%u_lists_%u_runs, sizeof sec_r%u_lists_%u_runs / sizeof sec_r%u_lists_%u_runs[0] },\n", n, s, n, s, n, s);
    }
    bprint(b, "};\n");
    for (unsigned s = 0; s < vram; s++) {
        p = record_of(t.vram_runs, s, &room);
        if (p)
            (void)vram_record(b, n, s, p, room, NULL);
    }
    bprint(b, "static const StageVramRunsRecord sec_r%u_vram[] = {\n", n);
    for (unsigned s = 0; s < vram; s++) {
        if (!record_of(t.vram_runs, s, &room))
            bprint(b, "    { false, NULL, 0 },\n");
        else
            bprint(b, "    { true, sec_r%u_vram_%u_stores, sizeof sec_r%u_vram_%u_stores / sizeof sec_r%u_vram_%u_stores[0] },\n", n, s, n, s, n, s);
    }
    bprint(b, "};\n");
    bprint(b, "static const StageEntryRecord sec_r%u_entries[] = {\n", n);
    for (unsigned e = 0; e < entries; e++) {
        p = record_of(t.entries, e, &room);
        if (!p) {
            bprint(b, "    { false, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },\n");
            continue;
        }
        if (room < ENTRY_BYTES)
            tg_fail("an entry record of route %u runs past the overlay", n);
        /* the record's bytes: the camera's screen X and Y, then its pixel in the screen X and Y (joined here into the two positions), then the rest */
        bprint(b, "    { true, 0x%04X, 0x%04X,", p[0] << 8 | p[2], p[1] << 8 | p[3]);
        for (unsigned i = 4; i < ENTRY_BYTES; i++)
            bprint(b, " 0x%02X%s", p[i], i + 1u < ENTRY_BYTES ? "," : "");
        bprint(b, " },\n");
    }
    bprint(b, "};\n");
    bprint(b, "#define SEC_R%u_SECTIONS %u\n#define SEC_R%u_LISTS %u\n#define SEC_R%u_VRAM %u\n#define SEC_R%u_ENTRIES %u\n", n, sections, n, lists, n, vram, n, entries);
}

/* ---- the whole unit ---- */

static Taken taken[2][LIST_ROUTES];

static void emit(void)
{
    Buf sections[2][ROUTES];

    memset(sections, 0, sizeof sections);
    tg_vram_reset();
    for (unsigned ch = 0; ch < 2; ch++)
        for (unsigned n = 0; n < ROUTES; n++) {
            const Route *r = &routes[n];
            uint8_t stage = (uint8_t)(r->stage | (r->secret ? 0x80u : 0u));

            (void)stage;
            load_context(r, ch);
            take_snapshot();
            emit_effects(n, ch, r, &taken[ch][n], NULL);
            emit_vram(n, ch, r, &taken[ch][n].r);
            restore_snapshot();
            emit_sections(&sections[ch][n], n, r);
        }
    for (unsigned ch = 0; ch < 2; ch++) {
        Reach both = boss_reach(&taken[ch][R_12].r, &taken[ch][S_12].r);

        load_boss_context(ch);
        take_snapshot();
        emit_effects(BOSS_ROUTE, ch, &boss_route, &taken[ch][BOSS_ROUTE], &both);
        emit_vram(BOSS_ROUTE, ch, &boss_route, &taken[ch][BOSS_ROUTE].r);
        restore_snapshot();
    }
    for (unsigned n = 0; n < ROUTES; n++) {
        if (strcmp(sections[0][n].text, sections[1][n].text) != 0)
            tg_fail("the section records of route %u differ by character", n);
        tg_print("%s\n", sections[0][n].text);
        bfree(&sections[0][n]);
        bfree(&sections[1][n]);
    }
    tg_print("const SystemSections system_sections[SYSTEM_LISTS_ROUTES] = {\n");
    for (unsigned n = 0; n < ROUTES; n++)
    {
        tg_print("    { ");
        tg_stage_id(routes[n].stage, routes[n].secret, false);
        tg_print(", SEC_R%u_SECTIONS, SEC_R%u_LISTS, sec_r%u_lists, SEC_R%u_VRAM, sec_r%u_vram, SEC_R%u_ENTRIES, sec_r%u_entries },\n", n, n, n, n, n, n, n);
    }
    tg_print("};\n\n");
    tg_print("const uint8_t system_writer_scenes[SYSTEM_LISTS_WRITERS] = {");
    for (unsigned w = 0; w < WRITERS; w++)
        tg_print(" 0x%02X,", writer_scenes[w]);
    tg_print(" };\n\n");
    tg_print("const SystemLists system_lists[2][SYSTEM_LISTS_ROUTES + 1] = {\n");
    for (unsigned ch = 0; ch < 2; ch++) {
        tg_print("  {\n");
        for (unsigned n = 0; n < LIST_ROUTES; n++) {
            const Reach *x = &taken[ch][n].r;
            const Route *r = n == BOSS_ROUTE ? &boss_route : &routes[n];
            unsigned fades = 0, copies = 0;

            tg_print("    {\n        .stage = ");
            tg_stage_id(r->stage, r->secret, false);
            tg_print(",\n");
            tg_print("        .effect = {");
            for (unsigned k = 0; k < 256u; k++)
                if (x->e1[k])
                    tg_print(" [%u][0x%02X] = &fx_c%u_r%u_list_%02X,", k >> 7, k & 0x7Fu, ch, n, k);
            tg_print(" },\n        .fade = {");
            for (unsigned k = 0; k < 256u; k++)
                if (x->e2[k]) {
                    tg_print(" [%u][0x%02X] = &fx_c%u_r%u_fade_%02X,", k >> 7, k & 0x7Fu, ch, n, k);
                    fades++;
                }
            tg_print("%s },\n        .colour = {", fades ? "" : " { 0 }");     /* ISO C has no empty braces */
            for (unsigned k = 0; k < 256u; k++)
                if (x->e4[k])
                    tg_print(" [%u][0x%02X] = &fx_c%u_r%u_colour_%02X,", k >> 7, k & 0x7Fu, ch, n, k);
            tg_print(" },\n        .vram = {");
            for (unsigned k = 0; k < 256u; k++)
                if (x->vram[k]) {
                    tg_print(" [%u][0x%02X] = { &fx_c%u_r%u_vram_%02X },", k >> 7, k & 0x7Fu, ch, n, k);
                }
            tg_print(" },\n        .copy = {");
            for (unsigned k = 0; k < NUMBERS; k++)
                if (x->copy[k]) {
                    tg_print(" [0x%02X] = { fx_c%u_r%u_copy_%02X_steps, sizeof fx_c%u_r%u_copy_%02X_steps / sizeof fx_c%u_r%u_copy_%02X_steps[0]"
                             " SYSTEM_COPY_ADDRESSES(fx_c%u_r%u_copy_%02X_addresses) },", k, ch, n, k, ch, n, k, ch, n, k, ch, n, k);
                    copies++;
                }
            tg_print("%s },\n    },\n", copies ? "" : " { 0 }");
        }
        tg_print("  },\n");
    }
    tg_print("};\n");
}

TG_UNIT(tg_system_lists, "system_lists_data", "data/system_lists_data.h", load, emit, false);
