/*
 * player_objects.h: the objects Richter owns, slots 1 to 15 of g.objects: the companions in slots 1 and 2 (his hit flash, his
 * trailing puffs), his whip (kind 1) and its spark, what he throws and uses (kinds 2 to 20) and the pieces of his death.
 *
 * Slot 0 is Richter himself (player_state.c and the rest of player/). The original ran these from his overlay: slots 1 and 2 by
 * RichterCompanions, slots 3 to 15 by the kind each holds (RichterObjectByKind), and after his death the pieces. The kinds are
 * numbered by what the slot's kind byte holds; each kind's handler steps its object by its state.
 */
#ifndef RONDO_PLAYER_OBJECTS_H
#define RONDO_PLAYER_OBJECTS_H

#include <stdbool.h>
#include <stdint.h>

#include "data/video_places.h"
#include "system/wait.h"

/* @routine 01BD:3A7 RichterObjects ($A009, StagePlayerObjects 024D:0B1): one frame of the objects he owns: slots 1 and 2 as
   companions, then each of slots 3 to 15 by its kind. Never waits. (Declared in player.h too.) */
WaitRun player_objects(void);
/* @routine 01BD:076 RichterDeathObjects ($A00F, StageDeathFall 024D:7DE): one frame of his death: his own object falling and
   flying apart, then each of slots 1 to 15 as a piece of him. Never waits (declared in player.h too). */
void player_death_objects(void);

/* ---- from the system ---- */

/* (the stage overlay's vector at $8009, @routine 024F:2D9 ClearStageBitRowsFour and its copies): clears the
   stage's bit in four rows of the pattern words from word `place.word` of tile `place.tile`; `progress` goes in and what the stage
   leaves in it comes back. */
uint8_t stage_clear_bit_rows_at(TileWord place, uint8_t progress);

/* The routines of the other areas that these files call are declared in their owners' headers: player_state.h (the hit script,
   the death sound), player_hurt.h (the object helpers of the overlay), player_terrain.h (stage_tile_read) and player_internal.h
   (the object system's routines). */

#endif
