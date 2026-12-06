/*
 * stage14_tables.c: the tables of zStage 14's objects' overlay (stage14_tables.h), at the addresses the original's code read them
 * at, in the objects' overlay (sector 1619).
 */
#include "data/data_internal.h"
#include "data/stage14_tables.h"

static uint16_t word_of(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

#define LIST_BOB_UNTIL 0xB298u
#define LIST_BOB_COUNT 0xB2D9u
#define LIST_WAIT_STEP 0xB399u
#define LIST_HEAD_POINT 0xB52Au
#define LIST_SPIT 0xB3AEu
#define LIST_SCATTER 0xB5A2u
#define LIST_HEAD 0xB70Du
#define LIST_LEAP 0xB867u
#define LIST_PACE 0xBBEFu
#define LIST_PACE_WAIT 0xBC11u
#define LIST_STRIKE 0xBD09u
#define LIST_SPIT_ROW 0xBD9Eu
#define LIST_HOP 0xBE5Du
#define LIST_DRAGON_WAIT 0xC0B2u
#define LIST_DRAGON_DIVE 0xC0DBu
#define LIST_DRAGON_FLY 0xC1D0u
#define LIST_DRAGON_SWOOP 0xC238u
#define LIST_DRAGON_LAUNCH 0xC351u
#define LIST_DRAGON_FALL 0xC42Du
#define LIST_BAT 0xC46Au
#define LIST_SPARK 0xC4FEu
#define LIST_BRUTE_WALK 0xC695u
#define LIST_BRUTE_LUNGE 0xC766u
#define LIST_BRUTE_SLIDE 0xC80Cu
#define LIST_BRUTE_BURST 0xC86Au
#define LIST_RISER 0xCE0Eu
#define LIST_BIRD 0xCA52u
#define LIST_CRYSTAL_UP 0xD045u
#define LIST_CRYSTAL_DOWN 0xD05Du

static const uint16_t list_places[S14_LISTS] = {
    [S14_LIST_BOB_UNTIL] = LIST_BOB_UNTIL,
    [S14_LIST_BOB_COUNT] = LIST_BOB_COUNT,
    [S14_LIST_WAIT_STEP] = LIST_WAIT_STEP,
    [S14_LIST_HEAD_POINT] = LIST_HEAD_POINT,
    [S14_LIST_SPIT] = LIST_SPIT,
    [S14_LIST_SCATTER] = LIST_SCATTER,
    [S14_LIST_HEAD] = LIST_HEAD,
    [S14_LIST_LEAP] = LIST_LEAP,
    [S14_LIST_PACE] = LIST_PACE,
    [S14_LIST_PACE_WAIT] = LIST_PACE_WAIT,
    [S14_LIST_STRIKE] = LIST_STRIKE,
    [S14_LIST_SPIT_ROW] = LIST_SPIT_ROW,
    [S14_LIST_HOP] = LIST_HOP,
    [S14_LIST_DRAGON_WAIT] = LIST_DRAGON_WAIT,
    [S14_LIST_DRAGON_DIVE] = LIST_DRAGON_DIVE,
    [S14_LIST_DRAGON_FLY] = LIST_DRAGON_FLY,
    [S14_LIST_DRAGON_SWOOP] = LIST_DRAGON_SWOOP,
    [S14_LIST_DRAGON_LAUNCH] = LIST_DRAGON_LAUNCH,
    [S14_LIST_DRAGON_FALL] = LIST_DRAGON_FALL,
    [S14_LIST_BAT] = LIST_BAT,
    [S14_LIST_SPARK] = LIST_SPARK,
    [S14_LIST_BRUTE_WALK] = LIST_BRUTE_WALK,
    [S14_LIST_BRUTE_LUNGE] = LIST_BRUTE_LUNGE,
    [S14_LIST_BRUTE_SLIDE] = LIST_BRUTE_SLIDE,
    [S14_LIST_BRUTE_BURST] = LIST_BRUTE_BURST,
    [S14_LIST_RISER] = LIST_RISER,
    [S14_LIST_BIRD] = LIST_BIRD,
    [S14_LIST_CRYSTAL_UP] = LIST_CRYSTAL_UP,
    [S14_LIST_CRYSTAL_DOWN] = LIST_CRYSTAL_DOWN,
};

const uint8_t *stage14_list(Stage14List which)
{
    return overlay_bytes(list_places[which]);
}

#define POINTS 0xB49Eu
#define SCATTER_STEPS 0xB58Du
#define SCATTER_ANGLES 0xB58Fu
#define SCATTER_HEADINGS 0xB591u
#define PIECE_SPEEDS 0xB773u

uint16_t stage14_point_x(unsigned point) { return word_of(overlay_bytes(POINTS) + (uint8_t)(point << 2)); }
uint16_t stage14_point_y(unsigned point) { return word_of(overlay_bytes(POINTS) + (uint8_t)(point << 2) + 2u); }
uint8_t stage14_scatter_step(unsigned facing) { return overlay_bytes(SCATTER_STEPS)[facing & 0xFFu]; }
uint8_t stage14_scatter_angle(unsigned facing) { return overlay_bytes(SCATTER_ANGLES)[facing & 0xFFu]; }
uint8_t stage14_scatter_heading(unsigned facing) { return overlay_bytes(SCATTER_HEADINGS)[facing & 0xFFu]; }
int16_t stage14_piece_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(PIECE_SPEEDS) + (uint8_t)(pick << 2)); }
int16_t stage14_piece_vy(unsigned pick) { return (int16_t)word_of(overlay_bytes(PIECE_SPEEDS) + (uint8_t)(pick << 2) + 2u); }

