/*
 * file_cursor.c: the file menu's pad and cursor (the record's menu/file_select.c).
 *
 * The menu reads the first pad with a key repeat, moves a cursor value up and down the items of the page, and shows it
 * as two cursor objects that glide (or shake) to the place the value names. The cursor value is the object's work_d, its
 * target place work_f (X) and work_g (Y), and work_e says it is on its way. The same code moves the name page's two
 * cursor objects, 2 and 3.
 */
#include "data/file_menu_tables.h"
#include "math/math.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/pad.h"
#include "system/state.h"

#define REPEAT_BUTTONS 8
#define REPEAT_FIRST 24                 /* frames a button is held before it repeats, and then between repeats */
#define REPEAT_NEXT 12
#define BUTTON_UP 0x10
#define BUTTON_DOWN 0x40
#define FRAME_FIRST 1
#define FRAMES_TURNING 8                /* the eight pictures a cursor turns through, each for four ticks */
#define SHAKE_MASK 0x0F
#define SHAKE_CENTRE 8
#define ITEM_NEEDS_DATA 0x14            /* an item that cannot be picked while the file has no data */
#define ITEM_NEEDS_ROOM 0x15            /* an item that cannot be picked while the slot is full */
#define CURSOR_MOVING 1
#define BELOW_PLACE 0xB0                /* a cursor below this Y shows the other picture */
#define SHIFT_FIRST_OBJECT 0x10
#define SHIFT_END_OBJECT 0x40

static uint8_t repeat_count[REPEAT_BUTTONS];
static uint8_t repeat_bits;
static bool slot_not_full;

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
#define CURSOR_VALUE(o) (g.objects[o].work_d)
#define TARGET_X(o) (g.objects[o].work_f)
#define TARGET_Y(o) (g.objects[o].work_g)
#define MOVING(o) (g.objects[o].work_e)

/*
 * @routine 00C4:5BA SetCursorTarget
 * @routine 00C4:5B6 SetCursorTargets
 * WHAT IT DOES: Sends a cursor object to the place its cursor value names (one pair of places for each value and each of
 * the two cursors), and marks it as on its way.
 */
static void set_cursor_target(unsigned object)
{
    TARGET_X(object) = file_menu_cursor_place(CURSOR_VALUE(object), object & 1, 0);
    TARGET_Y(object) = file_menu_cursor_place(CURSOR_VALUE(object), object & 1, 1);
    MOVING(object) = CURSOR_MOVING;
}

/*
 * @routine 00C4:46A SetCursorValue
 * WHAT IT DOES: Puts both cursors on the cursor value and sends them to its place.
 */
void menu_cursor_set_value(uint8_t value)
{
    CURSOR_VALUE(0) = value;
    CURSOR_VALUE(1) = value;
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
        CURSOR_VALUE(object) = value;
        g.objects[object].x_lo = file_menu_cursor_place(value, object & 1, 0);
        g.objects[object].y_lo = file_menu_cursor_place(value, object & 1, 1);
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
    Object *o = &g.objects[object];
    int16_t x = (int16_t)(o->vx_hi << 8 | o->vx_lo);
    int16_t y = (int16_t)(o->vy_hi << 8 | o->vy_lo);

    x = (int16_t)(x >> 1);
    y = (int16_t)(y >> 1);
    o->vx_hi = (uint8_t)((uint16_t)x >> 8);
    o->vx_lo = (uint8_t)x;
    o->vy_hi = (uint8_t)((uint16_t)y >> 8);
    o->vy_lo = (uint8_t)y;
}

/* A speed of half the distance to `aim` from `place` (a 9-bit difference rotated down, its sign flipped): high byte,
   then the low byte's top bit. */
static void speed_toward(uint8_t aim, uint8_t place, uint8_t *high, uint8_t *low)
{
    uint8_t diff = (uint8_t)(aim - place);
    bool no_borrow = aim >= place;

    *high = (uint8_t)(((no_borrow ? 0x80 : 0) | (diff >> 1)) ^ 0x80);
    *low = (uint8_t)((diff & 1) ? 0x80 : 0);
}

