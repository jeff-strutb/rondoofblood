/*
 * file_cursor.c: the file menu's pad and cursor (the record's menu/file_select.c).
 *
 * The menu reads the first pad with a key repeat, moves a cursor value up and down the items of the page, and shows it
 * as two cursor objects that glide (or shake) to the place the value names. The cursor value is the object's CURSOR_VALUE, its
 * target place CURSOR_TARGET_X and CURSOR_TARGET_Y, and CURSOR_ON_ITS_WAY says it is on its way. The same code moves the name page's two
 * cursor objects, 2 and 3.
 */
#include "data/file_menu_tables.h"
#include "math/math.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/dev_state.h"
#include "system/pad.h"
#include "system/state.h"

#define REPEAT_BUTTONS 8
#define REPEAT_FIRST 24                 /* frames a button is held before it repeats, and then between repeats */
#define REPEAT_NEXT 12
#define FRAME_FIRST 1
#define FRAMES_TURNING 8                /* the eight pictures a cursor turns through, each for four ticks */
#define SHAKE_MASK 0x0F
#define SHAKE_CENTRE 8
#define ITEM_NEEDS_DATA 0x14            /* an item that cannot be picked while the file has no data */
#define ITEM_NEEDS_ROOM 0x15            /* an item that cannot be picked while the slot is full */
#define BELOW_PLACE 0xB0                /* a cursor below this Y shows the other picture */
#define SHIFT_FIRST_OBJECT 0x10
#define SHIFT_END_OBJECT 0x40

static uint8_t repeat_count[REPEAT_BUTTONS];
STATE_KEEP(repeat_count);
static uint8_t repeat_bits;
STATE_KEEP(repeat_bits);
static bool slot_not_full;
STATE_KEEP(slot_not_full);

/*
 * @routine 00C3:2E7 PadRepeatReset
 * WHAT IT DOES: Starts the menu's key repeat afresh: no button is down, and each of the eight buttons waits the full
 * first delay.
 */
void menu_pad_repeat_reset(void)
{
    repeat_bits = 0;
    for (unsigned b = 0; b < REPEAT_BUTTONS; b++)
        repeat_count[b] = REPEAT_FIRST;
}

/*
 * @routine 00C4:025 PadRepeatUpdate
 * WHAT IT DOES: Gives the menu a pad with key repeat: for each of the eight pad bits, a bit that is set on the frame the
 * button goes down and then every 12 frames after 24 held. A held button counts its counter down; at zero it loads 12 and
 * sets the bit. A released button clears its counter.
 */
void menu_pad_repeat_update(void)
{
    uint8_t pressed = pad_pressed(0);
    uint8_t held = pad_held(0);

    repeat_bits = 0;
    for (unsigned b = 0; b < REPEAT_BUTTONS; b++) {
        uint8_t bit = (uint8_t)(1u << b);
        bool event = false;

        if (pressed & bit) {
            repeat_count[b] = REPEAT_FIRST;
            event = true;
        } else if (held & bit) {
            if (--repeat_count[b] == 0) {
                repeat_count[b] = REPEAT_NEXT;
                event = true;
            }
        } else {
            repeat_count[b] = 0;
        }
        if (event)
            repeat_bits |= bit;
    }
}

uint8_t menu_pad_repeat_bits(void)
{
    return repeat_bits;
}

void menu_set_slot_not_full(bool not_full)
{
    slot_not_full = not_full;
}

/* A cursor object's cursor value, and the place it is sent to. */
#define VALUE_OF(o) CURSOR_VALUE(&g.objects[o])
#define TARGET_X(o) CURSOR_TARGET_X(&g.objects[o])
#define TARGET_Y(o) CURSOR_TARGET_Y(&g.objects[o])
#define MOVING(o) CURSOR_ON_ITS_WAY(&g.objects[o])

/*
 * @routine 00C4:5BA SetCursorTarget
 * @routine 00C4:5B6 SetCursorTargets
 * WHAT IT DOES: Sends a cursor object to the place its cursor value names (one pair of places for each value and each of
 * the two cursors), and marks it as on its way.
 */
static void set_cursor_target(unsigned object)
{
    TARGET_X(object) = file_menu_cursor_place(VALUE_OF(object), object & 1, 0);
    TARGET_Y(object) = file_menu_cursor_place(VALUE_OF(object), object & 1, 1);
    MOVING(object) = CURSOR_MOVING;
}

