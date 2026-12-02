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

/* @routine 01E1:484 MariaDeathLeap (her overlay's vector $A00C, MariaVecDeathLeap): the leap her death starts with. */
void maria_death_leap(void);
/* @routine 01E1:3A9 MariaDeathFrame: one frame of her death: the leap, the fall, the landing, then the stage's point steps. */
void maria_death_frame(void);
/* @routine 01E1:39F MariaDeathObjects (her overlay's vector $A00F, MariaVecDeathObjects): one frame of her death's objects:
   her death's frame, the player's and the camera's frame, then the run of her objects. */
void maria_death_objects(void);

/* ---- wanted from the other Maria areas (names by the record's, in snake case; owner in brackets) ---- */

/* [A state: maria_frame.c, maria_stand.c, maria_ground.c] */
void maria_stop_moving(void);                           /* MariaStopMoving: no speed along Y and X */
void maria_to_fall(void);                               /* MariaToFall: state 4, animation $0D, Y speed $0200, no X speed */
void maria_stand(void);                                 /* MariaStand: state 0, step 0, standing */
void maria_pad_forces_off(void);                        /* MariaPadForcesOff: the pad's forced presses off */
void maria_clear_slot5_as_kind9(void);                  /* MariaClearSlot5AsKind9: item 4's object ended */
void maria_death_sound(void);                           /* MariaDeathSound: fades the music out, plays the death's sound */
void maria_start_hit_script(uint8_t script);            /* MariaStartHitScript: starts a script in the player's slot */
void maria_replace_slots_one_two_kind5(void);           /* MariaReplaceSlotsOneTwoKind5 */
void maria_check_bit3_under(void);                      /* MariaCheckBit3Under: the burst when a column under her reads bit 3 */
void maria_bit3_burst(void);                            /* MariaBit3Burst */
void maria_lift_three(void);                            /* MariaLiftThree: up three rows, no higher than the top of the map */
/* the animation: MariaSetAnimation, MariaAnimationTick, MariaAnimationWait (true when it has ended; false while it runs, and then
   the routine that called it returns at once: the original dropped its caller's return address), MariaAnimationRunning (steps the
   animation; true when it has ended, as player_animation_ended_after_tick) */
void maria_animation_set(uint8_t animation);
bool maria_animation_tick(void);
bool maria_animation_wait(void);
bool maria_animation_running(void);
/* [A/B air: maria_jump.c, maria_climb.c, maria_attack.c] */
void maria_gravity_light(void);                         /* MariaGravityLight: light gravity, held at $07xx */
void maria_jump_land(uint8_t column);                   /* MariaJumpLand: lands on the floor the floor check found at `column` */
bool maria_feet_on_marked_floor(uint8_t *row);          /* MariaFeetOnMarkedFloor: true when she lands on marked ground under her
                                                           feet; *row the row the feet's read left (zTemp02) */
void maria_land_on_marked(void);                        /* MariaLandOnMarked */
void maria_land_on_marked_feet(uint8_t row);            /* MariaLandOnMarkedFeet: `row` the one maria_feet_on_marked_floor gave */
void maria_climb_hold(void);                            /* MariaClimbHold: back in her ledge's hold */
/* [E2 terrain: player_terrain.c] */
void maria_read_columns(void);                          /* MariaReadColumns: the columns under her read into g.column_* */
bool maria_floor_check(uint8_t *column);                /* MariaFloorCheck: a floor under her after maria_read_columns; *column
                                                           (may be NULL) the column that found it */
bool maria_solid_under_column(unsigned column);         /* MariaSolidUnderColumn: the column holds a solid tile $0E below her */
bool maria_land_on_floor(void);                         /* MariaLandOnFloor: lifts her out of a floor under her; true if there was one */
void maria_lift_by_column(unsigned column);             /* MariaLiftByColumn */
bool maria_on_marked_floor(void);                       /* MariaOnMarkedFloor: true when the floor under her is marked (the
                                                           record's FLOOR_MARKED or FLOOR_MARKED_DOWN) */
/* [D1 objects core: maria_objects_probe.c, maria_objects_run.c] */
void maria_stage_point_frame(void);                     /* MariaStagePointFrame: the stage's point steps in her death */
void maria_run_objects(void);                           /* MariaRunObjects: one frame of her objects */

#endif
