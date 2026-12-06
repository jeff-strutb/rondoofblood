/*
 * stage5_b1_tables.h: the tables of zStage 5's objects of the first part of stage05_objects_b (the record's
 * src/rondo/object/stage05_objects_b.c, the routines of sector 093C, runs B82F-BFC0), held in data/stage5_data.h. A reader says which routine
 * reads it.
 */
#ifndef RONDO_STAGE5_B1_TABLES_H
#define RONDO_STAGE5_B1_TABLES_H

#include <stdint.h>

#define STAGE5_SCATTER_PIECES 6u        /* the rows of the scatter table */

uint8_t stage5_toss_kind(uint8_t count);                /* $BB35 (TossObjectByCount093C): the kind each count throws */
/* $BE93 (ScatterSix093C): four bytes a piece: its wait, its pick, its X speed (high) and its Y speed (high); k is 0 to 3. */
uint8_t stage5_scatter_byte(uint8_t piece, unsigned k);       /* its wait (0) and pick (1) */
int16_t stage5_scatter_vx(uint8_t piece);                       /* its whole X and Y speeds */
int16_t stage5_scatter_vy(uint8_t piece);

#endif
