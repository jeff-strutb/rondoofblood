/*
 * gen_file_menu.c: the file menu's tables (src/data/file_menu_data.h), read with the extraction readers
 * (read/data/file_menu_tables.c).
 *
 * Context (METHOD.md rule 1): the tables are in the front end's overlay, scene 4 (system/start.c scene_load_at_start(SCENE_MENU_A),
 * system/stage_load.c SCENE_MENU_A 4): its first read (sectors $C1 to $C8, run at $8000) and its third read (sectors $D5 to $E0,
 * whose last 8 KB the original mapped at $A000). The extraction readers read those two reads themselves, by the scene's steps
 * (file_menu_tables_load: scene_steps, scene_read), not through the banks, so no scene is loaded here and the fill does not reach
 * them; the unit's two fills still compare, and a byte the two reads did not write would show as a difference there.
 */
#include <stdlib.h>
#include <string.h>

#include "data/file_menu_tables.h"
#include "tablegen.h"

/* The array lengths of src/data/file_menu_data.h (the generated file asserts them, so a change there stops the build). */
#define TEXT_ROWS 15u
#define COLOUR_ROWS 13u
#define PERCENT_ROWS 12u
#define CURSOR_PLACE_BYTES 124u         /* CURSOR_PLACES_AT $AD1F: 31 values of four bytes; the next byte, $A5, is code (checked against the disc: assets/data/s*.bin) */
/* CURSOR_MENUS (6) is the read copy's: CURSOR_FIRST_ITEMS_AT $9CBE and CURSOR_LAST_ITEMS_AT $9CC4 hold six bytes each, the second followed by code */
#define TEXT_PALETTES 2u
#define FACES 13u
#define OBJECT_LISTS 8u
#define PORTRAIT_LISTS 4u               /* the start arguments 0 to 3 (PORTRAIT_LISTS_AT $BC90 to FLASH_LISTS_AT $BC98: four words) */
#define ITEMS 8u
#define SLOTS 3u
#define NAME_CHARACTERS 8u
#define GRID_ROWS 5u
#define MESSAGES 4u
#define POSITIONS 13u
#define MARKS 14u
#define NEIGHBOUR_DIRECTIONS 6u
#define NAME_GRID 81u                   /* NAME_GRID_AT $9645 to NAME_COLUMN_PLACES_AT $9696; the page forms at most index 40 */
#define PATH_LISTS 56u                  /* MAP_PATH_LISTS_AT $B1CA to MAP_NAMES_AT $B23A: 0x70 bytes, 56 words */
#define TEXT_CODES_MAX 256u             /* a text longer than this has no end in the bytes */
#define OBJECTS_MAX 64u
#define NAME_TILES 12u                  /* an entry's name: ENTRY_NAME_TILES */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t cleared_offset(unsigned i) { return file_menu_cleared_offset(i); }
static uint8_t cleared_mask(unsigned i) { return file_menu_cleared_mask(i); }
/* The cursor's places by the byte index the reader forms: index 2 * (2 * value + cursor) + axis, in a byte: the value's low six
   bits, the cursor and the axis make all 256 (file_cursor.c set_cursor_target, SetCursorTarget's table of places by value and cursor). */
static uint8_t cursor_place(unsigned i) { return file_menu_cursor_place(i >> 2, (i >> 1) & 1u, i & 1u); }
static uint8_t cursor_frame(unsigned i) { return file_menu_cursor_frame(i); }
static uint8_t cursor_first_item(unsigned i) { return file_menu_cursor_first_item(i); }
static uint8_t cursor_last_item(unsigned i) { return file_menu_cursor_last_item(i); }
static uint8_t cursor_first_item_past(unsigned i) { return file_menu_cursor_first_item(CURSOR_MENUS + i); }
static uint8_t cursor_last_item_past(unsigned i) { return file_menu_cursor_last_item(CURSOR_MENUS + i); }
static uint8_t text_palette(unsigned i) { return file_menu_text_palette(i); }
static uint8_t bought_mask(unsigned i) { return file_menu_bought_mask(i); }
static uint8_t entry_offset(unsigned i) { return file_menu_entry_offset(i); }
static uint8_t entry_mask(unsigned i) { return file_menu_entry_mask(i); }
/* The extraction reader gives the price as the disc holds it, packed decimal (a nibble a digit, the low nibble the units); the game
   holds the number. Every nibble of every entry must be a digit. */
