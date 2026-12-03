/*
 * stage1_boss.h: the names stage 1's objects of the overlay at sectors 025A to 025D give the bytes of the objects they share:
 * the boss (kind $27, and its slot $19 the others follow), the stage's sequence object (kind $20, slot $10), the pieces the boss
 * throws and the player's forced pad. The bytes are the kinds' own (state.h `Object`); the record's OBJ_* aliases name some.
 */
#ifndef RONDO_STAGE1_BOSS_H
#define RONDO_STAGE1_BOSS_H

#include <stdint.h>

#include "object/object_own.h"
#include "player/player.h"
#include "system/state.h"

/* The boss's own state. */
typedef OBJECT_OWN_VIEW {
    union {
        uint16_t timer;                 /* its 16-bit timer */
        struct {
            uint8_t count;              /* frames left of the phase: the timer's low byte, counted alone */
            uint8_t timer_high;         /* the timer's high byte, set alone where its count is not known */
        };
    };
    uint8_t clock;                      /* counted up every frame; its low five bits time the random script */
    uint8_t angle;                      /* the angle of its circle */
    uint8_t swing_angle;                /* the angle its swing in Y takes the cosine of */
    uint8_t mode;                       /* which of its shapes it is in; the object that follows it picks its frame by it */
    uint8_t phase_count;                /* frames left of its spin phase (the fireball's hit sets it from a table) */
    uint8_t scripts_on;                 /* not zero: it starts scripts at random */
    uint8_t pushes;                     /* not zero: it pushes the player */
    uint8_t spawn_held;                 /* not zero: it drops no new pickup (OBJ_SPAWN_HELD) */
    uint8_t piece_count;                /* frames left of the pieces it sheds when hit */
    uint16_t radius;                    /* the radius of its spiral out, 8.8 */
} Stage1Boss;
OBJECT_OWN_FITS(Stage1Boss);
#define BOSS_TIMER_HIGH(o) (OBJECT_OWN(Stage1Boss, o)->timer_high)
#define BOSS_COUNT(o) (OBJECT_OWN(Stage1Boss, o)->count)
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

/* The fireball (kind $29): frames left of its flight toward the player, and then of its wait; the order the boss gives it (1 new,
   2 again: it flies away). */
typedef OBJECT_OWN_VIEW {
    uint8_t unused;
    uint8_t count;
    uint8_t order;
} Stage1Fireball;
OBJECT_OWN_FITS(Stage1Fireball);
#define FIREBALL_ORDER(o) (OBJECT_OWN(Stage1Fireball, o)->order)
/* A piece the boss throws (kinds $2A, $2F): its number, which picks its speed or its flash. */
typedef OBJECT_OWN_VIEW { uint8_t number; } Stage1BossPiece;
OBJECT_OWN_FITS(Stage1BossPiece);
#define PIECE_NUMBER(o) (OBJECT_OWN(Stage1BossPiece, o)->number)
/* The sequence object (kind $20): the frames of the phase, the fall of the scroll it just made (the objects that sink read it),
   its step in the scroll's table, and whether the boss's arrival has begun. */
typedef OBJECT_OWN_VIEW {
    uint8_t timer;
    uint8_t fall;
    uint8_t step;
    uint8_t unused[OWN_3670 - OWN_35C0];
    uint8_t arrived;
} Stage1Sequence;
OBJECT_OWN_FITS(Stage1Sequence);
#define SEQUENCE_TIMER(o) (OBJECT_OWN(Stage1Sequence, o)->timer)
#define SEQUENCE_FALL(o) (OBJECT_OWN(Stage1Sequence, o)->fall)
#define SEQUENCE_STEP(o) (OBJECT_OWN(Stage1Sequence, o)->step)
#define SEQUENCE_ARRIVED(o) (OBJECT_OWN(Stage1Sequence, o)->arrived)
/* The player's slot while the scene runs it: the frames of the forced pad and the pad (player.h's PlayerOwn). */
#define PLAYER_PAD_FRAMES(o) (OBJECT_OWN(PlayerOwn, o)->pad_force_frames)
#define PLAYER_PAD(o) (OBJECT_OWN(PlayerOwn, o)->pad_forced)

#endif
