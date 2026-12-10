/*
 * gen_sprites.c: the object sprites' tables (src/data/sprite_data.h), for each scene that reads them.
 *
 * The reading is the sprite writer's (data/video_tables.c, read/ copy: sprite_frame_parts, sprite_frame_part, sprite_mirror_x,
 * sprite_least_x, sprite_draw_order): the set table at $01A3 of bank $0A holds a word for each set (at twice the set, in a byte)
 * naming the set's frame table, which holds a word for each frame naming its description (a part count, then five bytes a part);
 * the order table at $01B5 holds a word for each stage value naming its draw order ($58 bytes). A word names a place in the window
 * the frame maps at it: $6000 bank 0, $8000 bank $0A, $A000 bank 7; any other word names nothing (no parts, no order).
 *
 * Context: a scene that reads the low half of bank $0A, where the tables lie (a scene reads it whole or not at all: the generator
 * fails on a part), alone over banks of a fill; a stage's third scene after the character's scene and the stage's scene for the
 * character, as StageLoad loads them, for each character; the boss rush's scene ($5E, which only stage $0C's boss rush asks for:
 * object/stage12_more.c, system/stage_modes.c) after that stage's three, for each character, as its set table points at the
 * character's frames those left. Each is decoded over two fills: a set pointer, a frame pointer, a description or a draw order whose
 * bytes differ between them was not written by the context, and is printed unknown.
 */
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "tablegen.h"

#define SPRITE_BANK 0x0Au
#define WINDOW_6000 0x6000u
#define WINDOW_8000 0x8000u
#define WINDOW_A000 0xA000u
#define BANK_6000 0x00u
#define BANK_A000 0x07u
#define MIRROR_TABLE 0x19Fu
#define X_MIN_TABLE 0x1A1u
#define SET_TABLE 0x1A3u
#define ORDER_TABLE 0x1B5u
#define TABLES_END (ORDER_TABLE + 0x100u)
#define LOW_HALF 0x1000u
#define PART_BYTES 5u
#define SETS 128u
#define FRAMES 256u
#define ORDERS 128u
#define ORDER_BYTES 0x58u
#define FILLS 2u
#define BOSS_SCENE 0x5Eu                /* system/stage_modes.c SCENE_BOSS: loaded over a stage's scenes */
#define BOSS_STAGE 12u                  /* the stage whose boss rush loads it: $0C, not a secret stage */

void loaded_fill(uint8_t value);        /* read/data/loaded.c */

static uint8_t core_fill;

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    core_fill = fill;
}

/* ---- the context ---- */

static bool third_scene_of(unsigned scene, unsigned *index, bool *secret)
{
    for (unsigned s = 0; s < 2; s++)
        for (unsigned i = 0; i < (s ? SECRET_STAGES : STAGES); i++)
            if ((unsigned)stage_scene_base(i, s != 0) + 2u == scene) {
                *index = i;
                *secret = s != 0;
                return true;
            }
    return false;
}

/* The scenes a scene is loaded over: none, the stage's first two (its third scene), or all three (the boss rush's scene). */
typedef enum Over {
    OVER_NONE,
    OVER_STAGE_TWO,
    OVER_STAGE
} Over;

static Over over_of(unsigned scene, unsigned *index, bool *secret)
{
    if (scene == BOSS_SCENE) {
        *index = BOSS_STAGE;
        *secret = false;
        return OVER_STAGE;
    }
    return third_scene_of(scene, index, secret) ? OVER_STAGE_TWO : OVER_NONE;
}

static const uint8_t fills[FILLS] = { 0x00, 0xA5 };
static uint8_t image[FILLS][3][BANK_BYTES];     /* banks 0, 7 and $0A after the context, by fill */

