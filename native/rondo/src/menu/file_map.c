/*
 * file_map.c: the file menu's stage map (page 12; the record's menu/file_menu.c): the stages the selected slot has reached,
 * each marked on a map; the pad moves between neighbouring ones that are open; button I takes the stage chosen. The slot's
 * progress holds the position; whether the map was left by button II is kept apart (the original held it in the progress's
 * bit 7, cleared again before anything else reads the progress). The open positions are what
 * slot_last_cleared leaves in the slot's flags (menu_slot_cleared).
 */
#include <stdint.h>

#include "audio/audio.h"
#include "data/file_menu_tables.h"
#include "math/math.h"
#include "menu/file_menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/state.h"

#define MARK_FIRST 0x20                 /* the marks are objects $20 to $2D, their shadows $10 to $1D */
#define MARK_SHADOW_SHIFT 0x10
#define PATH_OBJECT 0x30
#define MAP_OBJECT 0                    /* the map page's first object: its picture, then the cursor that rides the path */
#define MOVE_SOUND 0x22
#define SELECT_SOUND 0x3F
#define PICTURE_SET_MAP 5
#define MARK_FRAME_OPEN 0x0D
#define MARK_ATTRIBUTE_LIT 0x10
#define POSITION_LINKED 0x01            /* position 1 lights the mark of position 3 as well */
#define POSITION_LINK_EXTRA 0x03
#define NO_NEIGHBOUR_LEFT 4             /* the second choices when left or right leads to a closed position */
#define NO_NEIGHBOUR_RIGHT 5
#define PAD_SIDES (PAD_LEFT | PAD_RIGHT)
#define DIRECTION_LEFT 0                /* the neighbour table's rows, in the order the original finds a direction in the pad */
#define DIRECTION_DOWN 1
#define DIRECTION_RIGHT 2
#define DIRECTION_UP 3
#define CURSOR_WAVE_VALUE 5
#define LIST_NOTICE 0x19
#define SCRIPT_MAP 0x0F
#define SCRIPT_SLOT 0x0E
#define LIST_ITEMS 0x0F
#define LIST_START_SCREEN 0x0D
#define LIST_SLOT_DATA 0x13
#define LIST_SLOT_NEW 0x12
#define CURSOR_AFTER_II 0x15
#define CURSOR_AFTER_I 0x13
#define BLINK_MASK 0x10
#define BLINK_FIRST 0x10
#define BLINK_END 0x1E
#define OBJECTS_SLOT_DATA 3
#define OBJECTS_SLOT_NEW 5
#define SHIFT_FIRST_OBJECT 0x10
#define SHIFT_END_OBJECT 0x40
#define MARKS 14
#define PAGE_SLOT_PANEL 7

static uint8_t entry_position;          /* the position the map was entered with */
STATE_KEEP(entry_position);

static bool left_by_button_ii;          /* the map was left by button II: the position is the entry position */
STATE_KEEP(left_by_button_ii);

#define PROGRESS (g.menu_slot_progress[menu_chosen_slot()])

/*
 * @routine 00DF:1F9 DrawMapStrings
 * WHAT IT DOES: Draws the strings of the map's position: its name, then the character's text for it.
 */
static void draw_map_strings(void)
{
    menu_draw_file_text(file_menu_map_name(PROGRESS));
    menu_draw_file_text(file_menu_map_text(g.menu_slot_character[menu_chosen_slot()], PROGRESS));
}

/*
 * @routine 00DF:068 PlaceMapMarks
 * WHAT IT DOES: Puts the map's 14 marks (objects $20 to $2D) and their shadows (objects $10 to $1D) at their places; a mark
 * whose position is open gets frame $0D.
 */
static void place_map_marks(void)
{
    for (unsigned k = 0; k < MARKS; k++) {
        unsigned mark = MARK_FIRST + k;
        unsigned shadow = mark - MARK_SHADOW_SHIFT;

        object_clear(mark);
        g.objects[mark].sprite_set = PICTURE_SET_MAP;
        g.objects[shadow].sprite_set = PICTURE_SET_MAP;
        object_set_px_x_in_screen(&g.objects[mark], file_menu_map_x(k));
        object_set_px_x_in_screen(&g.objects[shadow], file_menu_map_x(k));
        object_set_px_y_in_screen(&g.objects[mark], file_menu_map_y(k));
        object_set_px_y_in_screen(&g.objects[shadow], file_menu_map_y(k));
        if (menu_slot_cleared(k))
            g.objects[mark].frame = MARK_FRAME_OPEN;
    }
}

/* A mark lit (or put out): its shadow's start argument counted up (or cleared; the blink tests it for not zero), and, when its position is closed, its frame
   $0D and attribute $10 (or frame 0). */
static void light_mark(unsigned mark, bool light)
{
    if (light)
        g.objects[mark + MARK_SHADOW_SHIFT].start_arg++;
    else
        g.objects[mark + MARK_SHADOW_SHIFT].start_arg = 0;
    if (!menu_slot_cleared(mark)) {
        if (light) {
            g.objects[mark + MARK_FIRST].frame = MARK_FRAME_OPEN;
            g.objects[mark + MARK_FIRST].sprite_attr = MARK_ATTRIBUTE_LIT;
        } else {
            g.objects[mark + MARK_FIRST].frame = 0;
        }
    }
}