static uint16_t record_price(unsigned i)
{
    unsigned bcd = file_menu_record_score(i);
    unsigned value = 0;

    for (unsigned place = 1; bcd != 0; bcd >>= 4, place *= 10u) {
        if ((bcd & 0x0Fu) > 9u)
            tg_fail("record price %u is not packed decimal ($%04X)", i, file_menu_record_score(i));
        value += (bcd & 0x0Fu) * place;
    }
    return (uint16_t)value;
}
static uint8_t list_by_item(unsigned i) { return file_menu_list_by_item(i); }
static uint8_t kind_by_item(unsigned i) { return file_menu_kind_by_item(i); }
static uint8_t picture_by_character(unsigned i) { return file_menu_picture_by_character(i); }
static uint8_t cursor_by_item(unsigned i) { return file_menu_cursor_by_item(i); }
static uint8_t name_grid(unsigned i) { return file_menu_name_grid(i); }
static uint8_t name_column_place(unsigned i) { return file_menu_name_column_place(i); }
static uint8_t name_row_place(unsigned i) { return file_menu_name_row_place(i); }
static uint8_t name_cheat(unsigned i) { return file_menu_name_cheat(i); }
static uint8_t music_track(unsigned i) { return file_menu_music_track(i); }
static uint8_t portrait_x(unsigned i) { return file_menu_portrait_x(i); }
static uint8_t mark_x(unsigned i) { return file_menu_mark_x(i); }
static uint8_t shop_stage(unsigned i) { return file_menu_shop_stage(i); }
static uint8_t map_x(unsigned i) { return file_menu_map_x(i); }
static uint8_t map_y(unsigned i) { return file_menu_map_y(i); }
static uint8_t map_path(unsigned i) { return file_menu_map_path(i); }
static uint8_t map_path_x(unsigned i) { return file_menu_map_path_x(i); }
static uint8_t map_path_y(unsigned i) { return file_menu_map_path_y(i); }
static uint8_t map_link(unsigned i) { return file_menu_map_link(i); }
static uint8_t map_blink_frame(unsigned i) { return file_menu_map_blink_frame(i); }

/* ---- places ---- */
static void print_places(const char *field, unsigned count, MapPlace (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        MapPlace p = at(i);

        tg_print("%s{ %u, %u },", i % 4 == 0 ? "\n        " : " ", p.column, p.row);
    }
    tg_print("\n    },\n");
}

/* The text rows: row 0 to 14, the rows of the slot lists and commands (file_draw.c menu_draw_slot_name, menu_blank_text_row; the callers
   in file_menu.c, file_pages.c, file_map.c pass: a slot 0 to 2; slot + 2 and slot + 6 and slot + 8 for the slots 1 to 3, 0 to 2 and 1 to
   3 (the pick/copy pages' loops); the picked slot's cursor value 9 to 11 less 6 and less 6 again; g.save_slot + 6 and + 12, the save
   slot being 0 to 2; erase_start's 3 + (cursor value 9 to 11 - 9)), so 0 to 14. */
static MapPlace text_row_place(unsigned i) { return file_menu_text_row_place(i); }
/* The colour rows (file_draw.c menu_recolor_text_row): 3, 4, 5 and 6 as constants, a slot 0 to 2, a picked slot's value 9 to 11 less 2,
   slot + 9 and slot + 6 for the slots 1 to 3, so 0 to 12. */
static MapPlace text_colour_place(unsigned i) { return file_menu_text_colour_place(i); }
/* The percentage rows (menu_draw_slot_percent): a slot 0 to 2, slot + 8 for the slots 1 to 3 (9 to 11), g.save_slot + 6 (6 to 8). */
static MapPlace percent_place(unsigned i) { return file_menu_percent_place(i); }
static MapPlace entry_place(unsigned i) { return file_menu_entry_place(i); }

