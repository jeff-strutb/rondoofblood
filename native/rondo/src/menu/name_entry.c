/*
 * name_entry.c: the file menu's name page (page 11): the name of a new slot, typed on a grid of characters.
 *
 * The name is eight characters (tile numbers) in g.menu_name, the count typed so far g.menu_name_length; each is also drawn
 * as a tile in the row of the map from word $00D0, and a blank tile after the last marks where the next goes. A cursor
 * object (object 2 and its pair 3) moves over the grid: its column is CURSOR_VALUE, its row CURSOR_ROW, its target place CURSOR_TARGET_X and
 * CURSOR_TARGET_Y; the last row (4) is one wide key, "end". The cursor's own objects 0 and 1 are not on this page.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/file_menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/fault.h"
#include "system/pad.h"
#include "system/state.h"
#include "video/video.h"

#define NAME_LENGTH 8
#define NAME_COLUMN 16                  /* the map place the typed tiles are drawn from in the 64 wide map: (16, 3) */
#define NAME_ROW 3
#define TYPED_CURSOR_OBJECT 0           /* the two cursor objects over the typed name */
#define TYPED_CURSOR_OBJECT_B 1
#define NAME_OBJECT 2                   /* the grid cursor, with object 3 */
#define NAME_SPACE 0x20
#define NAME_PALETTE 1                  /* the typed tiles' palette */
#define TILE_CURSOR 0x0FF               /* the tile that marks where the next character goes */
#define TILE_ERASED 0x13D               /* a character taken back */
#define TILE_TYPED 0x100                /* a typed character's tile is this ORed with its number */
#define GRID_ROWS 5
#define GRID_COLUMNS 8
#define LAST_ROW 4
#define END_KEY_LEFT 0x60               /* the end key's two objects' places */
#define END_KEY_RIGHT 0xA0
#define CURSOR_START_PLACE 0x80
#define CURSOR_SPRITE_SET 4
#define PAD_DIRECTIONS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)
#define TYPE_SOUND 0x3B
#define ITEM_NEW_FILE_ONLY 5            /* the page row that does not mark the slot as begun */
#define CHEAT_FLAGS_SIZE 4
#define HIDDEN_ATTRIBUTE_CLEAR 0

/* The name buffer's place the length names: the buffer is NAME_LENGTH long, so a length of 8 has no place (a fault: the first). */
static unsigned name_place(const char *routine, unsigned length)
{
    return fault_index(routine, "name length", length, NAME_LENGTH);
}

static const uint8_t cheat_fill[CHEAT_FLAGS_SIZE] = { 0xC5, 0xFF, 0x7F, 0x45 };

/* The map entry of the name's `place`th character (the name is eight long: it stays in its row), set to tile `tile`. */
static void name_tile_put(unsigned place, unsigned tile)
{
    map_put(NAME_COLUMN + place, NAME_ROW, map_entry(tile, NAME_PALETTE));
}

/*
 * @routine 00C3:605 ShowNameCursor
 * WHAT IT DOES: Draws the blank tile where the next character of the name will go, and keeps a space in the name buffer
 * there.
 */
static void show_name_cursor(void)
{
    unsigned place = name_place("ShowNameCursor", g.menu_name_length);

    name_tile_put(place, TILE_CURSOR);
    g.menu_name[place] = NAME_SPACE;
}

/*
 * @routine 00C3:623 NameBackspace
 * WHAT IT DOES: Takes back the last character of the name: its tile is redrawn as the erased tile, the count goes down by one,
 * and the cursor tile goes where the character was.
 */
static void name_backspace(void)
{
    name_tile_put(g.menu_name_length, TILE_ERASED);
    if (g.menu_name_length == 0) {
        fault("NameBackspace", "name length", g.menu_name_length, 1);
        return;
    }
    g.menu_name_length--;
    g.menu_name[g.menu_name_length] = NAME_SPACE;
    show_name_cursor();
}

/*
 * @routine 00C3:5D2 NameTypeCharacter
 * WHAT IT DOES: Types the character the cursor is on: it is drawn at the next place, put in the buffer, the count goes up by
 * one, and unless the name is full the cursor tile follows it.
 */
