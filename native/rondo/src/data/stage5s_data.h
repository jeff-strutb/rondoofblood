/*
 * stage5s_data.h: the tables of stage 5's secret route's objects as the game holds them: the schema of gen/stage5s_data.c, which
 * tools/tablegen writes from the disc. data/stage5s_tables.c reads them for the rest of the game (stage5s_tables.h says what each
 * is). An array's length is every index its reader can give: the reader's own index in a byte, as the original indexed it, or the
 * values the game's own code can pass where an index has no bound of its own.
 */
#ifndef RONDO_STAGE5S_DATA_H
#define RONDO_STAGE5S_DATA_H

#include <stdint.h>

#include "data/frame_list.h"
#include "data/stage5s_tables.h"

#define STAGE5S_STANDING_STATES 8       /* STANDING_PICKS $B6FF to $B706 (the two list words at $B707 follow) */
#define STAGE5S_WAKER_STEPS 16          /* WAKER_STEPS $B59B to $B5BA: 16 X,Y byte pairs (RiseUntilAboveGround starts at $B5BB) */
#define STAGE5S_WAKER_SWINGS 16         /* WAKER_SWINGS $B614 to $B653: 16 rows of four bytes (FinalSpinAndEnd starts at $B654) */
#define STAGE5S_SPARK_VXS 2             /* SPARK_VX $B74E to $B751: two words, by the facing (StepFallingSpark starts at $B752) */
#define STAGE5S_FOLLOWER_HITBOXES 33    /* FOLLOWER_HITBOXES $BC8B to $BD10 (134 bytes: 33 whole rows of four; SubStepPickup09EC511 starts at $BD11) */
#define STAGE5S_BUBBLE_WAITS 16         /* BUBBLE_WAITS $B801 to $B810 (CountdownNextStateC starts at $B811): the slots $18 to $27 */
#define STAGE5S_TAIL_WAITS 8            /* TAIL_WAITS $B888 to $B88F (ChainCountdown starts at $B890): the slots $12 to $19 */
#define STAGE5S_TAIL_LEAD_VXS 2         /* TAIL_LEAD_VX_HIGH $B923 to $B924 (ScatterBySlot09EC starts at $B925) */
#define STAGE5S_TAIL_FALLS 8            /* TAIL_FALLS $B950 to $B96F: eight rows of four bytes (FallThenClear09EC_170 starts at $B970) */
#define STAGE5S_DROP_VXS 2              /* DROP_VX_HIGH $B9BD to $B9BE (FallStepAndLeave starts at $B9BF) */
#define STAGE5S_BIT_WAITS 5             /* BIT_WAITS $BA51 to $BA55 (the bytes 28 22 33 20 0E); from $BA56 the bytes DE B8 34 D0 03 FE A8 27 60 are code */
#define STAGE5S_SHARD_STEPS 8           /* SHARD_STEPS $BAB5 to $BAC4: eight X,Y byte pairs (SHARD_SPEEDS starts at $BAC5) */
#define STAGE5S_SHARD_SPEEDS 8          /* SHARD_SPEEDS $BAC5 to $BAE4: eight rows of four bytes (ListFallThenClear09EC starts at $BAE5) */
#define STAGE5S_SWIMMER_PHASES 3        /* kind $26's phases 0 to 2 (tools/tablegen/gen_stage5s.c SWIMMER_PHASES) */
#define STAGE5S_SWIMMER_VXS 6           /* SWIMMER_VX $C0DE to $C0E9: six words, two facings for each phase (StartThenStepList starts at $C0EA) */
#define STAGE5S_BOSS_FACES 24           /* BOSS_FACES $AD70 to $AD87 (SwitchStateOnHitRow starts at $AD88) */
#define STAGE5S_BOSS_HIT_ROWS 24        /* BOSS_HIT_ROWS $ADB0 to $ADC7 (BOSS_HIT_STATES starts at $ADC8) */
#define STAGE5S_BOSS_HIT_STATES 3       /* BOSS_HIT_STATES $ADC8 to $ADCA (AdvanceByHealth starts at $ADCB) */
#define STAGE5S_BOSS_HEALTH_MARKS 2     /* BOSS_HEALTH_MARKS $AE09 to $AE0A (BOSS_HEALTH_STATES starts at $AE0B) */
#define STAGE5S_BOSS_HEALTH_STATES 3    /* BOSS_HEALTH_STATES $AE0B to $AE0D (SetHitboxFromFrameFive starts at $AE0E) */
#define STAGE5S_BOSS_HITBOXES 30        /* BOSS_HITBOXES $BC13 to $BC8A: 120 bytes, 30 rows (FOLLOWER_HITBOXES starts at $BC8B) */
#define STAGE5S_SPIT_TIMERS 22          /* object/stage5s_boss.c spit_scripts: indices 0 to 7 (frame 8) and 8 to 21 (frame $0A) */

