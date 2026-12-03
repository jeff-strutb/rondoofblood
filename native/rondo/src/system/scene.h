/*
 * scene.h: loading a scene (src/rondo/system/disc_load.c LoadSceneScript, SceneReadSectors, SceneCallOverlay).
 *
 * A scene is a list of steps (data/data.h): a mapping of three banks, reads of the disc into them, the copy of its tiles,
 * and calls of the scene's overlay. The scene's code is C (menu/) and is not read; the tables and graphics the steps load are
 * read through the readers of data/.
 */
#ifndef RONDO_SCENE_H
#define RONDO_SCENE_H

#include <stdint.h>

#include "system/wait.h"

/* @routine 0048:7D8 LoadSceneScript: runs the scene's steps in order. WAIT_ON while an overlay call waits (the reads
   do not: a read is done when it returns). Call it again until it returns WAIT_DONE. */
WaitRun scene_load(uint8_t scene);
/* The scene the last load began (zTemp02, which the overlay read as its number). */
uint8_t scene_number(void);

#endif
