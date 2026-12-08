/*
 * gen_menu.c: the front end's overlay's tables (src/data/menu_data.h), read with the extraction readers (read/data/menu_tables.c,
 * and read/data/file_menu_tables.c for the stage select's text header and the file menu's list by item).
 *
 * Context (METHOD.md rule 1). The tables are the title overlay's: scene 4's first read (the title, attract and effect code
 * and tables) and its third read (the glyph objects' bank). The overlay is loaded by scene 4 and then scene 6 (system/start.c
 * scene_load_at_start, system/stage_load.c and system/stage_modes.c mode_back_to_title load SCENE_MENU_A 4 then SCENE_MENU_B 6),
 * so the unit loads those two after the core's fill, as gen_ending.c does. The extraction readers read the overlay from the disc
 * by the scene's steps, not through the banks, so the fill reaches only the VRAM lists' sources (tg_vram_list reads those from the
 * banks the two scenes left).
 *
 * Domains (rule 2), from the game's code:
 *  - script: the two scripts AttractBegin and AttractRestart/AttractWaitStart set (menu_script_start), each to its end command.
 *  - the objects the script places (menu/scene_objects.c, attract.c script_command): kind 1 by commands 9 and 10; kind 2 by 13
 *    (start argument after[0]); kind 3 by 14 (start argument after[2]); the kind a command 3 gives (after[0]); kind 8 by kind 7's
 *    debris and kind $0B by kind 10's cue (object code sets those). Every table an object kind reads is reached only when the
 *    script places that kind (the generator derives the set and stops on a kind past the 20 the overlay has).
 *  - frame lists: kind 2's by its start argument (command 13's after[0], or 0 by a command 3 of kind 2), and those the kinds'
 *    handlers play by number (kind 7: 2; 9: 3; 10: 4, 5, 6; 11: 6, 7; 13: 8; 14: 9; 15: $0A, $0B, $0D; 16: $0A, $0C, $0D; 17: 0;
 *    18: 1). A number of FRAME_LIST_COUNT or more stops the unit.
 *  - debris: the 27 pieces of kind 7's scatter_debris.
 *  - slide speeds: kind 3's two start arguments (the routine's record: 0 up, 1 left; the table is 2 X bytes then 2 Y bytes). The
 *    script places no kind 3 (no command 14, no command 3 of kind 3), so no argument is reached; the unit stops on one past 1.
 *  - stage select: the 23 entries (title_screen.c stage_select_move wraps over STAGE_SELECT_ENTRIES) and the 2 characters
 *    (select_character is 0 or 1).
 *  - start stages: the progress of a slot, 0 to 12 (gen_file_menu.c: slot_last_cleared finds an item below 13), both tables.
 *  - glyph objects: kind 1 objects' string numbers, start arguments from commands 9 and 10 (title.string, title.start_arg); the
 *    start arguments make one dense range from 0 (the unit stops if they do not); the glyph number table by the glyph count, 0 to
 *    the most glyphs a reached string draws less one.
 *  - palette effects and list channels: every start in the code run under this overlay (menu/title.c, title_screen.c, attract.c,
 *    scene_objects.c, glyph_objects.c, file_menu.c, file_pages.c, file_map.c, file_notice.c); written out at `starts` below with
 *    the caller of each. A script slot of kind 1, 2, 3, 4 reads the effect, fade, shade, colour list of its script number; kinds 6
 *    and 7 keep and put back the colours (no list); kind 5 (flash) is started by no code run here, so there are no flash tables.
 *    A list channel of kind 2 runs the video-memory list of its number; of kind 3 steps the list of copies of its number; no
 *    kind 1 channel is started, so there are no channel lists.
 *    Kind 1 effect lists must have at most 63 entries: menu/effects.c reads the entry at (cursor << 2) + 2 in a byte.
 */
#include <stdlib.h>
#include <string.h>

#include "data/file_menu_tables.h"
#include "data/menu_tables.h"
#include "tablegen.h"

void loaded_fill(uint8_t value);        /* read/data/loaded.c: the core's own fill of the banks */

#define TAG "menu"
#define SCENE_MENU_A 4
#define SCENE_MENU_B 6
#define SCRIPT_STEPS_MAX 200u
#define OBJECT_KINDS 20u                /* the overlay's table of scene object kinds (menu/scene_objects.c KINDS) */
#define LISTS 256u
#define COPY_LISTS 128u
#define TITLE_LIST 0u                   /* the list the title starts (menu/title.c): the one list run under the title's 128 x 32 map */
#define LISTS_KEPT 29u                  /* MENU_LISTS and MENU_GLYPH_STRINGS (src/data/menu_data.h): the highest number reached is 28 */
#define COPY_STEPS_MAX 64u
#define GLYPH_STRING_CODES_MAX 64u
#define TEXT_CODES_MAX 256u
#define STAGE_SELECT_CHARACTERS 2u
#define SLIDE_ARGUMENTS 2u
#define GLYPH_ARGUMENTS 5u              /* MENU_GLYPH_ARGUMENTS */
#define GLYPH_STEPS 17u                 /* MENU_GLYPH_STEPS */

