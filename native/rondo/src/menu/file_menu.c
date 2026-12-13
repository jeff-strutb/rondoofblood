/*
 * file_menu.c: the file menu's frame and its first pages (the record's menu/file_menu.c, the title overlay's fifth entry).
 *
 * The menu is a page (g.game_sub_mode) and a step of the page (g.mode_step): each frame it runs the step its page
 * names. Page 0 reads the save, 1 is the slot list's opening, 3 and 4 pick a slot with no data or with data, 5 erases
 * and 6 copies a slot, 7 is the slot's own page where the game starts. The pages that slide (2, 8, 9, 10) are in
 * file_pages.c, the name page in name_entry.c, the map in file_map.c, the shop in file_shop.c, the notice, the music
 * and the way out in file_notice.c.
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "audio/audio.h"
#include "data/file_menu_tables.h"
#include "data/menu_tables.h"
#include "math/math.h"
#include "menu/file_menu.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/channels.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/save.h"
#include "system/state.h"
#include "video/video.h"

#define PICK_OBJECT 0                   /* the cursor object whose value is the item the pad is on */
#define ITEM_MENU_PICK 1                /* the pick pages' menu number for the cursor */
#define ITEM_MENU_COPY 2
#define ITEM_MENU_CHARACTER 3
#define ITEM_LAST_SLOT_ROW 0x0C         /* the pick pages' last item: back */
#define ITEM_NO_PICK 8                  /* the pick pages' first item, which picks nothing */
#define ITEM_COPY_BACK 0x11
#define ITEM_COPY_BASE 0x0D             /* the copy page's slots are the items 0x0E to 0x10 */
#define ITEM_START 0x13                 /* the character page's items */
#define ITEM_SWAP_CHARACTER 0x14
#define ITEM_TO_MAP 0x15
#define ITEM_RECORDS 0x16
#define ITEM_MUSIC 0x17
#define ERASE_FRAMES 0x80
#define COPY_WAIT_FRAMES 0x80
#define ERASE_FILL_TILE 0x0FF           /* the erased row's eight tiles (palette 1) */
#define ERASE_FILL_WORDS 8
#define ERASE_SOUND 0x3C
#define REFUSED_SOUND 0x41
#define EVENT_INTRO 0x08                /* bit 3 of g.mode_events: the intro scenes (mode 10) */
#define OTHER_STAGES_PAD_2 (PAD_LEFT | PAD_RUN | PAD_SELECT | PAD_II)    /* what pad 2 holds to pick the other start stages */
#define CHARACTER_OBJECT 0x33           /* the character picture, with $34 beside it */
#define FLASH_OBJECT 0x34
#define TURN_FIRST_OBJECT 0x2F          /* the four objects that now and then turn round on the character page */
#define COPY_TIMER_OBJECT 0x26          /* whose SCENE_TIMER is the copy's wait */
#define TICK_OBJECT_FIRST 0x26          /* the two objects that take the tick's frame once shown, and the four after $3A */
#define TICK_OBJECT_END 0x28
#define TICK_GROUP_FIRST 0x3A
#define TICK_GROUP_END 0x3E
#define TICK_ATTRIBUTE 0x88
#define ITEM_PICK_SLOT_FIRST 9          /* the pick pages' items 9 to 11 are the slots 1 to 3 */
#define TEXT_ROW_FIRST_SLOT 3           /* the text row of the first slot's line */
#define LIST_COPY_FROM_BASE 0x0C        /* the copy lists: the item less this for the slot copied from, less 9 for the one to */
#define LIST_COPY_TO_BASE 9
#define PORTRAIT_TURN 2                 /* the turning picture's start argument is the character plus this */
#define SOUND_PORTRAIT_FIRST 0x79
#define SOUND_PORTRAIT_SECOND 0x78
#define PORTRAIT_FRAME_FIRST 0x31
#define PORTRAIT_FRAME_SECOND 0x37
#define LIST_COPY_ENDED 0x17
#define LIST_COPIED 0x18
#define LIST_ITEMS 0x0F
#define SAVE_SLOTS_LIST_SCRIPT 0x0E
#define LIST_START_SCREEN 0x0D
#define MUSIC_MENU 0x0E
#define SAVE_SLOT_COMMANDS_PALETTE 1

static uint8_t erase_timer;             /* frames left before a slot is erased */
STATE_KEEP(erase_timer);

