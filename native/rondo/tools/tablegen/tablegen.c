/*
 * tablegen.c: the table generator's core (tablegen.h). Run by tools/extract_assets.py once the assets are written:
 *
 *   tablegen ASSETS_DIR GEN_DIR
 *
 * The engine's asset calls the readers make are stood in for by stdio, from ASSETS_DIR.
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "npce/npce.h"
#include "data/data.h"
#include "data/data_internal.h"
#include "tablegen.h"

void loaded_fill(uint8_t value);        /* read/data/loaded.c */

/* ---- the engine's asset calls, from the assets folder ---- */

#define OPEN_MAX 16
static FILE *open_files[OPEN_MAX];
static const char *assets_dir;

npce_asset npce_asset_open(const char *path)
{
    npce_asset a = { 0 };
    char full[4096];
    FILE *f;

    snprintf(full, sizeof full, "%s/%s", assets_dir, path);
    f = fopen(full, "rb");
    if (!f)
        return a;
    for (uint32_t i = 1; i < OPEN_MAX; i++)
        if (!open_files[i]) {
            open_files[i] = f;
            a.id = i;
            return a;
        }
    fclose(f);
    return a;
}

uint32_t npce_asset_read(npce_asset a, void *data, uint32_t size)
{
    return a.id && a.id < OPEN_MAX && open_files[a.id] ? (uint32_t)fread(data, 1, size, open_files[a.id]) : 0;
}

void npce_asset_close(npce_asset a)
{
    if (a.id && a.id < OPEN_MAX && open_files[a.id]) {
        fclose(open_files[a.id]);
        open_files[a.id] = NULL;
    }
}

/* ---- failing ---- */

void tg_fail(const char *fmt, ...)
{
    va_list ap;

    fprintf(stderr, "tablegen: ");
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
    exit(1);
}

/* ---- contexts ---- */

#define STEPS_MAX 64

/* A scene's steps as LoadSceneScript runs them (system/scene.c): the reads, the bank mappings and the tile copy. Its calls run
   VRAM lists, which write the picture and no bank, so they are not run here. */
void tg_load_scene(unsigned scene)
{
    SceneStep steps[STEPS_MAX];
    unsigned count;
    bool mapped = false;

    if (scene >= SCENES)
        tg_fail("scene %u is not a scene", scene);
    count = scene_steps(scene, steps, STEPS_MAX);
    if (count > STEPS_MAX)
        tg_fail("scene %u has %u steps, more than %u", scene, count, STEPS_MAX);
    for (unsigned i = 0; i < count; i++)
        switch (steps[i].kind) {
        case SCENE_STEP_MAP_BANKS:
            scene_map_banks(scene, i);
            mapped = true;
            break;
        case SCENE_STEP_READ:
            if (!mapped)                /* its place would hang on the scene loaded before */
                tg_fail("scene %u reads before it maps its banks", scene);
            scene_read_step(scene, &steps[i]);
            break;
        case SCENE_STEP_COPY_TILES:
            scene_copy_tiles();
            break;
        default:
            break;
        }
}

/* StageLoad (system/stage_load.c): the character's scene, then the stage's two. */
void tg_load_stage(unsigned index, bool secret, unsigned character, uint8_t fill)
{
    uint8_t base = stage_scene_base(index, secret);

    loaded_fill(fill);
    tg_load_scene(character);
    tg_load_scene((unsigned)(base + character));
    tg_load_scene((unsigned)(base + 2u));
}

/* ---- output ---- */

static char *text;
static size_t text_len, text_cap;

void tg_print(const char *fmt, ...)
{
    va_list ap;
    int n;

    for (;;) {
        size_t room = text_cap - text_len;

        va_start(ap, fmt);
        n = vsnprintf(text ? text + text_len : NULL, room, fmt, ap);
        va_end(ap);
        if (n < 0)
            tg_fail("a print failed");
        if ((size_t)n < room)
            break;
        text_cap = (text_cap + (size_t)n + 1) * 2;
        text = realloc(text, text_cap);
        if (!text)
            tg_fail("out of memory");
    }
    text_len += (size_t)n;
}

