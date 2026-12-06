/*
 * maria_hurt_tables.h: the tables of Maria's hit (state 9) that are choices or speeds: which reaction a hit starts by the
 * state she was hit in, which handler a step of the hurt state runs, what kind of throw the state allows, and the X speeds of
 * the knock and of the throws. They are written at build time as typed arrays (data/maria_hurt_data.h, from
 * tools/tablegen/gen_maria_hurt.c) and read in maria_hurt_tables.c.
 */
#ifndef RONDO_MARIA_HURT_TABLES_H
#define RONDO_MARIA_HURT_TABLES_H

#include <stdint.h>

/* The way a hit reacts, chosen by the state she was hit in (MariaHurtByState, eighteen words, one per state $00 to $11). */
typedef enum MariaHurtReaction {
    MARIA_HURT_FROM_STAND,              /* standing or walking */
    MARIA_HURT_FROM_CROUCH,             /* crouched, or landed hard */
    MARIA_HURT_IN_AIR,                  /* in the air, falling, on the ledge ahead, or already hurt */
    MARIA_HURT_WHILE_CLIMBING,          /* on the ledge behind (states 7 and 8) */
    MARIA_HURT_KNOCK_UP,                /* the hit's own state's later cases ($0D, $0F): knocked up at once */
    MARIA_HURT_FROM_ITEM4,              /* item 4's state ($10) */
    MARIA_HURT_FROM_SEQUENCE,           /* the pad sequence's state ($11) */
    MARIA_HURT_UNKNOWN                  /* a word that is none of these (the record's table has none) */
} MariaHurtReaction;

/* What a step of the hurt state does (MariaHurtSteps, twelve words). */
typedef enum MariaHurtStepKind {
    MARIA_STEP_START, MARIA_STEP_SLIDE_START, MARIA_STEP_KNOCKED, MARIA_STEP_RESUME, MARIA_STEP_DOWN, MARIA_STEP_THROWN,
    MARIA_STEP_THROWN_LANDED, MARIA_STEP_SLIDE, MARIA_STEP_UNKNOWN
} MariaHurtStepKind;

/* What a throw does by the state she was hit in (MariaHurtThrowKinds): 0 on the ground, 1 in the air, 2 in item 4's state. The
   table has seventeen bytes; state $11 reads the byte after it (the first of MariaThrowSpeedsX, $80), which is none of the three
   and is taken as the air, as the original takes it. */
enum { MARIA_THROW_GROUND = 0, MARIA_THROW_AIR = 1, MARIA_THROW_ITEM4 = 2 };

MariaHurtReaction maria_hurt_reaction(unsigned state);
MariaHurtStepKind maria_hurt_step_kind(unsigned step);
uint8_t maria_hurt_throw_kind(unsigned state);

/* The X speeds (8.8, two's complement) by the side the hit throws her to: 0 left, 1 right. */
uint16_t maria_knock_speed(unsigned side);              /* MariaKnockSpeeds: $FF00, $0100 */
uint16_t maria_throw_speed_x(unsigned side);            /* MariaThrowSpeedsX: $FD80, $0280 */
uint16_t maria_thrown_land_speed_x(unsigned side);      /* MariaThrownLandSpeedsX: $FE00, $0200 */

#endif
