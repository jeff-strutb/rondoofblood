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
/* @routine 0046:375 ResetGameState: display off, colours 0 and $100 black, the level pointer and all game RAM from
   $26F3 zero, then ClearScreenState. Two waits. */
WaitRun game_reset(void);
/* The game's RAM as ResetGameState leaves it (without the waits or the screen): the level's stream and every field of
   the original's $26F3 to $3D3F. */
void game_ram_clear(void);

#endif