/* The marks of the position the slot is on: position 1 also has the mark of position 3. */
static void position_marks(bool light)
{
    unsigned position = PROGRESS;

    if (position == POSITION_LINKED)
        light_mark(POSITION_LINK_EXTRA, light);
    light_mark(file_menu_map_link(position), light);
}

/*
 * @routine 00DF:097 LightMapMarks
 * @routine 00DF:116 PutOutMapMarks
 * WHAT IT DOES: Lights, or puts out, the marks beside the slot's position.
 */
static void light_map_marks(void)
{
    position_marks(true);
}

static void put_out_map_marks(void)
{
    position_marks(false);
}

/*
 * @routine 00DF:0CA PlaceMapPath
 * WHAT IT DOES: Puts object $30, the path from the slot's position, on the map, when the position has one.
 */
static void place_map_path(void)
{
    unsigned position = PROGRESS;
    unsigned path = file_menu_map_path(position);

    object_clear(PATH_OBJECT);
    if (path == 0)
        return;
    g.objects[PATH_OBJECT].start_arg = (uint8_t)path;
    object_set_px_x_in_screen(&g.objects[PATH_OBJECT], file_menu_map_path_x(position));
    object_set_px_y_in_screen(&g.objects[PATH_OBJECT], file_menu_map_path_y(position));
    g.objects[PATH_OBJECT].sprite_set = PICTURE_SET_MAP;
}

/*
 * @routine 00DF:148 MoveMapCursor
 * WHAT IT DOES: Animates object 0, the map's cursor, and puts it at the slot's position with a vertical wave.
 */
static void move_map_cursor(void)
{
    unsigned position = PROGRESS;
    int16_t wave;
    int offset;

    (void)object_play_list(0, file_menu_map_cursor_list());
    wave = scale_by_sine((uint8_t)(g.frame_tick << 2), CURSOR_WAVE_VALUE);
    /* the product's middle byte is the signed offset (the 24-bit product is negated for the second half of the angles); the
       original adds it to the Y byte; the disc's map Y places run $30 to $70, so the sum stays in a byte */
    offset = (int8_t)step_fraction(wave);
    object_set_px_y_in_screen(&g.objects[MAP_OBJECT], (uint8_t)(file_menu_map_y(position) + offset));
    object_set_px_x_in_screen(&g.objects[MAP_OBJECT], file_menu_map_x(position));
}

/*
 * @routine 00DF:18C BlinkMapMarks
 * WHAT IT DOES: Blinks the lit marks (objects $10 to $1D): an object with a start argument shows its frame on every other 16
 * frames.
 */
static void blink_map_marks(void)
{
    for (unsigned object = BLINK_FIRST; object < BLINK_END; object++) {
        g.objects[object].frame = 0;
        if (g.objects[object].start_arg != 0 && (g.frame_tick & BLINK_MASK) != 0)
            g.objects[object].frame = file_menu_map_blink_frame(object - BLINK_FIRST);
    }
}

/*
 * @routine 00DF:1B6 AnimateMapPath
 * WHAT IT DOES: Steps the path object's animation, when it has one.
 */
static void animate_map_path(void)
{
    unsigned path = g.objects[PATH_OBJECT].start_arg;

    if (path != 0)
        (void)object_play_list(PATH_OBJECT, file_menu_map_path_list(path));
}

/* To a neighbour, if it is open: marks put out, the position moved, path, marks and strings drawn, a sound. */
static bool move_to(unsigned neighbour)
{
    if (!menu_slot_cleared(neighbour))
        return false;
    put_out_map_marks();
    PROGRESS = (uint8_t)neighbour;
    place_map_path();
    light_map_marks();
    draw_map_strings();
    sound_play(MOVE_SOUND);
    return true;
}

/*
 * @routine 00DE:6E1 MoveOnMap
 * WHAT IT DOES: Moves the slot's position by the pad: to the neighbour in the direction pressed when it is open; for left or
 * right, when that one is closed, to the one the fifth or sixth table gives, if open.
 */
static void move_on_map(void)
{
    uint8_t trigger = menu_trigger();
    unsigned direction;

    /* the first direction found, from the pad's top bit down: left, down, right, up */
    if (trigger & PAD_LEFT)
        direction = DIRECTION_LEFT;
    else if (trigger & PAD_DOWN)
        direction = DIRECTION_DOWN;
    else if (trigger & PAD_RIGHT)
        direction = DIRECTION_RIGHT;
    else if (trigger & PAD_UP)
        direction = DIRECTION_UP;
    else
        return;
    if (move_to(file_menu_map_neighbour(direction, PROGRESS)))
        return;
    if ((trigger & PAD_SIDES) == 0)
        return;
    (void)move_to(file_menu_map_neighbour((trigger & PAD_LEFT) ? NO_NEIGHBOUR_LEFT : NO_NEIGHBOUR_RIGHT, PROGRESS));
}

