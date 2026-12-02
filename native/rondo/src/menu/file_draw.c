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
#include "system/state.h"
#include "video/video.h"

#define DIGIT_TILE 0x10                 /* the tile of digit 0 */
#define DIGIT_PALETTE 0x11              /* the digit's and the name's palette byte: palette 1, tile numbers over $FF */
#define BLANK_TILE 0x3D                 /* a blanked text row's tile */
#define BLANK_DIGIT_WORD 0x1120         /* the blank before a two-digit percentage */
#define NAME_AT 0x15                    /* a slot's name in its bytes */
#define NAME_CHARS 8
#define ROW_SLOTS 3                     /* the rows of the slot lists count 0 to 2 for the slots, then again */
#define SELECTED_FILE_AT 0x00CE
#define CURSOR_ROW_AT 0x012B
#define CHOSEN_ITEM_AT 0x01C7
#define CONTINUES_AT 0x06AD
#define FACE_AT 0x0229
#define SCORE_AT 0x01D4
#define DETAILS_SCORE_AT 0x022E
#define SLOT_CONTINUES_LOW 0x1E         /* the slot's continues left: one digit, then two */
#define SLOT_CONTINUES_HIGH 0x1D
#define SLOT_SCORE 0x1F                 /* its score total, three bytes low first */
#define RECOLOUR_END 0x30               /* a tile with this high nibble ends a run of text */
#define RECOLOUR_KEEP 0x00              /* a tile with this high nibble has no number and is rewritten as it is */
#define MAP_MASK 0xFFFF

static void put_word(unsigned *address, uint16_t word)
{
    vram_write((uint16_t)*address, &word, 1);
    (*address)++;
}

/* A digit tile (the digit, or any value to be ORed with the digit tile's number) at the address. */
static void put_digit(unsigned *address, uint8_t digit)
{
    put_word(address, (uint16_t)(DIGIT_PALETTE << 8 | (uint8_t)(digit | DIGIT_TILE)));
}

/*
 * @routine 00DE:171 WriteHexByteTiles
 * @routine 00DE:179 WriteLowDigitTile
 * @routine 00DE:17B WriteDigitTile
 * WHAT IT DOES: Writes a byte to the screen as two hex digit tiles, high digit first.
 */
unsigned menu_write_hex_byte(unsigned address, uint8_t byte)
{
    put_digit(&address, (uint8_t)(byte >> 4));
    put_digit(&address, (uint8_t)(byte & 0x0F));
    return address;
}

/*
 * @routine 00C4:0CC DrawSelectedFileDigit
 * WHAT IT DOES: Draws the number of the selected file as a digit tile at the screen place $00CE.
 */
void menu_draw_selected_file_digit(void)
{
    unsigned at = SELECTED_FILE_AT;

    put_digit(&at, g.menu_selected_slot);
}

/*
 * @routine 00C4:0E2 DrawCursorRowDigit
 * WHAT IT DOES: Draws the number of the cursor's row (the chosen item) as a digit tile at the screen place $012B.
 */
void menu_draw_cursor_row_digit(void)
{
    unsigned at = CURSOR_ROW_AT;

    put_digit(&at, g.menu_chosen_item);
}

/*
 * @routine 00C4:0F1 DrawChosenItemDigit
 * WHAT IT DOES: Draws the chosen item as a digit tile at the screen place $01C7.
 */
void menu_draw_chosen_item_digit(void)
{
    unsigned at = CHOSEN_ITEM_AT;

    put_digit(&at, g.menu_chosen_item);
}

/* The slot a text row is of: the row less 3 as often as it takes to be under 3. */
static unsigned row_slot(unsigned row)
{
    return (row & 0xFF) % ROW_SLOTS;
}

/*
 * @routine 00DD:7D2 DrawSlotName
 * WHAT IT DOES: Writes the eight characters of a save slot's name to the screen at the place the menu has for the row.
 */
void menu_draw_slot_name(unsigned row)
{
    unsigned at = file_menu_text_row_address(row);
    const uint8_t *name = slot_bytes(row_slot(row)) + NAME_AT;

    for (unsigned i = 0; i < NAME_CHARS; i++)
        put_word(&at, (uint16_t)(DIGIT_PALETTE << 8 | name[i]));
}

/*
 * @routine 00DE:006 DrawSlotPercent
 * WHAT IT DOES: Writes the completion of a save slot as a number of up to three digits at the place the menu has for the
 * row: "100" or a blank and two digits.
 */
