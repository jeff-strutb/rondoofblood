/*
 * stage5_d.h: zStage 5's kinds $39, $3B, $3C and $41 (the objects' overlay at sector 0939, its table at $AB3A) and the routines of
 * the record's stage05_objects_d.c (sector 093F, runs D083 to D81B) that the stage's kind $38 (the one that carries the riders)
 * names in its state tables. The integrator adds the kinds to object/stage5.h and the dispatch in object/stage5.c.
 */
#ifndef RONDO_OBJECT_STAGE5_D_H
#define RONDO_OBJECT_STAGE5_D_H

#include "object/object.h"

void stage5_kind_39(unsigned slot);     /* @routine 093F:526 ByState093FD526 (the piece that hops and falls) */
void stage5_kind_3b(unsigned slot);     /* @routine 093F:4C3 ThrownDagger093F */
void stage5_kind_3c(unsigned slot);     /* @routine 093F:745 ByState093FD745 (the walker that waits and then summons) */
void stage5_kind_41(unsigned slot);     /* @routine 093F:5B9 ShieldOnHolder093F */

/* The states of kind $38 (stage05_objects_c.c; its table at $CFBD names these in state order 0 to 5). */
void stage5_set_up_riders_around(unsigned slot);        /* @routine 093F:083 SetUpRidersAround093F (state 0) */
void stage5_next_on_first_screen(unsigned slot);        /* @routine 093F:0AA NextOnFirstScreen093F (state 1) */
void stage5_walk_left_until_map_x(unsigned slot);       /* @routine 093F:0B3 WalkLeftUntilMap720_093F (state 2) */
void stage5_walk_right_until_map_x(unsigned slot);      /* @routine 093F:156 WalkRightUntilMap8A0_093F (state 3) */
void stage5_by_substate_attack(unsigned slot);          /* @routine 093F:184 BySubstate093FD184 (state 4) */
void stage5_by_substate_rain(unsigned slot);            /* @routine 093F:344 BySubstate093FD344 (state 5) */

#endif
