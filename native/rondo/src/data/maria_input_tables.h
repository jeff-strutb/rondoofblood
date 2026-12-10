/*
 * maria_input_tables.h: the tables of Maria's overlay that her pad, item, animation and turn routines read, as typed readers.
 *
 * Maria's overlay tables are written at build time as typed arrays (data/maria_input_data.h, from
 * tools/tablegen/gen_maria_input.c) and read by maria_input_tables.c; an index past a table's domain is a fault (system/fault.h).
 */
#ifndef RONDO_MARIA_INPUT_TABLES_H
#define RONDO_MARIA_INPUT_TABLES_H

#include <stdint.h>

#include "data/maria_tables.h"

/* Each table by what it holds; an index past a table's domain is a fault (system/fault.h) naming the table (data/maria_input_data.h gives the
   domains). */
uint8_t maria_pad_sequence_direction(unsigned index);   /* her pad sequence's directions: two bytes (by facing) a step */
uint8_t maria_turn_state_ready(unsigned state);         /* RichterTurnStates at her address: whether a state lets her turn at the screen's middle (a flag) */
uint8_t maria_invincible_script(unsigned mark);         /* the potion's flashing scripts (6): a script number */
uint8_t maria_invincible_mark(unsigned mark);           /* the timer values the scripts start at (6) */
uint8_t maria_item_cost(unsigned item);                 /* hearts (a number) an item costs: for the crash and for the hearts check (9) */
uint8_t maria_item_crash_list(unsigned item);           /* the sound list an item's crash starts (9): a list number */
uint8_t maria_item_crash_script(unsigned item);         /* the script an item's crash starts (9): a script number */
uint8_t maria_item_second_cost(unsigned item);          /* the hearts a second item in flight needs (9) */
uint8_t maria_item_throw_cost(unsigned item);           /* the hearts an item's throw asks and costs (9): not its crash's */
uint8_t maria_item_use_list(unsigned item);             /* the sound list a throw's first use starts (9): a list number */
uint8_t maria_item_use_script(unsigned item);           /* the script a throw's first use starts (9): a script number */
int16_t maria_turn_walk_speed(unsigned facing);              /* her X speed on a turn on the ground, by facing */
int16_t maria_air_speed(unsigned facing);               /* her X speed on a turn in the air, by facing */
int16_t maria_object_speed_y(unsigned entry);           /* the Y speeds of the objects of her overlay (SetVelocityYFromTable) */
int16_t maria_object_speed_x(unsigned entry);           /* the X speeds of the objects of her overlay (SetVelocityXFromTable) */

#endif
