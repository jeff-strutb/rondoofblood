/*
 * mode_screens.h: the modes after play: the continue screen (7), the game-over wait (8), the screens between stages (9) and
 * the ending (10) (src/rondo/system/game_mode.c ModeDead, ModeGameOverWait, ModeScreen, ModeEnding).
 */
#ifndef RONDO_MODE_SCREENS_H
#define RONDO_MODE_SCREENS_H

#include "system/wait.h"

WaitRun mode_dead(void);
WaitRun mode_game_over_wait(void);
WaitRun mode_screen(void);
WaitRun mode_ending(void);

#endif