#define COMMAND_START_LIST_AND_CLEAR 0u
#define COMMAND_SCRIPT_1 1u
#define COMMAND_END 2u
#define COMMAND_PLACE_KIND 3u
#define COMMAND_PLACE_FRAME 4u
#define COMMAND_SCRIPT_2 6u
#define COMMAND_SCRIPT_3 7u
#define COMMAND_TITLE_A 9u
#define COMMAND_TITLE_B 10u
#define COMMAND_START_LIST 12u
#define COMMAND_PLACE_NEXT 13u
#define COMMAND_PLACE_TIMED 14u

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    loaded_fill(fill);
    tg_load_scene(SCENE_MENU_A);
    tg_load_scene(SCENE_MENU_B);
}

/* ================= the palette effects' lists, shared with gen_scene_bank.c and gen_ending.c (each declares these) ================= */

#define OV_BLOCKS_MAX 128u
#define OV_ENTRIES_MAX 64u
#define OV_KIND_1_ENTRIES_MAX 63u       /* menu/effects.c reads kind 1's entry at (cursor << 2) + 2 in a byte */

static unsigned ov_keys[OV_BLOCKS_MAX], ov_counts[OV_BLOCKS_MAX], ov_count;

/* Forgets the packed palettes printed: for the first list of a file, or of a group with its own tag. */
void gen_overlay_reset(void)
{
    ov_count = 0;
}

/* The packed palette the entry's pointer word names, printed once as nine-bit words (the ninth bit put back exactly as menu/
   effects.c load_packed_palette does) in `tag`_colours_N; returns N. `blocks` is the extraction reader of the blocks. */
static unsigned ov_block(const char *tag, const uint8_t *pointer, const uint8_t *(*blocks)(const uint8_t *pointer))
{
    unsigned key = (unsigned)(pointer[0] | pointer[1] << 8), count;
    const uint8_t *b;

    for (unsigned i = 0; i < ov_count; i++)
        if (ov_keys[i] == key)
            return i;
    if (ov_count == OV_BLOCKS_MAX)
        tg_fail("more than %u packed palettes", OV_BLOCKS_MAX);
    b = blocks(pointer);
    count = b[0] + 1u;
    tg_print("static const uint16_t %s_colours_%u[] = {", tag, ov_count);
    for (unsigned k = 0; k < count * 8u; k++) {
        const uint8_t *at = b + 1 + 9 * (k / 8u);
        unsigned i = k % 8u;

        tg_print("%s0x%03X,", k % 8u == 0 ? "\n    " : " ", (unsigned)(at[1 + i] | (((at[0] >> (7 - i)) & 1) << 8)));
    }
    tg_print("\n};\n");
    ov_keys[ov_count] = key;
    ov_counts[ov_count] = count;
    return ov_count++;
}

typedef struct OvEntry {
    unsigned first, block;
} OvEntry;

/* The entries of a list from byte `at`, `step` bytes each, to an entry whose first byte is $FF; `pointer_at` is where an entry's
   pointer word is (2) or -1 for none. */
static unsigned ov_entries(const char *tag, const char *what, unsigned list, const uint8_t *b, unsigned at, unsigned step,
                           bool pointer, const uint8_t *(*blocks)(const uint8_t *pointer), OvEntry *out)
{
    unsigned n = 0;

    for (; b[at] != 0xFFu; at += step) {
        if (n == OV_ENTRIES_MAX)
            tg_fail("%s %s list %02X has no end within %u entries", tag, what, list, OV_ENTRIES_MAX);
        out[n].first = (unsigned)(b[at] | b[at + 1] << 8);
        out[n].block = pointer ? ov_block(tag, b + at + 2, blocks) : 0;
        n++;
    }
    return n;
}

/* The name of a list's array of entries, or NULL for a list with none. */
static void ov_name(char *name, size_t size, unsigned count, const char *tag, const char *kind, unsigned list, const char *what)
{
    if (count)
        snprintf(name, size, "%s_%s_%02X_%s", tag, kind, list, what);
    else
        snprintf(name, size, "NULL");
}

static void ov_palettes(const char *tag, const char *kind, unsigned list, const OvEntry *e, unsigned n)
{
    if (n == 0)
        return;
    tg_print("static const PackedPalette %s_%s_%02X_palettes[] = {\n", tag, kind, list);
    for (unsigned i = 0; i < n; i++)
        tg_print("    { 0x%04X, %u, %s_colours_%u },\n", e[i].first, ov_counts[e[i].block], tag, e[i].block);
    tg_print("};\n");
}

/* Kind 1's list `list` (a hold, a rounds byte, then four bytes an entry) from `b`, as `tag`_effect_NN (an EffectPaletteList). */
void gen_overlay_effect_list(const char *tag, unsigned list, const uint8_t *b, const uint8_t *(*blocks)(const uint8_t *pointer))
{
    OvEntry e[OV_ENTRIES_MAX];
    char name[96];
    unsigned n = ov_entries(tag, "effect", list, b, 2, 4, true, blocks, e);

    if (n > OV_KIND_1_ENTRIES_MAX)
        tg_fail("%s effect list %02X has %u entries: menu/effects.c reads at most %u", tag, list, n, OV_KIND_1_ENTRIES_MAX);
    ov_palettes(tag, "effect", list, e, n);
    ov_name(name, sizeof name, n, tag, "effect", list, "palettes");
    tg_print("static const EffectPaletteList %s_effect_%02X = { 0x%02X, %s, 0x%02X, %u, %s };\n", tag, list, b[0],
             (b[1] & 0x80u) != 0 ? "true" : "false", b[1] & 0x7Fu, n, name);
}

