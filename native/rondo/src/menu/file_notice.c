/*
 * file_notice.c: the file menu's notice of the backup memory (page 13), the music page (14) and the way out to the game
 * (page 16) (the record's menu/file_menu.c).
 */
#include <stdbool.h>
#include <stdint.h>

#include "audio/audio.h"
#include "data/file_menu_tables.h"
#include "menu/file_menu.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/save.h"
#include "system/state.h"
#include "video/video.h"

#define ITEM_MUSIC_PLAY 0x1C
#define ITEM_MUSIC_PAUSE 0x1D
#define ITEM_MUSIC_BACK 0x1E
#define MUSIC_PAUSED 0xFF
#define MENU_MUSIC 0x0E
#define CURSOR_MENU_MUSIC 5
#define CURSOR_OBJECT 0                 /* the cursor, which keeps the item it is on */
#define OBJECT_MARK_FIRST 0x0C
#define OBJECT_PORTRAIT_FIRST 0x0E
#define PICTURE_SET_NOTICE 5
#define PORTRAIT_Y 0xD8
static const uint8_t PORTRAIT_FRAME[2] = { 2, 1 };    /* the frames of the two portraits */
#define MARK_Y 0xC0
#define MARK_FRAME_FIRST 5
#define LIST_NOTICE 0x19
#define SCRIPT_NOTICE_A 0x0E
#define SCRIPT_NOTICE_B 0x0F
#define EVENT_INTRO 0x08
#define FADE_OBJECT 0x10                /* FADE_COUNT: the fade's steps left; FADE_FRAMES_LEFT: frames to the next */
#include "menu/file_notice_own.h"   /* its own state's view: NoticeFade */

#define FADE_COUNT(o) (OBJECT_OWN(NoticeFade, o)->count)
#define FADE_FRAMES_LEFT(o) (OBJECT_OWN(NoticeFade, o)->frames_left)
#define FADE_STEPS 9
#define FADE_FRAMES_FIRST 1
#define FADE_FRAMES 8
#define SCRIPT_SLOT_FADE 0
#define SCRIPT_KIND_SAVE 6              /* the palette effects that keep and put back the 512 colours */
#define SCRIPT_KIND_RESTORE 7
#define CLEARED_SLOT_COUNT 12
#define BLANK_FIRST_TILE 0x110          /* the blank tile (the screen's first row of tiles is this one), cleared */
#define BLANK_TILE_WORDS 0x10
#define COLOURS 512
#define COLOUR_PART_MASK 7
#define COLOUR_RED_SHIFT 3
#define COLOUR_GREEN_SHIFT 6
#define MESSAGE_FIRST_EXTRA 2

/* ---- page 14: the music ---- */

/*
 * @routine 00DF:68B MusicSelectStep
 * WHAT IT DOES: The music page's frame. Button II, or button I on item $1E, leaves for page $0A (the menu's track started
 * again, repeating, if one was playing). Button I on item $1D pauses the CD and marks it paused; on item $1C pauses it and
 * plays the slot's chosen track once. Left and right change the slot's choice among 13 and draw it. Otherwise the cursor
 * moves by the pad and shakes.
 */
