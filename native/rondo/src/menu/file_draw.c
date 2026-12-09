/*
 * file_draw.c: the numbers, names and rows the file menu writes into the map (the record's menu/file_select.c).
 *
 * The menu's text is tiles: a digit is the tile $10 plus the digit with palette 1, a slot's name its eight characters as
 * tile numbers with palette 1, a row of text eight tiles. Each is written as map words at a place the menu's tables name.
 * (The original wrote them through the video controller's data port, a word at a time from an address it set.)
 */
#include "data/file_menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/fault.h"
#include "system/state.h"
#include "video/video.h"

#define DIGIT_TILE 0x10                 /* the tile of digit 0 */
#define DIGIT_PALETTE 0x11              /* the digit's and the name's palette byte: palette 1, tile numbers over $FF */
#define BLANK_TILE 0x3D                 /* a blanked text row's tile */
#define BLANK_DIGIT_TILE 0x20           /* the blank before a two-digit percentage (with the digit palette byte) */
#define NAME_CHARS 8
#define ROW_SLOTS 3                     /* the rows of the slot lists count 0 to 2 for the slots, then again */
static const MapPlace SELECTED_FILE = { 14, 3 };    /* places in the file menu's 64 wide map */
static const MapPlace CURSOR_ROW = { 43, 4 };
static const MapPlace CHOSEN_ITEM = { 7, 7 };
static const MapPlace CONTINUES = { 45, 26 };
static const MapPlace FACE = { 41, 8 };
static const MapPlace SCORE = { 20, 7 };
static const MapPlace DETAILS_SCORE = { 46, 8 };
#define RECOLOUR_END 0x3                /* a tile with this palette ends a run of text */
#define RECOLOUR_KEEP 0x0               /* a tile with this palette has no number and is rewritten as it is */

/* One map entry written at the place, which moves on one. */
static void put_entry(MapPlace *at, npce_map_entry entry)
{
    map_put(at->column, at->row, entry);
    *at = map_place_after(*at, 1);
}

/*
 * @routine 00DE:179 WriteLowDigitTile
 * @routine 00DE:17B WriteDigitTile
 * WHAT IT DOES: A digit tile (the digit, or any value to be ORed with the digit tile's number) at the place.
 */
static void put_digit(MapPlace *at, uint8_t digit)
{
    put_entry(at, map_entry_of(DIGIT_PALETTE, (uint8_t)(digit | DIGIT_TILE)));
}

/*
 * @routine 00DE:171 WriteHexByteTiles
 * WHAT IT DOES: A number's `count` decimal digits from `at`, high digit first, each as a digit tile (the original wrote the
 * number's packed bytes, two digits a byte; the digits are those of the number, found by division here where they are
 * shown). Returns the place after them.
 */
MapPlace menu_write_digits(MapPlace at, uint32_t value, unsigned count)
{
    uint32_t place = 1;

    for (unsigned i = 1; i < count; i++)
        place *= 10u;
    for (; place != 0; place /= 10u)
        put_digit(&at, (uint8_t)(value / place % 10u));
    return at;
}

/*
 * @routine 00C4:0CC DrawSelectedFileDigit
 * WHAT IT DOES: Draws the number of the selected file as a digit tile at the map place (14, 3).
 */
void menu_draw_selected_file_digit(void)
{
    MapPlace at = SELECTED_FILE;

    put_digit(&at, g.menu_selected_slot);
}

/*
 * @routine 00C4:0E2 DrawCursorRowDigit
 * WHAT IT DOES: Draws the number of the cursor's row (the chosen item) as a digit tile at the map place (43, 4).
 */
void menu_draw_cursor_row_digit(void)
{
    MapPlace at = CURSOR_ROW;

    put_digit(&at, g.menu_chosen_item);
}

/*
 * @routine 00C4:0F1 DrawChosenItemDigit
 * WHAT IT DOES: Draws the chosen item as a digit tile at the map place (7, 7).
 */
void menu_draw_chosen_item_digit(void)
{
    MapPlace at = CHOSEN_ITEM;

    put_digit(&at, g.menu_chosen_item);
}

/* The slot a text row is of: the original takes 3 from the row's byte while it is 3 or more (DrawSlotName, DrawSlotPercent), the
   remainder by 3. The row is a byte there, so a row past 255 is a fault (its remainder by 3 is still a slot). */
static unsigned row_slot(unsigned row)
{
    if (row > 0xFF)
        fault("DrawSlotName", "text row", row, 0x100);
    return row % ROW_SLOTS;
}

/*
 * @routine 00DD:7D2 DrawSlotName
 * WHAT IT DOES: Writes the eight characters of a save slot's name to the screen at the place the menu has for the row.
 */
void menu_draw_slot_name(unsigned row)
{
    MapPlace at = file_menu_text_row_place(row);
    const uint8_t *name = slot_data(row_slot(row))->name;

    for (unsigned i = 0; i < NAME_CHARS; i++)
        put_entry(&at, map_entry_of(DIGIT_PALETTE, name[i]));
}

