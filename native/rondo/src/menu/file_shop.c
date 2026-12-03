/*
 * file_shop.c: the file menu's shop (page 15): the record list's entries, bought with the slot's total score, each of which
 * starts a stage (the record's menu/file_menu.c). Two cursor objects (0 and 1) mark the row (CURSOR_ROW, 7 the last) and the
 * column (CURSOR_VALUE); the entry is the row, plus 7 for the right column.
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/file_menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/state.h"

#define SHOP_ROWS 8
#define SHOP_LAST_ROW 7
#define SHOP_ENTRY_MARIA 0x0D
#define SHOP_SOUND_REFUSED 0x41
#define SHOP_SOUND_TAKEN 0x3F
#define SHOP_COLUMN_SHIFT 7             /* the right column's entries are the row plus 7 */
#define ATTRIBUTE_SHOWN 0x11
#define ATTRIBUTE_BOUGHT 0x51
#define ATTRIBUTE_PLAIN 0x41
#define EVENT_SCREENS 0x10              /* bit 4 of g.mode_events */
#define CENTRE 0x80
#define PLACE_Y_ROWS 0x88
#define PLACE_X_LEFT 0x08
#define PLACE_X_RIGHT 0xF8
#define PLACE_Y_LAST 0xC8
#define PLACE_X_LAST_LEFT 0x60
#define PLACE_X_LAST_RIGHT 0xA0
#define BUTTON_I 0x01
#define BUTTON_II 0x02
#define PAD_DIRECTIONS 0xF0
#define PAD_SIDES 0xA0
#define MENU_PAD_DOWN 0x40
#define MENU_PAD_UP 0x10
#define SLOT_BOUGHT_AT 0x22
#define SLOT_SCORE_AT 0x1F

#define CURSOR(n) (g.objects[n])

/*
 * @routine 00DF:739 PlaceShopCursor
 * WHAT IT DOES: Sends the shop's two cursor objects to the row's places: Y $88 and X $08 and $F8, or, on the last row, Y $C8
 * and X $60 and $A0; both marked moving.
 */
static void place_shop_cursor(void)
{
    if (CURSOR_ROW(&CURSOR(0)) == SHOP_LAST_ROW) {
        CURSOR_TARGET_Y(&CURSOR(0)) = PLACE_Y_LAST;
        CURSOR_TARGET_Y(&CURSOR(1)) = PLACE_Y_LAST;
        CURSOR_TARGET_X(&CURSOR(0)) = PLACE_X_LAST_LEFT;
        CURSOR_TARGET_X(&CURSOR(1)) = PLACE_X_LAST_RIGHT;
    } else {
        CURSOR_TARGET_Y(&CURSOR(0)) = PLACE_Y_ROWS;
        CURSOR_TARGET_Y(&CURSOR(1)) = PLACE_Y_ROWS;
        CURSOR_TARGET_X(&CURSOR(0)) = PLACE_X_LEFT;
        CURSOR_TARGET_X(&CURSOR(1)) = PLACE_X_RIGHT;
    }
    CURSOR_ON_ITS_WAY(&CURSOR(0)) = CURSOR_MOVING;
    CURSOR_ON_ITS_WAY(&CURSOR(1)) = CURSOR_MOVING;
}

/* The speed (8.8) that takes an object half the way to its place on one axis: half of the distance, signed. */
static int16_t half_way(uint8_t target, uint8_t position)
{
    uint8_t diff = (uint8_t)(target - position);
    unsigned positive = target >= position ? 0x80u : 0;
    uint8_t high = (uint8_t)(((diff >> 1) | positive) ^ 0x80);
    uint8_t low = (uint8_t)((diff & 1) << 7);

    return (int16_t)(high << 8 | low);
}

/* One cursor object's move towards its place, and its frame from the tick. */
static void move_shop_object(unsigned object)
{
    Object *o = &g.objects[object];

    if (CURSOR_ON_ITS_WAY(o) != 0) {
        o->vx = half_way(CURSOR_TARGET_X(o), object_x_low(o));
        o->vy = half_way(CURSOR_TARGET_Y(o), object_y_low(o));
        menu_halve_velocity(object);
        object_apply_velocity(object);
        if (object_x_low(o) == CURSOR_TARGET_X(o) && object_y_low(o) == CURSOR_TARGET_Y(o))
            CURSOR_ON_ITS_WAY(o) = 0;
    }
    menu_object_frame_from_tick(object);
}

/*
 * @routine 00DF:08F MoveShopCursor
 * WHAT IT DOES: Moves the two cursor objects: each, while moving, takes a velocity of half the distance left (signed), halved
 * again, applies it, and stops on its place; both take their frame from the tick.
 */
static void move_shop_cursor(void)
{
    move_shop_object(0);
    move_shop_object(1);
}

/* The entry the cursor is on: false on the last row. */
static bool shop_entry(unsigned *entry)
{
    unsigned row = CURSOR_ROW(&CURSOR(0));

    if (row == SHOP_LAST_ROW)
        return false;
    if (CURSOR_VALUE(&CURSOR(0)) != 0)
        row += SHOP_COLUMN_SHIFT;
    *entry = row;
    return true;
}

/*
 * @routine 00DF:124 ShowShopLine
 * WHAT IT DOES: Draws the price line for the cursor's entry and its name highlighted (attribute $11); an entry not reached
 * shows the unknown string.
 */
static void show_shop_line(void)
{
    unsigned entry;

    menu_draw_slot_record(0);
    if (!shop_entry(&entry))
        return;
    if (menu_slot_entry_reached(entry))
        menu_draw_entry_name(entry, ATTRIBUTE_SHOWN);
    else
        menu_draw_unknown_name(entry, ATTRIBUTE_SHOWN);
}