WaitRun file_music_select(void)
{
    uint8_t trigger = menu_trigger();
    unsigned slot = menu_chosen_slot();

    if (trigger & PAD_I) {
        uint8_t item = CURSOR_VALUE(&g.objects[CURSOR_OBJECT]);

        if (item == ITEM_MUSIC_PAUSE) {
            g.menu_music_playing = MUSIC_PAUSED;
            music_pause();
            return WAIT_DONE;
        }
        if (item == ITEM_MUSIC_PLAY) {
            uint8_t choice = g.menu_slot_music[slot];

            music_pause();
            g.menu_music_playing = choice;
            music_track(file_menu_music_track(choice), false);
            return WAIT_DONE;
        }
        if (item != ITEM_MUSIC_BACK)
            return WAIT_DONE;
    } else if ((trigger & PAD_II) == 0) {
        unsigned choice;

        if (trigger & PAD_LEFT) {
            /* the original counts the choice down in a byte and takes a set bit 7 for the wrap past 0 */
            choice = g.menu_slot_music[slot] == 0 ? MUSIC_CHOICES - 1 : g.menu_slot_music[slot] - 1u;
        } else if (trigger & PAD_RIGHT) {
            choice = g.menu_slot_music[slot] + 1u;
            if (choice == MUSIC_CHOICES)
                choice = 0;
        } else {
            menu_cursor_move_by_pad(CURSOR_MENU_MUSIC);
            menu_cursor_jitter();
            return WAIT_DONE;
        }
        g.menu_slot_music[slot] = (uint8_t)choice;
        menu_draw_slot_mark();
        return WAIT_DONE;
    }
    /* wrong: the original tests the number for not 0 (the reference MusicSelectStep): track choice 0 playing reads as none
       playing, so the menu's own track is not started again after it; kept as the original has it */
    if (g.menu_music_playing != 0)
        music_track(MENU_MUSIC, true);
    menu_set_page(PAGE_BACK);
    return WAIT_DONE;
}

/* ---- page 13: the notice ---- */

/*
 * @routine 00DF:04B PlaceMenuMarks
 * WHAT IT DOES: Puts objects $0C and $0D on the screen at Y $C0, X from the table.
 */
void menu_place_marks(void)
{
    for (unsigned i = 0; i < 2; i++) {
        unsigned object = OBJECT_MARK_FIRST + i;

        object_clear(object);
        g.objects[object].sprite_set = PICTURE_SET_NOTICE;
        object_set_px_y_in_screen(&g.objects[object], MARK_Y);
        object_set_px_x_in_screen(&g.objects[object], file_menu_mark_x(i));
    }
}

/*
 * @routine 00DF:027 PlaceMenuPortraits
 * WHAT IT DOES: Puts objects $0E and $0F on the screen at Y $D8, X from the table, frames 2 and 1.
 */
void menu_place_portraits(void)
{
    for (unsigned i = 0; i < 2; i++) {
        unsigned object = OBJECT_PORTRAIT_FIRST + i;

        object_clear(object);
        g.objects[object].sprite_set = PICTURE_SET_NOTICE;
        object_set_px_y_in_screen(&g.objects[object], PORTRAIT_Y);
        object_set_px_x_in_screen(&g.objects[object], file_menu_portrait_x(i));
        g.objects[object].frame = PORTRAIT_FRAME[i];
    }
}

/*
 * @routine 00DF:17C AnimateMenuMarks
 * WHAT IT DOES: Turns objects $0C and $0D through frames 5 to 12, one every four frames.
 */
void menu_animate_marks(void)
{
    uint8_t frame = (uint8_t)(((g.frame_tick >> 2) & 0x07) + MARK_FRAME_FIRST);

    g.objects[OBJECT_MARK_FIRST].frame = frame;
    g.objects[OBJECT_MARK_FIRST + 1].frame = frame;
}

/*
 * @routine 00E0:553 DrawMenuNotice
 * WHAT IT DOES: Draws the notice of the backup memory: the string for the continue choice (0 or 1), then two more.
 */
static void draw_menu_notice(void)
{
    menu_draw_file_text(file_menu_message(g.continue_choice ? 1 : 0));
    menu_draw_file_text(file_menu_message(MESSAGE_FIRST_EXTRA));
    menu_draw_file_text(file_menu_message(MESSAGE_FIRST_EXTRA + 1));
}

/*
 * @routine 00E0:51F FileMenuNoticeStart
 * WHAT IT DOES: The backup notice page's first step: the game state wiped, list $19 and script $0E started, the page's objects
 * placed.
 * WAITS: yes, in the reset (the vertical blank).
 */
