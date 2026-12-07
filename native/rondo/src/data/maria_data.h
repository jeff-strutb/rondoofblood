/*
 * maria_data.h: Maria's overlay tables as the game holds them: the schema of gen/maria_data.c, which tools/tablegen (gen_maria.c)
 * writes from the disc. data/maria_tables.c reads them for the rest of the game (maria_tables.h says what each is).
 *
 * An array's length is every index its readers can be given: a byte the original indexed in (256), a mask or modulus the reader
 * applies, or the values the game's own objects and tables can pass where the index has no bound of its own. The reason is
 * written at each array; the generator (gen_maria.c) states the same and a _Static_assert in the generated file holds each length
 * to it. An index past an array ends the run with a message (maria_tables.c).
 *
 * The facing of Maria and of her objects is 0 or 1: every writer in player/maria_*.c stores a constant 0 or 1, or the low bit of
 * a xor with 1, or a byte of MariaClimbTurnFacings, MariaClimbFacings or MariaPieceFacings (all 0 or 1: the generator checks
 * them), or copies another facing; the one writer outside her files (system/stage_start.c, the stage entry record's last byte,
 * stored only when its bit 7 is clear) holds 0, 1 or $FF in every record of stages 0 to 16 (read from the records of their
 * sections). Her state is 0 to 17 (MariaState: every writer stores a constant in that range, or a byte of the ledge and climb
 * tables the generator checks, or the state she was hit in; maria_state_dispatch's table has eighteen words).
 */
#ifndef RONDO_MARIA_DATA_H
#define RONDO_MARIA_DATA_H

#include <stdint.h>

#include "data/maria_tables.h"

#define MARIA_STATE_COUNT 18
#define MARIA_ANIMATION_SOUNDS 88       /* MariaAnimationSounds $C1A8 to MariaAnimationHitboxIndex $C200 (ram.h) */
#define MARIA_HITBOX_INDEXES 88         /* MariaAnimationHitboxIndex $C200 to MariaAnimationHitbox $C258 */
#define MARIA_FRAME_BY_PLAYER_FRAMES 2  /* MariaFrameByPlayerFrame $D3D1 up to the routine MariaCrash0Object 01E3:3D3 at $D3D3 (01E3:000 is $D000): her frames $53 and $54 */
#define MARIA_FRAME_PAST_FRAMES 6       /* the bytes after the table, $D3D3 to $D3D8: the code of MariaCrash0Object, which the original reads for her frames $55 to $5A */
#define MARIA_FACINGS 2
#define MARIA_POSES 4                   /* a ledge hold: her facing, plus 2 for the ledge behind her */
#define MARIA_CLIMB_WAYS 4              /* the climb states 5 to 8 less 5 */
#define MARIA_CLIMB_LOW_WAYS 2          /* states 5 and 6 less 5 (states 7 and 8 less 7) */
#define MARIA_ACROSS_COUNT 8            /* column 0's pixel across its tile: each ledge nudge table is 8 bytes ($ABFF, $AC07, $AC0F, $AC17; the last ends at the routine MariaStateLanded 01DE:41F = $AC1F, 01DE:000 being $A800) */
#define MARIA_PROBE_OFFSET_COUNT 4      /* pairs: climb low looks 0 and 1, and the hold behind's 2 and 3 */
#define MARIA_HITBOX_COUNT 16           /* MariaAnimationHitbox $C258 to MariaObjectSpeedsY $C29A: 66 bytes, 16 whole records of four */
#define MARIA_SLOT_PLACE_COUNT 10       /* pairs: (slot less 1) of slots 1 and 2, plus a state's first place (at most 8), and 1 more */
#define MARIA_CRASH_SOUND_COUNT 7       /* the crash kinds $0D to $13, less $0D: 0 to 6 (item 1's kind 0 is no crash: maria_attack.c stops on it) */
#define MARIA_ANIMATIONS 48             /* the table of animation lists: 48 words ($BF3D to $BF9C) */
#define MARIA_OBJECT_ANIMATIONS 22      /* the table of her objects' animation lists: 22 words ($DDDD to $DE08) */

