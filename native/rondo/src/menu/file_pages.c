/*
 * file_pages.c: the file menu's pages that slide the screen from one panel to the next (the record's menu/file_menu.c):
 * page 2 (a slot's own panel), page 9 (the lists: records or the music mark), page 8 (back to the slot list) and page 10
 * (back from a slot panel), with the drawing of the record list the lists show.
 *
 * The screen is a row of panels one page of scroll wide. A page's first step starts a list that draws the next panel off
 * to the side, the next draws what it shows, and the scroll then moves by a step that ramps up by $40 a frame and down
 * after the half way, over the 24-bit scroll X, with the objects moving with it. The scroll's high byte plus one is the
 * target; sliding back counts a distance from the target down.
 */
#include <stdint.h>

#include "data/file_menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/state.h"
#include "video/video.h"

#define PICK_OBJECT 0
#define ITEM_RECORDS_FIRST 4            /* the chosen items 4 to 7 are the pages of the slot list's commands */
#define ITEM_COPY 7
#define SLOT_ITEMS_END 4                /* the chosen items 1 to 3 are the slots */
#define LIST_ITEMS 0x11
#define LIST_MARKS 0x1A                 /* plus the records flag */
#define LIST_SLOT_DATA 0x13
#define LIST_SLOT_NEW 0x12
#define LIST_NOT_FULL 0x1C
#define LIST_BACK 0x0F
#define LIST_COMMANDS 0x10              /* plus the item: the lists of the commands 4 to 6 */
#define OBJECTS_SELECTED_FILE 4
#define OBJECTS_MARK 6
#define OBJECTS_RECORDS 7
#define OBJECTS_SLOT_DATA 3
#define OBJECTS_SLOT_NEW 5
#define CURSOR_NAME 0x18
#define CURSOR_MUSIC 0x1C
#define CURSOR_RECORDS 0x1D
#define CURSOR_NONE_HERE 0x13           /* a page's cursor value the slide leaves as it is */
#define ATTRIBUTE_HIDDEN 0x88
#define BIT_HAS_DATA 0x01
#define BIT_FULL 0x04
#define CHARACTER_OBJECT 0x33
#define FLASH_OBJECT 0x34
#define NOT_FULL_OBJECT 0x2B
#define RAMP_STEP 0x40
#define DIGIT_TILE_ATTRIBUTE 0x10       /* a digit's tile number: the digit plus $10 */
#define PALETTE_DIM 0x6100              /* the record's score before it is reached: palette 6 */
#define MARK_NUMBER_AT 0x02C4           /* where the mark's number is drawn */
#define SCORE_LINE_AT 0x0556            /* where the record's price is drawn */
#define ENTRY_TILES 12                  /* the tiles of an entry's name */
#define ATTRIBUTE_UNKNOWN 0x41
#define ATTRIBUTE_FIRST 0x11
#define ATTRIBUTE_BOUGHT 0x51
#define ATTRIBUTE_NOT_BOUGHT 0x41
#define ENTRY_SECOND_FLAG_BYTE 8        /* entries 8 on keep their bought bit in the next byte */
#define ENTRY_LAST_SPECIAL 13           /* the entry that is a bit of the slot's first byte */
#define PAGE_ROW_SEVEN 7                /* the object's page 7 shows the entry 14's price */
#define ENTRY_PRICE_LAST 14
#define SCORE_GROUP_BYTES 3
#define SLOT_SCORE_AT 0x1F              /* the slot's score total, three bytes, low first */
#define SLOT_BOUGHT_AT 0x22             /* the slot's bought bits, two bytes */
#define SLOT_FLAGS_AT 1                 /* the slot's flag bytes */
#define SLOT_FLAGS_SECOND 6
#define MARK_BCD_ADJUST 0x06            /* a mark number over 9 is made BCD: 10 becomes $10 */

static uint8_t scroll_target;           /* the scroll's high byte a page slides to */
static uint8_t travel_frac;             /* the distance slid back, 24 bits */
static uint8_t travel_lo;
static uint8_t travel_hi;

#define OBJ(n) (g.objects[n])

/* ---- the record list ---- */

/*
 * @routine 00DE:11D DrawSlotMark
 * WHAT IT DOES: Draws the selected slot's mark number plus one as a BCD number at $02C4, and the mark's string.
 */
