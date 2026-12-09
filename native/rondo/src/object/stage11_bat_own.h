/*
 * stage11_bat_own.h: the own-state views of object/stage11_bat.c (object/object_own.h), here so that
 * object/object_own_views.h can make every view a member of Object's union.
 */
#ifndef RONDO_OBJECT_STAGE11_BAT_OWN_H
#define RONDO_OBJECT_STAGE11_BAT_OWN_H

#include <stdbool.h>
#include <stdint.h>

#include "object/object_own.h"

/* The bat's own state, at the original's places (work_d to work_k). */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames it waits or flies */
    uint8_t beats;                      /* place 1 (work_e): the speeds it has taken (counted up; nothing reads it) */
    uint8_t unused_2_3[2];
    uint8_t ticks;                      /* place 4 (work_h): frames it has run, counted up always; its low bits time the wing sound */
    uint8_t speed_row;                  /* place 5 (work_i): the row of the table its speeds come from */
    uint8_t rise_to;                    /* place 6 (work_j): the low byte of Y where it stops rising */
    uint8_t facing_kept;                /* place 7 (work_k): its facing when it turned away */
} Stage11Bat;
OBJECT_OWN_FITS(Stage11Bat);

/* The piece it throws (kind $24): the bat's pieces start with the first two bytes of a row of the table. */
typedef OBJECT_OWN_VIEW {
    uint8_t wait;                       /* place 0 (work_d): frames before it moves on its circle */
    uint8_t life;                       /* place 1 (work_e): frames before it becomes debris */
    uint8_t angle;                      /* place 2 (work_f): its angle on the circle */
} Stage11BatPiece;
OBJECT_OWN_FITS(Stage11BatPiece);

#endif