static void load_context(unsigned scene, unsigned character, Over over, unsigned index, bool secret)
{
    for (unsigned f = 0; f < FILLS; f++) {
        if (over == OVER_STAGE) {
            tg_load_stage(index, secret, character, (uint8_t)(fills[f] ^ core_fill));
        } else {
            loaded_fill((uint8_t)(fills[f] ^ core_fill));
            if (over == OVER_STAGE_TWO) {
                tg_load_scene(character);
                tg_load_scene((unsigned)(stage_scene_base(index, secret) + character));
            }
        }
        tg_load_scene(scene);
        memcpy(image[f][0], loaded_bank(BANK_6000), BANK_BYTES);
        memcpy(image[f][1], loaded_bank(BANK_A000), BANK_BYTES);
        memcpy(image[f][2], loaded_bank(SPRITE_BANK), BANK_BYTES);
    }
}

/* A place in the three banks: which (0 bank 0, 1 bank 7, 2 bank $0A) and the offset; `which` 3 for none. */
typedef struct Place {
    unsigned which, offset;
} Place;

static Place pointed(unsigned word)
{
    Place p = { 3, 0 };

    if (word >= WINDOW_6000 && word < WINDOW_6000 + BANK_BYTES)
        p = (Place){ 0, word - WINDOW_6000 };
    else if (word >= WINDOW_8000 && word < WINDOW_8000 + BANK_BYTES)
        p = (Place){ 2, word - WINDOW_8000 };
    else if (word >= WINDOW_A000 && word < WINDOW_A000 + BANK_BYTES)
        p = (Place){ 1, word - WINDOW_A000 };
    return p;
}

/* The byte at a place `ahead` bytes on, in fill `f` (inside its bank: callers check with written first). */
static uint8_t byte_at(unsigned f, Place p, unsigned ahead)
{
    if (p.offset + ahead >= BANK_BYTES)
        tg_fail("a sprite table read past its bank (%u, %04X + %u)", p.which, p.offset, ahead);
    return image[f][p.which][p.offset + ahead];
}

/* Bytes at a place written by the context: inside its bank and the same in both fills. A read past a bank's end ran on into the
   next bank of the original's RAM, which is not one of the three: such an entry is unknown. */
static bool written(Place p, unsigned ahead, unsigned count)
{
    if (p.offset + ahead + count > BANK_BYTES)
        return false;
    for (unsigned i = 0; i < count; i++)
        if (byte_at(0, p, ahead + i) != byte_at(1, p, ahead + i))
            return false;
    return true;
}

static unsigned word_at(Place p, unsigned ahead)
{
    return (unsigned)(byte_at(0, p, ahead) | byte_at(0, p, ahead + 1u) << 8);
}

/* ---- printing, each content once in the file ---- */

typedef struct Seen {
    char *text;
    char name[32];
} Seen;
static Seen *seen;
static unsigned seen_count, seen_room, names;

static void seen_reset(void)
{
    for (unsigned i = 0; i < seen_count; i++)
        free(seen[i].text);
    seen_count = 0;
    names = 0;
}

/* The array whose type and initializer are `decl` and `body`, as its place in `seen` (its name is seen[place].name, good until the
   next call): one printed before with the same text, or a new one, printed now. */
static unsigned array_named(const char *decl, const char *body)
{
    size_t n = strlen(decl) + strlen(body) + 2;
    char *text = malloc(n);

    if (!text)
        tg_fail("out of memory");
    snprintf(text, n, "%s|%s", decl, body);
    for (unsigned i = 0; i < seen_count; i++)
        if (strcmp(seen[i].text, text) == 0) {
            free(text);
            return i;
        }
    if (seen_count == seen_room) {
        seen_room = seen_room ? 2u * seen_room : 256u;
        seen = realloc(seen, seen_room * sizeof *seen);
        if (!seen)
            tg_fail("out of memory");
    }
    seen[seen_count].text = text;
    snprintf(seen[seen_count].name, sizeof seen[seen_count].name, "sprite_a%u", names++);
    tg_print("static const %s %s[] = {%s\n};\n", decl, seen[seen_count].name, body);
    return seen_count++;
}