/* The unit's text in one context, as a string the caller frees. */
static char *unit_text(const TgUnit *u, unsigned character, uint8_t fill)
{
    char *t;

    text_len = 0;
    if (text)
        text[0] = '\0';
    u->load(character, fill);
    u->emit();
    t = malloc(text_len + 1);
    if (!t)
        tg_fail("out of memory");
    memcpy(t, text ? text : "", text_len);
    t[text_len] = '\0';
    return t;
}

static void write_file(const char *gen_dir, const char *name, const char *header, const char *body)
{
    char path[4096];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s.c", gen_dir, name);
    f = fopen(path, "w");
    if (!f)
        tg_fail("cannot write %s", path);
    fprintf(f, "/* %s.c: written by tools/tablegen from the disc (never edited, never committed). */\n", name);
    fprintf(f, "#include \"%s\"\n\n", header);
    fputs(body, f);
    if (fclose(f) != 0)
        tg_fail("cannot write %s", path);
}

static void run_unit(const TgUnit *u, const char *gen_dir)
{
    const uint8_t fills[2] = { 0x00, 0xA5 };
    char *by_char[2];

    for (unsigned c = 0; c < 2; c++) {
        by_char[c] = unit_text(u, c, fills[0]);
        char *other = unit_text(u, c, fills[1]);

        if (strcmp(by_char[c], other) != 0)
            tg_fail("%s (character %u) reads a byte no load of its context wrote", u->name, c);
        free(other);
    }
    if (!u->by_character) {
        if (strcmp(by_char[0], by_char[1]) != 0)
            tg_fail("%s differs by character", u->name);
        write_file(gen_dir, u->name, u->header, by_char[0]);
    } else {
        tg_fail("%s: a unit by character is not written yet", u->name);
    }
    free(by_char[0]);
    free(by_char[1]);
}

#define UNITS_MAX 256
static const TgUnit *units[UNITS_MAX];
static unsigned unit_count;

void tg_register(const TgUnit *unit)
{
    if (unit_count == UNITS_MAX)
        tg_fail("more than %u units", UNITS_MAX);
    units[unit_count++] = unit;
}

/* tablegen ASSETS_DIR GEN_DIR [NAME...]: every unit, or only those named (gen/<NAME>.c). */
int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: tablegen ASSETS_DIR GEN_DIR [UNIT...]\n");
        return 2;
    }
    assets_dir = argv[1];
    data_load();
    for (int a = 3; a < argc; a++) {
        unsigned i = 0;

        while (i < unit_count && strcmp(units[i]->name, argv[a]) != 0)
            i++;
        if (i == unit_count)
            tg_fail("no unit %s", argv[a]);
    }
    for (unsigned i = 0; i < unit_count; i++) {
        bool wanted = argc == 3;

        for (int a = 3; a < argc && !wanted; a++)
            wanted = strcmp(units[i]->name, argv[a]) == 0;
        if (wanted)
            run_unit(units[i], argv[2]);
    }
    return 0;
}

/* ---- printing helpers ---- */

#define PER_LINE 16

static void array_open(const char *field)
{
    tg_print("    .%s = {", field);
}

static void array_item(unsigned i, const char *fmt, long v)
{
    if (i % PER_LINE == 0)
        tg_print("\n        ");
    else
        tg_print(" ");
    tg_print(fmt, v);
}

static void array_close(void)
{
    tg_print("\n    },\n");
}

void tg_u8_array(const char *field, unsigned count, uint8_t (*at)(unsigned i))
{
    array_open(field);
    for (unsigned i = 0; i < count; i++)
        array_item(i, "0x%02lX,", (long)at(i));
    array_close();
}

void tg_i8_array(const char *field, unsigned count, int8_t (*at)(unsigned i))
{
    array_open(field);
    for (unsigned i = 0; i < count; i++)
        array_item(i, "%ld,", (long)at(i));
    array_close();
}