/*
 * @routine 00DF:01A PlaceMapBackground
 * WHAT IT DOES: Puts object 0 on the map screen: picture set 5, frame 1.
 */
static void place_map_background(void)
{
    object_clear(MAP_OBJECT);
    g.objects[MAP_OBJECT].sprite_set = PICTURE_SET_MAP;
    g.objects[MAP_OBJECT].frame++;
}

/*
 * @routine 00DE:5AE FileMenuMapStart
 * WHAT IT DOES: The map page's first step: the game state wiped, list $19 and script $0F, the position kept, the open
 * positions found, and the map's objects placed.
 * WAITS: yes, in the reset (the vertical blank).
 */
WaitRun file_map_start(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    list_channel_start(0, LIST_KIND_ONCE, LIST_NOTICE);
    script_slot_start(0, 1, SCRIPT_MAP);
    entry_position = PROGRESS;
    (void)slot_last_cleared();
    place_map_background();
    menu_place_marks();
    menu_place_portraits();
    place_map_marks();
    light_map_marks();
    place_map_path();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00DE:5DB FileMenuMapDraw
 * WHAT IT DOES: The map page's second step: the position's strings drawn.
 */
WaitRun file_map_draw(void)
{
    draw_map_strings();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00DE:5E1 FileMenuMapStep
 * WHAT IT DOES: The map's frame: the objects animate and the pad moves the position. Button I goes on a step with sound $3F;
 * button II goes on a step with the entry position put back, bit 7 set.
 */
WaitRun file_map_step(void)
{
    uint8_t trigger;

    move_map_cursor();
    menu_animate_marks();
    blink_map_marks();
    animate_map_path();
    move_on_map();
    trigger = menu_trigger();
    if ((trigger & (PAD_I | PAD_II)) == 0)
        return WAIT_DONE;
    menu_step_advance();
    if (trigger & PAD_I) {
        left_by_button_ii = false;
        sound_play(SELECT_SOUND);
    } else {
        left_by_button_ii = true;
        PROGRESS = entry_position;
    }
    return WAIT_DONE;
}

/*
 * @routine 00DE:613 FileMenuMapLeaveStart
 * WHAT IT DOES: The map page's step after the pick: the game state wiped, the start screen's lists again.
 * WAITS: yes, in the reset (the vertical blank).
 */
WaitRun file_map_leave_start(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    list_channel_start(0, LIST_KIND_ONCE, LIST_START_SCREEN);
    list_channel_start(7, LIST_KIND_COPIES, 0);
    list_channel_start(6, LIST_KIND_COPIES, 1);
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00DE:62B FileMenuMapLeaveObjects
 * WHAT IT DOES: Puts the slot page's objects back; the cursor on item $15 when button II left the map (the bit cleared), else
 * on $13.
 */
WaitRun file_map_leave_objects(void)
{
    unsigned item = CURSOR_AFTER_I;

    list_channel_start(0, LIST_KIND_ONCE, LIST_ITEMS);
    menu_place_object_list(0);
    if (left_by_button_ii) {
        left_by_button_ii = false;
        item = CURSOR_AFTER_II;
    }
    menu_cursor_place_objects((uint8_t)item);
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00DE:64C FileMenuMapLeaveList
 * WHAT IT DOES: Draws the slot menu and starts list $13 for a slot with data, $12 without.
 */
WaitRun file_map_leave_list(void)
{
    menu_draw_slot_menu();
    list_channel_start(0, LIST_KIND_ONCE, (slot_data(menu_chosen_slot())->character_bits & 0x01) ? LIST_SLOT_DATA : LIST_SLOT_NEW);
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00DE:663 FileMenuMapLeaveDraw
 * WHAT IT DOES: Draws the slot page a screen to the left of the map and goes back to page 7: script $0E, the slot's details,
 * name and percentage, its objects and character picture, then objects $10 to $3F moved a screen left and the scroll a
 * screen right.
 */
WaitRun file_map_leave_draw(void)
{
    unsigned slot = menu_chosen_slot();

    script_slot_start(0, 1, SCRIPT_SLOT);
    menu_draw_slot_details();
    menu_draw_cursor_row_digit();
    menu_draw_slot_name(slot + 6u);
    menu_draw_slot_percent(slot + 6u);
    menu_place_object_list((slot_data(slot)->character_bits & 0x01) ? OBJECTS_SLOT_DATA : OBJECTS_SLOT_NEW);
    menu_slot_pictures(slot);
    for (unsigned object = SHIFT_FIRST_OBJECT; object < SHIFT_END_OBJECT; object++)
        object_set_x_screen(&g.objects[object], (uint8_t)(object_x_screen(&g.objects[object]) - 1));
    g.scroll_x[0] = scroll_add_screen(g.scroll_x[0], 1);
    menu_set_page(PAGE_SLOT_PANEL);
    return WAIT_DONE;
}
