/*
 * file_menu.h: the file menu's own pieces (docs/rondo/native/STANDINS.md, "File menu"), which the files of menu/file_*.c share
 * with each other and with nobody else. menu.h has the one entry the rest of the game calls: stage_load_frame.
 *
 * The menu is a page (g.game_sub_mode) and a step of the page (g.mode_step, the record's zField80): each frame it runs
 * the step its page names. Seventeen pages take the player from reading the save through the slot list, the slot's own
 * page, the name, the map, the shop and the music to the page that leaves for the game.
 */
#ifndef RONDO_FILE_MENU_H
#define RONDO_FILE_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"
#include "video/video.h"

#define MENU_SLOTS 3                    /* the save file's slots */
#define SLOT_BYTES 0x30                 /* a slot's bytes in the file */
#define SLOT_FIRST_BYTE 0x00            /* the slot's flags of what it has (bit 0 data, bit 2 a game begun...) */
#define SLOT_GROUP_REACHED_A 0x01       /* four groups of five stage bits: reached, reached again, visited... */
#define SLOT_GROUP_REACHED_B 0x06
#define SLOT_GROUP_VISITED_A 0x0B
#define SLOT_GROUP_VISITED_B 0x10
#define SLOT_GROUP_BYTES 5
#define SLOT_CONTINUES_BYTE 0x1D        /* the continues used, two bytes, low first */
#define SLOT_NAME_AT 0x15               /* where the slot's name lies in it (eight tile numbers) */

/* ---- events: the 32 bytes of flags that say which items of a page can be picked (file_slots.c) ---- */
/*
 * @routine 00DE:1F9 EventBitTest
 * Whether event `event` is in the flags.
 */
bool menu_event_test(unsigned event);
/* @routine 00DE:1EE EventBitSet: puts event `event` in. */
void menu_event_set(unsigned event);
/* @routine 00DE:1E1 EventBitClear: takes it out. */
void menu_event_clear(unsigned event);
/* @routine 00DE:1D8 EventFlagsClear: every event forgotten. */
void menu_events_clear(void);

/* ---- the slots (file_slots.c) ---- */
/* @routine 00DE:216 SlotCompletionPercent: how complete slot `slot` (< MENU_SLOTS) is, as a decimal number of up to three
   digits in BCD (two for each bit of its first byte, four for each bit of the OR of its stage bytes). */
unsigned slot_completion_bcd(unsigned slot);
/* @routine 00DE:7B1 SlotClearedFlags, 00DE:7A3 SlotLastClearedFlag: the highest of the 13 things the chosen slot (g.save_slot)
   has, 0 for none. */
unsigned slot_last_cleared(void);
/* @routine 00DD:699 SlotToWorkArea: the chosen slot's character, continues and stage bits into g's work area. */
void slot_to_work_area(void);
/* A slot's bytes in the save file. */
uint8_t *slot_bytes(unsigned slot);
/* @routine 00C3:34A FileMenuEraseWait (the erase) : slot `slot` emptied: its $30 bytes of the file, its character and its mark. */
void slot_erase(unsigned slot);
/* @routine 00C3:469 FileMenuCopyMake (the copy): slot `from` copied over slot `to` with its progress, character and mark. */
void slot_copy(unsigned from, unsigned to);

/* ---- the pad and the cursor (file_cursor.c) ---- */
#define CURSOR_OBJECTS 2                /* the two cursor objects 0 and 1 (the name page's are 2 and 3) */
#define NAME_CURSOR_FIRST 2

/* @routine 00C3:2E7 PadRepeatReset: the menu's key repeat afresh: no button down, each waits the full first delay. */
void menu_pad_repeat_reset(void);
/* @routine 00C4:025 PadRepeatUpdate: the first pad with key repeat: for each of the eight pad bits a bit in
   menu_pad_repeat_bits(), set on the frame the button goes down and then every 12 frames after 24 held. */
void menu_pad_repeat_update(void);
uint8_t menu_pad_repeat_bits(void);
/* Whether the slot chosen is not yet full (no bit 2 in its first byte: the record's $7DDB), which keeps the cursor off item $15. */
void menu_set_slot_not_full(bool not_full);

/* @routine 00C4:46A SetCursorValue: both cursors put on cursor value `value` and sent to its place. */
void menu_cursor_set_value(uint8_t value);
/* @routine 00C4:4CA PlaceCursorObjects: both cursor objects made afresh at the place `value` names. */
void menu_cursor_place_objects(uint8_t value);
/* @routine 00C4:4F4 GlideCursorObject, 00C4:4EF GlideCursorObjects: the name page's cursor objects 2 and 3 glide to their targets. */
void menu_cursor_glide_name(void);
/* @routine 00C4:55D JitterCursorObject, 00C4:559 JitterCursorObjects: cursor objects 0 and 1 move to their targets, shaking. */
void menu_cursor_jitter(void);
/* @routine 00C4:473 CursorMoveByPad: the cursor moved up or down by the pad's new presses within menu `menu`'s items. */
void menu_cursor_move_by_pad(unsigned menu);
/* @routine 00C4:5D4 HalveObjectVelocity: an object's speed along both axes halved, keeping the sign. */
void menu_halve_velocity(unsigned object);
/* @routine 00C4:5E9 ObjectFrameFromTick: the picture frame (1 to 8) the frame counter says. */
void menu_object_frame_from_tick(unsigned object);
/* @routine 00C4:3F6 ShiftObjectsByScrollChange: objects 16 to 63 moved sideways by what the menu's scroll has moved. */
void menu_objects_shift_by_scroll(void);

