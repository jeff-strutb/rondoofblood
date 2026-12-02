/*
 * dev_start.h: a development start (off unless the environment sets it), beside RONDO_DEV_TRACE. RONDO_START_STAGE=n starts the game in
 * stage n, skipping the title and the file menu: n is the game's own stage number (zStage: 0 the first stage, 2 the second, ... as
 * StageEnter counts them; a secret stage adds $80). RONDO_START_CHARACTER=0|1 picks Richter (the default) or Maria.
 */
#ifndef RONDO_DEV_START_H
#define RONDO_DEV_START_H

#include <stdbool.h>
#include <stdint.h>

/* True when RONDO_START_STAGE is set (read once); the stage and the character it asks for. */
bool dev_start_enabled(void);
/* True once, the first time it is asked, when the development start is set: the stage load takes the start then and not again (a later stage load, after the stage or a death, is the game's own). */
bool dev_start_take(void);
/* What the file menu's leave step and the start item leave for the stage load (FileMenuLeaveStep 00E0:31D, the character page's start
   item): g.character, g.stage as a new game's request (bit 6: a restart of the stage, which makes StageEnter start it clean, with a
   new run's items and health), no save slot (negative: nothing is written), no events asked of the mode. */
void dev_start_apply(void);

#endif
