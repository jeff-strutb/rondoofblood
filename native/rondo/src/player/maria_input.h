/*
 * maria_input.h: Maria's pad, animation, turn window and item routines (maria_input.c), the twins of Richter's player_input.c and
 * player_items.c and the code of hers that he has no copy of. The owner of each is area E1; the other Maria areas call these.
 *
 * Her animation is the same engine as his on the same object columns (player_internal.h's ANIMATION macros) with her own lists.
 */
#ifndef RONDO_MARIA_INPUT_H
#define RONDO_MARIA_INPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "player/maria.h"

/* ---- the pad ---- */
/* @routine 01E0:124 MariaReadPad: what is held, and what is newly pressed (no steadying of bit 0, no history). */
void maria_read_pad(void);
/* @routine 01E0:173 MariaClearPadOverrides: the four bytes that force the pad cleared. */
void maria_clear_pad_overrides(void);
/* @routine 01E0:134 MariaPadSequence: follows her three-direction pad sequence; sets its done flag on the third. */
void maria_pad_sequence(void);
/* Her pad sequence's three bytes ($3BE5 to $3BE7: step, timer, done) cleared: part of what her clearing of the work does. */
void maria_pad_sequence_clear(void);

/* ---- the animation (slot 0) ---- */
/* @routine 01E0:1A2 MariaSetAnimation: starts an animation from its first step. */
void maria_animation_set(uint8_t animation);
/* maria_animation_tick (@routine 01E0:190 MariaAnimationTick, the table entry $A01B) and maria_set_animation (the entry $A018,
   which is maria_animation_set) are declared once, in maria.h. */
/* @routine 01E0:187 MariaAnimationRunning: steps the animation; true when it has ended. */
bool maria_animation_ended_after_tick(void);
/* @routine 01E0:180 MariaAnimationWait: steps the animation. True when it has ended; false while it runs, and then the routine
   that called it returns at once (the original dropped its caller's return address): `if (!maria_animation_wait()) return;`. */
bool maria_animation_wait(void);

/* ---- the turn window and the item ---- */
/* @routine 01E0:22B MariaCheckTurnWindow: g.door_ready for the state in play (first step only, facing away from the middle). */
void maria_check_turn_window(void);
/* @routine 01E0:306 MariaNoteItemPress: notes that the item button was pressed. */
void maria_note_item_press(void);
/* @routine 01E0:312 MariaCheckItemHearts: g.item_ready is $0F when she has the hearts the item in hand costs. */
void maria_check_item_hearts(void);
/* @routine 01E0:4F9 MariaTryItemCrash: the item crash (her item slots are 3 to 14). True when it started. */
bool maria_try_item_crash(void);
/* @routine 01E0:442 MariaUseItem: her attack button. True when she attacks (g.attack_kind says with what). */
bool maria_use_item(void);
/* MariaUseItem from the throw's test on ($BC5E; MariaItemOrAttack branches here with up pressed and button II held): the item's
   throw or the plain attack. Always true: she attacks. */
bool maria_use_item_from_throw(void);

#endif
