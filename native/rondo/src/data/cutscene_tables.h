/*
 * cutscene_tables.h: the tables of the cutscene overlays (the scenes between stages and the ending's), as typed readers
 * (docs/rondo/native/PLAN.md section 3, "Disc loads").
 *
 * Each cutscene scene's first read holds its overlay: the script engine's tables, the scene's scripts and its objects'
 * lists and speeds. The overlays of the scene pairs ($0A and $0B, $0C and $0D, ...) are one: the pair's first scene's. Where
 * each table lies is written only in cutscene_tables.c; the engine and the scenes ask for what a table holds.
 */
#ifndef RONDO_CUTSCENE_TABLES_H
#define RONDO_CUTSCENE_TABLES_H

#include <stdint.h>

/* The scenes whose overlays are read here. */
#define CUTSCENE_02 0x02
#define CUTSCENE_0A 0x0A
#define CUTSCENE_0C 0x0C
#define CUTSCENE_0E 0x0E
#define CUTSCENE_5C 0x5C

/* The script engine's length of a command (the table every overlay holds, at its own place), in bytes. */
unsigned cutscene_command_length(unsigned scene, unsigned command);

/* The script the scene's begin starts: for a scene with one, `index` is ignored; for one with a script for each
   character, `index` is the character. */
const uint8_t *cutscene_script(unsigned scene, unsigned index);

/* The frame list number `list` of the scene's table (a word each, doubled in a byte as the original's index was). */
const uint8_t *cutscene_frame_list(unsigned scene, unsigned list);

/* The speed a slide object takes for start argument `argument`: byte `part` of its four tables (0 X low, 1 X high, 2 Y low,
   3 Y high). */
uint8_t cutscene_slide_speed(unsigned scene, unsigned part, unsigned argument);

/* Scene $5C's drifting objects: the slot of drifter `index` (0 to 4). */
uint8_t cutscene_5c_drifter(unsigned index);

#endif
