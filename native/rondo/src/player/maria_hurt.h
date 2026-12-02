/*
 * maria_hurt.h: Maria's reaction to a hit (state 9) and her death (the leap, the death's frame and its objects).
 *
 * Files: maria_hurt.c (the hurt state), maria_death.c (the death's leap and frame), maria_death_objects.c (the death's objects
 * frame). Richter's twins are in player_hurt.c and player_death.c; hers have her own tables and numbers.
 */
#ifndef RONDO_MARIA_HURT_H
#define RONDO_MARIA_HURT_H

#include <stdbool.h>
#include <stdint.h>

#include "player/maria.h"
#include "player/maria_air.h"
#include "player/maria_e2.h"
#include "player/maria_input.h"
#include "player/maria_objects.h"
#include "player/maria_state.h"
#include "player/maria_twins.h"

/* ---- exported ---- */

/* @routine 01DF:288 MariaStateHurt: state 9, the hit's reaction: one frame of the step she is in. */
void maria_state_hurt(void);
/* @routine 01DF:2A6 MariaHurtSide: which way the hit knocks her (OBJ_KNOCK_RIGHT) and whether that is the way she faces
   (OBJ_KNOCK_FORWARD). */
void maria_hurt_side(void);
/* @routine 01DF:60B MariaKnockSpeedX: the knock's X speed for the side the hit throws her to. */
void maria_knock_speed_x(void);
/* @routine 01DF:3FE MariaHitSoundAndEffects: the hit's sound unless bit 5 or 6 of the hit, then its effects. */
void maria_hit_sound_and_effects(void);
/* @routine 01DF:409 MariaHitEffects: what the hit does besides hurting, by bits 4 to 6 of the hit taken; the hit is cleared. */
void maria_hit_effects(void);

/* maria_death_leap (@routine 01E1:484 MariaDeathLeap, the table entry $A00C) and maria_death_objects (@routine 01E1:39F
   MariaDeathObjects, the entry $A00F: her death's frame, the player's and the camera's frame, then the run of her objects) are
   declared once, in maria.h; they are defined in maria_death.c and maria_death_objects.c. */
/* @routine 01E1:3A9 MariaDeathFrame: one frame of her death: the leap, the fall, the landing, then the stage's point steps. */
void maria_death_frame(void);

#endif