/* ---- texts and lists ---- */

/* A text's glyph codes as menu_draw_glyph_text's pairs read them (file_text.c, DrawGlyphText): the four header bytes, then pairs
   of codes, each pair a first glyph and a second glyph or a zero byte (which blanks the second and ends the string, as it does
   the loop's test), until a zero byte where a first glyph's code would begin. */
static unsigned text_codes(const uint8_t *string, uint16_t *codes)
{
    unsigned count = 0;

    string += 4;
    while (*string != 0) {
        if (count + 2u > TEXT_CODES_MAX)
            tg_fail("a menu text has no end within %u glyphs", TEXT_CODES_MAX);
        codes[count++] = (uint16_t)(string[0] << 8 | string[1]);
        string += 2;
        if (string[0] == 0)
            break;
        codes[count++] = (uint16_t)(string[0] << 8 | string[1]);
        string += 2;
    }
    return count;
}

/* A text's codes as a static array named `name`_codes; the text's record, which holds the place, the count and the array, is
   printed in the struct (text_record). */
static void print_text_codes(const char *name, const uint8_t *string)
{
    uint16_t codes[TEXT_CODES_MAX];
    unsigned count = text_codes(string, codes);

    tg_print("static const uint16_t %s_codes[] = {", name);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s0x%04X,", i % 8 == 0 ? "\n    " : " ", codes[i]);
    if (count == 0)
        tg_print(" 0");
    tg_print("\n};\n");
    tg_glyph_sources(name, codes, count);
}

static void text_record(const char *name, const uint8_t *string)
{
    uint16_t codes[TEXT_CODES_MAX];
    unsigned count = text_codes(string, codes);
    MapPlace map;
    TileWord tile;

    (void)file_menu_glyph_text(string, &map, &tile);
    tg_check_text_tiles("menu text", tile.tile, count);
    tg_print("{ { %u, %u }, { %u, %u }, %u, %s_codes, %s_sources }", map.column, map.row, tile.tile, tile.word, count, name, name);
}

/* The object lists the menu starts (file_draw.c menu_place_object_list): 0 (open_start, file_map.c), 3 and 5 (OBJECTS_SLOT_DATA and
   OBJECTS_SLOT_NEW, which kind falls back to when file_menu_kind_by_item is 0, and file_map.c's by the slot's first byte), 4
   (OBJECTS_SELECTED_FILE), 6 (OBJECTS_MARK) and 7 (OBJECTS_RECORDS) in file_list_draw, and file_slide_draw's kind: the table's value
   by the chosen item, which is 1 to 7 (menu_event_set sets only the events 1 to 7 and the picked slot 1 to 3; file_menu.c open_pick
   makes an event's item the chosen one), when it is not 0. */
static bool object_list_reached(unsigned list)
{
    if (list == 0 || list == 3 || list == 4 || list == 5 || list == 6 || list == 7)
        return true;
    for (unsigned item = 1; item < ITEMS; item++)
        if (file_menu_kind_by_item(item) == list)
            return true;
    return false;
}

static void object_list_check(void)
{
    for (unsigned item = 1; item < ITEMS; item++)
        if (file_menu_kind_by_item(item) >= OBJECT_LISTS)
            tg_fail("the kind by item %u is object list %u, past the %u lists of the schema", item, file_menu_kind_by_item(item),
                    OBJECT_LISTS);
}

static void print_object_list(unsigned list)
{
    const uint8_t *p = file_menu_object_list(list);
    unsigned count = 0;

    tg_print("static const FileMenuObject object_list_%u_objects[] = {", list);
    for (const uint8_t *q = p + 2; q[0] != 0; q += 3, count++) {
        if (count == OBJECTS_MAX)
            tg_fail("object list %u has no end within %u objects", list, OBJECTS_MAX);
        tg_print("%s{ 0x%04X, 0x%04X, 0x%02X },", count % 4 == 0 ? "\n    " : " ", q[0] | p[1] << 8, q[1], q[2]);
    }
    if (count == 0)
        tg_print(" { 0, 0, 0 }");
    tg_print("\n};\n");
    tg_print("static const FileMenuObjectList object_list_%u = { 0x%02X, %u, object_list_%u_objects };\n", list, p[0], count,
             list);
}

