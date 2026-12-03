/*
 * stage5_c_tables.h: the tables of zStage 5's pale enemy (kind $2E's states 0 to 9), the flames (kinds $2F and $36) and the
 * two-part boss's head (kind $38), the record's src/rondo/object/stage05_objects_c.c (runs C8EB to D082), read from the
 * objects' overlay (data_internal.h overlay_bytes). Each lies at the address the original's code read it at; a reader says which
 * routine reads it. A frame list is a pointer for object_step_frames.
 */
#ifndef RONDO_STAGE5_C_TABLES_H
#define RONDO_STAGE5_C_TABLES_H

#include <stdint.h>

/* The frame lists, by the routine that steps each. */
typedef enum Stage5CList {
    STAGE5_C_LIST_WAKE,                 /* StepThenNext093E */
    STAGE5_C_LIST_WAIT,                 /* StepWaiting093E */
    STAGE5_C_LIST_CURVE,                /* CurveSlowing093E and DriftUntilWait093E (one list) */
    STAGE5_C_LIST_DASH,                 /* DashThenAim093E */
    STAGE5_C_LIST_FLY_TO_STATE_4,       /* FlyThenState4_093E */
    STAGE5_C_LIST_FLY_AT_POINT,         /* FlyAtPoint093E */
    STAGE5_C_LIST_THROW,                /* ThrowAtFrame6C_093E */
    STAGE5_C_LIST_FLY_TO_EDGE,          /* FlyUntilEdge093E */
    STAGE5_C_LIST_SPIT,                 /* SpitAtFrame6C_093E */
    STAGE5_C_LIST_LUNGE_AWAY,           /* LungeAway093E */
    STAGE5_C_LIST_FLAME_BURST,          /* FlameBurst093E */
    STAGE5_C_LIST_FLAME_FLY             /* FlyFlame093E */
} Stage5CList;
const uint8_t *stage5_c_list(Stage5CList list);

uint8_t stage5_c_choice_row(uint8_t pick);              /* $C967 (ChooseByDistance093E): sixteen rows by the random pick */
uint8_t stage5_c_choice_state(uint8_t row);             /* $C977: the state each row names */
uint8_t stage5_c_wait(uint8_t pick);                    /* $C994 (PickWaitThenMove093E): four waits */
uint8_t stage5_c_turn_count(uint8_t pick);              /* $C9D5 (CountToTurn093E): four counts */
uint8_t stage5_c_aim_offset(uint8_t row);               /* $CA09 (AimNearPlayer093E): the angle added, by row */
uint8_t stage5_c_aim_wait(uint8_t row);                 /* $CA11: the wait by row */
uint16_t stage5_c_drift_speed(unsigned side);           /* $CAA7 (DriftToPlayer093E): the speed by side (0 the lesser) */
uint16_t stage5_c_dash_speed(unsigned facing);          /* $CB51 (DashByFacing093E): the X speed by facing */
uint16_t stage5_c_beside_offset(unsigned facing);       /* $CC02 (AimBesidePlayer093E): the X offset of the aim by facing */
uint8_t stage5_c_edge_aim_x(unsigned facing);           /* $CCBD (AimAtPoint50_093E): the X it aims at by facing */
uint8_t stage5_c_lunge_turn(unsigned pick);             /* $CDD5 (LungeFromHolder093E): the angle added, by pick */
uint8_t stage5_c_spark_time(uint8_t row);               /* $CE68 (DieWithSparks093E): the eight counts that spark */
uint8_t stage5_c_flame_burst_box(uint8_t index, unsigned k);    /* $CF81 (FlameBurst093E): X, Y offset, half width, half height */
uint8_t stage5_c_flame_launch_speed(unsigned facing);   /* $CF1D (LaunchFlame093E): the X speed high byte by facing */
uint8_t stage5_c_flame_launch_angle(unsigned facing);   /* $CF1F: the base angle by facing */
uint8_t stage5_c_flame_spread(uint8_t number);          /* $CF21: the angle added, by the flame's number */
uint8_t stage5_c_head_faces_player(uint8_t state);      /* $CFDA (FacePlayerInSomeStates093E) */
uint8_t stage5_c_head_box(uint8_t index, unsigned k);   /* $D605 (SetHitBoxByFrame093F): X, Y offset, half width, half height */
uint8_t stage5_c_body_speed(uint8_t offset);            /* $D56F (DriveBodyBelow093F): the speeds by frame, offset a pair doubled (X, Y) */

#endif