static void name_type_character(void)
{
    const Object *cursor = &g.objects[NAME_OBJECT];
    unsigned row = OBJECT_OWN(const MenuCursor, cursor)->row;
    unsigned place = name_place("NameTypeCharacter", g.menu_name_length);
    uint8_t character;

    /* the grid is GRID_COLUMNS wide; its characters are the disc's first 32 bytes of the table (rows 0 to 3), the last row being
       the end key, which accepts the name instead of typing */
    if (row >= LAST_ROW) {                  /* a fault: nothing is typed */
        fault("NameTypeCharacter", "grid row", row, LAST_ROW);
        return;
    }
    character = file_menu_name_grid(row * GRID_COLUMNS + OBJECT_OWN(const MenuCursor, cursor)->value);

    name_tile_put(place, TILE_TYPED | character);
    g.menu_name[place] = character;
    g.menu_name_length++;
    if (g.menu_name_length != NAME_LENGTH)
        show_name_cursor();
}

/*
 * @routine 00C3:665 NameCursorTarget
 * WHAT IT DOES: Sends the name cursor object (and its pair, the next object) to the place of the grid character it is on: the
 * last row, the "end" key, is wide, from $60 to $A0.
 */
static void name_cursor_target(unsigned object)
{
    Object *a = &g.objects[object];
    Object *b = &g.objects[object + 1];
    uint8_t place = file_menu_name_row_place(CURSOR_ROW(a));

    CURSOR_TARGET_Y(a) = place;
    CURSOR_TARGET_Y(b) = place;
    if (CURSOR_ROW(a) == LAST_ROW) {
        CURSOR_TARGET_X(a) = END_KEY_LEFT;
        CURSOR_TARGET_X(b) = END_KEY_RIGHT;
    } else {
        place = file_menu_name_column_place(CURSOR_VALUE(a));
        CURSOR_TARGET_X(a) = place;
        CURSOR_TARGET_X(b) = place;
    }
    CURSOR_ON_ITS_WAY(a) = CURSOR_MOVING;
    CURSOR_ON_ITS_WAY(b) = CURSOR_MOVING;
}

/*
 * @routine 00C3:599 NameEntryStart
 * WHAT IT DOES: The name page's first step: the grid cursor (objects 2 and 3) is emptied, given its picture set and put at
 * the middle of the screen, sent to its grid place, the key repeat started afresh, the name buffer filled with spaces, the
 * count cleared and the first blank tile drawn; then the step goes on.
 */