/* The start arguments of the character picture (object $33): the slot's character 0 or 1 (menu_slot_pictures, the swap in file_menu.c,
   both from g.menu_slot_character, which is set to 0, copied, or xored with 1), then +2 while it turns (animate_character_portrait
   stores arg + 2) and -2 when it rests: 0 to 3. */
static bool portrait_reached(unsigned arg)
{
    return arg < 4u;
}

/* The paths a position has (file_map.c place_map_path puts file_menu_map_path(position) in the path object's start argument, which
   animate_map_path reads: the positions 0 to 12, the slot's progress or a cleared neighbour (menu_slot_cleared tests below 13)). */
static bool path_reached(unsigned path)
{
    if (path == 0)
        return false;
    for (unsigned position = 0; position < POSITIONS; position++)
        if (file_menu_map_path(position) == path)
            return true;
    return false;
}

static void lists(void)
{
    char name[64];

    for (unsigned position = 0; position < POSITIONS; position++)
        if (file_menu_map_path(position) >= PATH_LISTS)
            tg_fail("position %u has path %u, past the %u path lists", position, file_menu_map_path(position), PATH_LISTS);

    object_list_check();
    for (unsigned list = 0; list < OBJECT_LISTS; list++)
        if (object_list_reached(list))
            print_object_list(list);
    for (unsigned arg = 0; arg < PORTRAIT_LISTS; arg++)
        if (portrait_reached(arg)) {
            snprintf(name, sizeof name, "portrait_list_%u", arg);
            tg_frame_list(name, file_menu_portrait_list(arg));
        }
    for (unsigned i = 0; i < 2; i++) {
        snprintf(name, sizeof name, "flash_list_%u", i);
        tg_frame_list(name, file_menu_flash_list(i));
    }
    tg_frame_list("map_cursor_list", file_menu_map_cursor_list());
    for (unsigned path = 0; path < PATH_LISTS; path++)
        if (path_reached(path)) {
            snprintf(name, sizeof name, "map_path_list_%u", path);
            tg_frame_list(name, file_menu_map_path_list(path));
        }
    /* The texts: a mark by the slot's music (0 to 12: set to 0, stepped with a wrap at MUSIC_CHOICES, copied), the four messages
       (0 and 1 by the continue choice, 2 and 3 are MESSAGE_FIRST_EXTRA and the next, file_notice.c), a position's name and the text
       of its character (the positions 0 to 12, the characters 0 and 1). */
    for (unsigned i = 0; i < MUSIC_CHOICES; i++) {
        snprintf(name, sizeof name, "mark_text_%u", i);
        print_text_codes(name, file_menu_mark_text(i));
    }
    for (unsigned i = 0; i < MESSAGES; i++) {
        snprintf(name, sizeof name, "message_%u", i);
        print_text_codes(name, file_menu_message(i));
    }
    for (unsigned i = 0; i < POSITIONS; i++) {
        snprintf(name, sizeof name, "map_name_%u", i);
        print_text_codes(name, file_menu_map_name(i));
        for (unsigned c = 0; c < 2; c++) {
            snprintf(name, sizeof name, "map_text_%u_%u", c, i);
            print_text_codes(name, file_menu_map_text(c, i));
        }
    }
}

/* ---- glyphs and names ---- */
static void print_glyph(FileMenuGlyph which)
{
    const uint8_t *g = file_menu_glyph_table(which);

    tg_print("        {{");
    for (unsigned row = 0; row < 16; row++)
        tg_print("%s{ 0x%02X, 0x%02X },", row % 4 == 0 ? "\n            " : " ", g[2 * row], g[2 * row + 1]);
    tg_print("\n        }},\n");
}

