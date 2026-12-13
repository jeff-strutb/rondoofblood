/*
 * stage1_boss.h: the names stage 1's objects of the overlay at sectors 025A to 025D give the bytes of the objects they share:
 * the boss (kind $27, and its slot $19 the others follow), the stage's sequence object (kind $20, slot $10), the pieces the boss
 * throws and the player's forced pad. The bytes are the kinds' own (state.h `Object`); the record's OBJ_* aliases name some.
 */
#ifndef RONDO_STAGE1_BOSS_H
#define RONDO_STAGE1_BOSS_H

#include <stdint.h>

#include "player/player.h"
#include "system/state.h"

#include "object/stage1_boss_h_own.h"   /* its own state's views: Stage1Boss, Stage1Fireball, Stage1BossPiece, Stage1Sequence */

/* The boss's place in the table, where its room's stream starts it; its parts follow it from there. */
#define STAGE1_BOSS_SLOT 0x19u
static inline Object *stage1_boss(void) { return &g.objects[STAGE1_BOSS_SLOT]; }

#define BOSS_COUNT(o) (OBJECT_OWN(Stage1Boss, o)->timer)
#define BOSS_CLOCK(o) (OBJECT_OWN(Stage1Boss, o)->clock)
#define BOSS_ANGLE(o) (OBJECT_OWN(Stage1Boss, o)->angle)
#define BOSS_SWING_ANGLE(o) (OBJECT_OWN(Stage1Boss, o)->swing_angle)
#define BOSS_MODE(o) (OBJECT_OWN(Stage1Boss, o)->mode)
#define BOSS_PHASE_COUNT(o) (OBJECT_OWN(Stage1Boss, o)->phase_count)
#define BOSS_SCRIPTS_ON(o) (OBJECT_OWN(Stage1Boss, o)->scripts_on)
#define BOSS_PUSHES(o) (OBJECT_OWN(Stage1Boss, o)->pushes)
#define BOSS_SPAWN_HELD(o) (OBJECT_OWN(Stage1Boss, o)->spawn_held)
#define BOSS_PIECE_COUNT(o) (OBJECT_OWN(Stage1Boss, o)->piece_count)
static inline uint16_t boss_timer(Object *o) { return OBJECT_OWN(Stage1Boss, o)->timer; }
static inline void boss_set_timer(Object *o, uint16_t timer) { OBJECT_OWN(Stage1Boss, o)->timer = timer; }
static inline uint16_t boss_radius(Object *o) { return OBJECT_OWN(Stage1Boss, o)->radius; }
static inline void boss_set_radius(Object *o, uint16_t radius) { OBJECT_OWN(Stage1Boss, o)->radius = radius; }

#define FIREBALL_ORDER(o) (OBJECT_OWN(Stage1Fireball, o)->order)

#define PIECE_NUMBER(o) (OBJECT_OWN(Stage1BossPiece, o)->number)

#define SEQUENCE_TIMER(o) (OBJECT_OWN(Stage1Sequence, o)->timer)
#define SEQUENCE_FALL(o) (OBJECT_OWN(Stage1Sequence, o)->fall)
#define SEQUENCE_STEP(o) (OBJECT_OWN(Stage1Sequence, o)->step)
#define SEQUENCE_ARRIVED(o) (OBJECT_OWN(Stage1Sequence, o)->arrived)
/* The player's slot while the scene runs it: the frames of the forced pad and the pad (player.h's PlayerOwn). */
#define PLAYER_PAD_FRAMES(o) (OBJECT_OWN(PlayerOwn, o)->pad_force_frames)
#define PLAYER_PAD(o) (OBJECT_OWN(PlayerOwn, o)->pad_forced)

#endif