typedef struct MariaData {
    /* bytes: ids, frames, states, counts and masks (unsigned) */
    uint8_t animation_sounds[MARIA_ANIMATION_SOUNDS];            /* the sound list by her frame, a byte */
    uint8_t foot_y_by_state[MARIA_STATE_COUNT];             /* the row below her the spike check reads */
    uint8_t hit_timers[8];                                  /* by the hit's kind, its bits 0 to 2 */
    uint8_t crash_kinds[9];                                 /* by the item in hand, 0 to 8 */
    uint8_t crash_sounds[MARIA_CRASH_SOUND_COUNT];          /* by the crash kind less $0D, in a byte, of the kinds above */
    uint8_t item4_by_state[MARIA_STATE_COUNT];              /* 0, 1 or 2: the throw's choice */
    uint8_t ledge_states[MARIA_POSES];
    uint8_t ledge_frames[MARIA_POSES];
    uint8_t ledge_animations[MARIA_POSES];
    /* signed pixel moves of her place onto a ledge, by column 0's pixel across its tile (0 to 7) */
    int8_t ledge_nudge_x[MARIA_ACROSS_COUNT];
    int8_t ledge_nudge_y[MARIA_ACROSS_COUNT];
    int8_t ledge_nudge_x_behind[MARIA_ACROSS_COUNT];
    int8_t ledge_nudge_y_behind[MARIA_ACROSS_COUNT];
    int16_t climb_move_speeds_x[MARIA_CLIMB_WAYS];          /* by state less 5: the whole speed (the original held the high byte, low byte 0) */
    int16_t climb_move_speeds_y[MARIA_CLIMB_WAYS];
    uint8_t climb_pads_a[MARIA_CLIMB_WAYS];                 /* pad masks */
    uint8_t climb_pads_b[MARIA_CLIMB_WAYS];
    uint8_t climb_pads_c[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_pads_a[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_pads_b[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_pads_c[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_animations[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_frames[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_facings[MARIA_CLIMB_WAYS];
    uint8_t climb_turn_states[MARIA_CLIMB_WAYS];
    uint8_t climb_low_looks[MARIA_CLIMB_LOW_WAYS];          /* the probe offset (the pair's number) of states 5 and 6's look ahead */
    uint8_t climb_facings[MARIA_CLIMB_LOW_WAYS];            /* by state less 5 (states 5, 6) or less 7 (states 7, 8) */
    uint8_t climb_turn_pads[MARIA_CLIMB_LOW_WAYS];
    uint8_t climb_frames[MARIA_CLIMB_LOW_WAYS];             /* by (state less 5) / 2 */
    uint8_t climb_work[MARIA_CLIMB_LOW_WAYS];               /* her animation in that hold */
    int8_t slide_ahead[MARIA_FACINGS];                      /* signed pixels across */
    MariaProbeOffset probe_offsets[MARIA_PROBE_OFFSET_COUNT]; /* by the probe's number */
    int8_t column_offsets[10];                              /* by twice the column (0 to 4) plus her facing: signed pixels across */
    int8_t wall_reach[2];                                   /* by side, 0 or 1: signed pixels across */
    uint8_t wall_push_bits[2];
    uint8_t animation_hitbox_index[MARIA_HITBOX_INDEXES];   /* by her frame: the hitbox's number (the original shifted it by two in a byte) */
    MariaHitbox animation_hitbox[MARIA_HITBOX_COUNT];
    int8_t companion_y_offsets[4];                          /* (slot less 1) of slots 1 and 2, or'd with bit 1 of the frame tick */
    int8_t companion_x_offsets[4];
    MariaSlotPlace slot_places[MARIA_SLOT_PLACE_COUNT];
    uint8_t slot_place_by_state[MARIA_STATE_COUNT];         /* the number of the state's first place */
    uint8_t attack_angles[MARIA_FACINGS];
    uint8_t frame_by_player_frame[MARIA_FRAME_BY_PLAYER_FRAMES]; /* by her frame less $53 */
    uint8_t frame_by_player_frame_past[MARIA_FRAME_PAST_FRAMES]; /* second part: indexes 2 to 7, $D3D3 to $D3D8, the next routine's bytes the original reads for those frames */
    /* words: whole signed values */
    int16_t wall_lifts[6];                                  /* by the wall probe's column, 0 to 5 */
    int16_t walk_speeds[MARIA_FACINGS];
    int16_t fall_drift_speeds[MARIA_FACINGS];
    int16_t slide_speeds[MARIA_FACINGS];
    int16_t slide_friction[MARIA_FACINGS];
    int16_t slide_air_speeds[MARIA_FACINGS];
    int16_t crawl_speeds[MARIA_FACINGS];
    int16_t item4_walk_speeds[MARIA_FACINGS];
    int16_t object_accel_steps[MARIA_FACINGS];
    /* her animations' lists: only those the code starts (the others have no steps), see gen_maria.c: the constants and tables of her code, and the
       idle chain of maria_stand.c (the animation after the one that stopped, idle_chain_started) */
    MariaAnimationList animations[MARIA_ANIMATIONS];
    MariaAnimationList object_animations[MARIA_OBJECT_ANIMATIONS];
} MariaData;

extern const MariaData maria_data;

#endif
