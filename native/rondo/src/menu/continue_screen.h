/*
 * continue_screen.h: the continue screen (src/rondo/menu/continue_screen.c, the program at the start of the sound bank,
 * sector $4D), which the death mode (mode 7, ModeDead) calls once a frame.
 *
 * What the mode handler does: call continue_screen_frame() once for each update of mode 7, then read g.mode_done. The
 * screen walks g.game_sub_mode itself (0 on entering the mode): it sets up and spells the character's message, fades the
 * palette out, clears the stage's objects, shows the menu and runs it.
 *
 * What the screen reads of the game: g.character (0 Richter, else Maria), g.stage and g.progress_character (whether
 * the menu has its third choice), g.frame_tick, the pad (system/pad.h). What it leaves:
 *   g.mode_done      0 until a choice is made; then 1 (the screen's last act): the handler goes on
 *   g.continue_choice  the choice made: 0 continue, 1 go back to the title, 2 continue as the other character (only
 *                    when the menu had its third choice)
 *   g.game_sub_mode  the screen's step (0 to 5), g.stage_field_80 (the fade's mark), g.objects[0..8] (the message's
 *                    letters and the cursor), the script slots and list channels
 * and the palette, video memory (the letters from word $6E00, the menu), the music ($61) and the choice's voice.
 * The handler must keep the stage's frame code running each update (its palette-effect and script-slot step, its list
 * channels, its sprite writer): the screen starts scripts, a list channel and objects for them to run.
 */
#ifndef RONDO_CONTINUE_SCREEN_H
#define RONDO_CONTINUE_SCREEN_H

#include "system/wait.h"

/* @routine 004D:000 ContinueFrame: one frame of the continue screen (the program's entry at its start). No step waits:
   it always returns WAIT_DONE. */
WaitRun continue_screen_frame(void);

#endif