/* Kind 3's list (a hold, then four bytes an entry), as `tag`_shade_NN (an EffectShadeList). */
void gen_overlay_shade_list(const char *tag, unsigned list, const uint8_t *b, const uint8_t *(*blocks)(const uint8_t *pointer))
{
    OvEntry e[OV_ENTRIES_MAX];
    char name[96];
    unsigned n = ov_entries(tag, "shade", list, b, 1, 4, true, blocks, e);

    ov_palettes(tag, "shade", list, e, n);
    ov_name(name, sizeof name, n, tag, "shade", list, "palettes");
    tg_print("static const EffectShadeList %s_shade_%02X = { 0x%02X, %u, %s };\n", tag, list, b[0], n, name);
}

/* Kind 2's list (a hold, then two bytes an entry), as `tag`_fade_NN (an EffectFadeList). */
void gen_overlay_fade_list(const char *tag, unsigned list, const uint8_t *b)
{
    OvEntry e[OV_ENTRIES_MAX];
    char name[96];
    unsigned n = ov_entries(tag, "fade", list, b, 1, 2, false, 0, e);

    if (n) {
        tg_print("static const uint16_t %s_fade_%02X_firsts[] = {", tag, list);
        for (unsigned i = 0; i < n; i++)
            tg_print(" 0x%04X,", e[i].first);
        tg_print(" };\n");
    }
    ov_name(name, sizeof name, n, tag, "fade", list, "firsts");
    tg_print("static const EffectFadeList %s_fade_%02X = { 0x%02X, %u, %s };\n", tag, list, b[0], n, name);
}

/* Kind 4's colour (four bytes), as `tag`_colour_NN (an EffectColour). */
void gen_overlay_colour(const char *tag, unsigned list, const uint8_t *b)
{
    tg_print("static const EffectColour %s_colour_%02X = { 0x%04X, 0x%04X };\n", tag, list, (unsigned)(b[0] | b[1] << 8),
             (unsigned)(b[2] | b[3] << 8));
}

/* ================= the overlay's own tables ================= */

typedef struct Step {
    uint8_t raw[12];                    /* the command's bytes (the end command's two time bytes are the two after it) */
    unsigned length, command, time;
} Step;

static Step script_steps[2][SCRIPT_STEPS_MAX];
static unsigned script_counts[2];

/* The two scripts, each from its start to its end command (menu/attract.c script_step never goes past it). */
static void read_scripts(void)
{
    for (unsigned which = 0; which < 2; which++) {
        unsigned at = menu_script_start(which ? SCRIPT_RESTART : SCRIPT_ATTRACT), n = 0;

        for (;; n++) {
            Step *s = &script_steps[which][n];

            if (n == SCRIPT_STEPS_MAX)
                tg_fail("menu: script %u has no end within %u commands", which, SCRIPT_STEPS_MAX);
            s->command = menu_script_byte(at);
            if (s->command >= SCRIPT_COMMANDS)
                tg_fail("menu: script %u has command %u, which its table has no length for", which, s->command);
            s->length = menu_script_length((uint8_t)s->command);
            for (unsigned i = 0; i < sizeof s->raw; i++)
                s->raw[i] = menu_script_byte(at + i);
            s->time = (unsigned)(s->raw[1] | s->raw[2] << 8);
            if (n && s->time < script_steps[which][n - 1].time)
                tg_fail("menu: script %u is not in time order at command %u", which, n);
            if (s->command == COMMAND_END) {
                script_counts[which] = n + 1;
                break;
            }
            if (s->length > sizeof s->raw)
                tg_fail("menu: command %u is %u bytes long", s->command, s->length);
            at += s->length;
        }
    }
}

/* One command as the CutsceneStep the game holds (the layout gen_ending.c prints: place commands 3, 4, 13 and 14 have the
   object, X, Y and the bytes after them; the title commands 9 and 10 four operands; every other command its one operand). */
static void print_step(const Step *s)
{
    const uint8_t *b = s->raw;

    switch (s->command) {
    case COMMAND_PLACE_KIND:
    case COMMAND_PLACE_FRAME:
    case COMMAND_PLACE_NEXT:
    case COMMAND_PLACE_TIMED: {
        unsigned used = s->command == COMMAND_PLACE_KIND ? 1u : s->command == COMMAND_PLACE_TIMED ? 4u : 2u;

        if (s->length != 8u + used)
            tg_fail("menu: command %u has length %u, not %u", s->command, s->length, 8u + used);
        tg_print("    { .command = %u, .time = 0x%04X, .place = { %u, 0x%04X, 0x%04X, {", s->command, s->time, b[3],
                 (unsigned)(b[4] | b[5] << 8), (unsigned)(b[6] | b[7] << 8));
        for (unsigned i = 0; i < used; i++)
            tg_print(" 0x%02X,", b[8 + i]);
        tg_print(" }, false } },\n");           /* the attract script's list numbers are plain (menu/attract.c command 13) */
        break;
    }
    case COMMAND_TITLE_A:
    case COMMAND_TITLE_B:
        if (s->length != 7u)
            tg_fail("menu: command %u has length %u, not 7", s->command, s->length);
        tg_print("    { .command = %u, .time = 0x%04X, .title = { 0x%02X, 0x%02X, 0x%04X } },\n", s->command, s->time, b[3],
                 b[4], b[5] | b[6] << 8);
        break;
    default:
        tg_print("    { .command = %u, .time = 0x%04X, .operand = 0x%02X },\n", s->command, s->time, s->length >= 4u ? b[3] : 0u);
        break;
    }
}

