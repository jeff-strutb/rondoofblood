/*
 * player_hurt.h: Richter's reaction to a hit (state 9), the small helpers of his overlay that his objects and his climb
 * share, and the reset a stage's start makes.
 *
 * Files: player_hurt.c (the hurt state), player_leaves.c (the helpers), player_stage_start.c (the stage start).
 */
#ifndef RONDO_PLAYER_HURT_H
#define RONDO_PLAYER_HURT_H

#include <stdbool.h>
#include <stdint.h>

/* ---- player_hurt.c: what the state machine and the fall call ---- */

/* @routine 01BB:227 RichterStateHurt: state 9, the hit's reaction: one frame of the step he is in. */
void player_state_hurt(void);
/* @routine 01BA:6F3 RichterReplaceSlotsOneTwo: slots 1 and 2 emptied and made kind 4 (the companions' replacement),
   unless one holds kind 1 or 2. */
void player_replace_slots_one_two(void);
/* @routine 01BB:565 RichterKnockSpeedX: one pixel a frame of X speed, left for side 0, right for side 1. */
void player_knock_speed_x(unsigned side);

/* ---- player_leaves.c: helpers of Richter's overlay ---- */

/* @routine 01BB:79E RichterReadAtOffset: the terrain read at a point offset from his own place by the pair at `offset` of
   the probe offsets table; the tile's answer. */
uint8_t player_read_at_offset(unsigned offset);
/* @routine 01BB:0A0 RichterTurnOnPad: turns him round when the pad holds the other way, and moves a climbing state to the
   one on the other side. */
void player_turn_on_pad(void);
/* @routine 01BB:1AA CountDownThenStand: counts the animation timer down; at zero he stands. */
void player_count_down_then_stand(void);
/* @routine 01BC:7B4 RichterStateDoubled: twice the state of the object whose code is running (g.richter_object). */
uint8_t player_state_doubled(void);
/* @routine 01BD:01B RichterFlagsAgainstFour: true when his animation is at step 4. */
bool player_flags_against_four(void);

/* The object helpers that Richter's overlay holds, used by his objects (slots 1 to 15). */
/* @routine 01BC:7BC SetVelocityYFromTable: the object's Y speed from entry `entry` of the object speeds table. */
void player_set_velocity_y_from_table(unsigned slot, unsigned entry);
/* @routine 01BC:7DD SetVelocityXFromTable: its X speed from entry `entry` of the table. */
void player_set_velocity_x_from_table(unsigned slot, unsigned entry);
/* @routine 01C0:063 NegateVelocityXIfFacingLeft: turns its X speed round when it faces left. */
void player_negate_velocity_x_if_facing_left(unsigned slot);
/* @routine 01BE:174 ClearObjectIfOffRange: empties the object when it is off the map above or below, or far to the side
   of the first screen. */
void player_clear_object_if_off_range(unsigned slot);
/* @routine 01C0:129 ClearObjectInYAndCopyPlace: empties `target`, then gives it the place of `source` (whole pixels). */
void player_clear_object_in_y_and_copy_place(unsigned source, unsigned target);
/* @routine 01BE:567 MoveObjectUpBySigned: moves the object up by the signed amount `up` (negative moves it down). */
void player_move_object_up_by_signed(unsigned slot, int8_t up);
/* @routine 01BD:7C9 ObjectTouchesPlayerBox: true when the object lies within the box around him: 8 pixels either side of
   his X, and $14 either side of the point his Y plus his hitbox's Y offset gives; first screen only. */
bool player_object_touches_player_box(unsigned slot);
/* @routine 01BE:4E6 NudgeAngleByVelocityAndScroll: moves the object's angle by its X speed's sign and by the scroll
   speed. The angle is the object's work_g (high byte) and work_f (low byte); work_h is its fraction. */
void player_nudge_angle_by_velocity_and_scroll(unsigned slot);

/* ---- player_stage_start.c ---- */

/* @routine 024D:0CB ResetStageVariables024D and its 22 copies (050D, 05BD, 071D, 07CD, 087D, 092D, 09DD, 0A8D, 0B3D, 0BED,
   0C9D, 0D4D, 0DFD, 0EAD, 0F5D, 100D, 10BD, 116D, 12CD, 160D, 16BD, 18CD): while the game runs (g.game_running not zero)
   clears the random bytes, the wave counter, the frame tick and the demo's pad bytes, and points the demo reader at the
   record of stage program `program` (0 to PLAYER_STAGE_PROGRAMS - 1, in the order of the tags above). */
void player_stage_start_reset(unsigned program);

/* ---- wanted: the owners' names, as the record has them in snake_case ---- */
/* wanted (state): */
void player_stop_moving(void);                  /* @routine 01B9:4C0 RichterStopMoving */
void player_pad_overrides_off(void);            /* @routine 01B9:542 RichterPadOverridesOff */
void player_lift_three(void);                   /* @routine 01B9:71C RichterLiftThree */
void player_nudge_a(void);                      /* @routine 01B9:5AB RichterNudgeA */
void player_nudge_b(void);                      /* @routine 01B9:5BC RichterNudgeB */
void player_end_item_crash(void);               /* @routine 01BB:180 RichterEndItemCrash */
void player_fall_gravity(void);                 /* @routine 01BA:3CB RichterFallGravity */
void player_stand(void);                        /* @routine 01B9:7AC RichterStand */
void player_to_fall(void);                      /* @routine 01B9:521 RichterToFall */
void player_start_hit_script(uint8_t script);   /* @routine 01B9:2D7 RichterStartHitScript: script `script` in slot 7 */
bool player_on_marked_floor(void);              /* @routine 01BA:389 RichterOnMarkedFloor: true when the floor is marked */
/* wanted (air): */
bool player_on_marked_under_feet(void);         /* @routine 01BA:3A4 RichterOnMarkedUnderFeet */
void player_land_on_column(unsigned column);    /* @routine 01BA:451 RichterLandOnColumn */
void player_land_on_marked(void);               /* @routine 01BA:522 RichterLandOnMarked */
void player_land_on_marked_feet(void);          /* @routine 01BA:514 RichterLandOnMarkedFeet */
void player_debris_on_marked_columns(void);     /* @routine 01BA:68B RichterDebrisOnMarkedColumns */
/* wanted (terrain): */
void player_read_columns(void);                 /* @routine 01BC:323 RichterReadColumns */
int player_floor_check(void);                   /* @routine 01BC:2C2 RichterFloorCheck: the column with a floor under it (0 when a push already carries him), or -1 */
uint8_t player_solid_under_column(unsigned column); /* @routine 01BA:22F RichterSolidUnderColumn: 1 solid, 0 not (bit 7 counts as 0) */
void player_land_on_floor(void);                /* @routine 01BC:27A RichterLandOnFloor: lifts him out of a floor under him */
uint8_t player_read_on_screen(uint8_t x, uint8_t row, bool carry); /* @routine 01BB:6EA RichterReadOnScreen: the tile's answer */

#endif
