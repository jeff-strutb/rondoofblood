/*
 * stage5_data.h: zStage 5's objects' tables as the game holds them: the schema of gen/stage5_data.c, which tools/tablegen writes
 * from the disc. The readers of data/stage5_a_tables.c, _b1, _b2, _c, _d, _e, _extra, _more and _shared read them for the rest of
 * the game (each header says what its tables are). An array's length is every index its reader can be given: the reader's own
 * index in a byte, as the original indexed it, or the values the callers and the game's own tables can pass where an index has no
 * bound of its own (tools/tablegen/gen_stage5.c gives the reason at each). A list a pick or an argument names is a FrameList; an
 * array of them holds only the lists the game reaches, and the readers stop on a list that is not there.
 */
#ifndef RONDO_STAGE5_DATA_H
#define RONDO_STAGE5_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage5_record.h"
#include "data/stage5_a_tables.h"
#include "data/stage5_b1_tables.h"
#include "data/stage5_b2_tables.h"
#include "data/stage5_c_tables.h"
#include "data/stage5_d_tables.h"
#include "data/stage5_e_tables.h"
#include "data/stage5_extra_tables.h"
#include "data/stage5_more_tables.h"
#include "data/stage5_shared_tables.h"
#include "data/video_tables.h"

#define STAGE5_TILE_RECORDS 3u          /* TILE_RECORDS $B3A7 to $B3D6: three records of 16 bytes (ByState093AB3D7 starts at $B3D7) */
#define STAGE5_TILE_ENTRIES 32u         /* TILE_ENTRIES $B3B7 to $B3D6 (it overlaps the record bytes 16 to 47) */
#define STAGE5_WALL_BROKEN_FRAMES 7u    /* WALL_FRAMES $AF3E to $AF44 (BannerSpelledOut093A starts at $AF45) */
#define STAGE5_STONES 6u                /* STONE_X $B208, STONE_Y $B20E, STONE_SPEEDS $B214: six bytes each (WavingBackdrop093A starts at $B21A) */
#define STAGE5_BANNERS 2u               /* kind $33's texts: its start argument is 0 or 1 (object/stage5_e.c) */
#define STAGE5_GLYPH_PLACES 16u         /* the glyph cells of the banner: no text is longer */
#define STAGE5_COLUMN_PLACES 3u         /* the crumbling column's entries: (start argument >> 1) & 6, as words; the stream's reach 0 to 2 */
#define STAGE5_WAVE_RUNS 12u            /* the runs the waving backdrop copies */
#define STAGE5_WAVE_PHASES 8u           /* its source lists: the phase's three low bits */
#define STAGE5_CARRY_TIMES 8u           /* the counts the carrier sparks at */
#define STAGE5_SPARK_ROWS 8u            /* the rows of a spark's X speed */
#define STAGE5_EXPIRE_PICKS 2u          /* kind $29's pick, 0 or 1: the two words of EXPIRE_LISTS $BDF8 to $BDFB (the first word points to $BDFC, where the first list starts; reference enemies_stage05_temp.c:1817-1835) */
#define STAGE5_FACE_FRAMES 5u           /* the frames of a walker's piece, by its face pick */
#define STAGE5_TOSS_PHASES 3u           /* kind $26's phases (the phase table's values) */
#define STAGE5_B2_FACES_STATES 10u      /* FACES_PLAYER $C80D to $C816 (GrabWhenStruckOrIdle093E starts at $C817) */
#define STAGE5_B2_GRAB_STATES 10u       /* GRABS $C842 to $C84B (FindNearby093E starts at $C84C) */
#define STAGE5_B2_BOX_FRAMES 23u        /* HITBOX_ROWS $CF4A to $CF60: the frames $59 to $6F */
#define STAGE5_B2_HITBOX_ROWS 8u        /* HITBOX_BYTES $CF61 to $CF80: eight rows of four bytes (FLAME_BURST_BOXES starts at $CF81) */
#define STAGE5_C_CHOICE_ROWS 2u         /* the rows the choice's table names */
#define STAGE5_C_BURST_BOXES 6u         /* the flame burst's rows: frames from $70, the last row kept */
#define STAGE5_C_FLAME_SPREADS 7u       /* the flames of a volley */
#define STAGE5_C_HEAD_BOXES 35u         /* the head's frames 1 to $23, the last row kept */
#define STAGE5_C_HEAD_STATES 16u        /* HEAD_FACES_PLAYER $CFDA to $CFE9 (State5WhenHit093E starts at $CFEA) */
#define STAGE5_C_BODY_FRAMES 37u        /* BODY_SPEEDS $D56F to $D5B8 (ShieldOnHolder093F starts at $D5B9): a pair a frame, 37 frames */
#define STAGE5_D_STRIP_PLACES 10u
#define STAGE5_D_DAGGER_BOXES 10u       /* DAGGER_BOXES $D71D to $D744: ten rows of four bytes (ByState093FD745 starts at $D745) */
#define STAGE5_D_SHIELD_BOXES 35u       /* the holder's frames 1 to $23, the last row kept */
#define STAGE5_D_ARGUMENTS 8u           /* kind $3C's start argument: three random bits (object/stage5_e.c DripEmitter0940) */
#define STAGE5_E_TRAIL_ROWS 8u          /* TRAIL_OFFSETS $D98C to $D99B: eight rows of two bytes (ReadyDoorThenExit0940 starts at $D99C) */
#define STAGE5_E_SPLASH_FRAMES 4u       /* SPLASH_DX $D925 to $D928 (TrailOfDrop0940 starts at $D929) */
#define STAGE5_E_DRIFT_ENDS 2u          /* DRIFT_ENDS $DB1E to $DB1F (MoveAgainstScrollBand0940 starts at $DB20) */
#define STAGE5_EXTRA_THROWS 2u          /* kind $27's kinds of throw */
#define STAGE5_EXTRA_BOXES 20u          /* kind $2D's boxes: 0 to $13 */
#define STAGE5_SHARED_PHASES 3u         /* the phase table's values (0 to 2) */
#define STAGE5_SHARED_PHASE_WAITS 12u   /* four waits a phase */
#define STAGE5_SHARED_STEP_LISTS 6u     /* twice the phase plus the side pick, halved */
#define STAGE5_SHARED_BOXES 7u          /* the rows the walker's row numbers name */