void menu_draw_slot_mark(void)
{
    unsigned mark = g.menu_slot_music[g.save_slot % MENU_SLOTS];
    unsigned number = mark + 1;

    if (number >= 0x0A)
        number = (number + MARK_BCD_ADJUST) & 0xFF;
    (void)menu_write_hex_byte(MARK_NUMBER_AT, (uint8_t)number);
    menu_draw_glyph_text(file_menu_mark_text(mark));
}

/* Whether the selected slot has reached entry `entry` of the record list: entry 13 is bit 0 of the slot's first byte; the
   others are a bit of a pair of its flag bytes. */
/*
 * @routine 00E0:0EB SlotEntryTest
 * WHAT IT DOES: Tells whether the selected slot has reached entry `entry` of the record list.
 */
bool menu_slot_entry_reached(unsigned entry)
{
    const uint8_t *slot = slot_bytes(g.save_slot);

    if (entry == ENTRY_LAST_SPECIAL)
        return (slot[0] & BIT_HAS_DATA) != 0;
    {
        unsigned at = file_menu_entry_offset(entry);

        return ((slot[SLOT_FLAGS_AT + at] | slot[SLOT_FLAGS_SECOND + at]) & file_menu_entry_mask(entry)) != 0;
    }
}

/* Whether the selected slot has bought entry `entry`: its bit in the slot's byte $22 (entries 0 to 7) or $23. */
bool menu_slot_entry_bought(unsigned entry)
{
    unsigned at = SLOT_BOUGHT_AT + (entry >= ENTRY_SECOND_FLAG_BYTE ? 1u : 0u);

    return (slot_bytes(g.save_slot)[at] & file_menu_bought_mask(entry)) != 0;
}

/*
 * @routine 00DE:463 SlotScoreReaches
 * WHAT IT DOES: Tells whether the selected slot's total score reaches the price of entry `entry`: the third byte non-zero
 * says yes; else the second and first bytes are compared with the price's high and low.
 */
bool menu_slot_score_reaches(unsigned entry)
{
    const uint8_t *score = slot_bytes(g.save_slot) + SLOT_SCORE_AT;
    unsigned price = file_menu_record_score(entry);
    unsigned high = (price >> 8) & 0xFF;

    if (score[2] != 0)
        return true;
    if (score[1] == high)
        return score[0] >= (price & 0xFF);
    return score[1] > high;
}

/*
 * @routine 00DE:4EF WriteDimHexByte
 * WHAT IT DOES: Writes a byte as two digit tiles with palette 6 at a video address; returns the address after.
 */
static unsigned write_dim_hex_byte(unsigned at, uint8_t byte)
{
    uint16_t words[2];

    words[0] = (uint16_t)(PALETTE_DIM | ((byte >> 4) | DIGIT_TILE_ATTRIBUTE));
    words[1] = (uint16_t)(PALETTE_DIM | ((byte & 0x0F) | DIGIT_TILE_ATTRIBUTE));
    vram_write((uint16_t)at, words, 2);
    return at + 2;
}

/* The price line lit: "00" and the entry's price, six digits at $0556. */
static void price_line_lit(unsigned index)
{
    unsigned price = file_menu_record_score(index);
    unsigned at = menu_write_hex_byte(SCORE_LINE_AT, 0);

    at = menu_write_hex_byte(at, (uint8_t)(price >> 8));
    (void)menu_write_hex_byte(at, (uint8_t)price);
}

/*
 * @routine 00DE:48D DrawSlotRecord
 * WHAT IT DOES: Draws the price line at $0556 for the entry the cursor is on: the object's page (work_h) plus 7 when its
 * line (work_d) is not 0, or 14 for page 7. An entry the slot has bought shows "00" and the price, as does one its total
 * reaches; else the price with palette 6.
 */
void menu_draw_slot_record(unsigned object)
{
    unsigned entry = OBJ(object).work_h;
    unsigned at;
    unsigned price;

    if (entry == PAGE_ROW_SEVEN)
        entry = ENTRY_PRICE_LAST;
    else if (OBJ(object).work_d != 0)
        entry = (entry + PAGE_ROW_SEVEN) & 0xFF;
    if (menu_slot_entry_bought(entry) || menu_slot_score_reaches(entry)) {
        price_line_lit(entry);
        return;
    }
    price = file_menu_record_score(entry);
    at = write_dim_hex_byte(SCORE_LINE_AT, 0);
    at = write_dim_hex_byte(at, (uint8_t)(price >> 8));
    (void)write_dim_hex_byte(at, (uint8_t)price);
}

