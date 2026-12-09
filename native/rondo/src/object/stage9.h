/*
 * stage9.h: stage 9's object kinds, one function for each handler its table (the objects' overlay at sector 0EB9, the table at
 * $AB77) names that the stage owns. stage9.c is the dispatch; a kind is added here and as a case there.
 */
#ifndef RONDO_OBJECT_STAGE9_H
#define RONDO_OBJECT_STAGE9_H

#include <stdbool.h>

#include "object/object.h"

/* The bell (kind $22) rolls along the planks in slot $11; kinds $2E and $35 set its state and the barrels read its path. */
#define STAGE9_BELL_SLOT 0x11u
#define STAGE9_BELL_PATH_END 0x13u      /* its path index at the path's end */
#include "object/stage9_h_own.h"   /* its own state's views: Stage9Bell, Stage9HangingBell, Stage9Count, Stage9Toss, Stage9Spark3E, Stage9Side */

static inline Stage9Bell *stage9_bell(void) { return OBJECT_OWN(Stage9Bell, &g.objects[STAGE9_BELL_SLOT]); }

/* Slot $13: the bell throws a kind $2F into it, or hangs a bell from its rope there (kind $AA, which runs kind $2A's handler). */
#define STAGE9_BARREL_SLOT 0x13u

#define STAGE9_HANGING_START 0x80       /* its place on the rope as the rolling bell starts it */

/* stage9_rafts.c: what the bell shares with the rafts */
/* @routine 0EBC:0DE PushOnWhenHit0EBC: whether the player stands on it (its block $20 by $16), his push set or cleared to say so. */
bool stage9_push_on_when_hit(unsigned slot);
/* @routine 0EBC:12C NudgeByWave0EBC: every eighth wave tick, along Y by the next of sixteen steps, `wave` its step. */
void stage9_nudge_by_wave(unsigned slot, uint8_t *wave);
/* @routine 0EBB:3E4 FallUpToSpeed7_0EBB: $48 a frame on its Y speed until it reaches 7. */
void stage9_fall_up_to_speed_7(unsigned slot);
/* @routine 0EBB:4B9 CarryPlayerY0EBB: ridden, the player's Y fraction and Y low move by its Y speed. */
void stage9_carry_player_y(unsigned slot, bool ridden);

/* stage9_walkers.c */
void stage9_kind_2b(unsigned slot);
void stage9_kind_2c(unsigned slot);
void stage9_kind_2d(unsigned slot);

/* stage9_flyers.c */
void stage9_kind_3d(unsigned slot);
void stage9_kind_3e(unsigned slot);

/* stage9_message.c */
void stage9_kind_4a(unsigned slot);

/* stage9_water.c */
void stage9_kind_31(unsigned slot);
void stage9_kind_33(unsigned slot);

/* stage9_switch.c */
void stage9_kind_48(unsigned slot);

/* stage9_riser.c */
void stage9_kind_3f(unsigned slot);

/* stage9_hover.c */
void stage9_kind_40(unsigned slot);
void stage9_fall_list_then_clear(unsigned slot);  /* @routine 0EC0:1DC FallListThenClear0EC0 (kinds $3F and $40) */
void stage9_sound_then_debris(unsigned slot);     /* @routine 0EBF:7B5 Sound23ThenDebris0EBF */

/* stage9_diver.c */
void stage9_kind_38(unsigned slot);
void stage9_kind_44(unsigned slot);

/* stage9_bell.c */
void stage9_kind_22(unsigned slot);
void stage9_kind_2a(unsigned slot);

/* stage9_kinds.c */
/* @routine 0EBD:577 FallAndDropEmbers0EBD (kinds $2C and $2F, `frames` their frame count) */
void stage9_fall_and_drop_embers(unsigned slot, uint8_t frames);
void stage9_kind_21(unsigned slot);
void stage9_kind_24(unsigned slot);
void stage9_kind_27(unsigned slot);
void stage9_kind_28(unsigned slot);
void stage9_kind_29(unsigned slot);
void stage9_kind_2e(unsigned slot);
void stage9_kind_2f(unsigned slot);
void stage9_kind_30(unsigned slot);
void stage9_kind_32(unsigned slot);
void stage9_kind_34(unsigned slot);
void stage9_kind_36(unsigned slot);
void stage9_kind_39(unsigned slot);
void stage9_kind_3a(unsigned slot);
void stage9_kind_3b(unsigned slot);
void stage9_kind_41(unsigned slot);
void stage9_kind_42(unsigned slot);
void stage9_kind_45(unsigned slot);
void stage9_kind_46(unsigned slot);
void stage9_kind_49(unsigned slot);
void stage9_kind_4e(unsigned slot);
void stage9_kind_4b(unsigned slot);
void stage9_kind_4f(unsigned slot);
void stage9_kind_50(unsigned slot);

/* stage9_rafts.c */
void stage9_kind_23(unsigned slot);
void stage9_kind_43(unsigned slot);

/* stage9_kinds.c (more) */
void stage9_kind_47(unsigned slot);

/* stage9_chain.c */
void stage9_kind_35(unsigned slot);
void stage9_kind_37(unsigned slot);

#endif