static void print_name(const uint8_t *tiles)
{
    tg_print("{{");
    for (unsigned i = 0; i < NAME_TILES; i++)
        tg_print(" 0x%02X,", tiles[i]);
    tg_print(" }}");
}

static void print_asserts(void)
{
    tg_print("_Static_assert(FILE_MENU_TEXT_ROWS == %uu && FILE_MENU_COLOUR_ROWS == %uu && FILE_MENU_PERCENT_ROWS == %uu, \"rows\");\n",
             TEXT_ROWS, COLOUR_ROWS, PERCENT_ROWS);
    tg_print("_Static_assert(FILE_MENU_TEXT_PALETTES == %uu && FILE_MENU_FACES == %uu && FILE_MENU_OBJECT_LISTS == %uu, \"sets\");\n",
             TEXT_PALETTES, FACES, OBJECT_LISTS);
    tg_print("_Static_assert(FILE_MENU_PORTRAIT_LISTS == %uu && FILE_MENU_ITEMS == %uu && FILE_MENU_SLOTS == %uu, \"lists\");\n",
             PORTRAIT_LISTS, ITEMS, SLOTS);
    tg_print("_Static_assert(FILE_MENU_NAME_CHARACTERS == %uu && FILE_MENU_GRID_ROWS == %uu && FILE_MENU_MESSAGES == %uu, \"names\");\n",
             NAME_CHARACTERS, GRID_ROWS, MESSAGES);
    tg_print("_Static_assert(FILE_MENU_POSITIONS == %uu && FILE_MENU_MARKS == %uu && FILE_MENU_NEIGHBOUR_DIRECTIONS == %uu, \"map\");\n",
             POSITIONS, MARKS, NEIGHBOUR_DIRECTIONS);
    tg_print("_Static_assert(FILE_MENU_PATH_LISTS == %uu, \"paths\");\n", PATH_LISTS);
    tg_print("_Static_assert(FILE_MENU_CURSOR_PLACE_BYTES == %uu && FILE_MENU_CURSOR_MENUS == %uu, \"cursor\");\n", CURSOR_PLACE_BYTES, CURSOR_MENUS);
    tg_print("_Static_assert(CLEARED_ITEMS == %uu && MUSIC_CHOICES == %uu && RECORD_ENTRIES == %uu && MAP_POSITIONS == %uu, \"counts\");\n",
             (unsigned)CLEARED_ITEMS, (unsigned)MUSIC_CHOICES, (unsigned)RECORD_ENTRIES, (unsigned)MAP_POSITIONS);
}

