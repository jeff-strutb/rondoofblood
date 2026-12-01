/*
 * scene.h: loading a scene (src/rondo/system/disc_load.c LoadSceneScript, SceneReadSectors, SceneCallOverlay).
 *
 * A scene is a list of steps (data/data.h): a mapping of three banks, reads of the disc into them, the copy of its tiles,
 * and calls of the scene's overlay. The banks are the game's RAM banks the scene's data lies in; the scene's code is C
 * (menu/) and is not read; the tables and graphics it reads in place are read from scene_window(), and the graphics the
 * VRAM lists copy from data_bank().
 */
#ifndef RONDO_SCENE_H
#define RONDO_SCENE_H

#define DATA_BANKS 0x80u
#define BANK_BYTES (8u * 1024u)
#define SCENE_WINDOWS 3u

#include <stdint.h>

#include "data/system_tables.h"
#include "system/wait.h"

/* @routine 0048:7D8 LoadSceneScript: runs the scene's steps in order. WAIT_ON while an overlay call waits (the reads
   do not: a read is done when it returns). Call it again until it returns WAIT_DONE. */
WaitRun scene_load(uint8_t scene);
/* The 8 KB bank the scene's window `index` (0 to 2, the original's three windows the scene code ran and read from) maps. A
   table the scene's code read at the original's address A is at offset (A less the first window's address) in these three,
   one after the other, 8 KB each. */
const uint8_t *scene_window(unsigned index);
/* The 8 KB of RAM bank number `bank` (the numbers the scripts and the VRAM lists name, counted from the first bank of the
   game's RAM); bank n and bank n + 1 are one after the other, as two windows side by side were. */
const uint8_t *data_bank(uint8_t bank);
/* A place in the scene's three windows by the address the original's data pointers hold (a table's entries are such
   addresses); NULL outside them. The pointer is good to the end of its window. */
const uint8_t *scene_at(uint16_t address);
/* The scene the last load began (zTemp02, which the overlay read as its number). */
uint8_t scene_number(void);

#endif
