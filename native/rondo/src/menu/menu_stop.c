/*
 * menu_stop.c: the loud stop of the front end: a value outside what a table, a dispatch or a list holds ends the run with a
 * message naming the routine, the value and the limit (the form src/object/object.c's object_play_list uses).
 */
#include <stdio.h>
#include <stdlib.h>

#include "menu/menu_internal.h"

void menu_stop(const char *routine, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: value %u is outside its table of %u\n", routine, value, limit);
    exit(1);
}
