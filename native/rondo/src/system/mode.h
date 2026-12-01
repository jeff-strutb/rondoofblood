/*
 * mode.h: the game's modes (src/rondo/system/game_mode.c): FrameModeDispatch runs the handler of g.game_mode once a
 * frame; most handlers run the overlay's frame until it sets g.mode_done, then load what the next mode needs and set it.
 * Each handler is a routine that can wait (wait.h).
 */
#ifndef RONDO_MODE_H
#define RONDO_MODE_H

#include <stdint.h>

#include "system/wait.h"

/* game_mode.c: the modes the dispatch's table holds */
typedef enum {
    MODE_BOOT = 0, MODE_ATTRACT_LOAD = 1, MODE_TITLE = 2, MODE_INTRO = 3, MODE_STAGE_LOAD = 4, MODE_STAGE = 5,
    MODE_STAGE_CLEARED = 6, MODE_DEAD = 7, MODE_GAME_OVER = 8, MODE_SCREEN = 9, MODE_ENDING = 10, GAME_MODES
} GameMode;

/* @routine 0045:105 FrameModeDispatch, with the handler it ran: once a frame; a wait inside the handler is gone on
   with when this is called again (the dispatch's own count does not count twice). */
WaitRun mode_run(void);
/* @routine 0045:4BA SetGameMode: the mode set, its done flag, sub-mode and step cleared. */
void mode_set(uint8_t mode);
/* @routine 0045:4B7 NextGameMode: the mode after this one. */
uint8_t mode_next(void);
/* @routine 0045:4C1 NextSubMode: the sub-mode after this one, its step cleared. */
uint8_t sub_mode_next(void);
/* @routine 0045:4C9 ResetScoreCounters: the score zero and the stock three. */
void score_reset(void);

/* The modes of play (stage_modes.c): mode 4, 5 and 6, and the way back to the title. */
WaitRun mode_stage_load(void);
WaitRun mode_stage(void);
WaitRun mode_stage_cleared(void);
WaitRun mode_back_to_title(void);
/* The title's three screens and the fixed ADPCM (mode.c). */
WaitRun screens_load(void);

#endif
