/*
 * residents.h: the enemies of a joined map. The original has room for one screen: an enemy comes into being 64 dots outside it, begins at
 * once, and is thrown away when it is left behind, to stand at its old place again when the player comes back. In a joined map the picture
 * may show much more, so there each enemy is one enemy for as long as the stage is played: it stands at its place from the start, it begins
 * where the original would have had it begin, whatever the window's shape, and what he leaves behind is there as he left it.
 */
#ifndef RONDO_RESIDENTS_H
#define RONDO_RESIDENTS_H

#include <stdbool.h>

#include "data/object_data.h"
#include "system/state.h"

/* Whether the object is an enemy that stays: it is not let go for being far off. */
bool resident_stays(const Object *o, ObjectTablesStage stage);
/* Whether it is out of all sight, or its room is only being brought to where he is: it does nothing this frame. */
bool resident_rests(const Object *o);
/* Whether nobody can see what it does: it leaves no drops about. */
bool resident_unseen(const Object *o);
/* Whether it still waits for him: it is seen, but it has neither come as near as the original's enemies begin, nor been hit. */
bool resident_waits(Object *o);

#endif
