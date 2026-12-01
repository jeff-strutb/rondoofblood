/*
 * player_camera.h: the player's movement on the screen and the camera: the player's speed moves him on the screen until he
 * reaches the middle, $80; from there it moves the scroll, until the level's end stops the scroll and he moves on again.
 * Richter's own state routines only set his speed: the move itself is made here, once a frame, by player_camera_frame.
 */
#ifndef RONDO_PLAYER_CAMERA_H
#define RONDO_PLAYER_CAMERA_H

#include <stdbool.h>
#include <stdint.h>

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

/* ---- wanted from others ---- */

/* From the terrain area (player_wall, RichterWall 01BC:36E): asks whether he runs into a wall on one side; `side` is 0
   for the right, 1 for the left. The original answered in two ways, and the camera tests both:
     wall    a wall is there (the original's Z flag, which the callers branch on right after the call);
     answer  the value it returned in A is not zero. That is true at a wall, and also when the section bars the player from
             leaving the top (g.may_leave_top is 1): then `wall` is false and `answer` true. PlayerWallRight and
             PlayerWallLeft test only `answer`, on their second question.
     depth   how deep the wall goes; read only when `wall` (the original's zTemp00). */
typedef struct PlayerWallProbe {
    bool wall;
    bool answer;
    uint8_t depth;
} PlayerWallProbe;
/* wanted */ PlayerWallProbe player_wall(unsigned side);

/* From the terrain area (player_floor, RichterFloor): asks about the floor under him, and puts him on it if he has
   reached it. True when the original returned a value not zero: he landed, or is off the top of the map. The camera tests it
   only in the vertical mode (a floor found there stops the move down). */
/* wanted */ bool player_floor(void);

/* From the terrain area (player_read_columns, RichterReadColumns): reads the five columns under him where he
   now is. Nothing is tested afterwards. */
/* wanted */ void player_read_columns(void);

/* From the objects area (player_objects, RichterObjects, the vector at the start of his overlay): runs Richter's own objects, slots 1 to 15, for the
   frame. The walk to the middle runs them while it holds him. */
/* wanted */ void player_objects(void);

/* From core's layers (system/layers.h): the stage camera's calls on the scroll. scroll_x_advance(entry) exists there.
   @routine 0255:067 ClearScrollSpeeds: the eight X speeds and the eight Y speeds, g.speed_x and g.speed_y, to zero. */
/* wanted */ void scroll_speeds_clear(void);
/* @routine 0255:073 ScrollSpeedsFromBands: each entry's speed this frame (g.speed_x, g.speed_y) is its scroll (g.scroll_x_lo,
   g.scroll_y_lo) less its band's (g.band_bgx_lo, g.band_bgy_lo), as bytes, all eight entries. */
/* wanted */ void scroll_speeds_from_bands(void);
/* @routine 0255:122 ScrollYFromLevelWord: entry 0's scroll Y (g.scroll_y_lo[0], g.scroll_y_hi[0]) takes the level's Y word
   (g.level_y_word, low byte first). */
/* wanted */ void scroll_y_from_level_word(void);

/* From the stage camera area (nobody has it): the stage overlay's camera modes other than the three converted in
   player_stage_camera.c ($0D, $0F, $11), by mode number, as StageCameraModeDispatch ran them. */
/* wanted */ void stage_camera_mode_other(unsigned mode);

#endif