WaitRun name_entry_start(void)
{
    object_clear(NAME_OBJECT + 1);
    object_clear(NAME_OBJECT);
    for (unsigned object = NAME_OBJECT; object <= NAME_OBJECT + 1; object++) {
        g.objects[object].sprite_set = CURSOR_SPRITE_SET;
        object_set_px_x_in_screen(&g.objects[object], CURSOR_START_PLACE);
        object_set_px_y_in_screen(&g.objects[object], CURSOR_START_PLACE);
    }
    name_cursor_target(NAME_OBJECT);
    menu_pad_repeat_reset();
    for (unsigned i = 0; i < NAME_LENGTH; i++)
        g.menu_name[i] = NAME_SPACE;
    g.menu_name_length = 0;
    show_name_cursor();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C3:7F7 NameUseDefault
 * WHAT IT DOES: Fills the name buffer with the selected slot's default name.
 */
static void name_use_default(void)
{
    for (unsigned i = 0; i < NAME_LENGTH; i++)
        g.menu_name[i] = file_menu_default_name((unsigned)(g.menu_selected_slot - 1), i);
}

/* The end of the name page (an untagged tail of NameEntryType in the reference, the static name_leave): the cursor objects' attributes cleared, the grid cursor gone, and page $0A. */
static void name_leave(void)
{
    g.objects[TYPED_CURSOR_OBJECT].sprite_attr = HIDDEN_ATTRIBUTE_CLEAR;
    g.objects[TYPED_CURSOR_OBJECT_B].sprite_attr = HIDDEN_ATTRIBUTE_CLEAR;
    object_clear(NAME_OBJECT);
    object_clear(NAME_OBJECT + 1);
    menu_set_page(PAGE_BACK);
}

/*
 * The name accepted (an untagged tail of NameEntryType in the reference, the static name_accept): the default name when
 * nothing was typed, the name put in the slot's name, its first flag byte set to 1 unless the page row is 5; a name equal to the cheat code fills the slot's bytes 1 to 5 with $C5, $FF, $7F, $45 and 1;
 * the slot's event is set and the rows drawn.
 */
static void name_accept(void)
{
    SaveSlot *slot;
    unsigned matches = 0;

    if (g.menu_name_length == 0)
        name_use_default();
    slot = slot_data((unsigned)(g.menu_selected_slot - 1));
    if (g.menu_chosen_item != ITEM_NEW_FILE_ONLY)
        slot->reached[0] = 1;
    for (unsigned i = 0; i < NAME_LENGTH; i++) {
        slot->name[i] = g.menu_name[i];
        if (g.menu_name[i] == file_menu_name_cheat(i))
            matches++;
    }
    if (matches == NAME_LENGTH) {
        for (unsigned i = 0; i < CHEAT_FLAGS_SIZE; i++)
            slot->reached[i] = cheat_fill[i];
        slot->reached[CHEAT_FLAGS_SIZE] = 1;
    }
    menu_event_set(g.menu_selected_slot);
    menu_draw_used_slot_rows();
    name_leave();
}

/*
 * @routine 00C3:6A3 NameEntryType
 * WHAT IT DOES: The name page's typing step: the pad with repeat moves the grid cursor (left and right by column, except on
 * the last row; up and down by row, five rows), the cursor objects glide and shake. Button I types the character (sound $3B;
 * a full name moves the cursor to the last row, keeping the place it came from, and goes on a step), or on the last row
 * accepts the name; button II erases the last character, or with an empty name leaves.
 */
WaitRun name_entry_type(void)
{
    Object *cursor = &g.objects[NAME_OBJECT];
    uint8_t bits;
    uint8_t trigger;

    menu_pad_repeat_update();
    bits = (uint8_t)(menu_pad_repeat_bits() & PAD_DIRECTIONS);
    if (bits != 0) {
        if ((bits & PAD_LEFT) && CURSOR_ROW(cursor) != LAST_ROW)
            CURSOR_VALUE(cursor) = (uint8_t)((CURSOR_VALUE(cursor) + GRID_COLUMNS - 1) % GRID_COLUMNS);
        if (bits & PAD_DOWN) {
            CURSOR_ROW(cursor)++;
            if (CURSOR_ROW(cursor) == GRID_ROWS)
                CURSOR_ROW(cursor) = 0;
        }
        if ((bits & PAD_RIGHT) && CURSOR_ROW(cursor) != LAST_ROW)
            CURSOR_VALUE(cursor) = (uint8_t)((CURSOR_VALUE(cursor) + 1) % GRID_COLUMNS);
        if (bits & PAD_UP) {
            /* the original counts the row down in a byte and takes a set bit 7 for the wrap past 0; the row is 0 to 4 */
            if (CURSOR_ROW(cursor) == 0)
                CURSOR_ROW(cursor) = LAST_ROW;
            else
                CURSOR_ROW(cursor)--;
        }
        name_cursor_target(NAME_OBJECT);
    }
    menu_cursor_glide_name();
    menu_cursor_jitter();
    trigger = menu_trigger();
    if (trigger & PAD_I) {
        if (CURSOR_ROW(cursor) == LAST_ROW) {
            name_accept();
            return WAIT_DONE;
        }
        name_type_character();
        sound_play(TYPE_SOUND);
        if (g.menu_name_length != NAME_LENGTH)
            return WAIT_DONE;
        g.menu_copy_from = CURSOR_VALUE(cursor);
        g.menu_copy_to = CURSOR_ROW(cursor);
        CURSOR_ROW(cursor) = LAST_ROW;
        name_cursor_target(NAME_OBJECT);
        menu_step_advance();
        return WAIT_DONE;
    }
    if ((trigger & PAD_II) == 0 || CURSOR_ROW(cursor) == LAST_ROW)
        return WAIT_DONE;
    if (g.menu_name_length == 0) {
        name_leave();
        return WAIT_DONE;
    }
    name_backspace();
    return WAIT_DONE;
}

/*
 * @routine 00C3:74E NameEntryEnd
 * WHAT IT DOES: The name page's last step, with the cursor on the last row: button I accepts the name; button II goes back to
 * typing: the cursor returns to the grid place it came from, the last character is dropped and the step goes back one.
 */
WaitRun name_entry_end(void)
{
    Object *cursor = &g.objects[NAME_OBJECT];
    uint8_t trigger;

    menu_pad_repeat_update();
    menu_cursor_glide_name();
    menu_cursor_jitter();
    trigger = menu_trigger();
    if ((trigger & (PAD_I | PAD_II)) == 0)
        return WAIT_DONE;
    if (trigger & PAD_I) {
        name_accept();
        return WAIT_DONE;
    }
    CURSOR_VALUE(cursor) = g.menu_copy_from;
    CURSOR_ROW(cursor) = g.menu_copy_to;
    name_cursor_target(NAME_OBJECT);
    g.menu_name_length--;
    show_name_cursor();
    menu_set_step((uint8_t)(g.mode_step - 1));
    return WAIT_DONE;
}