/* ---- numbers, names and rows drawn into the map (file_draw.c) ---- */
/* @routine 00C4:0CC DrawSelectedFileDigit: the number of the selected file as a digit tile at map word $00CE. */
void menu_draw_selected_file_digit(void);
/* @routine 00C4:0E2 DrawCursorRowDigit: the cursor's row (the chosen item) as a digit tile at $012B. */
void menu_draw_cursor_row_digit(void);
/* @routine 00C4:0F1 DrawChosenItemDigit: the chosen item as a digit tile at $01C7. */
void menu_draw_chosen_item_digit(void);
/* @routine 00DD:7D2 DrawSlotName: the eight characters of a slot's name where text row `row` puts it (a row above 2 is the
   same slot as that less 3). */
void menu_draw_slot_name(unsigned row);
/* @routine 00DE:006 DrawSlotPercent: the completion of a slot as up to three digits where row `row` has it. */
void menu_draw_slot_percent(unsigned row);
/* @routine 00DE:183 DrawSlotContinuesAndFace: the chosen slot's continues left and its face (a pair of tiles by progress). */
void menu_draw_slot_continues_and_face(void);
/* @routine 00DE:153 DrawSlotDetails: that, and the slot's score total, six digits at $022E. */
void menu_draw_slot_details(void);
/* @routine 00DE:14A DrawSlotScore: the chosen slot's score total, six digits, at $01D4. */
void menu_draw_slot_score(void);
/* @routine 00DE:05D BlankTextRow: the eight tiles of text row `row` made the blank tile, their palettes kept. */
void menu_blank_text_row(unsigned row);
/* @routine 00DE:0B2 RecolorTextRun: a run of text row `row` given the palette `palette_index` names. */
void menu_recolor_text_row(unsigned row, unsigned palette_index);
/* @routine 00DE:171 WriteHexByteTiles: a byte as two hex digit tiles at map place `at`; returns the place after them. */
MapPlace menu_write_hex_byte(MapPlace at, uint8_t byte);
/* @routine 00DD:50A PlaceObjectList: the scene objects of object list `list` put on the screen. */
void menu_place_object_list(unsigned list);

/* ---- the glyph text (file_text.c) ---- */
/* @routine 00C1:4AC DrawGlyphText: the string drawn: its map place and tile place (two bytes each, low first), then pairs of
   glyph codes until a zero byte. */
void menu_draw_glyph_text(const uint8_t *string);

/* ---- the pages (file_menu.c has the frame, pages 0 to 7; the others have the rest) ---- */
#include "system/wait.h"

/* The last page the menu goes to, and the page numbers the pages name each other by. */
#define PAGE_READ_SAVE 0
#define PAGE_OPEN 1
#define PAGE_SLIDE 2
#define PAGE_PICK_EMPTY 3
#define PAGE_PICK_USED 4
#define PAGE_ERASE 5
#define PAGE_COPY 6
#define PAGE_CHARACTER 7
#define PAGE_BACK_TO_START 8
#define PAGE_LIST 9
#define PAGE_BACK 10
#define PAGE_NAME 11
#define PAGE_MAP 12
#define PAGE_NOTICE 13
#define PAGE_MUSIC 14
#define PAGE_SHOP 15
#define PAGE_LEAVE 16

/* @routine 00C4:605 SetMenuPage: the menu on page `page`, at its first step. */
void menu_set_page(uint8_t page);
/* @routine 00C4:60D SetMenuStep, 00C4:60A MenuStepAdvance */
void menu_set_step(uint8_t step);
void menu_step_advance(void);
/* @routine 00C4:602 MenuPageAdvance: the next page, at its first step. */
void menu_page_advance(void);
/* @routine 00C3:322 MenuBackToPageEight, 00C3:31B MenuBackOnButtonII (true when it went back). */
void menu_back_to_page_eight(void);
bool menu_back_on_button_ii(void);
/* The first pad's buttons newly down this frame (the card's BiosJoyTrigger). */
uint8_t menu_trigger(void);
/* @routine 00E0:40A AnimateCharacterChoice: the two character objects for a frame. */
void menu_animate_character_choice(void);
/* @routine 00DD:6D0 DrawSlotMenu: the slot list and its commands drawn, events and colours set. */
void menu_draw_slot_menu(void);
/* The record list's pieces the shop shares (file_pages.c). */
/* @routine 00E0:0EB SlotEntryTest, 00DE:463 SlotScoreReaches: whether the selected slot has reached entry `entry` of the record
   list, and whether its score total reaches the entry's price; and whether it has bought it. */