/* ---- what the game reaches ---- */

static bool r_frame[FRAME_LIST_COUNT];
static bool r_effect[LISTS], r_fade[LISTS], r_shade[LISTS], r_colour[LISTS], r_vram[LISTS], r_copy[COPY_LISTS];
static bool r_glyph_string[LISTS], r_glyph_argument[LISTS], r_slide_argument[LISTS];
static bool placed[OBJECT_KINDS + 1u];

/* A script slot started with kind `kind` and script number `list` (script_slot_start). */
static void slot(unsigned kind, unsigned list)
{
    list &= 0xFFu;
    switch (kind) {
    case 1:
        r_effect[list] = true;
        break;
    case 2:
        r_fade[list] = true;
        break;
    case 3:
        r_shade[list] = true;
        break;
    case 4:
        r_colour[list] = true;
        break;
    case 6:                             /* keep the 512 colours: no list */
    case 7:                             /* put them back */
        break;
    default:
        tg_fail("menu: a script slot of kind %u is started (kind 5's flash has no tables here)", kind);
    }
}

/* A list channel started with kind `kind` and list number `list` (list_channel_start). */
static void channel(unsigned kind, unsigned list)
{
    if (kind == 1)
        tg_fail("menu: a kind 1 list channel is started (list %u): its lists are not converted", list);
    if (kind == 3) {
        if (list >= COPY_LISTS)
            tg_fail("menu: a kind 3 channel has the list %u, which aliases another in the table's byte index", list);
        r_copy[list] = true;
    } else {
        r_vram[list & 0xFFu] = true;
    }
}

static void frame_list(unsigned list)
{
    if (list >= FRAME_LIST_COUNT)
        tg_fail("menu: frame list %u is past the table's %u", list, FRAME_LIST_COUNT);
    r_frame[list] = true;
}

/* What the scene's script starts and places (attract.c script_command). */
static void scan_scripts(void)
{
    for (unsigned which = 0; which < 2; which++)
        for (unsigned n = 0; n < script_counts[which]; n++) {
            const Step *s = &script_steps[which][n];
            const uint8_t *b = s->raw;
            unsigned kind;

            switch (s->command) {
            case COMMAND_START_LIST_AND_CLEAR:
            case COMMAND_START_LIST:
                channel(2, b[3]);
                break;
            case COMMAND_SCRIPT_1:
                slot(1, b[3]);
                break;
            case COMMAND_SCRIPT_2:
                slot(2, b[3]);
                break;
            case COMMAND_SCRIPT_3:
                slot(3, b[3]);
                break;
            case COMMAND_PLACE_KIND:    /* the kind is the command's first byte after the place; the start argument is cleared */
                kind = b[8];
                if (kind > OBJECT_KINDS)
                    tg_fail("menu: a script places the object kind %u, past the overlay's %u", kind, OBJECT_KINDS);
                placed[kind] = true;
                if (kind == 2)
                    frame_list(0);
                else if (kind == 3)
                    r_slide_argument[0] = true;
                else if (kind == 1) {
                    r_glyph_string[0] = true;
                    r_glyph_argument[0] = true;
                }
                break;
            case COMMAND_PLACE_NEXT:    /* kind 2, start argument b[8] */
                placed[2] = true;
                frame_list(b[8]);
                break;
            case COMMAND_PLACE_TIMED:   /* kind 3, start argument b[10] */
                placed[3] = true;
                r_slide_argument[b[10]] = true;
                break;
            case COMMAND_TITLE_A:       /* kind 1: the string b[4], the start argument b[3] */
            case COMMAND_TITLE_B:
                placed[1] = true;
                r_glyph_string[b[4]] = true;
                r_glyph_argument[b[3]] = true;
                break;
            default:
                break;
            }
        }
    placed[8] = placed[8] || placed[7];     /* kind 7's scatter_debris makes kind 8 */
    placed[0x0B] = placed[0x0B] || placed[10];  /* kind 10 turns object $1E into kind $0B */
}

/* Kind 9's first step (scene_objects.c kind_9) starts script $0B on slot 2 (kind 1) and the colour list 6 on slot 1 (kind 4), then
   swaps the script numbers of slots 2 and 0: slot 2 (kind 1) takes slot 0's script, slot 0 (its own kind) script $0B. The object
   is placed in the frame its command runs (attract_frame, then the objects' entry), so slot 0 is what the last of the script's
   slot 0 starts due by that frame (the commands with the same time) made it. */