/*
 * @routine 00E0:1E2 DrawUnknownName
 * @routine 00E0:202 DrawEntryName
 * WHAT IT DOES: Draws the name of entry `entry` (or the string of an entry not reached) at its place: twelve tiles, each
 * with `attribute` as its high byte.
 */
static void draw_entry_tiles(unsigned entry, const uint8_t *tiles, unsigned attribute)
{
    uint16_t words[ENTRY_TILES];

    for (unsigned i = 0; i < ENTRY_TILES; i++)
        words[i] = (uint16_t)(attribute << 8 | tiles[i]);
    vram_write(file_menu_entry_place(entry), words, ENTRY_TILES);
}

void menu_draw_entry_name(unsigned entry, unsigned attribute)
{
    draw_entry_tiles(entry, file_menu_entry_name(entry), attribute);
}

void menu_draw_unknown_name(unsigned entry, unsigned attribute)
{
    draw_entry_tiles(entry, file_menu_unknown_name(), attribute);
}

/*
 * @routine 00E0:1A1 DrawRecordList
 * WHAT IT DOES: Draws the selected slot's list of 14 entries and the price line: an entry not reached shows the unknown
 * string (attribute $41), entry 0 its name with attribute $11, a reached entry its name with $51 when the slot has bought it
 * and $41 when not. Then the price line.
 */
static void draw_record_list(void)
{
    for (unsigned entry = 0; entry < RECORD_ENTRIES; entry++) {
        if (!menu_slot_entry_reached(entry))
            draw_entry_tiles(entry, file_menu_unknown_name(), ATTRIBUTE_UNKNOWN);
        else if (entry == 0)
            draw_entry_tiles(entry, file_menu_entry_name(entry), ATTRIBUTE_FIRST);
        else
            draw_entry_tiles(entry, file_menu_entry_name(entry),
                             menu_slot_entry_bought(entry) ? ATTRIBUTE_BOUGHT : ATTRIBUTE_NOT_BOUGHT);
    }
    menu_draw_slot_record(0);
}

/*
 * @routine 00DD:76D DrawUsedSlotRows
 * WHAT IT DOES: Draws the three slots' rows of the slot list: a slot with data gets its name; each row is coloured with
 * palette 0 or 1 by whether it has data, swapped unless the page row (the chosen item) is 4.
 */
void menu_draw_used_slot_rows(void)
{
    unsigned swap = g.menu_chosen_item != ITEM_RECORDS_FIRST ? 1u : 0u;

    for (unsigned slot = MENU_SLOTS; slot != 0; slot--) {
        unsigned has = menu_event_test(slot) ? 1u : 0u;

        if (has)
            menu_draw_slot_name(slot + 2);
        menu_recolor_text_row(slot + 6, (has ^ 1u) ^ swap);
    }
}

/* ---- the scroll ---- */

/* The scroll's step along X grown by $40, or shrunk by $40 with the high byte counted up on a borrow too. */
static void scroll_step_ramp(bool shrink)
{
    unsigned low = g.step_x_lo[0];

    if (!shrink) {
        g.step_x_lo[0] = (uint8_t)(low + RAMP_STEP);
        if (low + RAMP_STEP > 0xFF)
            g.step_x_hi[0]++;
        return;
    }
    g.step_x_lo[0] = (uint8_t)(low - RAMP_STEP);
    if (low < RAMP_STEP)
        g.step_x_hi[0]++;
}

/*
 * @routine 00C4:23A FileMenuSlideLeft
 * WHAT IT DOES: Slides the screen to the next panel a frame: the step along X ramps by $40 a frame (up while the scroll's
 * middle byte is positive, down after), the 24-bit scroll moves by it, and at the target panel the scroll's low bytes are
 * zeroed and the step goes on. The objects move with the scroll.
 */
