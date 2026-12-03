/*
 * player_camera.h: the player's movement on the screen and the camera: the player's speed moves him on the screen until he
 * reaches the middle, $80; from there it moves the scroll, until the level's end stops the scroll and he moves on again.
 * Richter's own state routines only set his speed: the move itself is made here, once a frame, by player_camera_frame.
 */
#ifndef RONDO_PLAYER_CAMERA_H
#define RONDO_PLAYER_CAMERA_H

#include <stdbool.h>
#include <stdint.h>

#include "player/player_objects.h"
#include "player/player_terrain.h"
#include "system/wait.h"

/* ---- exported ---- */

/* @routine 0047:608 PlayerAndCameraFrame (also reached as 0043:0D8 VecPlayerAndCameraFrame): one frame of the player's
   movement: what pushes him (a platform, say) is added to his speed, the section's camera mode moves him and the scroll,
   the speed is put back, his columns are read where he now is, and the push is cleared. */
WaitRun player_camera_frame(void);

/* @routine 024D:0BF StageCameraStep (and 026D:0A8, 12CD:0BF): the stage's camera step: the layers' speeds cleared, the
   section's camera mode run on the layers, their speeds taken from the bands. */
WaitRun stage_camera_step(void);

/* @routine 024D:72C StagePlayerToCentre (and 026D:6F6): the walk that brings the player to the screen's middle while the
   stage holds the walk on. */
WaitRun stage_player_to_centre(void);

/* Also exported, for Richter's state routines, which stop him in X in many places.
   @routine 0047:598 StopPlayerX: his X speed zero. */
void player_stop_x(void);

/* ---- from the other areas of player/ ---- */

/* The terrain area's (player_terrain.h): player_wall(side) (RichterWall: `.wall` is the camera's first test, and `.wall ||
   .barred` the test after it pushed him back from a wall, the original's "A is not 0"), player_floor() (RichterFloor) and
   player_read_columns() (RichterReadColumns). The objects area's (player_objects.h): player_objects(), Richter's own objects
   (slots 1 to 15), which the walk to the middle runs while it holds him. */

/* ---- wanted from core ---- */

/* From core's layers (system/layers.h): the stage camera's calls on the scroll. */
/* wanted (core): scroll_x_advance(entry) (the layers' file has it; it is not in this tree yet). */
void scroll_x_advance(unsigned entry);
/* wanted (core):
   @routine 0255:067 ClearScrollSpeeds: the eight X speeds and the eight Y speeds, g.speed_x and g.speed_y, to zero. */
void scroll_speeds_clear(void);
/* wanted (core): @routine 0255:073 ScrollSpeedsFromBands: each entry's speed this frame (g.speed_x, g.speed_y) is its scroll's pixel low byte (scroll_low of g.scroll_x,
   g.scroll_y) less its band's (g.band_x, g.band_y), as bytes, all eight entries. */
void scroll_speeds_from_bands(void);
/* wanted (core): @routine 0255:122 ScrollYFromLevelWord: entry 0's scroll Y (g.scroll_y[0]'s pixel, scroll_px) takes the level's Y word
   (g.level_y_word, low byte first). */
void scroll_y_from_level_word(void);

/* wanted (core, the stage camera area; nobody has it yet): the stage overlay's camera modes other than the three converted in
   player_stage_camera.c ($0D, $0F, $11), by mode number, as StageCameraModeDispatch ran them. */
void stage_camera_mode_other(unsigned mode);

#endif
