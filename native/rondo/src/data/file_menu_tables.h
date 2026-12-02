/*
 * file_menu_tables.h: the file menu's tables as typed readers (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * The file menu's code and its tables are in the front end's overlay, the scene 4 reads: the first read (sectors $C1 to
 * $C8) holds the pages' code and the tables up to $9FFF as the original ran it from $8000, the third (sectors $D5 to
 * $E0) the rest of the menu in its last 8 KB, which the original mapped at $A000. Where each table lies is written only
 * in file_menu_tables.c; the menu asks for what a table holds. Each reader's comment names the routine of the record
 * that read it.
 */
#ifndef RONDO_FILE_MENU_TABLES_H
#define RONDO_FILE_MENU_TABLES_H

#include <stdint.h>

#include "npce/font.h"

/* Reads the overlay's banks through data/ (at the first use of any reader below); ends the run with a message when they
   are missing. */
void file_menu_tables_load(void);

/* ---- what a slot has done (SlotClearedFlags, file_select.c) ---- */
#define CLEARED_ITEMS 13
/* Item `item` (< CLEARED_ITEMS): the byte offset into the slot's stage bits and the mask the item tests. */
uint8_t file_menu_cleared_offset(unsigned item);
uint8_t file_menu_cleared_mask(unsigned item);

#endif
