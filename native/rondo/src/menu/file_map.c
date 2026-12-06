/*
 * file_map.c: the file menu's stage map (page 12; the record's menu/file_menu.c): the stages the selected slot has reached,
 * each marked on a map; the pad moves between neighbouring ones that are open; button I takes the stage chosen. The slot's
 * progress holds the position, bit 7 set when the map was left by button II. The open positions are what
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
#include "system/reset.h"
#include "system/state.h"

#define MARK_FIRST 0x20                 /* the marks are objects $20 to $2D, their shadows $10 to $1D */
#define MARK_SHADOW_SHIFT 0x10
#define PATH_OBJECT 0x30
#define MOVE_SOUND 0x22
#define SELECT_SOUND 0x3F
#define PICTURE_SET_MAP 5
#define MARK_FRAME_OPEN 0x0D
#define MARK_ATTRIBUTE_LIT 0x10
#define POSITION_LINKED 0x01            /* position 1 lights the mark of position 3 as well */
#define POSITION_LINK_EXTRA 0x03
#define NO_NEIGHBOUR_LEFT 4             /* the second choices when left or right leads to a closed position */
#define NO_NEIGHBOUR_RIGHT 5
#define PAD_DIRECTIONS 0xF0
#define MENU_PAD_LEFT 0x80
#define PAD_SIDES 0xA0
#define BUTTON_I 0x01
#define BUTTON_II 0x02
#define LEFT_BIT_FROM_TOP 0x80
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
#define PROGRESS_BIT7 0x80
#define OBJECTS_SLOT_DATA 3
#define OBJECTS_SLOT_NEW 5
#define SHIFT_FIRST_OBJECT 0x10
#define SHIFT_END_OBJECT 0x40
#define MARKS 14
#define PAGE_SLOT_PANEL 7

static uint8_t entry_position;          /* the position the map was entered with */
STATE_KEEP(entry_position);

#define PROGRESS (g.menu_slot_progress[g.save_slot % MENU_SLOTS])

/*
 * @routine 00DF:1F9 DrawMapStrings
 * WHAT IT DOES: Draws the strings of the map's position: its name, then the character's text for it.
 */
static void draw_map_strings(void)
{
    menu_draw_file_text(file_menu_map_name(PROGRESS));
    menu_draw_file_text(file_menu_map_text(g.menu_slot_character[g.save_slot % MENU_SLOTS], PROGRESS));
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
        /* the mark was just cleared; the shadow is still as game_reset left it (the only caller is file_map_start, right after
           game_reset, and nothing else writes objects $10 to $1D between): screens and fractions 0, so the whole position is the place */
        g.objects[mark].x = (uint32_t)file_menu_map_x(k) << 8;
        g.objects[shadow].x = (uint32_t)file_menu_map_x(k) << 8;
        g.objects[mark].y = (uint32_t)file_menu_map_y(k) << 8;
        g.objects[shadow].y = (uint32_t)file_menu_map_y(k) << 8;
        if (menu_slot_cleared(k))
            g.objects[mark].frame = MARK_FRAME_OPEN;
    }
}

/* A mark lit (or put out): its shadow's start argument counted up (or cleared), and, when its position is closed, its frame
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
    /* object_clear above: screens and fractions 0 */
    g.objects[PATH_OBJECT].x = (uint32_t)file_menu_map_path_x(position) << 8;
    g.objects[PATH_OBJECT].y = (uint32_t)file_menu_map_path_y(position) << 8;
    g.objects[PATH_OBJECT].sprite_set = PICTURE_SET_MAP;
}

/*
 * @routine 00DF:148 MoveMapCursor
 * WHAT IT DOES: Animates object 0, the map's cursor, and puts it at the slot's position with a vertical wave.
 */
static void move_map_cursor(void)
{
    unsigned position = PROGRESS;
    uint32_t wave;

    (void)object_play_list(0, file_menu_map_cursor_list());
    wave = scale_by_sine((uint8_t)(g.frame_tick << 2), CURSOR_WAVE_VALUE);
    /* object 0 was cleared by file_map_start and only these two lines place it afterwards: screens and fractions 0 */
    g.objects[0].y = (uint32_t)(uint8_t)(file_menu_map_y(position) + ((wave >> 8) & 0xFF)) << 8;
    g.objects[0].x = (uint32_t)file_menu_map_x(position) << 8;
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

/* To a neighbour, if it is open ($AF08): marks put out, the position moved, path, marks and strings drawn, a sound. */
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
    unsigned pad = trigger & PAD_DIRECTIONS;
    unsigned direction = 0;

    if (pad == 0)
        return;
    while ((pad & LEFT_BIT_FROM_TOP) == 0) {
        direction++;
        pad <<= 1;
    }
    if (move_to(file_menu_map_neighbour(direction, PROGRESS)))
        return;
    if ((trigger & PAD_SIDES) == 0)
        return;
    (void)move_to(file_menu_map_neighbour((trigger & MENU_PAD_LEFT) ? NO_NEIGHBOUR_LEFT : NO_NEIGHBOUR_RIGHT, PROGRESS));
}

/*
 * @routine 00DE:5AE FileMenuMapStart
 * @routine 00DF:01A PlaceMapBackground
 * WHAT IT DOES: The map page's first step: the game state wiped, list $19 and script $0F, the position kept, the open
 * positions found, and the map's objects placed.
 * WAITS: yes, in the reset (the vertical blank).
 */
WaitRun file_map_start(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    list_channel_start(0, 2, LIST_NOTICE);
    script_slot_start(0, 1, SCRIPT_MAP);
    entry_position = PROGRESS;
    (void)slot_last_cleared();
    object_clear(0);
    g.objects[0].sprite_set = PICTURE_SET_MAP;
    g.objects[0].frame++;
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
    if ((trigger & (BUTTON_I | BUTTON_II)) == 0)
        return WAIT_DONE;
    menu_step_advance();
    if (trigger & BUTTON_I)
        sound_play(SELECT_SOUND);
    else
        PROGRESS = (uint8_t)(entry_position | PROGRESS_BIT7);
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
    list_channel_start(0, 2, LIST_START_SCREEN);
    list_channel_start(7, 3, 0);
    list_channel_start(6, 3, 1);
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

    list_channel_start(0, 2, LIST_ITEMS);
    menu_place_object_list(0);
    if (PROGRESS & PROGRESS_BIT7) {
        PROGRESS &= 0x7F;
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
    list_channel_start(0, 2, (slot_data(g.save_slot)->character_bits & 0x01) ? LIST_SLOT_DATA : LIST_SLOT_NEW);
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
    unsigned slot = g.save_slot % MENU_SLOTS;

    script_slot_start(0, 1, SCRIPT_SLOT);
    menu_draw_slot_details();
    menu_draw_cursor_row_digit();
    menu_draw_slot_name(g.save_slot + 6u);
    menu_draw_slot_percent(g.save_slot + 6u);
    menu_place_object_list((slot_data(slot)->character_bits & 0x01) ? OBJECTS_SLOT_DATA : OBJECTS_SLOT_NEW);
    menu_slot_pictures(slot);
    for (unsigned object = SHIFT_FIRST_OBJECT; object < SHIFT_END_OBJECT; object++)
        object_set_px_x(&g.objects[object], (uint16_t)(object_px_x(&g.objects[object]) - 0x100));    /* the screen byte down one */
    g.scroll_x[0] = (g.scroll_x[0] + 0x10000u) & OBJ_POS_MASK;
    menu_set_page(PAGE_SLOT_PANEL);
    return WAIT_DONE;
}