typedef struct Stage5sPair {
    uint8_t first, second;
} Stage5sPair;
typedef struct Stage5sWave {
    uint16_t speed, step;
} Stage5sWave;

typedef struct Stage5sData {
    FrameList lists[S5_LISTS];                  /* by Stage5sList */
    uint8_t standing_is_b[STAGE5S_STANDING_STATES];     /* by slot $10's state: 1 for S5_LIST_STANDING_B, 0 for _A */
    uint16_t shakes[4];
    Stage5sSpeed waker_steps[STAGE5S_WAKER_STEPS];      /* whole X then Y speeds: by the start argument */
    Stage5sSwing waker_swings[STAGE5S_WAKER_SWINGS];    /* by the start argument */
    int16_t spark_vxs[STAGE5S_SPARK_VXS];               /* by the facing */
    Stage5sHitbox follower_hitboxes[STAGE5S_FOLLOWER_HITBOXES];     /* by the frame less 5 */
    uint8_t bubble_waits[STAGE5S_BUBBLE_WAITS];
    uint8_t tail_waits[STAGE5S_TAIL_WAITS];
    uint16_t tail_turns[8];
    int16_t tail_lead_vxs[STAGE5S_TAIL_LEAD_VXS];
    Stage5sSpeed tail_falls[STAGE5S_TAIL_FALLS];        /* by the part */
    int16_t drop_vxs[STAGE5S_DROP_VXS];
    uint8_t bit_waits[STAGE5S_BIT_WAITS];
    Stage5sSpeed shard_steps[STAGE5S_SHARD_STEPS];      /* by the shard */
    Stage5sSpeed shard_speeds[STAGE5S_SHARD_SPEEDS];    /* by the shard */
    Stage5sSpeed scatter_speeds[16];
    FrameList swimmer_lists[STAGE5S_SWIMMER_PHASES];    /* by the phase */
    int16_t swimmer_vxs[STAGE5S_SWIMMER_VXS];           /* by the phase and the facing: 2 * phase + facing */

    FrameList boss_lists[S5B_LISTS];            /* by Stage5sBossList */
    uint8_t boss_faces[STAGE5S_BOSS_FACES];             /* by its state */
    uint8_t boss_hit_rows[STAGE5S_BOSS_HIT_ROWS];
    uint8_t boss_hit_states[STAGE5S_BOSS_HIT_STATES];   /* by the row */
    uint8_t boss_health_marks[STAGE5S_BOSS_HEALTH_MARKS];   /* by how many it has passed */
    uint8_t boss_health_states[STAGE5S_BOSS_HEALTH_STATES];
    Stage5sHitbox boss_hitboxes[STAGE5S_BOSS_HITBOXES]; /* by the frame less 5 */
    uint8_t boss_move_waits[4];
    Stage5sPair boss_moves[2];                  /* state, then sound, by the random bit */
    uint8_t boss_spit_timers[STAGE5S_SPIT_TIMERS];
    uint8_t boss_swim_picks[16];
    int16_t boss_swim_vxs[4];
    Stage5sWave boss_waves[4];
    uint8_t boss_throw_counts[STAGE5S_BOSS_THROWS];
    Stage5sSpeed boss_throw_speeds[STAGE5S_BOSS_THROWS];
} Stage5sData;

extern const Stage5sData stage5s_data;

#endif