/* A banner's text: its Shift-JIS codes, to where the original's end test (a code whose first byte is 0) ended it. */
typedef struct Stage5Text {
    const uint16_t *codes;
    uint8_t count;
} Stage5Text;

/* Kind $27's speeds (8.8) for a kind of throw and facing. */
typedef struct Stage5Throw {
    int16_t vx, vy;
} Stage5Throw;

typedef struct Stage5Data {
    /* ---- stage5_a_tables.c ---- */
    Stage5TileRecord a_tile_records[STAGE5_TILE_RECORDS];   /* by the piece (the start argument); the speeds by the break less one */
    uint8_t a_tile_entries[STAGE5_TILE_ENTRIES];
    uint8_t a_wall_broken_frames[STAGE5_WALL_BROKEN_FRAMES];
    Stage5Text a_banners[STAGE5_BANNERS];
    TileWord a_glyph_places[STAGE5_GLYPH_PLACES];
    MapPlace a_column_places[STAGE5_COLUMN_PLACES];
    int8_t a_stone_x_offsets[STAGE5_STONES];
    uint8_t a_stone_y_offsets[STAGE5_STONES];
    int16_t a_stone_speeds[STAGE5_STONES];
    TileWord a_wave_destinations[STAGE5_WAVE_RUNS];
    TileWord a_wave_sources[STAGE5_WAVE_PHASES][STAGE5_WAVE_RUNS];
    uint8_t a_carry_times[STAGE5_CARRY_TIMES];
    int16_t a_spark_speeds[STAGE5_SPARK_ROWS];
    FrameList a_expire_lists[STAGE5_EXPIRE_PICKS];
    uint8_t a_face_frames[STAGE5_FACE_FRAMES];

    /* ---- stage5_b1_tables.c ---- */
    uint8_t b1_toss_kinds[STAGE5_TOSS_PHASES];
    Stage5Scatter b1_scatter[STAGE5_SCATTER_PIECES];    /* wait, pick */
    int16_t b1_scatter_vxs[STAGE5_SCATTER_PIECES];      /* the whole X and Y speeds */
    int16_t b1_scatter_vys[STAGE5_SCATTER_PIECES];

    /* ---- stage5_b2_tables.c ---- */
    uint16_t b2_pulls[2];
    int8_t b2_slash_speeds[2];                  /* the whole part of the X speed (pixels a frame) */
    FrameList b2_slash_list;
    FrameList b2_land_list;
    uint16_t b2_hop_speeds[2];
    uint8_t b2_faces_player[STAGE5_B2_FACES_STATES];
    uint8_t b2_grabs[STAGE5_B2_GRAB_STATES];
    uint8_t b2_hitbox_rows[STAGE5_B2_BOX_FRAMES];
    Stage5Box b2_hitbox_boxes[STAGE5_B2_HITBOX_ROWS];

    /* ---- stage5_c_tables.c ---- */
    FrameList c_lists[12];                              /* by Stage5CList */
    uint8_t c_choice_rows[16];
    uint8_t c_choice_states[STAGE5_C_CHOICE_ROWS];
    uint8_t c_waits[4];
    uint8_t c_turn_counts[4];
    uint8_t c_aim_offsets[8];
    uint8_t c_aim_waits[8];
    uint16_t c_drift_speeds[2];
    uint16_t c_dash_speeds[2];
    uint16_t c_beside_offsets[2];
    uint8_t c_edge_aim_xs[2];
    uint8_t c_lunge_turns[2];
    uint8_t c_spark_times[8];
    Stage5Box c_flame_burst_boxes[STAGE5_C_BURST_BOXES];
    int16_t c_flame_launch_speeds[2];
    uint8_t c_flame_launch_angles[2];
    uint8_t c_flame_spreads[STAGE5_C_FLAME_SPREADS];
    uint8_t c_head_faces_player[STAGE5_C_HEAD_STATES];
    Stage5Box c_head_boxes[STAGE5_C_HEAD_BOXES];
    Stage5Velocity c_body_speeds[STAGE5_C_BODY_FRAMES];   /* by the frame less one */

    /* ---- stage5_d_tables.c ---- */
    int16_t d_walk_speeds[2];
    FrameList d_walk_list;
    uint8_t d_next_attacks[8];
    FrameList d_slash_list;
    int16_t d_slash_speeds[2];
    FrameList d_backstep_list;
    int16_t d_backstep_speeds[2];
    int16_t d_thrust_speeds[2];
    FrameList d_thrust_list;
    FrameList d_throw_list;
    uint8_t d_attack_pauses[4];
    FrameList d_rain_list;
    uint8_t d_rain_counts[8];
    Stage5Velocity d_rain_speeds[8];
    TileWord d_strip_places[STAGE5_D_STRIP_PLACES];
    int16_t d_dagger_speeds[2];
    FrameList d_dagger_list;
    Stage5Box d_dagger_boxes[STAGE5_D_DAGGER_BOXES];
    uint16_t d_hop_speeds[2];
    Stage5Box d_shield_boxes[STAGE5_D_SHIELD_BOXES];
    uint8_t d_waits[STAGE5_D_ARGUMENTS];
    FrameList d_walk_pause_lists[STAGE5_D_ARGUMENTS];

    /* ---- stage5_e_tables.c ---- */
    uint8_t e_minion_kinds[2];
    FrameList e_splash_list;
    uint8_t e_splash_dx[STAGE5_E_SPLASH_FRAMES];
    FrameList e_trail_list;
    Stage5Offset e_trail_offsets[STAGE5_E_TRAIL_ROWS];
    FrameList e_drift_list;
    uint8_t e_drift_end_frames[STAGE5_E_DRIFT_ENDS];
    uint8_t e_fish_ys[4];
    uint8_t e_fish_xs[8];
    FrameList e_fish_flight_list;
    FrameList e_fish_sink_list;

    /* ---- stage5_extra_tables.c ---- */
    Stage5Throw extra_throws[STAGE5_EXTRA_THROWS][2];   /* by kind of throw, then facing */
    FrameList extra_throw_lists[STAGE5_EXTRA_THROWS];
    Stage5ExtraBox extra_follower_boxes[STAGE5_EXTRA_BOXES];

    /* ---- stage5_more_tables.c ---- */
    uint8_t more_mark_beats[2][STAGE5_MARK_BEATS];      /* by mode, then beat */

    /* ---- stage5_shared_tables.c ---- */
    uint8_t shared_mark_dx[STAGE5_MARK_FRAMES];
    FrameList shared_group_lists[2];
    uint8_t shared_phases[STAGE5_PHASE_PICKS];
    uint8_t shared_phase_waits[STAGE5_SHARED_PHASE_WAITS];
    uint8_t shared_piece_picks[2];
    FrameList shared_step_lists[STAGE5_SHARED_STEP_LISTS];      /* by the word index; only those a phase and side reach */
    FrameList shared_number_lists[2];
    FrameList shared_expire_list;
    Stage5Box shared_expire_boxes[STAGE5_EXPIRE_BOX_FRAMES];
    int16_t shared_throw_speeds[2];
    uint16_t shared_timers[4];                          /* the whole 16-bit values (the original held two bytes) */
    uint16_t shared_angles[4];
    int16_t shared_sideways_speeds[2];
    FrameList shared_facing_lists[STAGE5_FACING_LISTS];         /* only the entries the callers name */
    uint8_t shared_distance_states[STAGE5_DISTANCE_STATES];
    int16_t shared_speed_xs[16];                        /* the whole X and Y speeds of a row */
    int16_t shared_speed_ys[16];
    int16_t shared_beat_speeds[2];
    uint8_t shared_beat_waits[8];
    uint8_t shared_faces_player[8];
    FrameList shared_walk_lists[2];
    int8_t shared_walk_speeds[2];                /* the whole part of the X speed (pixels a frame) */
    int16_t shared_hop_speeds[2];
    uint8_t shared_phase_timers[4];
    uint16_t shared_leap_speeds[STAGE5_LEAP_STEPS];
    FrameList shared_next_step_list_b;
    Stage5BurstPiece shared_burst[STAGE5_BURST_PIECES]; /* its frame pick, its life */
    int16_t shared_burst_vxs[STAGE5_BURST_PIECES];      /* the whole X and Y speeds */
    int16_t shared_burst_vys[STAGE5_BURST_PIECES];
    uint8_t shared_box_rows[STAGE5_INDIRECT_BOX_FRAMES];
    Stage5Box shared_boxes[STAGE5_SHARED_BOXES];
} Stage5Data;

extern const Stage5Data stage5_data;

#endif
