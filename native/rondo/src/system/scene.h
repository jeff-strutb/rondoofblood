/*
 * scene.h: loading a scene (src/rondo/system/disc_load.c LoadSceneScript, SceneReadSectors, SceneCallOverlay).
 *
 * A scene is a list of steps (data/data.h): reads of the disc into the scene's image, the copy of its tiles, and calls
 * of the scene's overlay. The image is what the original's three banks held once the reads had run:
 * the scene's code (which is C here and is not read) and the tables and graphics its code reads in place. The scene's
 * own code (menu/) reads its tables from the image by the offsets its original read them at (the original's address less the image's first).
 */
#ifndef RONDO_SCENE_H
#define RONDO_SCENE_H

#include <stdint.h>

#include "data/system_tables.h"
#include "system/wait.h"

/* @routine 0048:7D8 LoadSceneScript: runs the scene's steps in order. WAIT_ON while an overlay call waits (the reads
   do not: a read is done when it returns). Call it again until it returns WAIT_DONE. */
WaitRun scene_load(uint8_t scene);
/* The scene's image as the reads left it: SCENE_IMAGE_BYTES bytes. */
const uint8_t *scene_image(void);
/* The scene the last load began (zTemp02, which the overlay read as its number). */
uint8_t scene_number(void);

#endif