static void scan_swap(unsigned which)
{
    unsigned count = script_counts[which];

    for (unsigned n = 0; n < count; n++) {
        const Step *s = &script_steps[which][n];
        unsigned last = n, kind = 0, list = 0;
        bool have = false;

        if (s->command != COMMAND_PLACE_KIND || s->raw[8] != 9u)
            continue;
        while (last + 1 < count && script_steps[which][last + 1].time == s->time)
            last++;
        for (unsigned k = 0; k <= last; k++) {
            const Step *t = &script_steps[which][k];

            if (t->command == COMMAND_SCRIPT_1 || t->command == COMMAND_SCRIPT_2 || t->command == COMMAND_SCRIPT_3) {
                kind = t->command == COMMAND_SCRIPT_1 ? 1u : t->command == COMMAND_SCRIPT_2 ? 2u : 3u;
                list = t->raw[3];
                have = true;
            }
        }
        if (!have)
            tg_fail("menu: kind 9 is placed with no script slot 0 start before it");
        slot(1, list);
        slot(kind, 0x0B);
    }
}

/* What each scene object kind the script places reaches (scene_objects.c): its frame lists, its script slots, its tables. */
static void scan_kinds(void)
{
    if (placed[2])
        ;                               /* its start argument's list: noted at the placing command */
    if (placed[7]) {
        frame_list(2);
        slot(1, 8);
    }
    if (placed[6])
        slot(1, 0x0A);
    if (placed[9]) {
        frame_list(3);
        slot(1, 0x0B);
        slot(4, 6);
    }
    if (placed[10]) {
        frame_list(4);
        frame_list(5);
        frame_list(6);
    }
    if (placed[11]) {
        frame_list(6);
        frame_list(7);
    }
    if (placed[13]) {
        frame_list(8);
        slot(1, 9);
    }
    if (placed[14]) {
        frame_list(9);
        slot(1, 9);
    }
    if (placed[15]) {
        frame_list(0x0A);
        frame_list(0x0B);
        frame_list(0x0D);
    }
    if (placed[16]) {
        frame_list(0x0A);
        frame_list(0x0C);
        frame_list(0x0D);
    }
    if (placed[17]) {
        frame_list(0);
        slot(1, 7);
    }
    if (placed[18]) {
        frame_list(1);
        slot(1, 7);
    }
}

/* The starts of the code run under this overlay that do not come from the script: menu/title.c, title_screen.c, attract.c,
   glyph_objects.c, file_menu.c, file_pages.c, file_map.c, file_notice.c. */