/* A list the table of pointers at `table` names by `index`. */
static const uint8_t *list_of_table(uint16_t table, unsigned index)
{
    return overlay_bytes(word_of(overlay_bytes(table) + (uint8_t)(index << 1)));
}

#define FACE_LISTS 0xB831u
#define DRIFT_SPEEDS 0xB81Au
#define THROW_WAITS 0xB930u
#define LEAP_ACROSS_SPEEDS 0xB97Bu
#define FRAGMENTS 0xB9E9u
#define LEAP_SPEEDS 0xBA54u
#define TOSS_LISTS 0xBABCu

const uint8_t *stage14_face_list(unsigned index) { return list_of_table(FACE_LISTS, index >> 1); }
uint8_t stage14_drift_speed(unsigned side) { return overlay_bytes(DRIFT_SPEEDS)[side & 0xFFu]; }
uint8_t stage14_throw_wait(unsigned count) { return overlay_bytes(THROW_WAITS)[count & 0x03u]; }
uint8_t stage14_leap_across_speed(unsigned index) { return overlay_bytes(LEAP_ACROSS_SPEEDS)[index & 0xFFu]; }

Stage14Fragment stage14_fragment(unsigned piece)
{
    const uint8_t *p = overlay_bytes(FRAGMENTS) + (uint8_t)(piece << 3);
    Stage14Fragment f = { p[0], p[1], (int16_t)(p[2] << 8 | p[3]), (int16_t)(p[4] << 8 | p[5]) };

    return f;
}

int16_t stage14_leap_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(LEAP_SPEEDS) + (uint8_t)(pick << 1)); }
const uint8_t *stage14_toss_list(unsigned index) { return list_of_table(TOSS_LISTS, index); }

#define PACE_SPEEDS 0xBBFEu
#define WALK_SPEEDS 0xBC5Fu
#define WALK_LISTS 0xBC61u
#define WALKER_SOUNDS 0xBB18u
#define WALKER_HEALTH 0xBB8Bu
#define ROWS 0xBDEEu
#define PARTNER_BOXES 0xBF6Fu
#define HOP_STEPS 0xBE2Cu
#define HOP_SPEEDS 0xBE2Eu
#define SHARD_SPEEDS 0xBEB0u
#define SHED_SPEEDS 0xBF20u

uint8_t stage14_pace_speed(unsigned facing) { return overlay_bytes(PACE_SPEEDS)[facing & 0xFFu]; }
uint8_t stage14_walk_speed(unsigned side) { return overlay_bytes(WALK_SPEEDS)[side & 0xFFu]; }
const uint8_t *stage14_walk_list(unsigned index) { return list_of_table(WALK_LISTS, index); }
uint8_t stage14_walker_sound(unsigned pick) { return overlay_bytes(WALKER_SOUNDS)[pick & 0xFFu]; }
uint8_t stage14_walker_health(unsigned pick) { return overlay_bytes(WALKER_HEALTH)[pick & 0xFFu]; }

Stage14Row stage14_row(unsigned pick)
{
    const uint8_t *p = overlay_bytes(ROWS) + (uint8_t)(pick << 1);
    Stage14Row r = { p[0], p[1] };

    return r;
}