bool menu_slot_entry_reached(unsigned entry);
bool menu_slot_score_reaches(unsigned entry);
bool menu_slot_entry_bought(unsigned entry);
/* @routine 00DE:48D DrawSlotRecord: the price line for the entry the cursor object `object` is on. */
void menu_draw_slot_record(unsigned object);
/* @routine 00E0:1E2 DrawUnknownName, 00E0:202 DrawEntryName: the entry's name (or the string of one not reached) at its place,
   each tile with `attribute` as its high byte. */
void menu_draw_entry_name(unsigned entry, unsigned attribute);
void menu_draw_unknown_name(unsigned entry, unsigned attribute);
/* @routine 00DE:11D DrawSlotMark: the selected slot's mark number and its string. */
void menu_draw_slot_mark(void);
/* @routine 00DD:76D DrawUsedSlotRows: the three slots' rows of the slot list, coloured by whether each has data. */
void menu_draw_used_slot_rows(void);
/* @routine 00DD:7A0 DrawSlotRows: the copy page's three rows; `swap` 1 gives the colours the other way. */
void menu_draw_slot_rows(unsigned swap);

#define ASK_FOR_INTRO 1                 /* the intro scenes (mode 10, menu/ending.c) are converted: the record's bit 3 is set */

/* The cursor value's slot items: item values 9 to 11 are the slots 1 to 3 on the pick pages. */
#define ITEM_FIRST_SLOT 8

/* The steps of each page, in the order of the page's table (file_pages.c, name_entry.c, file_map.c, file_shop.c,
   file_notice.c): each runs one frame of its step. */
WaitRun file_list_start(void);          /* @routine 00C4:065 FileMenuListStart */
WaitRun file_list_draw(void);           /* @routine 00C4:08A FileMenuListDraw */
WaitRun file_list_leave(void);          /* @routine 00C4:0F8 FileMenuListLeave */
WaitRun file_slide_start(void);         /* @routine 00C4:13D FileMenuSlideStart */
WaitRun file_slide_draw(void);          /* @routine 00C4:16C FileMenuSlideDraw */
WaitRun file_slide_left(void);          /* @routine 00C4:23A FileMenuSlideLeft */
WaitRun file_slide_end(void);           /* @routine 00C4:29E FileMenuSlideEnd */
WaitRun file_back_start(void);          /* @routine 00C4:312 FileMenuBackStart */
WaitRun file_slide_back_start(void);    /* @routine 00C4:348 FileMenuSlideBackStart */
WaitRun file_slide_back(void);          /* @routine 00C4:367 FileMenuSlideBack */
WaitRun file_slide_prepare(void);       /* @routine 00C4:342 FileMenuSlidePrepare */
WaitRun file_back_to_start(void);       /* @routine 00C4:3E3 FileMenuBackToStart */
WaitRun name_entry_start(void);         /* @routine 00C3:599 NameEntryStart */
WaitRun name_entry_type(void);          /* @routine 00C3:6A3 NameEntryType */
WaitRun name_entry_end(void);           /* @routine 00C3:74E NameEntryEnd */
WaitRun file_map_start(void);           /* @routine 00DE:5AE FileMenuMapStart */
WaitRun file_map_draw(void);            /* @routine 00DE:5DB FileMenuMapDraw */
WaitRun file_map_step(void);            /* @routine 00DE:5E1 FileMenuMapStep */
WaitRun file_map_leave_start(void);     /* @routine 00DE:613 FileMenuMapLeaveStart */
WaitRun file_map_leave_objects(void);   /* @routine 00DE:62B FileMenuMapLeaveObjects */
WaitRun file_map_leave_list(void);      /* @routine 00DE:64C FileMenuMapLeaveList */
WaitRun file_map_leave_draw(void);      /* @routine 00DE:663 FileMenuMapLeaveDraw */
WaitRun file_notice_start(void);        /* @routine 00E0:51F FileMenuNoticeStart */
WaitRun file_notice_draw(void);         /* @routine 00E0:535 FileMenuNoticeDraw */
WaitRun file_notice_wait(void);         /* @routine 00E0:540 FileMenuNoticeWait */
WaitRun file_music_select(void);        /* @routine 00DF:68B MusicSelectStep */
WaitRun file_shop_start(void);          /* @routine 00DF:71B FileMenuShopStart */
WaitRun file_shop_step(void);           /* @routine 00DF:76F FileMenuShopStep */
WaitRun file_leave_step(void);          /* @routine 00E0:31D FileMenuLeaveStep */

/* The kept 512 colours of palette effect kind 6, which the way out fades (menu/effects.c: n-front's). */
uint16_t *effect_saved_colours(void);

/* @routine 00DE:7B1 SlotClearedFlags: whether the flag of item `item` the last slot_last_cleared found is set. */
bool menu_slot_cleared(unsigned item);
/* @routine 00DF:04B PlaceMenuMarks, 00DF:027 PlaceMenuPortraits, 00DF:17C AnimateMenuMarks (file_notice.c) */
void menu_place_marks(void);
void menu_place_portraits(void);
void menu_animate_marks(void);
/* The slot panel's character picture and the marks of what the slot has (file_pages.c). */
void menu_slot_pictures(unsigned slot);

#endif
