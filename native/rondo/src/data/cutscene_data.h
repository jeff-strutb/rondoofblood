/*
 * cutscene_data.h: the tables of the five cutscene overlays between stages (scenes $02, $0A, $0C, $0E and $5C) as the game holds
 * them: the schema of gen/cutscene_data.c, which tools/tablegen/gen_cutscene.c writes from the disc. data/cutscene_tables.c reads
 * them for the rest of the game (cutscene_tables.h says what each is). An array's length is every index its reader can give,
 * the reasons being in gen_cutscene.c.
 */
#ifndef RONDO_CUTSCENE_DATA_H
#define RONDO_CUTSCENE_DATA_H

#include <stdint.h>

#include "data/cutscene_tables.h"
#include "data/frame_list.h"

#define CUTSCENE_SCENES 5               /* $02, $0A, $0C, $0E, $5C, in that order (cutscene_tables.c cutscene_index) */
#define CUTSCENE_CHARACTERS 2           /* the scripts of a scene that has one for each character */
#define CUTSCENE_SLIDE_ARGUMENTS 5      /* the start arguments the scripts give a slide (0 to 4) */
#define CUTSCENE_DRIFTERS 5

#define CUTSCENE_LISTS 38               /* the disc extent of the largest scene's word table: scene $0C $82F8 to $8344 = 38 (the others: $5C 11, $0A 10, $0E 23, $02 8) */

typedef struct CutsceneSceneData {
    const CutsceneStep *scripts[CUTSCENE_CHARACTERS];   /* by character; a scene with one script has only the first */
    FrameList lists[CUTSCENE_LISTS];    /* by the start argument's low seven bits; only the lists the scripts play */
    int16_t slide_speeds[2][CUTSCENE_SLIDE_ARGUMENTS];  /* X speed, Y speed (8.8), by start argument */
} CutsceneSceneData;

typedef struct CutsceneData {
    CutsceneSceneData scenes[CUTSCENE_SCENES];
    uint8_t drifters_5c[CUTSCENE_DRIFTERS];             /* scene $5C's drifting objects' slots */
} CutsceneData;

extern const CutsceneData cutscene_data;

#endif
