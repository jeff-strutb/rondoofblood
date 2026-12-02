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

#endif