/* The pad's new presses: the reference reads BiosJoyTrigger inline in each step, so no routine tag. */
uint8_t menu_trigger(void)
{
    return pad_pressed(0);
}

/*
 * @routine 00C4:605 SetMenuPage
 * @routine 00C4:60D SetMenuStep
 * @routine 00C4:60A MenuStepAdvance
 * @routine 00C4:602 MenuPageAdvance
 * WHAT IT DOES: Puts the menu on a page (at its first step), on a step of its page, on the page's next step or on the next
 * page.
 */
void menu_set_step(uint8_t step)
{
    g.mode_step = step;
}

void menu_set_page(uint8_t page)
{
    g.game_sub_mode = page;
    menu_set_step(0);
}

void menu_step_advance(void)
{
    menu_set_step((uint8_t)(g.mode_step + 1));
}

void menu_page_advance(void)
{
    menu_set_page((uint8_t)(g.game_sub_mode + 1));
}

/*
 * @routine 00C3:322 MenuBackToPageEight
 * WHAT IT DOES: Puts the menu on its page 8, at its first step.
 */
void menu_back_to_page_eight(void)
{
    menu_set_page(PAGE_BACK_TO_START);
}

/*
 * @routine 00C3:31B MenuBackOnButtonII
 * WHAT IT DOES: Takes the menu back to its page 8 when button II has just been pressed. Returns whether it did.
 */
bool menu_back_on_button_ii(void)
{
    if ((menu_trigger() & PAD_II) == 0)
        return false;
    menu_back_to_page_eight();
    return true;
}

/* ---- page 0: the save read, then the start screen ---- */

/*
 * @routine 00C3:265 FileMenuReadSave
 * WHAT IT DOES: Page 0, step 0: the game state wiped, the save file read (reference: save_ready, save_fresh, FileMenuReadSave).
 * Read: the menu's music (track $0E) starts, the slots' characters and marks are cleared and each slot's progress found, and the step
 * goes on. No file: an empty file is made and written, then as for read; a write that is refused: page $0D with the continue choice 0
 * (the reference's "no room"; its other write answer is a loop that never ends, which a refused write here is not told from). A bad file
 * (save_read's SAVE_READ_BAD, the reference's answer 2): page $0D with the continue choice 1, nothing written, no music.
 * HOW: game_reset (which waits), save_read, music_track, slot_last_cleared for the slots 0 to 2.
 * WAITS: yes, in game_reset (the vertical blank).
 */