/* A growing string. */
typedef struct Text {
    char *s;
    size_t len, cap;
} Text;

static void text_str(Text *t, const char *piece)
{
    size_t n = strlen(piece);

    if (t->len + n + 1 > t->cap) {
        t->cap = (t->cap + n + 1) * 2;
        t->s = realloc(t->s, t->cap);
        if (!t->s)
            tg_fail("out of memory");
    }
    memcpy(t->s + t->len, piece, n + 1);
    t->len += n;
}

/* ---- one context's tables ---- */

/* The frame `frame` of the set whose frame table is at `frames`: printed into `t` as a SpriteFrame initializer. */
static void frame_text(Text *t, Place frames, unsigned frame)
{
    static const char unknown[] = "\n    { 0, 0, NULL },", none[] = "\n    { 1, 0, NULL },";
    Text parts = { 0 };
    char line[96];
    Place d;
    unsigned count, place;

    if (!written(frames, 2u * frame, 2)) {
        text_str(t, unknown);
        return;
    }
    d = pointed(word_at(frames, 2u * frame));
    if (d.which == 3) {
        text_str(t, none);
        return;
    }
    if (!written(d, 0, 1)) {
        text_str(t, unknown);
        return;
    }
    count = byte_at(0, d, 0);
    if (!written(d, 1, count * PART_BYTES)) {
        text_str(t, unknown);
        return;
    }
    if (count == 0) {
        text_str(t, none);
        return;
    }
    for (unsigned i = 0; i < count; i++) {
        unsigned at = 1u + i * PART_BYTES;

        unsigned flags = byte_at(0, d, at), pattern = byte_at(0, d, at + 3u), attribute = byte_at(0, d, at + 4u);
        unsigned pattern_high = (attribute & 0x70u) >> 4;

        /* flags: bit 0 wide, bit 3 mirrored across, bits 4-5 height code, bit 7 mirrored down; attribute: bit 7 in front, bits 4-6 the
           pattern's bits 8-10, bits 0-3 the palette; the cell is the 11-bit pattern halved (bit 0 is not part of the cell), 9 bits. */
        snprintf(line, sizeof line, "\n    { %u, %u, %u, %u, %d, %d, 0x%03X, %u, %u, %u },", flags & 1u, (flags >> 3) & 1u,
                 (flags >> 7) & 1u, (flags >> 4) & 3u, (int)(int8_t)byte_at(0, d, at + 1u), (int)(int8_t)byte_at(0, d, at + 2u),
                 ((pattern | pattern_high << 8) >> 1) & 0x1FFu, pattern_high, (attribute >> 7) & 1u, attribute & 0xFu);
        text_str(&parts, line);
    }
    place = array_named("SpritePart", parts.s);         /* before indexing `seen`, which the call may move */
    snprintf(line, sizeof line, "\n    { 1, %u, %s },", count, seen[place].name);
    free(parts.s);
    text_str(t, line);
}