void tg_u16_array(const char *field, unsigned count, uint16_t (*at)(unsigned i))
{
    array_open(field);
    for (unsigned i = 0; i < count; i++)
        array_item(i, "0x%04lX,", (long)at(i));
    array_close();
}

void tg_i16_array(const char *field, unsigned count, int16_t (*at)(unsigned i))
{
    array_open(field);
    for (unsigned i = 0; i < count; i++)
        array_item(i, "%ld,", (long)at(i));
    array_close();
}

#define LIST_PAIRS_MAX 128              /* a list's step indexes it by (step << 1) in a byte (StepObjectFrames) */
#define OBJECT_BANK_LOW 8u              /* the objects' overlay: bank 8 at $A000, bank 9 at $C000 (object_tables.c overlay_bytes) */

/* A frame list. StepObjectFrames read the pair at (step << 1) in a byte from the list's start, whatever its end mark says: a step
   carried over from a longer list (one changed without the step set back) reads on past the mark. So a list in the loaded banks is
   printed as the 128 pairs from its start, the bytes the original read at every step: the core's two fills prove the context wrote
   them all. The banks are one array, bank after bank, so 256 bytes from a list near a bank's end run on into the next bank's: what the
   original read only where the next window maps the next bank, which is the objects' overlay's two banks (8 then 9); a list that
   runs past any other bank's end fails.
   A list outside the banks (an overlay image a unit reads from the disc: the cutscenes', the after-stage scenes', the ending's, the
   file menu's) is printed to its end mark: their objects each play one list from a cleared object, from step 0, so no step carries
   over (menu/cutscene.c, scene_after_stage.c, ending_objects.c, file_map.c, file_menu.c). */
void tg_frame_list(const char *name, const uint8_t *bytes)
{
    const uint8_t *banks = loaded_bank(0);
    ptrdiff_t place = bytes - banks;
    unsigned pairs = 0;

    if (getenv("TABLEGEN_TRACE"))
        fprintf(stderr, "tablegen: list %s\n", name);
    while (pairs < LIST_PAIRS_MAX && bytes[2u * pairs] != 0)
        pairs++;
    if (pairs == LIST_PAIRS_MAX)
        tg_fail("frame list %s has no end within %u pairs", name, LIST_PAIRS_MAX);
    tg_print("static const FrameHold %s[] = {", name);
    if (place >= 0 && place < (ptrdiff_t)(DATA_BANKS * BANK_BYTES)) {
        unsigned bank = (unsigned)(place / BANK_BYTES);

        if ((unsigned)(place % BANK_BYTES) + 2u * LIST_PAIRS_MAX > BANK_BYTES && bank != OBJECT_BANK_LOW)
            tg_fail("frame list %s's 128 pairs run past the end of bank %u, whose next window is not the next bank", name, bank);
        for (unsigned i = 0; i < LIST_PAIRS_MAX; i++)
            tg_print("%s{ %u, 0x%02X },", i % 8 == 0 ? "\n    " : " ", bytes[2u * i], bytes[2u * i + 1u]);
        tg_print("\n};\n");
        return;
    }
    for (unsigned i = 0; i < pairs; i++)
        tg_print("%s{ %u, 0x%02X },", i % 8 == 0 ? "\n    " : " ", bytes[2u * i], bytes[2u * i + 1u]);
    tg_print("%s{ 0, 0 }\n};\n", pairs % 8 == 0 ? "\n    " : " ");
}

void tg_frame_list_first(const char *name, const uint8_t *bytes, unsigned pairs)
{
    unsigned end = 0;

    while (end < LIST_PAIRS_MAX && bytes[2u * end] != 0)
        end++;
    if (pairs > LIST_PAIRS_MAX || end >= pairs)
        tg_fail("frame list %s: %u pairs do not hold its end mark at %u", name, pairs, end);
    tg_print("static const FrameHold %s[] = {", name);
    for (unsigned i = 0; i < pairs; i++)
        tg_print("%s{ %u, 0x%02X },", i % 8 == 0 ? "\n    " : " ", bytes[2u * i], bytes[2u * i + 1u]);
    tg_print("\n};\n");
}
