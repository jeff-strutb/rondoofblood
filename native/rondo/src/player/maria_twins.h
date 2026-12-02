/*
 * maria_twins.h: the small routines of Maria's overlay that are copies of Richter's (the work and place clears, the hit script,
 * the marked floor, the fall's gravity, the potion's invincibility, the move and the push) or hers alone (her pad's forces, her
 * turns), and the velocity and state tables of the objects of her overlay (maria_twins.c). Area E1 owns them; the other Maria
 * areas call them.
 */
#ifndef RONDO_MARIA_TWINS_H
#define RONDO_MARIA_TWINS_H

#include <stdbool.h>
#include <stdint.h>

/* @routine 01DD:16B MariaClearWork: clears her work (her own variables and the pad bytes and pushes). */
void maria_clear_work(void);
/* @routine 01DD:17A MariaClearKeepPlace: clears object 0, keeping where she is (X and Y low bytes) and which way she faces. */
void maria_clear_keep_place(void);
/* @routine 01DD:359 MariaStartHitScript: starts a script in her own script slot (7). */
void maria_start_hit_script(uint8_t script);
/* @routine 01DD:02A MariaApplyMoveAndPush: after her move, the columns and the lift a push gives (nothing while she may go above the map). */
void maria_apply_move_and_push(void);
/* @routine 01DE:226 MariaOnMarkedFloor: whether the floor under her is marked. */
bool maria_on_marked_floor(void);
/* @routine 01DE:20B MariaFallGravity: $24 more Y speed a frame, held at $0700. */
void maria_fall_gravity(void);
/* @routine 01E0:266 MariaInvincibleTick: runs the invincibility a potion gives. */
void maria_invincible_tick(void);
/* @routine 01DE:095 MariaPadForcesOff: the two forced presses off. */
void maria_pad_forces_off(void);
/* @routine 01DE:143 MariaTurnOnPress: a press of a way sets her walking speed; a press of the other way turns her first. */
void maria_turn_on_press(void);
/* @routine 01DE:17F MariaAirTurn: her turn in the air. */
void maria_air_turn(void);
/* @routine 01E1:4E4 MariaStateDoubled: twice the state of the object whose code is running (g.richter_object). */
uint8_t maria_state_doubled(void);
/* @routine 01E1:28B MariaSetVelocityYFromTable, 01E1:2BC MariaSetVelocityXFromTable: the object's speed from her table, entry `entry`. */
void maria_set_velocity_y_from_table(unsigned slot, unsigned entry);
void maria_set_velocity_x_from_table(unsigned slot, unsigned entry);

/* ---- wanted from the terrain area (E2, maria_terrain.h) ---- */
/* @routine MariaReadColumns: reads the five columns under her into g.column_hit, g.column_row, g.column_x. */
void maria_read_columns(void);
/* @routine MariaLiftByColumn: lifts her out of the floor the column found (column_row pixels). */
void maria_lift_by_column(unsigned column);

#endif
