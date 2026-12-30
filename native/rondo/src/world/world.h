/*
 * world.h: a stage as one joined map. The original shows a stage as rooms, one at a time, with the screen dark between them. Here the
 * rooms stand where they belong beside each other in one world, the ones in sight are alive and drawn together, and the player goes
 * from one to the next without the picture ever stopping.
 *
 * There is one camera. It follows him by the original's own rules, and a room's end stops it only where the way on is shut: wherever he
 * stands in a room, but for the half screen before an open end, the middle of the picture is the original's picture. Every room in sight is
 * played, each frame, with the camera at the same place of the world and with him in it, so that nothing in the game goes by which room he is
 * in: what he sees he can hit, and it him. He goes from room to room without knowing it, and nothing moves him or the picture but he.
 */
#ifndef RONDO_WORLD_H
#define RONDO_WORLD_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"
#include "world/world.h"

/* Whether the stage being played is a joined map now. */
bool world_joined(void);
/* A stage has started (or started again after a death): if it is one of a joined map's, the room it starts in is the player's and the
   others are made ready. */
void world_stage_started(void);
/* A stage is about to be set up: a joined map's is made ready at the wide view's full width. */
void world_stage_starting(void);
/* The stage's scenes are about to be loaded: the art as it is before any of the map's stages. */
void world_scenes_loading(void);
/* The stage's scenes have just been loaded: its art as every room's own lists start from. */
void world_scenes_loaded(void);
/* The stage is left for a screen that is not of the map. */
void world_leave(void);

/* A way out was asked for in g.sub_step: true when it is a gate to another room of the map, which then opens while he goes on. */
bool world_takes_way_out(void);
/* Whether the entry is another room of the map: he walks, climbs or falls into it himself, and what sent him there does nothing. */
bool world_leads_on(uint8_t entry);

/* The camera's limits in the player's room, in its level's dots; false where the stage is not joined and the original's own hold. */
bool world_camera_limits(int *min, int *max);
/* After his move and before the camera's: a camera that is behind him, since a way has opened, comes after him as he moves. */
void world_camera_settles(void);
/* A place along a level of a joined map, told from its start: the original's levels are 16 screens round, and the camera may stand left of one. */
int world_level_x(int place);
/* Whether what stands at `x` in the level is in the room whose turn it is; true for all of it where the map is not joined. */
bool world_room_has(int x);
/* Whether a room that comes alive again is only being brought to where he is: nothing in it begins on the way. */
bool world_travels(void);
/* What the ground is at a place of the level of the room whose turn it is: its own, or the next room's where the place is past its end. */
uint8_t world_ground(int x, int y);
/* Whether the player is where a way leads down out of his room, or up: the ground goes on there past its bottom or its top. */
bool world_way_down(void);
bool world_way_up(void);
/* Whether another room of the map lies over the player's where he is: the screen's top is no end for him there. */
bool world_goes_on_above(void);
/* Puts the player `dy` dots lower. The original counts the row in its screen alone: where the map goes on over it he may be past its top. */
void world_player_moves_y(Object *o, int dy);

/* Whether the player is in the room whose turn it is; true where the stage is not joined. */
bool world_room_is_his(void);
/* Whether the fight of that room has to wait: he is not shut in with it yet, or `boss` stands further out than the original's
   screen would have brought it in. */
bool world_fight_waits(const Object *boss);
/* How far the bars of the map's own gate `portcullis` are down, in dots: 0 they are up. */
int world_bars_down(unsigned portcullis);

/* The other rooms in sight, a frame each: after the player's room has had its own. */
void world_rooms_frame(void);
/* Each room's place as the picture will show it: at the frame's start, with the original's own reading of the scroll. */
void world_picture_starts(void);
/* The play's frame has ended: he may be in another room now. */
void world_play_frame_ends(void);
/* The rooms in sight drawn into the composed picture, `height` lines high. */
void world_draw(int height);

#endif
