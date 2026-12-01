/*
 * menu_internal.h: what the files of menu/ share with each other and with nobody else.
 */
#ifndef RONDO_MENU_INTERNAL_H
#define RONDO_MENU_INTERNAL_H

#include <stdint.h>

#include "system/wait.h"

#define PAD_RUN 0x08                    /* the pad's RUN bit, in g.pad_pressed and g.pad_held */

/* A routine of the front end that is not converted yet: names itself once on stderr and does nothing. */
void menu_unconverted(const char *what);


#endif