static WaitRun read_save(void)
{
    SaveRead read;
    bool ready = true;

    if (game_reset() == WAIT_ON)
        return WAIT_ON;
    read = save_read();
    if (read == SAVE_READ_BAD) {
        g.continue_choice = 1;
        menu_set_page(PAGE_NOTICE);
        return WAIT_DONE;
    }
    if (read == SAVE_READ_NONE) {
        memset(&g.save_file, 0, sizeof g.save_file);
        ready = save_write();
    }
    if (!ready) {
        g.continue_choice = 0;
        menu_set_page(PAGE_NOTICE);
        return WAIT_DONE;
    }
    music_track(MUSIC_MENU, true);
    for (unsigned slot = 0; slot < MENU_SLOTS; slot++) {
        g.menu_slot_character[slot] = 0;
        g.menu_slot_music[slot] = 0;
    }
    for (unsigned slot = 0; slot < MENU_SLOTS; slot++) {
        g.save_slot = (SaveSlotChoice){ true, (uint8_t)slot };
        g.menu_slot_progress[slot] = (uint8_t)slot_last_cleared();
    }
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C3:2CF FileMenuStartScreen
 * WHAT IT DOES: Page 0, step 1: every event flag cleared, list $0D started on channel 0, lists 0 and 1 on channels 7 and 6
 * as kind 3, and the menu goes on to page 1.
 */
static WaitRun start_screen(void)
{
    menu_events_clear();
    list_channel_start(0, LIST_KIND_ONCE, LIST_START_SCREEN);
    list_channel_start(7, LIST_KIND_COPIES, 0);
    list_channel_start(6, LIST_KIND_COPIES, 1);
    menu_page_advance();
    return WAIT_DONE;
}

/* ---- the slot list ---- */

/*
 * @routine 00DD:731 OfferSlotCommands
 * WHAT IT DOES: Draws menu item 3 in palette 1 and makes event 4 pickable.
 */
static void offer_slot_commands(void)
{
    menu_recolor_text_row(3, SAVE_SLOT_COMMANDS_PALETTE);
    menu_event_set(4);
}

/*
 * @routine 00DD:73D DrawSlotMenuGreyed
 * WHAT IT DOES: DrawSlotMenu's two arms that grey commands: with three slots used, item 3 greyed and event 4 cleared; with
 * none, items 4 and 5 greyed with events 5 and 6 cleared. Both end greying item 6 and clearing event 7.
 */
static void grey_commands(bool none_used)
{
    if (!none_used) {
        menu_recolor_text_row(3, 0);
        menu_event_clear(4);
    } else {
        menu_recolor_text_row(4, 0);
        menu_event_clear(5);
        menu_recolor_text_row(5, 0);
        menu_event_clear(6);
    }
    menu_recolor_text_row(6, 0);
    menu_event_clear(7);
}

/*
 * @routine 00DD:6D0 DrawSlotMenu
 * WHAT IT DOES: Draws the slot list and its commands: each of the three slots with data gets its event, name and
 * percentage, one without has its event cleared and its row blanked, and the row is coloured by it. Then the command rows:
 * with no slot used, only item 3 is offered and items 4 to 6 are greyed with their events cleared; with one or two used,
 * items 4, 5, 6 and 3 are offered; with all three, items 4 and 5 are offered and 3 is greyed.
 */
void menu_draw_slot_menu(void)
{
    unsigned used_count = 0;

    for (unsigned slot = 0; slot < MENU_SLOTS; slot++) {
        unsigned used = slot_data(slot)->reached[0] & 0x01;

        if (used == 0) {
            menu_event_clear(slot + 1);
            menu_blank_text_row(slot);
        } else {
            menu_event_set(slot + 1);
            menu_draw_slot_name(slot);
            used_count++;
        }
        menu_draw_slot_percent(slot);
        menu_recolor_text_row(slot, used);
    }
    if (used_count == 0) {
        offer_slot_commands();
        grey_commands(true);
        return;
    }
    menu_recolor_text_row(4, 1);
    menu_event_set(5);
    menu_recolor_text_row(5, 1);
    menu_event_set(6);
    if (used_count != MENU_SLOTS) {
        menu_recolor_text_row(6, 1);
        menu_event_set(7);
        offer_slot_commands();
        return;
    }
    grey_commands(false);
}

/*
 * @routine 00C4:42F FileMenuOpenStart
 * WHAT IT DOES: The opening page's first step: list $0F, the objects of object list 0, the cursor objects put on item 1, and
 * the step goes on.
 */
static WaitRun open_start(void)
{
    list_channel_start(0, LIST_KIND_ONCE, LIST_ITEMS);
    menu_place_object_list(0);
    menu_cursor_place_objects(1);
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C4:440 FileMenuOpenSlots
 * WHAT IT DOES: The opening page's second step: script $0E, the slot list drawn, and the step goes on.
 */
static WaitRun open_slots(void)
{
    script_slot_start(0, 1, SAVE_SLOTS_LIST_SCRIPT);
    menu_draw_slot_menu();
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C4:44B FileMenuOpenPick
 * WHAT IT DOES: The opening page's pick: button I on an item whose event is set makes it the chosen item and goes to the
 * next page; otherwise the cursor moves by the pad and shakes.
 */
static WaitRun open_pick(void)
{
    if (menu_trigger() & PAD_I) {
        uint8_t item = CURSOR_VALUE(&g.objects[PICK_OBJECT]);

        if (menu_event_test(item)) {
            g.menu_chosen_item = item;
            menu_page_advance();
            return WAIT_DONE;
        }
    }
    menu_cursor_move_by_pad(0);
    menu_cursor_jitter();
    return WAIT_DONE;
}

/* ---- pages 3 and 4: a slot picked ---- */

typedef enum { PICK_ENDED, PICK_EMPTY, PICK_USED } PickResult;

/*
 * @routine 00C3:2F5 MenuPickSlot
 * WHAT IT DOES: The pick of a slot on the pages that choose one: the cursor moves by the pad and shakes; on button I over a
 * slot (cursor values 9 to 11) it answers whether the slot has data. Button I over item 8, or no button I, ends the
 * caller's step: back to page 8 on button II. Button I over item $0C: back to page 8.
 */
static PickResult pick_slot(void)
{
    uint8_t item;

    menu_cursor_move_by_pad(ITEM_MENU_PICK);
    menu_cursor_jitter();
    if ((menu_trigger() & PAD_I) == 0) {
        menu_back_on_button_ii();
        return PICK_ENDED;
    }
    item = CURSOR_VALUE(&g.objects[PICK_OBJECT]);
    if (item == ITEM_NO_PICK) {
        menu_back_on_button_ii();
        return PICK_ENDED;
    }
    if (item == ITEM_LAST_SLOT_ROW) {
        menu_back_to_page_eight();
        return PICK_ENDED;
    }
    return menu_event_test((unsigned)(item - ITEM_FIRST_SLOT)) ? PICK_USED : PICK_EMPTY;
}

/* The end FileMenuPickEmpty and FileMenuPickUsed share ($932C): the slot chosen, and page 9. */
static void select_slot(void)
{
    g.menu_selected_slot = (uint8_t)(CURSOR_VALUE(&g.objects[PICK_OBJECT]) - ITEM_FIRST_SLOT);
    menu_set_page(PAGE_LIST);
}

/*
 * @routine 00C3:327 FileMenuPickEmpty
 * WHAT IT DOES: Page 3: a slot with no data is picked (one with data is refused), and becomes the selected file; page 9.
 */
static WaitRun pick_empty(void)
{
    PickResult pick = pick_slot();

    if (pick == PICK_ENDED)
        return WAIT_DONE;
    if (pick == PICK_USED)
        menu_back_on_button_ii();
    else
        select_slot();
    return WAIT_DONE;
}

/*
 * @routine 00C3:33A FileMenuPickUsed
 * WHAT IT DOES: Page 4: a slot with data is picked (an empty one is refused), and becomes the selected file; page 9.
 */
static WaitRun pick_used(void)
{
    PickResult pick = pick_slot();

    if (pick == PICK_ENDED)
        return WAIT_DONE;
    if (pick == PICK_EMPTY)
        menu_back_on_button_ii();
    else
        select_slot();
    return WAIT_DONE;
}

/* ---- page 5: erase ---- */

/*
 * @routine 00C3:34A FileMenuEraseStart
 * WHAT IT DOES: Page 5, step 0: a slot with data is picked for erasing; its text row is overwritten with eight tiles $10FF,
 * sound $3C plays, the erase count is set to $80 frames and the step goes on.
 */
static WaitRun erase_start(void)
{
    PickResult pick = pick_slot();
    MapPlace row;

    if (pick == PICK_ENDED)
        return WAIT_DONE;
    if (pick == PICK_EMPTY) {
        menu_back_on_button_ii();
        return WAIT_DONE;
    }
    row = file_menu_text_row_place(TEXT_ROW_FIRST_SLOT + (unsigned)(CURSOR_VALUE(&g.objects[PICK_OBJECT]) - ITEM_PICK_SLOT_FIRST));
    map_fill(row.column, row.row, map_entry(ERASE_FILL_TILE, 1), ERASE_FILL_WORDS);
    sound_play(ERASE_SOUND);
    erase_timer = ERASE_FRAMES;
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C3:37F FileMenuEraseWait
 * WHAT IT DOES: Page 5, step 1: the cursor shakes while the erase count runs down. Button II stops it: the slot's name is
 * drawn back. At zero the slot is erased: its progress and character go to zero, its $30 bytes of the save file are cleared,
 * its event bit is taken out, its row's colours set back and its text row blanked. Either way the menu goes back to step 0.
 */
static WaitRun erase_wait(void)
{
    unsigned item;

    menu_cursor_jitter();
    item = CURSOR_VALUE(&g.objects[PICK_OBJECT]);
    if (menu_trigger() & PAD_II) {
        menu_draw_slot_name(item - 6);
    } else {
        if (--erase_timer != 0)
            return WAIT_DONE;
        slot_erase(item - ITEM_FIRST_SLOT - 1);
        menu_event_clear(item - ITEM_FIRST_SLOT);
        menu_recolor_text_row(item - 2, 0);
        menu_blank_text_row(item - 6);
    }
    menu_set_step((uint8_t)(g.mode_step - 1));
    return WAIT_DONE;
}

/* ---- page 6: copy ---- */

/*
 * @routine 00DD:7A0 DrawSlotRows
 * WHAT IT DOES: Draws the three slots' rows of the copy page, from the third up: a slot with data gets its name and its
 * percentage; each row is coloured with palette 1 or 0 by whether the slot has data, swapped when the argument is 1.
 */
void menu_draw_slot_rows(unsigned swap)
{
    for (unsigned slot = MENU_SLOTS; slot != 0; slot--) {
        unsigned has = menu_event_test(slot) ? 1u : 0u;

        if (has) {
            menu_draw_slot_name(slot + 8);
            menu_draw_slot_percent(slot + 8);
        }
        menu_recolor_text_row(slot + 9, has ^ swap);
    }
}

/* The end of a copy, made or given up ($945B): the rows drawn again, list $17 on channel 0, the page's step 0. */
static void copy_end(void)
{
    menu_draw_slot_rows(0);
    list_channel_start(0, LIST_KIND_ONCE, LIST_COPY_ENDED);
    menu_set_step(0);
}

/*
 * @routine 00C3:3E2 FileMenuCopyPickFrom
 * WHAT IT DOES: Page 6, step 0: the cursor moves by the pad over the copy page's items; button I over a slot with data
 * (cursor values $0E to $10) makes it the slot copied from, draws the copy list for it and goes on a step. Item $11, or an
 * empty slot, or no button I: back to page 8 (an empty slot and no press only on button II).
 */
static WaitRun copy_pick_from(void)
{
    unsigned item;

    menu_cursor_move_by_pad(ITEM_MENU_COPY);
    if ((menu_trigger() & PAD_I) == 0) {
        menu_back_on_button_ii();
        return WAIT_DONE;
    }
    item = CURSOR_VALUE(&g.objects[PICK_OBJECT]);
    if (item == ITEM_COPY_BACK) {
        menu_back_to_page_eight();
        return WAIT_DONE;
    }
    g.menu_copy_from = (uint8_t)(item - ITEM_COPY_BASE);
    if (!menu_event_test(g.menu_copy_from)) {
        menu_back_on_button_ii();
        return WAIT_DONE;
    }
    list_channel_start(0, LIST_KIND_COPIES, (uint8_t)(item - LIST_COPY_FROM_BASE));
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C3:416 FileMenuCopyDrawRows
 * WHAT IT DOES: Page 6, step 1: the slots' rows drawn with the colours swapped, and the step goes on.
 */
static WaitRun copy_draw_rows(void)
{
    menu_draw_slot_rows(1);
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C3:454 FileMenuCopyCancel
 * WHAT IT DOES: The end of the copy page's second pick: on button II the copy is given up (the rows drawn again, list $17,
 * the page's step 0); otherwise nothing.
 */
static void copy_cancel(void)
{
    if (menu_trigger() & PAD_II)
        copy_end();
}

/*
 * @routine 00C3:41E FileMenuCopyPickTo
 * WHAT IT DOES: Page 6, step 2: the cursor moves by the pad; button I over an empty slot (cursor values $0E to $10) makes
 * it the slot copied to, draws the copy list for it, sets the copy's wait to $80 frames and goes on a step. Item $11: back to
 * page 8. A slot with data, or no button I: FileMenuCopyCancel.
 */
static WaitRun copy_pick_to(void)
{
    unsigned item;

    menu_cursor_move_by_pad(ITEM_MENU_COPY);
    if ((menu_trigger() & PAD_I) == 0) {
        copy_cancel();
        return WAIT_DONE;
    }
    item = CURSOR_VALUE(&g.objects[PICK_OBJECT]);
    if (item == ITEM_COPY_BACK) {
        menu_back_to_page_eight();
        return WAIT_DONE;
    }
    g.menu_copy_to = (uint8_t)(item - ITEM_COPY_BASE);
    if (menu_event_test(g.menu_copy_to)) {
        copy_cancel();
        return WAIT_DONE;
    }
    list_channel_start(0, LIST_KIND_COPIES, (uint8_t)(item - LIST_COPY_TO_BASE));
    SCENE_TIMER(&g.objects[COPY_TIMER_OBJECT]) = COPY_WAIT_FRAMES;
    menu_step_advance();
    return WAIT_DONE;
}

/*
 * @routine 00C3:469 FileMenuCopyMake
 * WHAT IT DOES: Page 6, step 3: when the copy's wait has run out, the slot copied from is copied to the slot copied to: its
 * $30 bytes of the save file, its progress, its character and its mark; list $18 starts on channel 1, the slot copied to
 * gets its event bit, and the copy ends as FileMenuCopyCancel's (the rows, list $17, step 0).
 */
static WaitRun copy_make(void)
{
    if (--SCENE_TIMER(&g.objects[COPY_TIMER_OBJECT]) != 0)
        return WAIT_DONE;
    slot_copy((unsigned)(g.menu_copy_from - 1), (unsigned)(g.menu_copy_to - 1));
    list_channel_start(1, LIST_KIND_ONCE, LIST_COPIED);
    menu_event_set(g.menu_copy_to);
    copy_end();
    return WAIT_DONE;
}

/* ---- page 7: the slot's own page ---- */

/*
 * @routine 00E0:443 AnimateCharacterPortrait
 * WHAT IT DOES: Steps the animation of the menu's character picture (the object whose start argument the character page
 * sets to the slot's character). When the start argument has changed from the one shown (PORTRAIT_SHOWN), the turning animation of
 * the new one (start argument plus 2) starts; at its end the picture rests on its character's own (start argument less 2).
 * Frames $31 and $37 of the turn play sounds $79 and $78.
 */
static void animate_character_portrait(unsigned object)
{
    Object *o = &g.objects[object];
    uint8_t arg = o->start_arg;
    FrameStep step;

    if (arg != PORTRAIT_SHOWN(o)) {
        o->anim_timer = 0;
        o->anim_step = 0;
        if (arg + PORTRAIT_TURN > UINT8_MAX)    /* the start argument is a byte: past it, the sum wraps as the original's */
            fault("AnimateCharacterPortrait", "start argument", arg, UINT8_MAX - PORTRAIT_TURN + 1u);
        arg = (uint8_t)(arg + PORTRAIT_TURN);
        PORTRAIT_SHOWN(o) = arg;
        o->start_arg = arg;
    }
    step = object_play_list(object, file_menu_portrait_list(arg));
    if (step == FRAME_LIST_ENDED) {
        /* the original takes 2 off in a byte and keeps the result when its bit 7 is clear: when the argument was 2 or more */
        if (o->start_arg >= PORTRAIT_TURN) {
            arg = (uint8_t)(o->start_arg - PORTRAIT_TURN);
            o->start_arg = arg;
            PORTRAIT_SHOWN(o) = arg;
        }
        return;
    }
    if (step == FRAME_HELD)
        return;
    if (o->frame == PORTRAIT_FRAME_FIRST)
        sound_play(SOUND_PORTRAIT_FIRST);
    else if (o->frame == PORTRAIT_FRAME_SECOND)
        sound_play(SOUND_PORTRAIT_SECOND);
}

/*
 * @routine 00E0:40A AnimateCharacterChoice
 * WHAT IT DOES: The character page's two objects for a frame: object $33 (the character picture) is animated while it is on
 * the screen (its Y low byte not zero); object $34 plays the list for the picture's character (bit 0 of $33's start
 * argument) while its FLASH_STATE is not zero: 2 starts the list afresh, 1 goes on, and the list's end sets 0.
 */
void menu_animate_character_choice(void)
{
    Object *flash = &g.objects[FLASH_OBJECT];

    if (object_px_y_in_screen(&g.objects[CHARACTER_OBJECT]) == 0)
        return;
    animate_character_portrait(CHARACTER_OBJECT);
    if (FLASH_STATE(flash) == 0)
        return;
    if (FLASH_STATE(flash) - 1 != 0) {
        flash->anim_timer = 0;
        flash->anim_step = 0;
        FLASH_STATE(flash)--;
    }
    if (object_play_list(FLASH_OBJECT, file_menu_flash_list(g.objects[CHARACTER_OBJECT].start_arg & 1)) ==
        FRAME_LIST_ENDED)
        FLASH_STATE(flash) = 0;
}

/*
 * @routine 00C3:4B2 FileMenuCharacterPage
 * WHAT IT DOES: Page 7, the slot's game page: the character objects animate; without button I the cursor moves and shakes,
 * now and then one of objects $2F to $32 turns round (every 32 frames, one time in 16), and button II goes back to page 8.
 * Button I picks the item: $14 swaps the slot's character (and the picture's), $15 page $0C, $16 and $17 set and clear the
 * records flag and go to page 9, $13 starts the game: Maria on a slot with no progress is refused (sound $41); otherwise
 * g.character is the slot's, g.stage the start stage for its progress (from the other table when pads 1 and 3 hold
 * nothing but button I and pad 2 holds $8E), a slot's first game asks for the intro scenes, and the menu goes to page $10.
 * Any other item is taken as no press.
 */
static WaitRun character_page(void)
{
    unsigned slot, progress;

    menu_animate_character_choice();
    if (menu_trigger() & PAD_I) {
        uint8_t item = CURSOR_VALUE(&g.objects[PICK_OBJECT]);

        slot = menu_chosen_slot();
        if (item == ITEM_TO_MAP) {
            menu_set_page(PAGE_MAP);
            return WAIT_DONE;
        }
        if (item == ITEM_RECORDS) {
            g.menu_show_records = 1;
            menu_set_page(PAGE_LIST);
            return WAIT_DONE;
        }
        if (item == ITEM_MUSIC) {
            g.menu_show_records = 0;
            menu_set_page(PAGE_LIST);
            return WAIT_DONE;
        }
        if (item == ITEM_START) {
            SaveSlot *saved = slot_data(slot);

            progress = g.menu_slot_progress[slot];
            if (g.menu_slot_character[slot] != 0 && progress == 0) {
                sound_play(REFUSED_SOUND);
                return WAIT_DONE;
            }
            g.character = g.menu_slot_character[slot];
            g.stage = menu_start_stage(progress, false);
            if (((pad_held(0) | pad_held(2)) & ~PAD_I) == 0 && pad_held(1) == OTHER_STAGES_PAD_2)
                g.stage = menu_start_stage(progress, true);
            if (saved->intro_seen == 0) {
                saved->intro_seen++;
                /* The record asks for the intro scenes here (g.mode_events bit 3: mode 4 then loads the screens' scenes and
                   goes to mode 10, the cutscene overlay, menu/cutscene.c). */
                g.mode_events |= EVENT_INTRO;
            }
            menu_set_page(PAGE_LEAVE);
            return WAIT_DONE;
        }
        if (item == ITEM_SWAP_CHARACTER) {
            uint8_t character = (uint8_t)(g.menu_slot_character[slot] ^ 0x01);

            g.menu_slot_character[slot] = character;
            g.objects[CHARACTER_OBJECT].start_arg = character;
            FLASH_STATE(&g.objects[FLASH_OBJECT]) = 2;
            return WAIT_DONE;
        }
    }
    menu_cursor_move_by_pad(ITEM_MENU_CHARACTER);
    menu_cursor_jitter();
    if ((g.frame_tick & 0x1F) == 0 && (next_random(&g.random) & 0x0F) == 0) {
        unsigned object = TURN_FIRST_OBJECT + (next_random(&g.random) & 0x03u);

        g.objects[object].facing_left ^= 1;
    }
    menu_back_on_button_ii();
    return WAIT_DONE;
}

/* ---- the frame ---- */

typedef WaitRun (*Step)(void);

static const Step read_steps[] = { read_save, start_screen };
static const Step open_steps[] = { open_start, open_slots, open_pick };
static const Step slide_steps[] = { file_slide_start, file_slide_draw, file_slide_left, file_slide_end };
static const Step pick_empty_steps[] = { pick_empty };
static const Step pick_used_steps[] = { pick_used };
static const Step erase_steps[] = { erase_start, erase_wait };
static const Step copy_steps[] = { copy_pick_from, copy_draw_rows, copy_pick_to, copy_make };

/*
 * @routine 00C3:3D2 FileMenuCopyPage
 * WHAT IT DOES: Page 6: copying a slot; the cursor shakes each frame, then the page's step by g.mode_step.
 */
static WaitRun copy_page(void)
{
    menu_cursor_jitter();
    if (g.mode_step >= sizeof copy_steps / sizeof copy_steps[0]) {
        fault("FileMenuCopyPage", "step", g.mode_step, sizeof copy_steps / sizeof copy_steps[0]);
        return WAIT_DONE;
    }
    return copy_steps[g.mode_step]();
}

static const Step copy_page_steps[] = { copy_page };
static const Step character_steps[] = { character_page };
static const Step to_start_steps[] = { file_slide_prepare, file_slide_back, file_back_to_start };
static const Step list_steps[] = { file_list_start, file_list_draw, file_slide_left, file_list_leave };
static const Step back_steps[] = { file_slide_back_start, file_slide_back, file_back_start };
static const Step name_steps[] = { name_entry_start, name_entry_type, name_entry_end };
static const Step map_steps[] = { file_map_start, file_map_draw, file_map_step, file_map_leave_start,
                                  file_map_leave_objects, file_map_leave_list, file_map_leave_draw };
static const Step notice_steps[] = { file_notice_start, file_notice_draw, file_notice_wait };
static const Step music_steps[] = { file_music_select };
static const Step shop_steps[] = { file_shop_start, file_shop_step };
static const Step leave_steps[] = { file_leave_step };

/* A page whose steps the original dispatched by g.mode_step (a step table), or a page that is one routine in the original, run
   at every step: that routine reads g.mode_step itself (FileMenuLeaveStep's first step and its later ones). */
#define STEPS(table) { table, sizeof table / sizeof table[0], false }
#define ONE_ROUTINE(table) { table, 1, true }

typedef struct StepTable {
    const Step *steps;
    unsigned count;
    bool one_routine;
} StepTable;

/*
 * The pages below are the reference's page routines, each a table of its steps (the step tables above; a page of one routine
 * runs it at every step); the table is the reference's dispatch of the pages.
 * @routine 00C3:255 FileMenuReadSavePage
 * @routine 00C4:424 FileMenuOpenPage
 * @routine 00C4:130 FileMenuSlidePage
 * @routine 00C3:341 FileMenuErasePage
 * @routine 00C4:337 FileMenuBackToStartPage
 * @routine 00C4:058 FileMenuListPage
 * @routine 00C4:307 FileMenuBackPage
 * @routine 00C3:58E FileMenuNamePage
 * @routine 00DE:59B FileMenuMapPage
 * @routine 00E0:514 FileMenuNoticePage
 * @routine 00DF:712 FileMenuShopPage
 * @routine 00C4:5F4 MenuStepDispatch
 */
static const StepTable pages[] = {
    [PAGE_READ_SAVE] = STEPS(read_steps),
    [PAGE_OPEN] = STEPS(open_steps),
    [PAGE_SLIDE] = STEPS(slide_steps),
    [PAGE_PICK_EMPTY] = ONE_ROUTINE(pick_empty_steps),
    [PAGE_PICK_USED] = ONE_ROUTINE(pick_used_steps),
    [PAGE_ERASE] = STEPS(erase_steps),
    [PAGE_COPY] = ONE_ROUTINE(copy_page_steps),
    [PAGE_CHARACTER] = ONE_ROUTINE(character_steps),
    [PAGE_BACK_TO_START] = STEPS(to_start_steps),
    [PAGE_LIST] = STEPS(list_steps),
    [PAGE_BACK] = STEPS(back_steps),
    [PAGE_NAME] = STEPS(name_steps),
    [PAGE_MAP] = STEPS(map_steps),
    [PAGE_NOTICE] = STEPS(notice_steps),
    [PAGE_MUSIC] = ONE_ROUTINE(music_steps),
    [PAGE_SHOP] = STEPS(shop_steps),
    [PAGE_LEAVE] = ONE_ROUTINE(leave_steps),
};

/*
 * @routine 00C3:1E2 FileMenuFrame
 * WHAT IT DOES: A frame of the file menu (mode 4): away from pages 0 and 12, when object $26 shows, objects $26 and $27 given
 * attribute $88 and the tick's frame, and likewise $3A to $3D when $3A shows; then the step of the page g.game_sub_mode.
 * WAITS: yes, where a page waits (the read of the save).
 */
WaitRun stage_load_frame(void)
{
    unsigned page = g.game_sub_mode;
    unsigned step = g.mode_step;

    if (page != PAGE_READ_SAVE && page != PAGE_MAP) {
        if (g.objects[TICK_OBJECT_FIRST].frame != 0) {
            for (unsigned object = TICK_OBJECT_FIRST; object < TICK_OBJECT_END; object++) {
                g.objects[object].sprite_attr = TICK_ATTRIBUTE;
                menu_object_frame_from_tick(object);
            }
            if (g.objects[TICK_GROUP_FIRST].frame != 0) {
                for (unsigned object = TICK_GROUP_FIRST; object < TICK_GROUP_END; object++) {
                    g.objects[object].sprite_attr = TICK_ATTRIBUTE;
                    menu_object_frame_from_tick(object);
                }
            }
        }
    }
    /* the disc's page table (the words after FileMenuFrame's call) holds the 17 pages; a step table's words end at its page's
       code, so a step past them would run that code */
    if (page >= sizeof pages / sizeof pages[0]) {
        fault("FileMenuFrame", "page", page, sizeof pages / sizeof pages[0]);
        return WAIT_DONE;
    }
    if (pages[page].one_routine)
        return pages[page].steps[0]();
    if (step >= pages[page].count) {
        fault("MenuStepDispatch", "step", step, pages[page].count);
        return WAIT_DONE;
    }
    return pages[page].steps[step]();
}
