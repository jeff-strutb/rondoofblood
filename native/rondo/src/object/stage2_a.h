/*
 * stage2_a.h: stage 2's kinds of the first slice (stage2_a.c, stage2_a_walker.c, stage2_a_boss.c), one function each.
 */
#ifndef RONDO_OBJECT_STAGE2_A_H
#define RONDO_OBJECT_STAGE2_A_H

#include <stdint.h>

#include "system/state.h"

/* ---- the kinds' own state, shared by the files of the slice ---- */
/* Kinds $21 and $45 wait on a 16-bit count of frames. */
typedef OBJECT_OWN_VIEW {
    uint16_t wait;
} Stage2Waiter;
OBJECT_OWN_FITS(Stage2Waiter);
static inline uint16_t stage2_a_wait(const Object *o) { return OBJECT_OWN(const Stage2Waiter, o)->wait; }
static inline void stage2_a_set_wait(Object *o, uint16_t frames) { OBJECT_OWN(Stage2Waiter, o)->wait = frames; }
/* Kind $33 keeps its number, 0 to 3, the table rows of its speeds and list are by (the walker and the big walker start four); the
   number is the kind's only own byte, and it is read only of objects that set it (start_four_pieces). */
typedef OBJECT_OWN_VIEW {
    uint8_t number;
} Stage2Piece;
OBJECT_OWN_FITS(Stage2Piece);
#define PIECE_NUMBER(o) (OBJECT_OWN(Stage2Piece, o)->number)

void stage2_kind_21(unsigned slot);     /* @routine 051B:286 the spawner */
void stage2_kind_22(unsigned slot);     /* @routine 051B:2E7 the walker */
void stage2_kind_30(unsigned slot);     /* @routine 051A:7C5 */
void stage2_kind_31(unsigned slot);     /* @routine 051B:02F */
void stage2_kind_32(unsigned slot);     /* @routine 051B:730 the block that follows */
void stage2_kind_24(unsigned slot);     /* @routine 051C:071 the thing that sways and drops */
void stage2_kind_25(unsigned slot);     /* @routine 051C:329 */
void stage2_kind_43(unsigned slot);     /* @routine 051C:3F1 */
void stage2_kind_45(unsigned slot);     /* @routine 051C:495 */
void stage2_kind_46(unsigned slot);     /* @routine 051C:4D9 */
void stage2_kind_48(unsigned slot);     /* @routine 051B:225 */
void stage2_kind_4e(unsigned slot);     /* @routine 051C:59E the big walker */
/* @routine 051B:6ED StartFourPiecesWithCount: four kind $33 objects at the place, numbered 0 to 3 (the walker and the big walker break into them) */
void stage2_start_four_pieces(unsigned slot);
void stage2_kind_33(unsigned slot);     /* @routine 051B:0FE */
void stage2_kind_3d(unsigned slot);     /* @routine 051B:195 */

#endif
