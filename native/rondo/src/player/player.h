/*
 * player.h: Richter, as the stage and the object system call him (docs/rondo/native/STAGE1.md section 4).
 *
 * The original ran Richter as an overlay of his own at $A000, entered through a table of jumps: one frame of him, his
 * start, the move his camera makes, the objects he owns (slots 1 to 15), his death. Each entry is a function here. Slot 0 of
 * g.objects is Richter; slots 1 to 15 are his whip, his items and his effects (player_objects.c).
 */
#ifndef RONDO_PLAYER_H
#define RONDO_PLAYER_H

#include <stdint.h>

#include "system/wait.h"

#define PLAYER_SLOT 0                   /* Richter's object */
#define PLAYER_FIRST_OWN_SLOT 1         /* the objects he owns: slots 1 to 15 */
#define PLAYER_OWN_SLOT_END 16

/* @routine 01BB:000 RichterFrame (the overlay's $A000, StagePlayerFrame 024D:0AB): one frame of Richter: the pad, the hit gate,
   the state's handler, the animation and the hitbox. His movement is made later in the frame, by the camera
   (player_move_x/y below). */
WaitRun player_frame(void);
/* @routine 01BF:3A7 RichterObjects ($A009, StagePlayerObjects 024D:0B1): one frame of the objects he owns, slots 1 to 15. */
WaitRun player_objects(void);

#endif
