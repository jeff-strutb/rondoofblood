/*
 * reset.h: starting a screen or the game over (src/rondo/system/video.c ClearScreenState, ResetGameState). Both wait for
 * the vertical blank with the display off before they change anything (twice, for ResetGameState: its own wait, then
 * ClearScreenState's).
 */
#ifndef RONDO_RESET_H
#define RONDO_RESET_H

#include "system/wait.h"

/* @routine 0046:3A0 ClearScreenState: display off, no raster effect, the scroll and band tables zero, the whole
   background map the blank tile. One wait. */
WaitRun screen_clear(void);
/* @routine 0046:375 ResetGameState: display off, colours 0 and the sprite palette's first black, the level pointer and all game RAM of the level and the objects
   zero, then ClearScreenState. Two waits. */
WaitRun game_reset(void);
/* The game's RAM as ResetGameState leaves it (without the waits or the screen): the level's stream and every field of
   the original's block from the hit tables to the script slots and channels. */
void game_ram_clear(void);

#endif
