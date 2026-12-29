/*
 * place.h: what a room of the joined map keeps of its own. The original has one room in memory at a time, and its code names its
 * objects, its scroll, its tiles and its terrain as the only ones there are. In a joined map several rooms are alive at once, so each
 * keeps a full set, and the set of the room whose turn it is stands where the code looks for it. What belongs to the player and to the
 * run (his objects, his health, the score, the status bar) is not a room's: it stays where it is whichever room's turn it is.
 *
 * Each module that holds something of a room's names it once, in its own `..._place_parts`, by place_part(): the same list keeps a
 * room and brings it back.
 */
#ifndef RONDO_PLACE_H
#define RONDO_PLACE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PLACE_COUNT 14                  /* the rooms of the largest joined map, one for each of its stages' scenes, one before them, and one
                                           for the first room as it is once its start is over */

/* One thing of a room's: kept, or brought back, as the turn is ending or beginning. */
void place_part(void *thing, size_t bytes);

/* For a module that has to know: whether a room is being kept now, and which; and where the next thing goes. */
bool place_being_kept(unsigned *place);
const uint8_t *place_next(void);

/* The room's turn begins, and ends: what stands in the game's own state is kept in `place`, or brought back from it. A room is kept
   before it is first brought back. */
void place_keep(unsigned place);
void place_bring(unsigned place);

/* ---- each module's list ---- */
void state_place_parts(void);           /* world/place.c: the fields of the game's state that are a room's */
void video_place_parts(void);
void raster_place_parts(void);
void layers_place_parts(void);
void terrain_place_parts(void);
void stream_place_parts(void);
void loop_place_parts(void);
void channels_place_parts(void);
void effects_place_parts(void);
void tile_script_place_parts(void);
void scene_place_parts(void);
void sprite_tables_place_parts(void);
void object_tables_place_parts(void);
void stage_load_place_parts(void);
void system_lists_place_parts(void);

/* Whether a list channel or a script slot is the player's, not a room's. */
bool place_channel_of_player(unsigned channel);
bool place_script_of_player(unsigned slot);

#endif