void menu_draw_slot_percent(unsigned row)
{
    unsigned at = file_menu_percent_address(row);
    unsigned percent = slot_completion_bcd(row_slot(row));

    if ((percent >> 8) != 0) {
        put_digit(&at, 1);
        at = menu_write_hex_byte(at, 0);
    } else {
        put_word(&at, BLANK_DIGIT_WORD);
        at = menu_write_hex_byte(at, (uint8_t)percent);
    }
}

/*
 * @routine 00DE:183 DrawSlotContinuesAndFace
 * WHAT IT DOES: Writes the chosen save slot's continues left (two digits, from its $1D and $1E bytes) at the screen place
 * $06AD, and the character's face tile pair (by the slot's progress), at $0229.
 */
void menu_draw_slot_continues_and_face(void)
{
    const uint8_t *s = slot_bytes(g.save_slot);
    unsigned at = CONTINUES_AT;
    unsigned face = g.menu_slot_progress[g.save_slot % MENU_SLOTS];

    put_digit(&at, (uint8_t)(s[SLOT_CONTINUES_LOW] & 0x0F));
    menu_write_hex_byte(at, s[SLOT_CONTINUES_HIGH]);
    at = FACE_AT;
    put_word(&at, (uint16_t)(DIGIT_PALETTE << 8 | file_menu_face_tile(face, 0)));
    put_word(&at, (uint16_t)(DIGIT_PALETTE << 8 | file_menu_face_tile(face, 1)));
}

/* The slot's score total, high byte first, as six digits from `at`. */
static void draw_score(unsigned at)
{
    const uint8_t *s = slot_bytes(g.save_slot);

    at = menu_write_hex_byte(at, s[SLOT_SCORE + 2]);
    at = menu_write_hex_byte(at, s[SLOT_SCORE + 1]);
    menu_write_hex_byte(at, s[SLOT_SCORE]);
}

/*
 * @routine 00DE:153 DrawSlotDetails
 * WHAT IT DOES: Writes the chosen save slot's continues and face (DrawSlotContinuesAndFace) and its score total, six
 * digits, at the screen place $022E.
 */
void menu_draw_slot_details(void)
{
    menu_draw_slot_continues_and_face();
    draw_score(DETAILS_SCORE_AT);
}

/*
 * @routine 00DE:14A DrawSlotScore
 * WHAT IT DOES: Draws the selected slot's total score, six digits, at $01D4.
 */
void menu_draw_slot_score(void)
{
    draw_score(SCORE_AT);
}

/*
 * @routine 00DE:05D BlankTextRow
 * WHAT IT DOES: Blanks a row of eight tiles of the menu's text: each tile's number becomes $3D and its palette byte stays.
 */
void menu_blank_text_row(unsigned row)
{
    unsigned at = file_menu_text_row_address(row);

    for (unsigned i = 0; i < NAME_CHARS; i++) {
        uint16_t word = vram_read((uint16_t)at);

        word = (uint16_t)((word & 0xFF00) | BLANK_TILE);
        put_word(&at, word);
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
    unsigned at = file_menu_text_colour_address(row);
    uint8_t palette = file_menu_text_palette(palette_index);

    for (;;) {
        uint16_t word = vram_read((uint16_t)at);
        uint8_t high = (uint8_t)(word >> 8);

        if ((high & 0xF0) == RECOLOUR_END)
            return;
        if ((high & 0xF0) != RECOLOUR_KEEP)
            word = (uint16_t)(palette << 8 | (word & 0xFF));
        put_word(&at, word);
    }
}

/*
 * @routine 00DD:50A PlaceObjectList
 * WHAT IT DOES: Puts a list of scene objects on the screen: each is cleared and given a place and a picture frame, all the
 * same X high byte, in consecutive slots from the one the list names. The slot after the last is cleared too.
 */
void menu_place_object_list(unsigned list)
{
    const uint8_t *p = file_menu_object_list(list);
    unsigned slot = p[0];
    uint8_t x_high = p[1];

    for (p += 2;; p += 3, slot++) {
        object_clear(slot);
        if (p[0] == 0)
            break;
        g.objects[slot].x_lo = p[0];
        g.objects[slot].x_hi = x_high;
        g.objects[slot].y_lo = p[1];
        g.objects[slot].frame = p[2];
        g.objects[slot].sprite_set = 4;
    }
}