/*
 * @routine 00DF:151 HideShopLine
 * WHAT IT DOES: Draws the cursor's entry back in its plain look: the unknown string when not reached, else its name, $51 when
 * bought and $41 when not.
 */
static void hide_shop_line(void)
{
    unsigned entry;

    if (!shop_entry(&entry))
        return;
    if (menu_slot_entry_reached(entry))
        menu_draw_entry_name(entry, menu_slot_entry_bought(entry) ? ATTRIBUTE_BOUGHT : ATTRIBUTE_PLAIN);
    else
        menu_draw_unknown_name(entry, ATTRIBUTE_PLAIN);
}

/*
 * @routine 00DF:71B FileMenuShopStart
 * WHAT IT DOES: The shop page's first step: the cursor objects to the screen's middle, row and column 0, sent to the row's
 * places, the entry's line shown; the step goes on.
 */
WaitRun file_shop_start(void)
{
    object_set_x_low(&CURSOR(0), CENTRE);
    object_set_y_low(&CURSOR(0), CENTRE);
    object_set_x_low(&CURSOR(1), CENTRE);
    object_set_y_low(&CURSOR(1), CENTRE);
    CURSOR_VALUE(&CURSOR(0)) = 0;
    CURSOR_ROW(&CURSOR(0)) = 0;
    place_shop_cursor();
    show_shop_line();
    menu_step_advance();
    return WAIT_DONE;
}

/* Subtracts a BCD byte (and the borrow) as the decimal mode does; `carry` is the no-borrow flag. */
static uint8_t bcd_subtract(uint8_t a, uint8_t value, bool *carry)
{
    uint8_t low = (uint8_t)((a & 0x0F) - (value & 0x0F) - (*carry ? 0 : 1));
    uint8_t high = (uint8_t)((a >> 4) - (value >> 4) - ((low >> 4) & 1));
    uint8_t result = (uint8_t)((high << 4) | (low & 0x0F));

    if (low & 0x10)
        result = (uint8_t)(result - 0x06);
    if (high & 0x10)
        result = (uint8_t)(result - 0x60);
    *carry = !((high >> 4) & 1);
    return result;
}

/* An entry taken: its stage, Maria for the last entry, the screens asked for, and page $10. */
static void shop_take(unsigned entry)
{
    g.character = 0;
    if (entry == SHOP_ENTRY_MARIA)
        g.character++;
    g.stage = file_menu_shop_stage(entry);
    g.mode_events |= EVENT_SCREENS;
    sound_play(SHOP_SOUND_TAKEN);
    menu_set_page(PAGE_LEAVE);
}

/*
 * @routine 00DF:76F FileMenuShopStep
 * WHAT IT DOES: The shop's frame. The pad moves the cursor (left and right change column, except on the last row; up and down
 * change row) and the old and new entries' lines are redrawn; the objects move. Button I: on the last row, back to page $0A;
 * else an entry already bought starts its stage; one not bought is bought if the slot's total score reaches its price and the
 * slot has reached it (the price taken from the score in decimal, the slot's total redrawn), else sound $41. Button II: back
 * to page $0A.
 */
WaitRun file_shop_step(void)
{
    uint8_t trigger = menu_trigger();
    unsigned entry;
    uint8_t *slot;
    unsigned flag_at;

    if (trigger & PAD_DIRECTIONS) {
        hide_shop_line();
        if ((trigger & PAD_SIDES) && CURSOR_ROW(&CURSOR(0)) != SHOP_LAST_ROW)
            CURSOR_VALUE(&CURSOR(0)) ^= 1;
        if (trigger & MENU_PAD_DOWN) {
            CURSOR_ROW(&CURSOR(0))++;
            if (CURSOR_ROW(&CURSOR(0)) == SHOP_ROWS)
                CURSOR_ROW(&CURSOR(0)) = 0;
        }
        if (trigger & MENU_PAD_UP) {
            CURSOR_ROW(&CURSOR(0))--;
            if (CURSOR_ROW(&CURSOR(0)) & 0x80)
                CURSOR_ROW(&CURSOR(0)) = SHOP_LAST_ROW;
        }
        place_shop_cursor();
        show_shop_line();
    }
    move_shop_cursor();
    if ((trigger & BUTTON_I) == 0) {
        if (trigger & BUTTON_II)
            menu_set_page(PAGE_BACK);
        return WAIT_DONE;
    }
    if (!shop_entry(&entry)) {
        menu_set_page(PAGE_BACK);
        return WAIT_DONE;
    }
    if (!menu_slot_entry_bought(entry)) {
        bool carry = true;
        unsigned price;

        if (!menu_slot_score_reaches(entry) || !menu_slot_entry_reached(entry)) {
            sound_play(SHOP_SOUND_REFUSED);
            return WAIT_DONE;
        }
        slot = slot_bytes(g.save_slot);
        flag_at = SLOT_BOUGHT_AT + (entry >= 8 ? 1u : 0u);
        slot[flag_at] |= file_menu_bought_mask(entry);
        price = file_menu_record_score(entry);
        slot[SLOT_SCORE_AT] = bcd_subtract(slot[SLOT_SCORE_AT], (uint8_t)price, &carry);
        slot[SLOT_SCORE_AT + 1] = bcd_subtract(slot[SLOT_SCORE_AT + 1], (uint8_t)(price >> 8), &carry);
        slot[SLOT_SCORE_AT + 2] = bcd_subtract(slot[SLOT_SCORE_AT + 2], 0, &carry);
        menu_draw_slot_score();
    }
    shop_take(entry);
    return WAIT_DONE;
}