WaitRun file_notice_start(void)
{
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    list_channel_start(0, LIST_KIND_ONCE, LIST_NOTICE);
    script_slot_start(0, 1, SCRIPT_NOTICE_A);
    menu_place_marks();
    menu_place_portraits();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00E0:535 FileMenuNoticeDraw
 * WHAT IT DOES: The notice page's second step: script $0F and the strings drawn.
 */
WaitRun file_notice_draw(void)
{
    script_slot_start(0, 1, SCRIPT_NOTICE_B);
    draw_menu_notice();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00E0:540 FileMenuNoticeWait
 * WHAT IT DOES: The notice stays up until button I: then the mode is done with no save slot, and the intro scenes are asked
 * for.
 */
WaitRun file_notice_wait(void)
{
    menu_animate_marks();
    if ((menu_trigger() & PAD_I) == 0)
        return WAIT_DONE;
    g.mode_events |= EVENT_INTRO;
    g.save_slot = (SaveSlotChoice){ false, 0 };
    g.mode_done++;
    return WAIT_DONE;
}

/* ---- page 16: the way out ---- */

/*
 * (inline in the reference's FileMenuLeaveStep, which has the routine tag)
 * WHAT IT DOES: Takes each of a colour's three parts (blue, red, green; three bits each) down by one unless it is zero.
 */
static uint16_t fade_colour(uint16_t colour)
{
    unsigned blue = colour & COLOUR_PART_MASK;
    unsigned red = (colour >> COLOUR_RED_SHIFT) & COLOUR_PART_MASK;
    unsigned green = (colour >> COLOUR_GREEN_SHIFT) & COLOUR_PART_MASK;

    if (blue != 0)
        blue--;
    if (red != 0)
        red--;
    if (green != 0)
        green--;
    return (uint16_t)(green << COLOUR_GREEN_SHIFT | red << COLOUR_RED_SHIFT | blue);
}

static bool leaving;                    /* the reset is running: the step's frames are over */

/*
 * @routine 00E0:31D FileMenuLeaveStep
 * WHAT IT DOES: The page that leaves the file menu for the game. First: the channels and script slots cleared, all colours
 * kept (script slot 0 as kind 6), nine fade steps set up and the CD faded. Then, a frame at a time: when the step's frames are
 * out, the 512 kept colours are faded one step and put back (kind 7); after the ninth step the screen's first row at $1100 is
 * blanked, the game state wiped, the slot copied to the work area, the save written (unless there is no slot), and the mode
 * is done.
 * WAITS: yes, in the reset (the vertical blank) on the last step.
 */
WaitRun file_leave_step(void)
{
    Object *fade = &g.objects[FADE_OBJECT];

    if (!leaving) {
        menu_cursor_jitter();
        if (g.mode_step == 0) {
            list_channels_clear();
            for (unsigned slot = 0; slot < CLEARED_SLOT_COUNT; slot++)
                script_slot_clear((uint8_t)slot);
            script_slot_start(SCRIPT_SLOT_FADE, SCRIPT_KIND_SAVE, 0);
            FADE_COUNT(fade) = FADE_STEPS;
            FADE_FRAMES_LEFT(fade) = FADE_FRAMES_FIRST;
            music_fade(MUSIC_FADE_CD_SHORT);
            menu_step_advance();
            return WAIT_DONE;
        }
        if (--FADE_FRAMES_LEFT(fade) != 0)
            return WAIT_DONE;
        {
            uint16_t *kept = effect_saved_colours();

            for (unsigned i = 0; i < COLOURS; i++)
                kept[i] = fade_colour(kept[i]);
        }
        script_slot_start(SCRIPT_SLOT_FADE, SCRIPT_KIND_RESTORE, 0);
        FADE_FRAMES_LEFT(fade) = FADE_FRAMES;
        if (--FADE_COUNT(fade) != 0)
            return WAIT_DONE;
        tile_words_fill(BLANK_FIRST_TILE, 0, 0, BLANK_TILE_WORDS);
        leaving = true;
    }
    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    leaving = false;
    slot_to_work_area();
    if (g.save_slot.chosen)
        save_write();
    g.mode_done++;
    return WAIT_DONE;
}
