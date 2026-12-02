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

/* ---- wanted from the other Maria areas (record names in snake_case; the prototypes agree with the ones the other Maria
   headers already declare, maria_kinds.h among them) ---- */
/* E2 (the twins of the object helpers): */
void maria_object_from_player(unsigned slot);                             /* MariaObjectFromPlayer */
void maria_object_at_player(unsigned slot, int8_t across, int8_t down);   /* MariaObjectAtPlayer */
void maria_set_velocity_x_from_table(unsigned slot, unsigned entry);      /* MariaSetVelocityXFromTable (E1) */
void maria_set_velocity_y_from_table(unsigned slot, unsigned entry);      /* MariaSetVelocityYFromTable (E1) */
void maria_object_facing_velocity(unsigned slot);                         /* MariaObjectFacingVelocity */
void maria_object_apply_velocity(unsigned slot);                          /* MariaObjectApplyVelocity: Y then X, no scroll */
void maria_object_move(unsigned slot);                                    /* MariaObjectMove: against the scroll, then by speed */
void maria_object_fall_capped(unsigned slot);                             /* MariaObjectFallCapped: pull work_h/work_i, held at $0700 */
void maria_object_against_scroll(unsigned slot);                          /* MariaObjectAgainstScroll */
void maria_object_animation_tick(unsigned slot);                          /* MariaObjectAnimationTick */
bool maria_object_animation_ended_after_tick(unsigned slot);              /* MariaObjectAnimationRunning: true when ended */
void maria_object_set_animation(unsigned slot, uint8_t animation);        /* MariaObjectSetAnimation */
void maria_object_next_state(unsigned slot);                              /* MariaObjectNextState */
/* D1 (maria_objects*.c): */
void maria_object_at_player_place(unsigned slot);                         /* MariaObjectAtPlayerPlace */
void maria_object_start_animation(unsigned slot, uint8_t animation);      /* MariaObjectStartAnimation */
void maria_object_stop_x(unsigned slot);                                  /* MariaObjectStopX */
void maria_object_stop_y(unsigned slot);                                  /* MariaObjectStopY */
void maria_object_stop(unsigned slot);                                    /* MariaObjectStop: both */
void maria_claim_kind3_slot(void);                                        /* MariaClaimKind3Slot */
void maria_object_velocity_from_work(unsigned slot);                      /* MariaObjectVelocityFromWork: work_d angle, speed work_f:work_e */
void maria_start_script_slot3(uint8_t script);                            /* MariaStartScriptSlot3 */
bool maria_object_far_off_screen(unsigned slot);                          /* MariaObjectFarOffScreen: true when far off */
void maria_object_frame24_next(unsigned slot);                            /* MariaObjectFrame24Next */
void maria_object_frame_by_player_frame(unsigned slot);                   /* MariaObjectFrameByPlayerFrame */
void maria_object_frame25(unsigned slot);                                 /* MariaObjectFrame25 */
uint8_t maria_object_probe_below_any(unsigned slot, int8_t down, uint8_t *depth);   /* MariaObjectProbeBelowAny; depth = zTemp02 */
uint8_t maria_object_probe_below(unsigned slot, int8_t down);             /* MariaObjectProbeBelow */
uint8_t maria_object_probe_at_bit1(unsigned slot, int8_t across, int8_t down);      /* MariaObjectProbeAtBit1 */

#endif
