/*
 * cutscene_tables.h: the tables of the cutscene overlays (the scenes between stages and the ending's), as typed readers
 * (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * Each cutscene scene's first read holds its overlay: the script engine's tables, the scene's scripts and its objects'
 * lists and speeds. The overlays of the scene pairs ($0A and $0B, $0C and $0D, ...) are one: the pair's first scene's. The tables
 * are generated at build time (tools/tablegen/gen_cutscene.c into gen/cutscene_data.c, schema cutscene_data.h); the engine and
 * the scenes ask for what a table holds.
 */
#ifndef RONDO_CUTSCENE_TABLES_H
#define RONDO_CUTSCENE_TABLES_H

#include <stdbool.h>
#include <stdint.h>

#include "data/frame_list.h"

/* The scenes whose overlays are read here. */
#define CUTSCENE_02 0x02
#define CUTSCENE_0A 0x0A
#define CUTSCENE_0C 0x0C
#define CUTSCENE_0E 0x0E
#define CUTSCENE_5C 0x5C

/* One command of a script: the command number, the frame count it is due at (its two bytes after the number; the end command is
   one byte long, so its two are the bytes that follow it in the overlay), and what it holds by kind of command. A script ends with its end command
   (command 2), which the engine never steps past. The unions say which operands the engine reads of each command:
     place    commands 3, 4, 13 and 14 (and $58's 17): an object's number, its X and Y, and the bytes after the place (`after`:
              as many as the command's length gave, the rest 0);
     title    commands 9 and 10 (the title objects): the four operands;
     operand  every other command: its one operand (0 for a command with none). */
typedef struct CutscenePlace {
    uint8_t object;
    uint16_t x, y;
    uint8_t after[4];
    bool list_holds;                    /* commands 13 (and 17 of the scenes after a stage): the list number's bit 7, which makes the list's end leave the object where it is; after[0] is then the number alone */
} CutscenePlace;
typedef struct CutsceneTitle {
    uint8_t start_arg, string;
    uint16_t wait;                      /* the frames before the glide (the original's two bytes, low first) */
} CutsceneTitle;
typedef struct CutsceneStep {
    uint8_t command;
    uint16_t time;
    union {
        uint8_t operand;
        CutscenePlace place;
        CutsceneTitle title;
    };
} CutsceneStep;

/* The script the scene's begin starts: for a scene with one, `index` is ignored; for one with a script for each
   character, `index` is the character (0 or 1). */
const CutsceneStep *cutscene_script(unsigned scene, unsigned index);

/* The frame list number `list` of the scene's table (a word each, doubled in a byte as the original's index was, so a number
   from $80 names the list of the number less $80). Only the lists the scene's scripts play are there. */
FrameList cutscene_frame_list(unsigned scene, unsigned list);

/* The speed (8.8, whole) a slide object takes along `axis` (0 X, 1 Y) for start argument `argument` (0 to 4). */
int16_t cutscene_slide_speed(unsigned scene, unsigned axis, unsigned argument);

/* Scene $5C's drifting objects: the slot of drifter `index` (0 to 4). */
uint8_t cutscene_5c_drifter(unsigned index);

#endif
