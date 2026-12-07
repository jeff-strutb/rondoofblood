/*
 * stage7.h: stage 7's object kinds, one function for each handler its table (the objects' overlay at sector 0BF9, the table at
 * $AB3A) names. The files stage7_*.c hold them; stage7.c is the dispatch. A kind is added here and as a case in stage7.c.
 */
#ifndef RONDO_OBJECT_STAGE7_H
#define RONDO_OBJECT_STAGE7_H

#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"

/* A slot number the reference reaches by adding to or taking from the object's own slot (its neighbours, or a partner named in
   its start argument), checked against the table: the reference never makes one outside the slots, and one here stops the game. */
static inline unsigned stage7_slot(unsigned slot)
{
    if (slot >= OBJECT_SLOTS) {
        fprintf(stderr, "rondo: stage 7 object code names slot %u, past the object table's %u slots\n", slot, (unsigned)OBJECT_SLOTS);
        exit(1);
    }
    return slot;
}

/* A state or substate past its jump table's last entry: the original reads the bytes after the table as an address, so the run stops
   with the routine, the value and the table's entry count. */
static inline void stage7_past_the_table(const char *routine, unsigned value, unsigned count)
{
    fprintf(stderr, "rondo: stage 7: %s: %u is past the table's %u entries\n", routine, value, count);
    exit(1);
}

/* A thrown object's own state (kinds $3D, $3E and $3F), which its thrower (the column, kind $3C) sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;                       /* the pick it was thrown as: picks its speeds and lists */
    uint8_t time;                       /* its frames of waiting, or of life */
    uint8_t owner;                      /* its thrower */
} Stage7Thrown;
OBJECT_OWN_FITS(Stage7Thrown);

void stage7_kind_21(unsigned slot);     /* the top that sinks under the player (stage7_platforms.c) */
void stage7_kind_26(unsigned slot);     /* the block shoved to the screen's edge (stage7_blocks.c) */
void stage7_kind_27(unsigned slot);     /* the sprite that carries the player down */
void stage7_kind_28(unsigned slot);     /* the pair that breaks together */
void stage7_kind_29(unsigned slot);     /* tiles drawn once */
void stage7_kind_2a(unsigned slot);     /* the guard that falls when beaten */
void stage7_kind_2b(unsigned slot);     /* the pair swung by a sine */
void stage7_kind_2c(unsigned slot);     /* the opening object that holds three guards (stage7_opener.c) */
void stage7_kind_2d(unsigned slot);     /* the opening object's guard (stage7_guards.c) */
void stage7_kind_2e(unsigned slot);     /* the orbiter around slot $4C */
void stage7_kind_33(unsigned slot);     /* the spawner of kind $34 */
void stage7_kind_34(unsigned slot);     /* the flier from a screen edge (stage7_crawlers.c) */
void stage7_kind_35(unsigned slot);     /* the thrower of crawlers */
void stage7_kind_36(unsigned slot);     /* the crawler */
void stage7_kind_37(unsigned slot);     /* a crawler's piece */
void stage7_kind_38(unsigned slot);     /* the thrower (stage7_thrower.c) */
void stage7_kind_39(unsigned slot);     /* what the thrower throws: a leaper */
void stage7_kind_3a(unsigned slot);     /* the thrower's pieces */
void stage7_kind_3b(unsigned slot);     /* the hopper (stage7_hopper.c) */
void stage7_kind_3c(unsigned slot);     /* the column of throwers (stage7_column.c) */
void stage7_kind_3d(unsigned slot);     /* the column's launched object (stage7_thrown.c) */
void stage7_kind_3e(unsigned slot);     /* the column's boxed object */
void stage7_kind_3f(unsigned slot);     /* the trail they leave */
void stage7_kind_40(unsigned slot);     /* the chain's head (stage7_chain.c) */
void stage7_kind_41(unsigned slot);     /* a link of the chain */
void stage7_kind_42(unsigned slot);     /* the chain's shot */
void stage7_kind_46(unsigned slot);     /* the knight (stage7_knight.c) */
void stage7_kind_47(unsigned slot);     /* the knight's weapon */
/* stage7_walls.c: the stage's walls, doors, gates and tiles */
void stage7_kind_20(unsigned slot);     /* a still picture */
void stage7_kind_23(unsigned slot);     /* tiles that turn with the scroll */
void stage7_kind_2f(unsigned slot);     /* the secret wall */
void stage7_kind_30(unsigned slot);     /* the gate */
void stage7_kind_31(unsigned slot);     /* the door that drops when its partner is ready */
void stage7_kind_32(unsigned slot);     /* the block that sinks when stood on */
void stage7_kind_43(unsigned slot);     /* a picture that plays its list */
void stage7_kind_44(unsigned slot);     /* the grabber that sinks the player into a pit */
void stage7_kind_45(unsigned slot);     /* the wall that waits for a hit */
void stage7_kind_48(unsigned slot);     /* an event kept */
void stage7_kind_49(unsigned slot);     /* an animated picture */
void stage7_kind_4c(unsigned slot);     /* the player turned by the scroll */
void stage7_kind_4d(unsigned slot);     /* fifty hearts */
void stage7_kind_4e(unsigned slot);     /* tiles swapped when hit */
void stage7_kind_4f(unsigned slot);     /* a still record */
void stage7_kind_50(unsigned slot);     /* the fade that ends the stage */
void stage7_kind_51(unsigned slot);     /* the partner flagged by the character's progress */
void stage7_kind_52(unsigned slot);     /* the breakable wall */

/* @routine 025A:10B StartDebrisBurst (the core's): the burst of debris at the object in `slot`. */

#endif
