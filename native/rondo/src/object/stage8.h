/*
 * stage8.h: stage 8's object kinds, one function for each handler its table (the objects' overlay at sector 0D59, the table at
 * $AB77) names. The files stage8_*.c hold them; stage8.c is the dispatch. A kind is added here and as a case in stage8.c.
 */
#ifndef RONDO_OBJECT_STAGE8_H
#define RONDO_OBJECT_STAGE8_H

#include <stdio.h>
#include <stdlib.h>

#include "object/object.h"
#include "object/object_own.h"

/* A value outside what a routine's table or switch covers: the run stops with a message naming the routine, the value and the limit
   (every state, kind and slot a routine takes is below its limit; a value past it is a bug, not a case to skip). */
static inline _Noreturn void stage8_stop(const char *routine, const char *what, unsigned value, unsigned limit)
{
    fprintf(stderr, "rondo: %s: %s %u is not below %u\n", routine, what, value, limit);
    exit(1);
}

/* The rider's own state (kind $2E): the object it rides, which its starter sets. */
typedef OBJECT_OWN_VIEW {
    uint8_t owner;
} Stage8Rider;
OBJECT_OWN_FITS(Stage8Rider);

/* The cart's own state (kind $45; the lift room and the lifts set the slot it rides). */
typedef OBJECT_OWN_VIEW {
    uint8_t shake;                      /* frames it shakes after a hard landing */
    uint8_t owner;                      /* the slot it rides */
} Stage8Cart;
OBJECT_OWN_FITS(Stage8Cart);

/* The own state kinds $53, $54 and $55 share: the pick of their list and speeds (their starter sets it), the frames they count, and
   the slot whose Y they keep to (their starter sets it). */
typedef OBJECT_OWN_VIEW {
    uint8_t pick;
    uint8_t frames;
    uint8_t owner;
} Stage8Follower;
OBJECT_OWN_FITS(Stage8Follower);

/* stage8_blocks.c */
void stage8_kind_2d(unsigned slot);
void stage8_kind_2e(unsigned slot);
void stage8_kind_2f(unsigned slot);
void stage8_kind_30(unsigned slot);
void stage8_kind_31(unsigned slot);
void stage8_kind_32(unsigned slot);
void stage8_kind_35(unsigned slot);
/* Whether the event block (kind $35) has let go: its event was marked (the planks under it, kinds $33 and $3D, read this). */
bool stage8_event_block_let_go(const Object *block);
/* stage8_thrower.c */
void stage8_kind_36(unsigned slot);
void stage8_kind_37(unsigned slot);
void stage8_kind_38(unsigned slot);
/* stage8_bones.c */
void stage8_kind_3e(unsigned slot);
/* stage8_swing.c */
void stage8_kind_2b(unsigned slot);
/* stage8_still.c */
void stage8_kind_20(unsigned slot);
void stage8_kind_3c(unsigned slot);
void stage8_kind_3d(unsigned slot);
void stage8_kind_33(unsigned slot);
void stage8_kind_48(unsigned slot);
/* stage8_leaper.c */
void stage8_kind_21(unsigned slot);
/* stage8_chain.c */
void stage8_kind_22(unsigned slot);
void stage8_kind_23(unsigned slot);
void stage8_kind_24(unsigned slot);
/* stage8_nest.c */
void stage8_kind_25(unsigned slot);
void stage8_kind_26(unsigned slot);
void stage8_kind_27(unsigned slot);
/* stage8_lobber.c */
void stage8_kind_40(unsigned slot);
/* stage8_section.c */
void stage8_kind_56(unsigned slot);
void stage8_kind_57(unsigned slot);
void stage8_kind_58(unsigned slot);
/* stage8_bank0c.c: kinds $59 to $5C */
void stage8_kind_59_to_5c(unsigned slot);
/* stage8_bank19.c */
void stage8_kind_43(unsigned slot);
void stage8_kind_44(unsigned slot);
void stage8_kind_5f(unsigned slot);
/* stage8_lift.c */
void stage8_kind_3f(unsigned slot);
void stage8_kind_47(unsigned slot);
void stage8_kind_49(unsigned slot);
void stage8_kind_5d(unsigned slot);
/* stage8_cart.c */
void stage8_kind_45(unsigned slot);
/* stage8_pillar.c */
void stage8_kind_52(unsigned slot);
/* stage8_roamer.c */
void stage8_kind_4f(unsigned slot);
void stage8_kind_50(unsigned slot);
/* stage8_burners.c */
void stage8_kind_53(unsigned slot);
void stage8_kind_54(unsigned slot);
/* @routine 0D5F:5DA KeepYOfWorkFSlot0D5F: a follower kept to its owner's Y, cleared once the owner is in state 4. */
void stage8_keep_owner_y(unsigned slot);
/* stage8_spawners.c */
void stage8_kind_46(unsigned slot);
void stage8_kind_51(unsigned slot);
void stage8_kind_55(unsigned slot);
void stage8_kind_5e(unsigned slot);

#endif
