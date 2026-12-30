/*
 * dev_start.h: a development start (off unless the environment sets it), beside RONDO_DEV_TRACE. RONDO_START_STAGE=n starts the game in
 * stage n, skipping the title and the file menu: n is the game's own stage number (zStage: 0 the first stage, 2 the second, ... as
 * StageEnter counts them; a secret stage adds $80). RONDO_START_CHARACTER=0|1 picks Richter (the default) or Maria.
 */
#ifndef RONDO_DEV_START_H
#define RONDO_DEV_START_H

#include <stdbool.h>
#include <stdint.h>

#ifdef RONDO_DEV
/* True when RONDO_START_STAGE is set (read once); the stage and the character it asks for. */
bool dev_start_enabled(void);
/* True once, the first time it is asked, when the development start is set: the stage load takes the start then and not again (a later stage load, after the stage or a death, is the game's own). */
bool dev_start_take(void);
/* What the file menu's leave step and the start item leave for the stage load (FileMenuLeaveStep 00E0:31D, the character page's start
   item): g.character, g.stage as a new game's request (bit 6: a restart of the stage, which makes StageEnter start it clean, with a
   new run's items and health), no save slot (negative: nothing is written), no events asked of the mode. */
void dev_start_apply(void);
/* RONDO_START_SECTION=k with RONDO_START_ENTRY=e: once, as the first stage entry has cleared the section bytes, g.section_index k and
   g.section_entry e (the stage's section order for k, which the caller reads from the disc: the new stage's overlay is not loaded yet).
   The stage comparison sets the original's $2082 and $2083 at the same point (tools/rondo/stagecompare). */
void dev_start_section(void);

/* The original's random bytes and frame tick as its first stage frame began, when RONDO_START_RANDOM gives them (once). */
void dev_start_random(void);

/* RONDO_DEV_ORIGINAL: the original's rooms one at a time in place of the joined map, to compare the two. */
bool dev_original_rooms(void);
/* RONDO_DEV_COLOURS: the joined map's fires in the original's own steps of colour (video/glow.h), to compare the two. */
bool dev_original_colours(void);

/* As a frame's logic ends: RONDO_DEV_SAFE keeps the player's health full and lets nothing hit him, RONDO_DEV_PUT="update,x,y ..." puts him at
   places of the screen, RONDO_DEV_BROKEN=bits starts with those walls broken, RONDO_DEV_BEAT=update has the enemies there take their last hit,
   RONDO_DEV_OBJECTS=update lists the objects, and RONDO_DEV_WHERE says where he is (the update, the sub-mode,
   the camera's place in the level, his own on the screen, his state), to walk the joined map by a script. */
void dev_walk(uint32_t update);

/* RONDO_DEV_CAMERA=update,x,y: true at that update, when the camera of the player's room goes to that place of the level. */
bool dev_camera_put(int *x, int *y);

/* RONDO_DEV_CAST: each frame, every enemy of a joined map's rooms that are alive, for a room whose camera stands at `x`, `y` of the world. */
bool dev_cast_wanted(void);
void dev_cast(unsigned room, int x, int y);

/* The sub-mode's step set as a given update begins, when RONDO_DEV_SUB_STEP asks (a development aid). */
void dev_sub_step(uint32_t update);
#else
static inline bool dev_start_enabled(void) { return false; }
static inline bool dev_start_take(void) { return false; }
static inline void dev_start_apply(void) {}
static inline void dev_start_section(void) {}
static inline void dev_start_random(void) {}
static inline bool dev_original_rooms(void) { return false; }
static inline bool dev_original_colours(void) { return false; }
static inline bool dev_camera_put(int *x, int *y) { (void)x; (void)y; return false; }
static inline bool dev_cast_wanted(void) { return false; }
static inline void dev_cast(unsigned room, int x, int y) { (void)room; (void)x; (void)y; }
static inline void dev_walk(uint32_t update) { (void)update; }
static inline void dev_sub_step(uint32_t update) { (void)update; }
#endif

#endif