Stage14Box stage14_partner_box(unsigned frame_less_10)
{
    const uint8_t *p = overlay_bytes(PARTNER_BOXES) + (uint8_t)(frame_less_10 << 1);
    Stage14Box b = { p[0], p[1] };

    return b;
}

uint8_t stage14_hop_step(unsigned facing) { return overlay_bytes(HOP_STEPS)[facing & 0xFFu]; }
int16_t stage14_hop_vx(unsigned pick) { return (int16_t)word_of(overlay_bytes(HOP_SPEEDS) + (uint8_t)(pick << 1)); }
int16_t stage14_shard_vx(unsigned arg) { return (int16_t)word_of(overlay_bytes(SHARD_SPEEDS) + (uint8_t)(arg << 2)); }
int16_t stage14_shard_vy(unsigned arg) { return (int16_t)word_of(overlay_bytes(SHARD_SPEEDS) + (uint8_t)(arg << 2) + 2u); }
uint8_t stage14_shed_vx_high(unsigned arg) { return overlay_bytes(SHED_SPEEDS)[(uint8_t)(arg << 1)]; }
uint8_t stage14_shed_vy_high(unsigned arg) { return overlay_bytes(SHED_SPEEDS)[(uint8_t)(arg << 1) + 1u]; }

static const uint16_t table_places[S14_TABLES] = {
    [S14_T_DRAGON_POINTS] = 0xC1C8u,
    [S14_T_DRAGON_FACING] = 0xC308u,
    [S14_T_DRAGON_TOSS_VX] = 0xC362u,
    [S14_T_DRAGON_AIM_SPREAD] = 0xC3D0u,
    [S14_T_DRAGON_HIT_ALLOWED] = 0xBFD2u,
    [S14_T_DRAGON_SIDE_ALLOWED] = 0xC058u,
    [S14_T_BAT_HEADINGS] = 0xC4A0u,
    [S14_T_BAT_TURNS] = 0xC4A3u,
    [S14_T_HOLD_TARGETS] = 0xC59Au,
    [S14_T_HOLD_STEPS] = 0xC5A2u,
    [S14_T_BRUTE_FACE_STATES] = 0xC5E8u,
    [S14_T_BRUTE_COUNTS] = 0xC6C6u,
    [S14_T_BRUTE_WALK_VX] = 0xC6A2u,
    [S14_T_BRUTE_SUBSTATES] = 0xC717u,
    [S14_T_BRUTE_LUNGE_VX] = 0xC789u,
    [S14_T_BRUTE_SLIDE_VX] = 0xC7A2u,
    [S14_T_BRUTE_SLIDE_EASE] = 0xC7A6u,
    [S14_T_BLOCK_HEIGHTS] = 0xCBD4u,
    [S14_T_COLUMN_FIRST] = 0xCDC5u,
    [S14_T_COLUMN_ROWS] = 0xCDC9u,
    [S14_T_COLUMN_TILES] = 0xCDD1u,
    [S14_T_CRYSTAL_ADDRESSES] = 0xD02Cu,
    [S14_T_PARTNER_BOXES] = 0xC8B5u,
    [S14_T_LIFT_VY] = 0xCEB4u,
    [S14_T_LIFT_PUSH_X] = 0xCEEAu,
    [S14_T_LIFT_REACH] = 0xCEECu,
    [S14_T_CONVEYOR_REACH] = 0xCF6Bu,
    [S14_T_CONVEYOR_PUSH] = 0xCF6Du,
    [S14_T_DELAY_WAITS] = 0xC943u,
    [S14_T_FALL_OFFSETS] = 0xC9A0u,
    [S14_T_COPY_STEPS] = 0xD33Eu,
    [S14_T_CHAIN_HEIGHTS] = 0xD5B0u,
    [S14_T_LIFT_PUSHES] = 0xD0EFu,
    [S14_T_LIFT_HEIGHTS] = 0xD17Du,
    [S14_T_LIFT_LISTS] = 0xD0F7u,
};

uint8_t stage14_byte(Stage14Table table, unsigned index)
{
    return overlay_bytes(table_places[table])[index & 0xFFu];
}

uint16_t stage14_word(Stage14Table table, unsigned index)
{
    return word_of(overlay_bytes(table_places[table]) + (uint8_t)(index << 1));
}

const uint8_t *stage14_lift_list(unsigned arg) { return list_of_table(table_places[S14_T_LIFT_LISTS], arg); }
