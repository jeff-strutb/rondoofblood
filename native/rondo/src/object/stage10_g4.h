/*
 * stage10_g4.h: stage 10's object kinds $41 to $4A that stage10_g4.c owns (the objects' overlay at sector 1019, the table at $AB77): the
 * lead and its fifteen pieces ($41, $42), the row it drops ($43), the spawner and the faller ($44, $45), the spill ($48), the hopper
 * ($49) and the arena's limits ($4A). The dispatch in stage10.c names each as a case.
 */
#ifndef RONDO_OBJECT_STAGE10_G4_H
#define RONDO_OBJECT_STAGE10_G4_H

#include "object/object.h"

void stage10_kind_41(unsigned slot);    /* @routine 101D:7DA LeadTrail101D (kind $C1 is the same code) */
void stage10_kind_42(unsigned slot);    /* @routine 101E:385 ByStateWhileSlot10IsC1_101E (kind $C2 is the same code) */
void stage10_kind_43(unsigned slot);    /* @routine 101E:579 StartBySlotFrom11_101E (kind $C3 is the same code) */
void stage10_kind_44(unsigned slot);    /* @routine 101E:618 SpawnerPastStart101E */
void stage10_kind_45(unsigned slot);    /* @routine 101E:671 CheckedJump101E671 */
void stage10_kind_48(unsigned slot);    /* @routine 101F:675 JumpByStateTable101F675 */
void stage10_kind_49(unsigned slot);    /* @routine 101C:64B CheckedJump101C64B */
void stage10_kind_4a(unsigned slot);    /* @routine 101C:620 ArenaLimits101C */

/* The leader's trail cleared as the overlay's load leaves it (object/loop.c, on binding stage 10). */
void stage10_trail_clear(void);

#endif
