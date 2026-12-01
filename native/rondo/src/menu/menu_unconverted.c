/*
 * menu_unconverted.c: the stand-in message for front-end routines not converted yet (PLAN, "How the conversion is
 * shared": a stand-in prints its name once to stderr, in its owner's file).
 */
#include <stdio.h>
#include <string.h>

#include "menu/menu_internal.h"

void menu_unconverted(const char *what)
{
    static const char *seen[16];
    static unsigned count;
    unsigned i;

    for (i = 0; i < count; i++)
        if (strcmp(seen[i], what) == 0)
            return;
    if (count < sizeof seen / sizeof seen[0])
        seen[count++] = what;
    fprintf(stderr, "menu: %s is not converted yet\n", what);
}