WaitRun file_slide_left(void)
{
    unsigned sum;
    unsigned carry;

    menu_animate_character_choice();
    menu_cursor_jitter();
    scroll_step_ramp((g.scroll_x_lo[0] & 0x80) != 0);
    sum = (unsigned)g.scroll_x_frac[0] + g.step_x_lo[0];
    g.scroll_x_frac[0] = (uint8_t)sum;
    carry = sum > 0xFF ? 1u : 0u;
    g.speed_x[0] = g.scroll_x_lo[0];
    sum = (unsigned)g.scroll_x_lo[0] + g.step_x_hi[0] + carry;
    g.scroll_x_lo[0] = (uint8_t)sum;
    carry = sum > 0xFF ? 1u : 0u;
    g.speed_y[0] = g.scroll_x_hi[0];
    g.scroll_x_hi[0] = (uint8_t)(g.scroll_x_hi[0] + carry);
    if (g.scroll_x_hi[0] == scroll_target) {
        g.scroll_x_lo[0] = 0;
        g.scroll_x_frac[0] = 0;
    }
    menu_objects_shift_by_scroll();
    if (g.scroll_x_hi[0] != scroll_target)
        return WAIT_DONE;
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C4:348 FileMenuSlideBackStart
 * WHAT IT DOES: Starts the slide back: the scroll's step and the distance travelled cleared, the target the panel the scroll
 * is on, the cursor on item 0, and the step goes on.
 */
WaitRun file_slide_back_start(void)
{
    g.step_x_lo[0] = 0;
    g.step_x_hi[0] = 0;
    travel_frac = 0;
    travel_lo = 0;
    travel_hi = 0;
    scroll_target = g.scroll_x_hi[0];
    menu_cursor_set_value(0);
    menu_cursor_jitter();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C4:367 FileMenuSlideBack
 * WHAT IT DOES: Slides the screen back a panel a frame: the step ramps by $40 (up while the distance's middle byte is
 * positive, down after) and adds to the 24-bit distance, cleared to a whole panel once it reaches one; the scroll is the
 * target less the distance; at a whole panel the step goes on. The objects move with the scroll.
 */
WaitRun file_slide_back(void)
{
    unsigned sum;
    unsigned carry;
    unsigned borrow;

    menu_animate_character_choice();
    menu_cursor_jitter();
    scroll_step_ramp((travel_lo & 0x80) != 0);
    sum = (unsigned)travel_frac + g.step_x_lo[0];
    travel_frac = (uint8_t)sum;
    carry = sum > 0xFF ? 1u : 0u;
    sum = (unsigned)travel_lo + g.step_x_hi[0] + carry;
    travel_lo = (uint8_t)sum;
    carry = sum > 0xFF ? 1u : 0u;
    travel_hi = (uint8_t)(travel_hi + carry);
    if (travel_hi != 0) {
        travel_lo = 0;
        travel_frac = 0;
    }
    g.speed_x[0] = g.scroll_x_lo[0];
    g.speed_y[0] = g.scroll_x_hi[0];
    g.scroll_x_frac[0] = (uint8_t)(0 - travel_frac);
    borrow = travel_frac != 0 ? 1u : 0u;
    g.scroll_x_lo[0] = (uint8_t)(0 - travel_lo - borrow);
    borrow = (unsigned)travel_lo + borrow > 0 ? 1u : 0u;
    g.scroll_x_hi[0] = (uint8_t)(scroll_target - travel_hi - borrow);
    menu_objects_shift_by_scroll();
    if (travel_hi == 0)
        return WAIT_DONE;
    menu_step_advance();
    return WAIT_DONE;
}

/* ---- leaving a panel ---- */

/*
 * @routine 00C4:2F0 FileMenuReturnPage
 * WHAT IT DOES: Goes to the page an item returns to: page 7 for the slots (items 1 to 3), else the page the item less one.
 */
static void return_page(void)
{
    unsigned chosen = g.menu_chosen_item;

    menu_cursor_jitter();
    if (chosen < SLOT_ITEMS_END)
        chosen = 8;
    menu_set_page((uint8_t)(chosen - 1));
}

/*
 * @routine 00C4:29E FileMenuSlideEnd
 * WHAT IT DOES: After the slide: puts the cursor where the item's page has it (the table; for value $13 as it is, else moved
 * down to the first slot with data, or for item 4 to the first empty one) and goes to the item's page.
 */
WaitRun file_slide_end(void)
{
    unsigned chosen = g.menu_chosen_item;
    unsigned value;

    menu_animate_character_choice();
    value = file_menu_cursor_by_item(chosen);
    if (value != CURSOR_NONE_HERE) {
        bool want_empty = chosen == ITEM_RECORDS_FIRST;
        unsigned slot = 1;

        if (!menu_event_test(1) != want_empty) {
            slot = 2;
            if (!menu_event_test(2) != want_empty)
                slot = 3;
        }
        value = (value - 1 + slot) & 0xFF;
    }
    menu_cursor_set_value((uint8_t)value);
    return_page();
    return WAIT_DONE;
}

/*
 * @routine 00C4:312 FileMenuBackStart
 * WHAT IT DOES: Leaves a slot panel without sliding: list $0F, the cursor on item $17 or $16 by the records flag (slots), or
 * on the selected slot plus 8, and the item's page.
 */
WaitRun file_back_start(void)
{
    unsigned value;

    list_channel_start(0, 2, LIST_BACK);
    if (g.menu_chosen_item < SLOT_ITEMS_END)
        value = g.menu_show_records != 0 ? 0x16u : 0x17u;
    else
        value = (unsigned)g.menu_selected_slot + ITEM_FIRST_SLOT;
    menu_cursor_set_value((uint8_t)value);
    return_page();
    return WAIT_DONE;
}

/*
 * @routine 00C4:3E3 FileMenuBackToStart
 * WHAT IT DOES: After the slide back to the first panel: the cursor on the item chosen, page 1 at its step 2.
 */
WaitRun file_back_to_start(void)
{
    menu_animate_character_choice();
    menu_cursor_set_value(g.menu_chosen_item);
    menu_set_page(PAGE_OPEN);
    menu_set_step(2);
    return WAIT_DONE;
}

/*
 * @routine 00C4:342 FileMenuSlidePrepare
 * WHAT IT DOES: The first step of the page that slides back to the slot list: the character objects animate and the slot
 * list is drawn; then, as FileMenuSlideBackStart.
 */
WaitRun file_slide_prepare(void)
{
    menu_animate_character_choice();
    menu_draw_slot_menu();
    return file_slide_back_start();
}

/* ---- page 9: the lists ---- */

/*
 * @routine 00C4:065 FileMenuListStart
 * WHAT IT DOES: Page 9, step 0: starts the list for the chosen item (list $11 for items 4 and up, else $1A plus the records
 * flag), keeps the scroll's high byte plus one as the target, puts the cursor on item 0 and goes on a step.
 */
WaitRun file_list_start(void)
{
    unsigned list = g.menu_chosen_item < SLOT_ITEMS_END ? LIST_MARKS + (g.menu_show_records & 0xFFu) : LIST_ITEMS;

    list_channel_start(0, 2, (uint8_t)list);
    scroll_target = (uint8_t)(g.scroll_x_hi[0] + 1);
    menu_cursor_set_value(0);
    menu_cursor_jitter();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C4:08A FileMenuListDraw
 * WHAT IT DOES: Page 9, step 1: draws what the chosen item shows: items 4 and up the selected slot's number (object list
 * 4); else the slot's mark (list 6), or, with the records flag set, the item number, the slot's name, its score and its
 * record list (list 7). Then the scroll's step is cleared and the step goes on.
 */
WaitRun file_list_draw(void)
{
    unsigned list;

    if (g.menu_chosen_item >= SLOT_ITEMS_END) {
        menu_draw_selected_file_digit();
        list = OBJECTS_SELECTED_FILE;
    } else if (g.menu_show_records == 0) {
        menu_draw_slot_mark();
        list = OBJECTS_MARK;
    } else {
        menu_draw_chosen_item_digit();
        menu_draw_slot_name(g.save_slot + 12u);
        menu_draw_slot_score();
        OBJ(PICK_OBJECT).work_d = 0;
        OBJ(PICK_OBJECT).work_h = 0;
        draw_record_list();
        list = OBJECTS_RECORDS;
    }
    menu_place_object_list(list);
    g.step_x_lo[0] = 0;
    g.step_x_hi[0] = 0;
    menu_cursor_jitter();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C4:0F8 FileMenuListLeave
 * WHAT IT DOES: Page 9, step 3: where the chosen item leads: items 4 and up to page $0B (cursor on item $18, objects 0 and 1
 * given attribute $88); else page $0E (cursor on item $1C, the music playing cleared) or, with the records flag set, page
 * $0F (cursor on item $1D).
 */
WaitRun file_list_leave(void)
{
    unsigned page;

    menu_cursor_jitter();
    if (g.menu_chosen_item >= SLOT_ITEMS_END) {
        menu_cursor_set_value(CURSOR_NAME);
        OBJ(0).sprite_attr = ATTRIBUTE_HIDDEN;
        OBJ(1).sprite_attr = ATTRIBUTE_HIDDEN;
        page = PAGE_NAME;
    } else if (g.menu_show_records == 0) {
        menu_cursor_set_value(CURSOR_MUSIC);
        g.menu_music_playing = 0;
        page = PAGE_MUSIC;
    } else {
        menu_cursor_set_value(CURSOR_RECORDS);
        page = PAGE_SHOP;
    }
    menu_set_page((uint8_t)page);
    return WAIT_DONE;
}

/* ---- page 2: a slot's panel ---- */

/*
 * @routine 00C4:13D FileMenuSlideStart
 * WHAT IT DOES: The first step of the page that slides the screen on: starts the item's list (the table; where that is 0,
 * list $13 when the slot has data and $12 when not), keeps the scroll's high byte plus one as the target, puts the cursor on
 * item 0 and goes on.
 */
WaitRun file_slide_start(void)
{
    unsigned chosen = g.menu_chosen_item;
    unsigned list = file_menu_list_by_item(chosen);

    if (list == 0)
        list = (slot_bytes(chosen - 1)[0] & BIT_HAS_DATA) != 0 ? LIST_SLOT_DATA : LIST_SLOT_NEW;
    list_channel_start(0, 2, (uint8_t)list);
    scroll_target = (uint8_t)(g.scroll_x_hi[0] + 1);
    menu_cursor_set_value(0);
    menu_cursor_jitter();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * WHAT IT DOES: Gives the slot panel its character picture (objects $33 and $34), with the frame of the one beside it when the
 * slot has data, and puts out the marks of what the slot has not done (objects $31, $32, $2F and $30 by the first byte's bits
 * 0 to 3).
 */
void menu_slot_pictures(unsigned slot)
{
    unsigned character = g.menu_slot_character[slot];
    unsigned bits = slot_bytes(slot)[0];

    OBJ(CHARACTER_OBJECT).start_arg = (uint8_t)character;
    OBJ(CHARACTER_OBJECT).work_d = (uint8_t)character;
    if (bits & BIT_HAS_DATA)
        OBJ(FLASH_OBJECT).frame = file_menu_picture_by_character(character);
    if (!(bits & 0x01))
        OBJ(0x31).frame = 0;
    if (!(bits & 0x02))
        OBJ(0x32).frame = 0;
    if (!(bits & 0x04))
        OBJ(0x2F).frame = 0;
    if (!(bits & 0x08))
        OBJ(0x30).frame = 0;
}

/*
 * @routine 00C4:16C FileMenuSlideDraw
 * WHAT IT DOES: Draws the next panel of the chosen item off to the side: item 7 the copy rows, items 4 to 6 their list ($14
 * to $16) and the used slots' rows, items 1 to 3 the slot (its number made g.save_slot): list $1C when its first flag byte
 * has no bit 2, its details, name and percentage; then the item's objects (list 3 or 5 for a slot with and without data, or
 * the item's kind), and the slot's character picture and marks. The scroll's step is cleared and the step goes on.
 */
WaitRun file_slide_draw(void)
{
    unsigned chosen = g.menu_chosen_item;
    bool not_full = false;
    unsigned kind;

    if (chosen == ITEM_COPY) {
        menu_draw_slot_rows(0);
    } else if (chosen >= ITEM_RECORDS_FIRST) {
        list_channel_start(0, 2, (uint8_t)(chosen + LIST_COMMANDS));
        menu_draw_used_slot_rows();
    } else if ((slot_bytes(chosen - 1)[SLOT_FLAGS_AT] & BIT_FULL) == 0) {
        list_channel_start(0, 2, LIST_NOT_FULL);
        not_full = true;
    }
    menu_set_slot_not_full(not_full);
    if (chosen < SLOT_ITEMS_END) {
        g.save_slot = (uint8_t)(chosen - 1);
        menu_draw_slot_details();
        menu_draw_cursor_row_digit();
        menu_draw_slot_name(g.save_slot + 6u);
        menu_draw_slot_percent(g.save_slot + 6u);
    }
    kind = file_menu_kind_by_item(chosen);
    if (kind == 0)
        kind = (slot_bytes(chosen - 1)[0] & BIT_HAS_DATA) != 0 ? OBJECTS_SLOT_DATA : OBJECTS_SLOT_NEW;
    menu_place_object_list(kind);
    if (not_full)
        OBJ(NOT_FULL_OBJECT).frame = 0;
    if (file_menu_kind_by_item(chosen) == 0)
        menu_slot_pictures(chosen - 1);
    g.step_x_lo[0] = 0;
    g.step_x_hi[0] = 0;
    menu_step_advance();
    return WAIT_DONE;
}
