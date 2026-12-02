/*
 * file_menu.h: the file menu's own pieces (docs/rondo/native/STANDINS.md, "File menu"), which the files of menu/file_*.c share
 * with each other and with nobody else. menu.h has the one entry the rest of the game calls: stage_load_frame.
 *
 * The menu is a page (g.game_sub_mode) and a step of the page (g.stage_field_80, the record's zField80): each frame it runs
 * the step its page names. Seventeen pages take the player from reading the save through the slot list, the slot's own
 * page, the name, the map, the shop and the music to the page that leaves for the game.
 */
#ifndef RONDO_FILE_MENU_H
#define RONDO_FILE_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"

#define MENU_SLOTS 3                    /* the save file's slots */
#define SLOT_BYTES 0x30                 /* a slot's bytes in the file */
#define SLOT_FIRST_BYTE 0x00            /* the slot's flags of what it has (bit 0 data, bit 2 a game begun...) */
#define SLOT_GROUP_REACHED_A 0x01       /* four groups of five stage bits: reached, reached again, visited... */
#define SLOT_GROUP_REACHED_B 0x06
#define SLOT_GROUP_VISITED_A 0x0B
#define SLOT_GROUP_VISITED_B 0x10
#define SLOT_GROUP_BYTES 5
#define SLOT_CONTINUES_BYTE 0x1D        /* the continues used, two bytes, low first */
#define SLOT_NAME_AT 0x26               /* where the slot's name lies in it (set where name entry is converted) */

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
/* @routine 00DE:171 WriteHexByteTiles: a byte as two hex digit tiles at map word `address`; returns the address after them. */
unsigned menu_write_hex_byte(unsigned address, uint8_t byte);
/* @routine 00DD:50A PlaceObjectList: the scene objects of object list `list` put on the screen. */
void menu_place_object_list(unsigned list);

#endif