/* A cursor object one frame towards (aim_x, aim_y), a quarter of the way: its speed set, halved again and applied. */
static void move_toward(unsigned object, uint8_t aim_x, uint8_t aim_y)
{
    Object *o = &g.objects[object];

    speed_toward(aim_x, o->x_lo, &o->vx_hi, &o->vx_lo);
    speed_toward(aim_y, o->y_lo, &o->vy_hi, &o->vy_lo);
    menu_halve_velocity(object);
    object_apply_velocity(object);
}

/* The moving flag cleared once the object is on its target. */
static void stop_on_target(unsigned object)
{
    if (g.objects[object].x_lo == TARGET_X(object) && g.objects[object].y_lo == TARGET_Y(object))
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
        index = (o->y_lo >= BELOW_PLACE ? 2u : 0u) | (object >= 3 ? 1u : 0u);
        o->frame = file_menu_cursor_frame(index);
        stop_on_target(object);
    }
    if ((uint8_t)(o->frame - FRAME_FIRST) < FRAMES_TURNING)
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
        uint8_t aim_x = (uint8_t)((next_random(g.random) & SHAKE_MASK) - SHAKE_CENTRE + TARGET_X(object));
        uint8_t aim_y = (uint8_t)((next_random(g.random) & SHAKE_MASK) - SHAKE_CENTRE + TARGET_Y(object));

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
 * menu). An item that cannot be picked repeats the move. The table index a pass after the first reads the first and last
 * items by is the index of the cursor places the move left (the original's registers carried it), reproduced here.
 */
void menu_cursor_move_by_pad(unsigned menu)
{
    unsigned index = menu;

    for (;;) {
        uint8_t pressed = pad_pressed(0) & (BUTTON_UP | BUTTON_DOWN);
        uint8_t value;

        if (pressed == 0)
            return;
        value = CURSOR_VALUE(0);
        if ((pressed & BUTTON_DOWN) == 0) {
            value--;
            if (value == file_menu_cursor_first_item(index))
                value = (uint8_t)(file_menu_cursor_last_item(index) - 1);
        } else {
            value++;
            if (value == file_menu_cursor_last_item(index))
                value = (uint8_t)(file_menu_cursor_first_item(index) + 1);
        }
        menu_cursor_set_value(value);
        index = (uint8_t)((uint8_t)((value << 1) | 1) << 1);
        if (CURSOR_VALUE(0) == ITEM_NEEDS_DATA && (slot_bytes(g.save_slot)[SLOT_FIRST_BYTE] & 1) == 0)
            continue;
        if (CURSOR_VALUE(0) == ITEM_NEEDS_ROOM && slot_not_full)
            continue;
        return;
    }
}

/*
 * @routine 00C4:3F6 ShiftObjectsByScrollChange
 * WHAT IT DOES: Moves the menu's objects 16 to 63 sideways by what the menu's scroll has moved since the last time, so they
 * stay where they are on the screen.
 * HOW: The X scroll word kept last time (in the first X and Y speed bytes, which the menu has no other use for) less the
 * scroll's X word now is kept in their place as the shift, and added to the X place of each of the objects.
 */
void menu_objects_shift_by_scroll(void)
{
    uint16_t kept = (uint16_t)(g.speed_y[0] << 8 | g.speed_x[0]);
    uint16_t now = (uint16_t)(g.scroll_x_hi[0] << 8 | g.scroll_x_lo[0]);
    uint16_t shift = (uint16_t)(kept - now);

    g.speed_x[0] = (uint8_t)shift;
    g.speed_y[0] = (uint8_t)(shift >> 8);
    for (unsigned object = SHIFT_FIRST_OBJECT; object < SHIFT_END_OBJECT; object++) {
        uint16_t x = (uint16_t)(g.objects[object].x_hi << 8 | g.objects[object].x_lo);

        x = (uint16_t)(x + shift);
        g.objects[object].x_hi = (uint8_t)(x >> 8);
        g.objects[object].x_lo = (uint8_t)x;
    }
}
