/*
 * start.h: power-on (src/rondo/system/interrupt.c KernelStart).
 */
#ifndef RONDO_START_H
#define RONDO_START_H

/* @routine 0043:0F9 KernelStart: the game as the original's start left it, ready for its first frame. Called once at
   init and again by the soft reset. */
void game_start(void);

#endif