static void emit(void)
{
    char name[64];

    print_asserts();
    lists();
    tg_print("\nconst FileMenuData file_menu_data = {\n");

    /* what a slot has done: the items 0 to 12 (file_slots.c slot_last_cleared's loop to DISPLAYED_ITEMS 13) */
    tg_u8_array("cleared_offsets", CLEARED_ITEMS, cleared_offset);
    tg_u8_array("cleared_masks", CLEARED_ITEMS, cleared_mask);
    tg_u8_array("cursor_places", CURSOR_PLACE_BYTES, cursor_place);
    /* the cursor's picture: index 0 to 3, a Y below BELOW_PLACE or not and the objects 0 and 1 or 3 up (file_cursor.c glide_cursor) */
    tg_u8_array("cursor_frames", 4, cursor_frame);
    /* the cursor's first and last items: file_cursor.c menu_cursor_move_by_pad indexes them by the menu, then by the byte the
       move left (index = (value << 1 | 1) << 1, in a byte), so every byte */
    tg_u8_array("cursor_first_items", CURSOR_MENUS, cursor_first_item);
    tg_u8_array("cursor_first_items_past", 256u - CURSOR_MENUS, cursor_first_item_past);
    tg_u8_array("cursor_last_items", CURSOR_MENUS, cursor_last_item);
    tg_u8_array("cursor_last_items_past", 256u - CURSOR_MENUS, cursor_last_item_past);
    print_places("text_row_places", TEXT_ROWS, text_row_place);
    print_places("text_colour_places", COLOUR_ROWS, text_colour_place);
    print_places("percent_places", PERCENT_ROWS, percent_place);
    /* the palette by index: 0 and 1 only (every menu_recolor_text_row call passes 0, 1, SLOT_COMMAND_PALETTE_ON (1), or a 0/1 flag) */
    tg_u8_array("text_palettes", TEXT_PALETTES, text_palette);
    /* the face of a slot: its progress, 0 to 12 (slot_last_cleared finds an item below 13 and file_map.c moves only to a cleared
       position below 13) */
    tg_print("    .face_tiles = {");
    for (unsigned face = 0; face < FACES; face++)
        tg_print("%s{ 0x%02X, 0x%02X },", face % 4 == 0 ? "\n        " : " ", file_menu_face_tile(face, 0), file_menu_face_tile(face, 1));
    tg_print("\n    },\n    .object_lists = {");
    for (unsigned list = 0; list < OBJECT_LISTS; list++)
        if (object_list_reached(list))
            tg_print("\n        [%u] = &object_list_%u,", list, list);
    tg_print("\n    },\n    .portrait_lists = {");
    for (unsigned arg = 0; arg < PORTRAIT_LISTS; arg++)
        if (portrait_reached(arg))
            tg_print("\n        [%u] = portrait_list_%u,", arg, arg);
    tg_print("\n    },\n    .flash_lists = { flash_list_0, flash_list_1 },\n    .glyphs = {\n");
    print_glyph(GLYPH_FIRST);
    print_glyph(GLYPH_C9);
    print_glyph(GLYPH_72);
    print_glyph(GLYPH_E081);
    tg_print("    },\n    .mark_texts = {\n");
    for (unsigned i = 0; i < MUSIC_CHOICES; i++) {
        snprintf(name, sizeof name, "mark_text_%u", i);
        tg_print("        ");
        text_record(name, file_menu_mark_text(i));
        tg_print(",\n");
    }
    tg_print("    },\n");
    /* the prices (numbers): entry 0 to 14 (file_pages.c: the record list 0 to 13, the price line's entry 14, the shop's entries 0 to 13 and row
       7's 14) */
    tg_u16_array("record_prices", RECORD_ENTRIES + 1, record_price);
    /* the flag pair of an entry: entries 0 to 12 (the 13th is a bit of the slot's first byte, file_pages.c ENTRY_LAST_SPECIAL) */
    tg_u8_array("entry_offsets", RECORD_ENTRIES - 1, entry_offset);
    tg_u8_array("entry_masks", RECORD_ENTRIES - 1, entry_mask);
    tg_u8_array("bought_masks", RECORD_ENTRIES + 1, bought_mask);
    print_places("entry_places", RECORD_ENTRIES, entry_place);
    tg_print("    .entry_names = {\n");
    for (unsigned entry = 0; entry < RECORD_ENTRIES; entry++) {
        tg_print("        ");
        print_name(file_menu_entry_name(entry));
        tg_print(",\n");
    }
    tg_print("    },\n    .unknown_name = ");
    print_name(file_menu_unknown_name());
    tg_print(",\n");
    /* by the chosen item: 1 to 7 (menu_event_set sets the events 1 to 7 and the slots 1 to 3; open_pick takes an event's item), and 0 */
    tg_u8_array("list_by_item", ITEMS, list_by_item);
    tg_u8_array("kind_by_item", ITEMS, kind_by_item);
    /* by the slot's character: 0 or 1 (it is set to 0, copied, and xored with 1) */
    tg_u8_array("picture_by_character", 2, picture_by_character);
    tg_u8_array("cursor_by_item", ITEMS, cursor_by_item);
    /* the name page's grid: the index is (row << 3) + column + ... in a byte (name_entry.c name_type_character) */
    tg_u8_array("name_grid", NAME_GRID, name_grid);
    /* the cursor's column 0 to 7 (masked with GRID_COLUMNS - 1) and its row 0 to 4 (wrapped at GRID_ROWS 5) */
    tg_u8_array("name_column_places", 8, name_column_place);
    tg_u8_array("name_row_places", GRID_ROWS, name_row_place);
    /* the cheat name and the default names: NAME_LENGTH 8 characters of the slots 0 to 2 (the selected slot 1 to 3 less 1) */
    tg_u8_array("name_cheat", NAME_CHARACTERS, name_cheat);
    tg_print("    .default_names = {");
    for (unsigned slot = 0; slot < SLOTS; slot++) {
        tg_print("\n        {");
        for (unsigned i = 0; i < NAME_CHARACTERS; i++)
            tg_print(" 0x%02X,", file_menu_default_name(slot, i));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    /* the music: the choice 0 to 12 (file_notice.c: MUSIC_CHOICES 13, wrapped) */
    tg_u8_array("music_tracks", MUSIC_CHOICES, music_track);
    tg_print("    .messages = {\n");
    for (unsigned i = 0; i < MESSAGES; i++) {
        snprintf(name, sizeof name, "message_%u", i);
        tg_print("        ");
        text_record(name, file_menu_message(i));
        tg_print(",\n");
    }
    tg_print("    },\n");
    tg_u8_array("portrait_x", 2, portrait_x);
    tg_u8_array("mark_x", 2, mark_x);
    /* the shop's entries 0 to 13 (file_shop.c shop_entry: rows 0 to 6 plus 7 for the second column) */
    tg_stage_array("shop_stages", RECORD_ENTRIES, shop_stage);
    /* the map's moves: the direction 0 to 3 from the pad (move_on_map) and 4 and 5 (NO_NEIGHBOUR_LEFT, NO_NEIGHBOUR_RIGHT), from a
       position 0 to 12 (the slot's progress) */
    tg_print("    .map_neighbours = {");
    for (unsigned d = 0; d < NEIGHBOUR_DIRECTIONS; d++) {
        tg_print("\n        {");
        for (unsigned p = 0; p < POSITIONS; p++)
            tg_print(" 0x%02X,", file_menu_map_neighbour(d, p));
        tg_print(" },");
    }
    tg_print("\n    },\n");
    /* the marks 0 to 13 (file_map.c place_map_marks), which include the positions 0 to 12 the cursor is placed at */
    tg_u8_array("map_x", MAP_POSITIONS, map_x);
    tg_u8_array("map_y", MAP_POSITIONS, map_y);
    tg_u8_array("map_paths", POSITIONS, map_path);
    tg_u8_array("map_path_x", POSITIONS, map_path_x);
    tg_u8_array("map_path_y", POSITIONS, map_path_y);
    tg_u8_array("map_links", POSITIONS, map_link);
    tg_print("    .map_cursor_list = map_cursor_list,\n");
    tg_u8_array("map_blink_frames", MARKS, map_blink_frame);
    tg_print("    .map_path_lists = {");
    for (unsigned path = 0; path < PATH_LISTS; path++)
        if (path_reached(path))
            tg_print("\n        [%u] = map_path_list_%u,", path, path);
    tg_print("\n    },\n    .map_names = {\n");
    for (unsigned i = 0; i < POSITIONS; i++) {
        snprintf(name, sizeof name, "map_name_%u", i);
        tg_print("        ");
        text_record(name, file_menu_map_name(i));
        tg_print(",\n");
    }
    tg_print("    },\n    .map_texts = {\n");
    for (unsigned c = 0; c < 2; c++) {
        tg_print("        {\n");
        for (unsigned i = 0; i < POSITIONS; i++) {
            snprintf(name, sizeof name, "map_text_%u_%u", c, i);
            tg_print("            ");
            text_record(name, file_menu_map_text(c, i));
            tg_print(",\n");
        }
        tg_print("        },\n");
    }
    tg_print("    },\n};\n");
}

TG_UNIT(tg_file_menu, "file_menu_data", "data/file_menu_data.h", load, emit, false);
