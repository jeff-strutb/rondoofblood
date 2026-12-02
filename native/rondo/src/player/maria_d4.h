/*
 * maria_d4.h: Maria's crash objects and item objects, as the frame's run of her objects calls them.
 *
 * Files: maria_crashes.c (crash kind 0's object, kind 13, and the pieces it drops, kind 21; crash kind 1's object, kind 14) and
 * maria_items.c (item 3's object, kind 3; item 4's object, kind 4; item 6's object, kind 6, and its pieces, kind 20; item 7's
 * part, kind 7; item 8's objects, kind 8; the four pieces of kind 9). Each handler steps one object, the slot of g.objects it
 * is given, by that object's state. Slot 0 is Maria herself. None waits.
 */
#ifndef RONDO_MARIA_D4_H
#define RONDO_MARIA_D4_H

#include <stdbool.h>
#include <stdint.h>

#include "system/state.h"
#include "player/maria_e2.h"
#include "player/maria_objects.h"
#include "player/maria_twins.h"

/* ---- exported: the handlers (the run of her objects picks them by the kind byte) ---- */
/* @routine 01E3:3D3 MariaCrash0Object: one frame of a kind 13 object (crash kind 0's). */
void maria_crash0_object(unsigned slot);
/* @routine 01E3:5C0 MariaCrash0Piece: one frame of a kind 21 object (a piece crash kind 0's object drops). */
void maria_crash0_piece(unsigned slot);
/* @routine 01E3:273 MariaCrash1Object: one frame of a kind 14 object (crash kind 1's). */
void maria_crash1_object(unsigned slot);
/* @routine 01E2:73B MariaItem3: one frame of a kind 3 object (item 3's). */
void maria_item3(unsigned slot);
/* @routine 01E2:509 MariaItem4Object: one frame of a kind 4 object (item 4's). */
void maria_item4_object(unsigned slot);
/* @routine 01E3:00A MariaItem6: one frame of a kind 6 object (item 6's). */
void maria_item6(unsigned slot);
/* @routine 01E3:107 MariaItem6Piece: one frame of a kind 20 object (one of item 6's pieces). */
void maria_item6_piece(unsigned slot);
/* @routine 01E2:497 MariaItem7Part: one frame of a kind 7 object (item 7's part). */
void maria_item7_part(unsigned slot);
/* @routine 01E3:182 MariaItem8: one frame of a kind 8 object (item 8's). */
void maria_item8(unsigned slot);
/* @routine 01E2:52B MariaObjectKind9: one frame of a kind 9 object (one of four pieces). */
void maria_object_kind9(unsigned slot);

/* ---- exported: called by other Maria areas ---- */
/* @routine 01E2:5A1 MariaObjectFallStart7: the object starts falling ($0038 a frame) with animation 7. */
void maria_object_fall_start7(unsigned slot);
/* @routine 01E3:138 MariaItem6PieceHitbox: the hitbox of one of item 6's pieces, its animation 0 and its next state. */
void maria_item6_piece_hitbox(unsigned slot);

#endif