/*
 * @routine 00C4:46A SetCursorValue
 * WHAT IT DOES: Puts both cursors on the cursor value and sends them to its place.
 */
void menu_cursor_set_value(uint8_t value)
{
    VALUE_OF(0) = value;
    VALUE_OF(1) = value;
    set_cursor_target(0);
    set_cursor_target(1);
}

/*
 * @routine 00C4:4D0 PlaceCursorObject
 * @routine 00C4:4CA PlaceCursorObjects
 * WHAT IT DOES: Makes the two cursor objects afresh at the place the cursor value names: the object cleared, given its
 * picture set 4, the value and the place.
 */
void menu_cursor_place_objects(uint8_t value)
{
    for (unsigned object = 0; object < CURSOR_OBJECTS; object++) {
        object_clear(object);
        g.objects[object].sprite_set = 4;
        VALUE_OF(object) = value;
        /* object_clear above left the pixel's high byte (the screen) and the fractions 0 */
        object_set_px_x_in_screen(&g.objects[object], file_menu_cursor_place(value, object & 1, 0));
        object_set_px_y_in_screen(&g.objects[object], file_menu_cursor_place(value, object & 1, 1));
    }
}

/*
 * @routine 00C4:5E9 ObjectFrameFromTick
 * WHAT IT DOES: Gives an object the picture frame (1 to 8) that the frame counter says: a frame lasts four ticks, and the
 * eight frames go round.
 */
void menu_object_frame_from_tick(unsigned object)
{
    g.objects[object].frame = (uint8_t)(((g.frame_tick >> 2) & 0x07) + FRAME_FIRST);
}

/*
 * @routine 00C4:5D4 HalveObjectVelocity
 * WHAT IT DOES: Halves an object's speed along both axes, keeping the sign.
 */
void menu_halve_velocity(unsigned object)
{
    object_halve_velocity(&g.objects[object]);
}

/* A speed (8.8) of half the distance from `place` to `aim`: the original rotates the byte difference d = aim - place right
   through the carry (set when aim >= place), and flips the top bit. That is d * 128 for aim >= place, and (d - 256) * 128
   for aim < place: (aim - place) * 128 as a signed 16-bit value in both cases (the product is within -0x7F80..0x7F80). */
static int16_t speed_toward(int aim, int place)
{
    return (int16_t)((aim - place) * 0x80);
}

/* A cursor object one frame towards (aim_x, aim_y), a quarter of the way: its speed set, halved again and applied. */
static void move_toward(unsigned object, int aim_x, int aim_y)
{
    Object *o = &g.objects[object];

    o->vx = speed_toward(aim_x, object_px_x_in_screen(o));
    o->vy = speed_toward(aim_y, object_px_y_in_screen(o));
    menu_halve_velocity(object);
    object_apply_velocity(object);
}

/* The moving flag cleared once the object is on its target. */
static void stop_on_target(unsigned object)
{
    if (object_px_x_in_screen(&g.objects[object]) == TARGET_X(object) && object_px_y_in_screen(&g.objects[object]) == TARGET_Y(object))
        MOVING(object) = 0;
}

/*
 * @routine 00C4:4F4 GlideCursorObject
 * @routine 00C4:4EF GlideCursorObjects
 * WHAT IT DOES: Moves a cursor object a quarter of the way to its target each frame, and stops it there; shows its picture
 * frame from a table by whether it is below $B0 and whether the object is 3 or 4 while it is moving, or the frame that
 * turns with the tick once it has arrived.
 */
static void glide_cursor(unsigned object)
{
    Object *o = &g.objects[object];

    if (MOVING(object) != 0) {
        unsigned index;

        move_toward(object, TARGET_X(object), TARGET_Y(object));
        index = (object_px_y_in_screen(o) >= BELOW_PLACE ? 2u : 0u) | (object >= 3 ? 1u : 0u);
        o->frame = file_menu_cursor_frame(index);
        stop_on_target(object);
    }
    if (o->frame >= FRAME_FIRST && o->frame < FRAME_FIRST + FRAMES_TURNING)
        menu_object_frame_from_tick(object);
}

void menu_cursor_glide_name(void)
{
    glide_cursor(NAME_CURSOR_FIRST);
    glide_cursor(NAME_CURSOR_FIRST + 1);
}