/*
 * @routine 00DE:006 DrawSlotPercent
 * WHAT IT DOES: Writes the completion of a save slot as a number of up to three digits at the place the menu has for the
 * row: "100" or a blank and two digits.
 */
void menu_draw_slot_percent(unsigned row)
{
    MapPlace at = file_menu_percent_place(row);
    unsigned percent = slot_completion(row_slot(row));

    if (percent >= 100u) {              /* the original drew "1" and "00" for any hundreds digit: 100 to 176 show as 100 */
        put_digit(&at, 1);
        at = menu_write_digits(at, 0, 2);
    } else {
        put_entry(&at, map_entry_of(DIGIT_PALETTE, BLANK_DIGIT_TILE));
        at = menu_write_digits(at, percent, 2);
    }
}

/*
 * @routine 00DE:183 DrawSlotContinuesAndFace
 * WHAT IT DOES: Writes the chosen save slot's continues left (two digits, from its $1D and $1E bytes) at the map place
 * (45, 26), and the character's face tile pair (by the slot's progress), at (41, 8).
 */
void menu_draw_slot_continues_and_face(void)
{
    const SaveSlot *s = slot_data(menu_chosen_slot());
    MapPlace at = CONTINUES;
    unsigned face = g.menu_slot_progress[menu_chosen_slot()];

    /* the continues are a number 0 to 999 (state.h): the hundreds digit, then the tens and units (of a larger number, its low three) */
    if (s->continues > 999)
        fault("DrawSlotContinuesAndFace", "continues", s->continues, 1000);
    menu_write_digits(at, s->continues, 3);
    at = FACE;
    put_entry(&at, map_entry_of(DIGIT_PALETTE, file_menu_face_tile(face, 0)));
    put_entry(&at, map_entry_of(DIGIT_PALETTE, file_menu_face_tile(face, 1)));
}

/* The slot's score total, high byte first, as six digits from `at`. */
static void draw_score(MapPlace at)
{
    const SaveSlot *s = slot_data(menu_chosen_slot());

    if (s->score_total > 999999)                /* of a larger number, its low six digits are drawn */
        fault("DrawSlotScore", "score total", s->score_total, 1000000);
    menu_write_digits(at, s->score_total, 6);
}

/*
 * @routine 00DE:153 DrawSlotDetails
 * WHAT IT DOES: Writes the chosen save slot's continues and face (DrawSlotContinuesAndFace) and its score total, six
 * digits, at the map place (46, 8).
 */
void menu_draw_slot_details(void)
{
    menu_draw_slot_continues_and_face();
    draw_score(DETAILS_SCORE);
}

/*
 * @routine 00DE:14A DrawSlotScore
 * WHAT IT DOES: Draws the selected slot's total score, six digits, at (20, 7).
 */
void menu_draw_slot_score(void)
{
    draw_score(SCORE);
}

/*
 * @routine 00DE:05D BlankTextRow
 * WHAT IT DOES: Blanks a row of eight tiles of the menu's text: each tile's number becomes $3D and its palette byte stays.
 */
void menu_blank_text_row(unsigned row)
{
    MapPlace at = file_menu_text_row_place(row);

    for (unsigned i = 0; i < NAME_CHARS; i++) {
        npce_map_entry entry = map_get(at.column, at.row);

        entry.tile = (uint16_t)((entry.tile & 0x0F00) | BLANK_TILE);
        put_entry(&at, entry);
    }
}

/*
 * @routine 00DE:0B2 RecolorTextRun
 * WHAT IT DOES: Gives a run of the menu's text a palette: from the row's address on, each tile that has a number is rewritten
 * with the palette byte, until a tile whose high nibble is 3 ends the run; tiles whose high nibble is 0 are rewritten as
 * they are.
 */
void menu_recolor_text_row(unsigned row, unsigned palette_index)
{
    MapPlace at = file_menu_text_colour_place(row);
    uint8_t palette = file_menu_text_palette(palette_index);

    for (;;) {
        npce_map_entry entry = map_get(at.column, at.row);

        if (entry.palette == RECOLOUR_END)
            return;
        if (entry.palette != RECOLOUR_KEEP)
            entry = map_entry_of(palette, (uint8_t)entry.tile);
        put_entry(&at, entry);
    }
}

/*
 * @routine 00DD:50A PlaceObjectList
 * WHAT IT DOES: Puts a list of scene objects on the screen: each is cleared and given a place and a picture frame, all the
 * same X high byte, in consecutive slots from the one the list names. The slot after the last is cleared too.
 */
void menu_place_object_list(unsigned list)
{
    const FileMenuObjectList *objects = file_menu_object_list(list);
    unsigned slot = objects->first_slot;

    for (unsigned i = 0; i < objects->count; i++, slot++) {
        const FileMenuObject *o = &objects->objects[i];

        object_clear(slot);
        object_set_px_x(&g.objects[slot], o->x);        /* the original writes x_lo, x_hi and y_lo */
        object_set_px_y(&g.objects[slot], o->y);        /* (every list's Y is under $100: gen/file_menu_data.c) */
        g.objects[slot].frame = o->frame;
        g.objects[slot].sprite_set = 4;
    }
    object_clear(slot);                 /* the slot after the last is cleared too */
}
