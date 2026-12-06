/*
 * stage5_e_tables.h: the tables of zStage 5's objects of the sectors 093F-0940's last file (the record's
 * src/rondo/object/stage05_objects_e.c, runs D81C-DDE0), read from the objects' overlay (data_internal.h overlay_bytes). Each
 * lies at the address the original's code read it at; a reader says which routine reads it. A frame list is a pointer for
 * object_step_frames.
 */
#ifndef RONDO_STAGE5_E_TABLES_H
#define RONDO_STAGE5_E_TABLES_H

#include <stdint.h>

uint8_t stage5_minion_kind(uint8_t pick);               /* $D86D (StartMinion0940): the kind each pick starts */
const uint8_t *stage5_splash_list(void);                /* $D904 (SplashOfDrop0940) */
uint8_t stage5_splash_dx(uint8_t row);                  /* $D925: the hit box's X offset by frame less $8A */
const uint8_t *stage5_trail_list(void);                 /* $D963 (TrailOfDrop0940) */
uint8_t stage5_trail_offset(uint8_t row, unsigned k);   /* $D98C: X and Y offset (k 0, 1) by (frame less $8E) doubled */
const uint8_t *stage5_drift_list(void);                 /* $DB15 (DriftWithTheCurrent0940) */
uint8_t stage5_drift_end_frame(uint8_t start_arg);      /* $DB1E: the frame it turns back on, by start argument */
uint8_t stage5_fish_y(uint8_t pick);                    /* $DD3E (FishLeapOut0940): four Y */
uint8_t stage5_fish_x(uint8_t pick);                    /* $DD42: eight X */
const uint8_t *stage5_fish_flight_list(void);           /* $DDAD (FishFlight0940) */
const uint8_t *stage5_fish_sink_list(void);             /* $DDD9 (FishSink0940) */

#endif
