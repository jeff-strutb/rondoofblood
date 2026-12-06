/*
 * state.c: the game's state, `g` (state.h). Zero at start: the original cleared its RAM when it started, and each
 * area sets what it needs where it initialises.
 */
#include "system/dev_state.h"
#include "system/state.h"

State g;
STATE_KEEP(g);