/* Prints the context's SpriteTables as `name`. */
static void tables(const char *name)
{
    Place table = { 2, 0 };
    int set_arrays[SETS];               /* places in `seen`, -1 none */
    bool set_known[SETS];
    int order_arrays[ORDERS];
    int order_state[ORDERS];            /* 0 unknown, 1 none, 2 an order */

    for (unsigned s = 0; s < SETS; s++) {
        Place frames;
        Text t = { 0 };

        set_arrays[s] = -1;
        set_known[s] = written(table, SET_TABLE + 2u * s, 2);
        if (!set_known[s])
            continue;
        frames = pointed(word_at(table, SET_TABLE + 2u * s));
        if (frames.which == 3)
            continue;
        for (unsigned f = 0; f < FRAMES; f++)
            frame_text(&t, frames, f);
        set_arrays[s] = (int)array_named("SpriteFrame", t.s);
        free(t.s);
    }
    for (unsigned v = 0; v < ORDERS; v++) {
        Place o;
        Text t = { 0 };

        order_arrays[v] = -1;
        order_state[v] = 0;
        if (!written(table, ORDER_TABLE + 2u * v, 2))
            continue;
        o = pointed(word_at(table, ORDER_TABLE + 2u * v));
        if (o.which == 3) {
            order_state[v] = 1;
            continue;
        }
        if (!written(o, 0, ORDER_BYTES))
            continue;
        for (unsigned i = 0; i < ORDER_BYTES; i++) {
            char piece[16];

            snprintf(piece, sizeof piece, "%s0x%02X,", i % 16 == 0 ? "\n    " : " ", byte_at(0, o, i));
            text_str(&t, piece);
        }
        order_arrays[v] = (int)array_named("uint8_t", t.s);
        order_state[v] = 2;
        free(t.s);
    }
    tg_print("static const SpriteTables %s = {\n    .sets = {", name);
    for (unsigned s = 0; s < SETS; s++)
        if (set_arrays[s] >= 0)
            tg_print("\n        [%u] = %s,", s, seen[set_arrays[s]].name);
    tg_print("\n    },\n    .set_known = {");
    for (unsigned s = 0; s < SETS; s++)
        tg_print("%s%u,", s % 32 == 0 ? "\n        " : " ", set_known[s] ? 1u : 0u);
    if (!written(table, MIRROR_TABLE, 4))
        tg_fail("%s: the mirror and least X tables were not written", name);
    tg_print("\n    },\n    .mirror_x = { 0x%02X, 0x%02X },\n    .least_x = { 0x%02X, 0x%02X },\n    .orders = {",
             byte_at(0, table, MIRROR_TABLE), byte_at(0, table, MIRROR_TABLE + 1u), byte_at(0, table, X_MIN_TABLE),
             byte_at(0, table, X_MIN_TABLE + 1u));
    for (unsigned v = 0; v < ORDERS; v++)
        if (order_state[v] == 1)
            tg_print("\n        [%u] = { 1, NULL },", v);
        else if (order_state[v] == 2)
            tg_print("\n        [%u] = { 1, %s },", v, seen[order_arrays[v]].name);
    tg_print("\n    },\n};\n\n");
}

/* Whether the context wrote the low half of bank $0A: all of it (true), none of it (false); a part fails. */
static bool reads_tables(unsigned scene)
{
    Place table = { 2, 0 };
    unsigned same = 0;

    for (unsigned i = 0; i < LOW_HALF; i++)
        same += written(table, i, 1);
    if (same == LOW_HALF)
        return true;
    for (unsigned i = MIRROR_TABLE; i < TABLES_END; i++)
        if (written(table, i, 1))
            tg_fail("scene %u writes part of the sprite tables' half of bank $0A", scene);
    return false;
}

static void emit(void)
{
    bool has[SCENES][2];

    seen_reset();
    for (unsigned scene = 0; scene < SCENES; scene++) {
        unsigned index = 0;
        bool secret = false;
        Over over = over_of(scene, &index, &secret);

        for (unsigned c = 0; c < 2; c++) {
            char name[32];

            has[scene][c] = false;
            if (c == 1 && over == OVER_NONE)
                continue;
            load_context(scene, c, over, index, secret);
            if (!reads_tables(scene))
                continue;
            snprintf(name, sizeof name, "sprite_scene_%02X_c%u", scene, c);
            tables(name);
            has[scene][c] = true;
        }
    }
    tg_print("const SpriteTables *const sprite_tables_by_scene[SPRITE_SCENES][2] = {\n");
    for (unsigned scene = 0; scene < SCENES; scene++)
        if (has[scene][0])
            tg_print("    [0x%02X] = { &sprite_scene_%02X_c0, &sprite_scene_%02X_c%u },\n", scene, scene, scene,
                     has[scene][1] ? 1u : 0u);
    tg_print("};\n");
}

TG_UNIT(tg_sprites, "sprite_data", "data/sprite_data.h", load, emit, false);