/*
 * @routine 00C4:55D JitterCursorObject
 * @routine 00C4:559 JitterCursorObjects
 * WHAT IT DOES: GlideCursorObject's way of moving, aimed at a point a few pixels off the target, chosen at random on each
 * axis each frame, so the cursor looks to shake as it settles; its picture frame always turns with the tick.
 */
static void jitter_cursor(unsigned object)
{
    if (MOVING(object) != 0) {
        /* the original stores each aim in a byte; the targets in the disc's cursor places run from $10 to $F0, so the aim
           (target - 8 .. target + 7) stays within $08..$F7 and never wraps */
        int aim_x = (int)(next_random(&g.random) & SHAKE_MASK) - SHAKE_CENTRE + TARGET_X(object);
        int aim_y = (int)(next_random(&g.random) & SHAKE_MASK) - SHAKE_CENTRE + TARGET_Y(object);

        move_toward(object, aim_x, aim_y);
        stop_on_target(object);
    }
    menu_object_frame_from_tick(object);
}

void menu_cursor_jitter(void)
{
    jitter_cursor(0);
    jitter_cursor(1);
}

/*
 * @routine 00C4:473 CursorMoveByPad
 * WHAT IT DOES: Moves the menu cursor up or down by the pad's new presses, wrapping within the menu's first and last item,
 * and over the items that cannot be picked: item $14 when the file has no data (bit 0 of its first byte clear), item $15
 * when the slot is full.
 * HOW: Up or down takes one from or adds one to the cursor value; at the first item's edge it wraps to the last (tables by
 * menu). An item that cannot be picked repeats the move.
 * wrong: the reference CursorMoveByPad sets y = SetCursorValue's returned index (the byte offset into the cursor places,
 * 4 * value + 2 for the cursor 1) and reads CURSOR_FIRST_ITEMS + y and CURSOR_LAST_ITEMS + y with it on the next pass, not
 * the menu number; so after an item that cannot be picked the first and last items come from the wrong table entries
 * (bytes beyond the six menus' entries, on into the disc's code bytes). The index is a byte, so the 256-entry tables from
 * the disc hold it; the original's behaviour is kept.
 */
void menu_cursor_move_by_pad(unsigned menu)
{
    unsigned index = menu;

    for (;;) {
        uint8_t pressed = pad_pressed(0) & (PAD_UP | PAD_DOWN);
        uint8_t value;

        if (pressed == 0)
            return;
        value = VALUE_OF(0);
        if ((pressed & PAD_DOWN) == 0) {
            value--;
            if (value == file_menu_cursor_first_item(index))
                value = (uint8_t)(file_menu_cursor_last_item(index) - 1);
        } else {
            value++;
            if (value == file_menu_cursor_last_item(index))
                value = (uint8_t)(file_menu_cursor_first_item(index) + 1);
        }
        menu_cursor_set_value(value);
        index = (uint8_t)(((value << 1) | 1) << 1);  /* SetCursorValue's index byte */
        if (VALUE_OF(0) == ITEM_NEEDS_DATA && (slot_data(menu_chosen_slot())->character_bits & 1) == 0)
            continue;
        if (VALUE_OF(0) == ITEM_NEEDS_ROOM && slot_not_full)
            continue;
        return;
    }
}

/*
 * @routine 00C4:3F6 ShiftObjectsByScrollChange
 * WHAT IT DOES: Moves the menu's objects 16 to 63 sideways by what the menu's scroll has moved since the last time, so they
 * stay where they are on the screen.
 * HOW: The X scroll word kept last time (g.menu_scroll_kept, the menu's first X and Y speed bytes in the original) less the
 * scroll's X word now is kept in their place as the shift, and added to the X place of each of the objects.
 */
void menu_objects_shift_by_scroll(void)
{
    int16_t kept = g.menu_scroll_kept;
    int16_t now = (int16_t)scroll_px(g.scroll_x[0]);
    int16_t shift = (int16_t)(kept - now);

    g.menu_scroll_kept = shift;
    for (unsigned object = SHIFT_FIRST_OBJECT; object < SHIFT_END_OBJECT; object++) {
        /* a 16-bit add of the signed shift to the object's pixel word */
        object_set_px_x(&g.objects[object], (uint16_t)(object_px_x(&g.objects[object]) + shift));
    }
}
