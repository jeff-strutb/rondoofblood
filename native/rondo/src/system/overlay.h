/*
 * overlay.h: the code the original mapped for the scene or the stage now running, as the game sees it: four
 * entries, called by the kernel's frame (interrupt.c:148) and by the mode handlers (game_mode.c). Natively an overlay is a
 * set of functions (PLAN section 3: "a bank switch is a pointer"), set when a scene or a stage is loaded.
 */
#ifndef RONDO_OVERLAY_H
#define RONDO_OVERLAY_H

#include <stdint.h>

#include "system/wait.h"

#define OVERLAY_ENTRIES 5               /* the entries the mode handlers call: the scene's title, attract and stage-load frames (entry 4: the stage-load mode) */
#define OVERLAY_PER_FRAME 3             /* the calls the frame makes of the scene or stage: the effects' step, the list channels' run; the third is reserved (the frame's last call is the sprite writer's, which is the kernel's: video/object_sprites.c) */

typedef WaitRun (*OverlayEntry)(void);
typedef struct Overlay {
    OverlayEntry entry[OVERLAY_ENTRIES];        /* NULL: the entry is a bare return */
    OverlayEntry per_frame[OVERLAY_PER_FRAME];  /* NULL: nothing is called */
} Overlay;

/* The overlay now mapped (the scene loader sets it when a scene's reads have run; stage 6's loader sets a stage's). */
void overlay_set(const Overlay *overlay);
/* Runs entry `entry` (a mode handler's call) of the overlay now mapped: WAIT_ON while it waits; none set returns WAIT_DONE. */
WaitRun overlay_entry(unsigned entry);
/* Runs the frame's call number `call` (0 to 2) of the overlay now mapped. */
WaitRun overlay_per_frame(unsigned call);

/* ---- wanted, from the area that owns each (a stand-in in system/standins.c prints its name once) ---- */
/* wanted from menu/ (n-front): the overlay of scene `scene`'s code, NULL where the scene's code is not converted yet. */
const Overlay *scene_overlay_entries(uint8_t scene);
/* wanted from menu/ (n-front): the loader's call of the scene overlay (SceneCallOverlay, disc_load.c:850): `offset` picks
   the call, and scene_call_pointer(offset) (data/system_tables.h) is the pointer the original handed it. */
WaitRun scene_overlay_call(uint8_t scene, unsigned offset);

#endif