static void scan_code(void)
{
    /* title.c title_set_up, title_last_script, title_logo_start, title_logo_fade */
    channel(2, 0);
    slot(1, 0);
    slot(2, 0);
    slot(1, 1);
    slot(1, 2);
    /* title_screen.c title_screen_begin (BEGIN_LIST, BEGIN_SCRIPT) */
    channel(2, 1);
    slot(1, 3);
    /* attract.c: END_HOLD_SCRIPT (command 2), SCRIPT_BLINK_OFF and SCRIPT_BLINK_ON, all kind 2 */
    slot(2, 7);
    slot(2, 8);
    slot(2, 9);
    /* glyph_objects.c: the first title object (command 9) starts script 1 as kind 3 and, in state 3, script 6 as kind 2 */
    for (unsigned which = 0; which < 2; which++)
        for (unsigned n = 0; n < script_counts[which]; n++)
            if (script_steps[which][n].command == COMMAND_TITLE_A) {
                slot(3, 1);
                slot(2, 6);
            }
    /* file_menu.c: file_menu_start (LIST_START_SCREEN, copy lists 0 and 1), open_start (LIST_ITEMS), open_slots (SLOT_LIST_SCRIPT) */
    channel(2, 0x0D);
    channel(3, 0);
    channel(3, 1);
    channel(2, 0x0F);
    slot(1, 0x0E);
    /* file_menu.c copy_end (LIST_COPY_ENDED), copy_make (LIST_COPIED) */
    channel(2, 0x17);
    channel(2, 0x18);
    /* file_menu.c copy_pick_from and copy_pick_to: item - $0C and item - 9 for the copy page's slots, the items $0E to $10 (the
       cursor moves over $0E to $11 (menu 2's first item $0D and last $12 wrap past themselves); $11 is taken before the lists,
       and an event test of any other item is false) */
    for (unsigned item = 0x0Eu; item <= 0x10u; item++) {
        channel(3, item - 0x0Cu);
        channel(3, item - 9u);
    }
    /* file_map.c: map start (LIST_NOTICE, SCRIPT_MAP), leave (LIST_START_SCREEN, copy lists 0 and 1, LIST_ITEMS), slot panel
       (LIST_SLOT_DATA or LIST_SLOT_NEW, SCRIPT_SLOT) */
    channel(2, 0x19);
    slot(1, 0x0F);
    channel(2, 0x0D);
    channel(3, 0);
    channel(3, 1);
    channel(2, 0x0F);
    channel(2, 0x13);
    channel(2, 0x12);
    slot(1, 0x0E);
    /* file_notice.c: LIST_NOTICE, SCRIPT_NOTICE_A and B, and the kinds that keep and put back the colours */
    channel(2, 0x19);
    slot(1, 0x0E);
    slot(1, 0x0F);
    slot(6, 0);
    slot(7, 0);
    /* file_pages.c file_list_start: LIST_MARKS plus the records flag (g.menu_show_records is 0 or 1: file_menu.c sets 1 and 0),
       or LIST_ITEMS; file_back_start: LIST_BACK */
    channel(2, 0x1Au);
    channel(2, 0x1Bu);
    channel(2, 0x11);
    channel(2, 0x0F);
    /* file_pages.c file_slide_start: file_menu_list_by_item(chosen) for the chosen item 1 to 7 (gen_file_menu.c: the events 1 to 7
       are the only ones set), where it is 0 LIST_SLOT_DATA or LIST_SLOT_NEW */
    for (unsigned item = 1; item <= 7u; item++) {
        unsigned list = file_menu_list_by_item(item);

        if (list == 0) {
            channel(2, 0x13);
            channel(2, 0x12);
        } else {
            channel(2, list);
        }
    }
    /* file_pages.c file_slide_draw: LIST_COMMANDS plus the chosen item for the items 4 to 6 (7 is taken before), LIST_NOT_FULL */
    for (unsigned item = 4; item <= 6u; item++)
        channel(2, 0x10u + item);
    channel(2, 0x1C);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t start_stage_off(unsigned i) { return menu_start_stage(i, false); }
static uint8_t start_stage_held(unsigned i) { return menu_start_stage(i, true); }
static uint8_t stage_select_stage(unsigned i) { return menu_stage_select_stage(i); }
static uint8_t stage_select_voice(unsigned i) { return menu_stage_select_voice(i); }
static uint8_t glyph_number(unsigned i) { return menu_glyph_number(i); }
static uint8_t glyph_frame(unsigned i) { return menu_glyph_frame(i); }
static uint8_t glyph_sprite_set(unsigned i) { return menu_glyph_sprite_set(i); }
static uint8_t slide_speed_x(unsigned i) { return menu_slide_speed(0, i); }
static uint8_t slide_speed_y(unsigned i) { return menu_slide_speed(1, i); }

/* A text's glyph codes as menu_draw_glyph_text's pairs read them (file_text.c, DrawGlyphText): after the four header bytes, pairs
   of codes, each pair a first glyph and a second glyph or a zero byte (which blanks the second and ends the string), until a zero
   byte where a first glyph's code would begin. */
static unsigned text_codes(const uint8_t *string, uint16_t *codes)
{
    unsigned count = 0;

    string += 4;
    while (*string != 0) {
        if (count + 2u > TEXT_CODES_MAX)
            tg_fail("menu: a text has no end within %u glyphs", TEXT_CODES_MAX);
        codes[count++] = (uint16_t)(string[0] << 8 | string[1]);
        string += 2;
        if (string[0] == 0)
            break;
        codes[count++] = (uint16_t)(string[0] << 8 | string[1]);
        string += 2;
    }
    return count;
}

/* The glyph object's string: the place byte, then pairs of bytes; GlyphRevealNext draws a code, counts it, and goes on while the
   next pair's first byte is not 0 (so the first code is always drawn). */
static unsigned glyph_codes(const uint8_t *string, uint16_t *codes)
{
    unsigned count = 0;

    for (;; count++) {
        const uint8_t *pair = string + 1 + 2u * count;

        if (count == GLYPH_STRING_CODES_MAX)
            tg_fail("menu: a glyph string has no end within %u glyphs", GLYPH_STRING_CODES_MAX);
        if (count == 0 && pair[0] == 0)
            tg_fail("menu: a glyph string begins with a zero byte");
        if (pair[0] == 0)
            return count;
        codes[count] = (uint16_t)(pair[0] << 8 | pair[1]);
    }
}

static unsigned glyph_most;             /* the most glyphs a reached string draws */

static void print_codes(const char *name, const uint16_t *codes, unsigned count)
{
    tg_print("static const uint16_t %s[] = {", name);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s0x%04X,", i % 8 == 0 ? "\n    " : " ", codes[i]);
    tg_print("\n};\n");
}

static void print_copy_list(unsigned list)
{
    unsigned place = menu_copy_list_start((uint8_t)list), n = 0;

    tg_print("static const OverlayCopyStep copy_list_%u_steps[] = {\n", list);
    for (;; n++) {
        CopyStep s;

        if (n == COPY_STEPS_MAX)
            tg_fail("menu: copy list %u has no end within %u steps", list, COPY_STEPS_MAX);
        /* the copy lists run under the 64 x 64 map */
        s = menu_copy_step((uint16_t)place, SCREEN_MAP_COLUMNS);
        tg_check_copy_step(&s, "menu copy list");
        tg_print("    { %s, %u, %u, %u, { %u, %u }, { %u, %u }, { %u, %u }, { %u, %u }, %u },\n",
                 s.kind == COPY_STEP_END ? "COPY_STEP_END" : s.kind == COPY_STEP_HOLD ? "COPY_STEP_HOLD" :
                 s.kind == COPY_STEP_RESTART ? "COPY_STEP_RESTART" : "COPY_STEP_COPY", s.hold, (unsigned)s.from_tiles,
                 (unsigned)s.to_tiles, s.tile_from.tile, s.tile_from.word, s.tile_to.tile, s.tile_to.word, s.map_from.column,
                 s.map_from.row, s.map_to.column, s.map_to.row, s.count);
        if (s.kind == COPY_STEP_END || s.kind == COPY_STEP_RESTART) {
            n++;
            break;
        }
        place = s.next;
    }
    tg_print("};\nstatic const OverlayCopyList copy_list_%u = { copy_list_%u_steps, %u };\n", list, list, n);
}

static void emit(void)
{
    char name[64];
    unsigned glyph_arguments = 0;

    memset(r_frame, 0, sizeof r_frame);
    memset(r_effect, 0, sizeof r_effect);
    memset(r_fade, 0, sizeof r_fade);
    memset(r_shade, 0, sizeof r_shade);
    memset(r_colour, 0, sizeof r_colour);
    memset(r_vram, 0, sizeof r_vram);
    memset(r_copy, 0, sizeof r_copy);
    memset(r_glyph_string, 0, sizeof r_glyph_string);
    memset(r_glyph_argument, 0, sizeof r_glyph_argument);
    memset(r_slide_argument, 0, sizeof r_slide_argument);
    memset(placed, 0, sizeof placed);
    glyph_most = 0;
    tg_vram_reset();
    gen_overlay_reset();

    read_scripts();
    scan_scripts();
    for (unsigned which = 0; which < 2; which++)
        scan_swap(which);
    scan_kinds();
    scan_code();
    for (unsigned a = 0; a < LISTS; a++)
        if (r_slide_argument[a] && a >= SLIDE_ARGUMENTS)
            tg_fail("menu: a slide has the start argument %u, past the table's %u", a, SLIDE_ARGUMENTS);
    if (placed[7] == 0)
        tg_fail("menu: the script places no kind 7, so the debris is not reached");

    /* the script */
    tg_print("static const CutsceneStep script[] = {\n");
    for (unsigned which = 0; which < 2; which++)
        for (unsigned n = 0; n < script_counts[which]; n++)
            print_step(&script_steps[which][n]);
    tg_print("};\n");

    /* the frame lists */
    for (unsigned i = 0; i < FRAME_LIST_COUNT; i++)
        if (r_frame[i]) {
            snprintf(name, sizeof name, "frame_list_%02X", i);
            tg_frame_list(name, menu_frame_list(i));
        }

    /* the stage select's texts */
    for (unsigned i = 0; i < STAGE_SELECT_ENTRIES; i++) {
        uint16_t codes[TEXT_CODES_MAX];
        unsigned count = text_codes(menu_stage_select_string(i), codes);

        snprintf(name, sizeof name, "stage_select_%u_codes", i);
        print_codes(name, codes, count);
        snprintf(name, sizeof name, "stage_select_%u", i);
        tg_glyph_sources(name, codes, count);
    }

    for (unsigned i = LISTS_KEPT; i < LISTS; i++)
        if (r_effect[i] || r_fade[i] || r_shade[i] || r_colour[i] || r_vram[i] || r_glyph_string[i])
            tg_fail("menu: list or string %u is reached, past the %u the header holds", i, LISTS_KEPT);

    /* the palette effects' lists */
    for (unsigned i = 0; i < LISTS; i++) {
        if (r_effect[i])
            gen_overlay_effect_list(TAG, i, menu_effect_list((uint8_t)i), menu_effect_blocks);
        if (r_fade[i])
            gen_overlay_fade_list(TAG, i, menu_effect_fade_list((uint8_t)i));
        if (r_shade[i])
            gen_overlay_shade_list(TAG, i, menu_effect_shade_list((uint8_t)i), menu_effect_blocks);
        if (r_colour[i])
            gen_overlay_colour(TAG, i, menu_effect_colour((uint8_t)i));
    }

    /* the lists of copies */
    for (unsigned i = 0; i < COPY_LISTS; i++)
        if (r_copy[i])
            print_copy_list(i);

    /* the video-memory lists */
    for (unsigned i = 0; i < LISTS; i++)
        if (r_vram[i]) {
            snprintf(name, sizeof name, "vram_%02X", i);
            tg_vram_map_size(i == TITLE_LIST ? 128u : 64u, i == TITLE_LIST ? 32u : 64u);
            tg_vram_list(name, menu_vram_list((uint8_t)i).entries);
        }

    /* the glyph objects' strings */
    for (unsigned i = 0; i < LISTS; i++)
        if (r_glyph_string[i]) {
            uint16_t codes[GLYPH_STRING_CODES_MAX];
            unsigned count = glyph_codes(menu_glyph_string((uint8_t)i), codes);

            snprintf(name, sizeof name, "glyph_string_%u_codes", i);
            print_codes(name, codes, count);
            tg_print("static const MenuGlyphString glyph_string_%u = { 0x%02X, %u, glyph_string_%u_codes };\n", i,
                     menu_glyph_string((uint8_t)i)[0], count, i);
            if (count > glyph_most)
                glyph_most = count;
        }
    for (unsigned a = 0; a < LISTS; a++)
        if (r_glyph_argument[a]) {
            if (a != glyph_arguments)
                tg_fail("menu: the glyph objects' start arguments are not a dense range from 0 (%u is missing)", glyph_arguments);
            glyph_arguments++;
        }
    if (glyph_arguments != GLYPH_ARGUMENTS || glyph_most != GLYPH_STEPS)
        tg_fail("menu: the glyph objects have %u start arguments and draw at most %u glyphs: update MENU_GLYPH_ARGUMENTS and "
                "MENU_GLYPH_STEPS (src/data/menu_data.h)", glyph_arguments, glyph_most);

    tg_print("\n_Static_assert(MENU_GLYPH_ARGUMENTS == %uu && MENU_GLYPH_STEPS == %uu && MENU_VOICES == %uu && "
             "MENU_SLIDE_ARGUMENTS == %uu, \"the sizes the generator found\");\n", glyph_arguments, glyph_most,
             STAGE_SELECT_CHARACTERS, SLIDE_ARGUMENTS);
    tg_print("\nconst MenuData menu_data = {\n    .script = script,\n    .script_starts = { 0, %u },\n", script_counts[0]);
    tg_print("    .frame_lists = {");
    for (unsigned i = 0; i < FRAME_LIST_COUNT; i++)
        if (r_frame[i])
            tg_print("\n        [%u] = frame_list_%02X,", i, i);
    tg_print("\n    },\n    .debris = {");
    for (unsigned i = 0; i < DEBRIS_PIECES; i++) {
        DebrisPiece p = menu_debris(i);

        tg_print("%s{ 0x%02X, 0x%02X, 0x%02X, %d, %d },", i % 4 == 0 ? "\n        " : " ", p.x, p.y, p.frame, (int8_t)p.y_speed_whole, 2 * (int8_t)(uint8_t)(p.x - 0x80));
    }
    tg_print("\n    },\n    .slide_speeds = {");
    tg_print("\n        {");
    for (unsigned a = 0; a < SLIDE_ARGUMENTS; a++)
        tg_print(" %d,", (int16_t)(slide_speed_x(a) << 8));
    tg_print(" },\n        {");
    for (unsigned a = 0; a < SLIDE_ARGUMENTS; a++)
        tg_print(" %d,", (int16_t)(slide_speed_y(a) << 8));
    tg_print(" },\n    },\n");
    tg_stage_array("stage_select_stages", STAGE_SELECT_ENTRIES, stage_select_stage);
    tg_print("    .stage_select_texts = {");
    for (unsigned i = 0; i < STAGE_SELECT_ENTRIES; i++) {
        uint16_t codes[TEXT_CODES_MAX];
        const uint8_t *string = menu_stage_select_string(i);
        unsigned count = text_codes(string, codes);
        MapPlace map;
        TileWord tile;

        (void)file_menu_glyph_text(string, &map, &tile);
        tg_check_text_tiles("menu text", tile.tile, count);
        tg_print("\n        { { %u, %u }, { %u, %u }, %u, stage_select_%u_codes, stage_select_%u_sources },", map.column, map.row, tile.tile, tile.word,
                 count, i, i);
    }
    tg_print("\n    },\n");
    tg_u8_array("stage_select_voices", STAGE_SELECT_CHARACTERS, stage_select_voice);
    tg_print("    .effect_lists = {");
    for (unsigned i = 0; i < LISTS; i++)
        if (r_effect[i])
            tg_print("\n        [0x%02X] = &" TAG "_effect_%02X,", i, i);
    tg_print("\n    },\n    .fade_lists = {");
    for (unsigned i = 0; i < LISTS; i++)
        if (r_fade[i])
            tg_print("\n        [0x%02X] = &" TAG "_fade_%02X,", i, i);
    tg_print("\n    },\n    .shade_lists = {");
    for (unsigned i = 0; i < LISTS; i++)
        if (r_shade[i])
            tg_print("\n        [0x%02X] = &" TAG "_shade_%02X,", i, i);
    tg_print("\n    },\n    .colours = {");
    for (unsigned i = 0; i < LISTS; i++)
        if (r_colour[i])
            tg_print("\n        [0x%02X] = &" TAG "_colour_%02X,", i, i);
    tg_print("\n    },\n    .copy_lists = {");
    for (unsigned i = 0; i < COPY_LISTS; i++)
        if (r_copy[i])
            tg_print("\n        [%u] = &copy_list_%u,", i, i);
    tg_print("\n    },\n    .vram_lists = {");
    for (unsigned i = 0; i < LISTS; i++)
        if (r_vram[i])
            tg_print("\n        [0x%02X] = { &vram_%02X_busy, &vram_%02X_idle },", i, i, i);
    tg_print("\n    },\n    .start_stages = {");
    tg_print("\n        {");
    for (unsigned i = 0; i < START_STAGE_ENTRIES; i++) {
        tg_print(" ");
        tg_stage_byte(start_stage_off(i));
        tg_print(",");
    }
    tg_print(" },\n        {");
    for (unsigned i = 0; i < START_STAGE_ENTRIES; i++) {
        tg_print(" ");
        tg_stage_byte(start_stage_held(i));
        tg_print(",");
    }
    tg_print(" },\n    },\n    .glyph_strings = {");
    for (unsigned i = 0; i < LISTS; i++)
        if (r_glyph_string[i])
            tg_print("\n        [%u] = &glyph_string_%u,", i, i);
    tg_print("\n    },\n    .glyph_places = {");
    for (unsigned a = 0; a < GLYPH_ARGUMENTS; a++) {
        TileWord t = menu_glyph_place(a);

        tg_print(" { %u, %u },", t.tile, t.word);
    }
    tg_print(" },\n");
    tg_u8_array("glyph_numbers", GLYPH_STEPS, glyph_number);
    tg_u8_array("glyph_frames", GLYPH_ARGUMENTS, glyph_frame);
    tg_u8_array("glyph_sprite_sets", GLYPH_ARGUMENTS, glyph_sprite_set);
    tg_print("};\n");
}

TG_UNIT(tg_menu, "menu_data", "data/menu_data.h", load, emit, false);
