/*
 * stage5_c_tables.c: the tables of zStage 5's pale enemy, flames and boss head (stage5_c_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_c_tables.h"

#define LIST_WAKE 0xC92Au
#define LIST_WAIT 0xC9CEu
#define LIST_CURVE 0xCA53u
#define LIST_DASH 0xCB8Cu
#define LIST_FLY_TO_STATE_4 0xCBC7u
#define LIST_FLY_AT_POINT 0xCC3Du
#define LIST_THROW 0xCC7Au
#define LIST_FLY_TO_EDGE 0xCCE4u
#define LIST_SPIT 0xCD25u
#define LIST_LUNGE_AWAY 0xCDF3u
#define LIST_FLAME_BURST 0xCED6u
#define LIST_FLAME_FLY 0xCF41u

#define CHOICE_ROWS 0xC967u
#define CHOICE_STATES 0xC977u
#define WAITS 0xC994u
#define TURN_COUNTS 0xC9D5u
#define AIM_OFFSETS 0xCA09u
#define AIM_WAITS 0xCA11u
#define DRIFT_SPEEDS 0xCAA7u
#define DASH_SPEEDS 0xCB51u
#define BESIDE_OFFSETS 0xCC02u
#define EDGE_AIM_XS 0xCCBDu
#define LUNGE_TURNS 0xCDD5u
#define SPARK_TIMES 0xCE68u
#define FLAME_BURST_BOXES 0xCF81u
#define FLAME_LAUNCH_SPEEDS 0xCF1Du
#define FLAME_LAUNCH_ANGLES 0xCF1Fu
#define FLAME_SPREADS 0xCF21u
#define HEAD_FACES_PLAYER 0xCFDAu
#define HEAD_BOXES 0xD605u
#define BODY_SPEEDS 0xD56Fu

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

const uint8_t *stage5_c_list(Stage5CList list)
{
    static const uint16_t places[] = {
        [STAGE5_C_LIST_WAKE] = LIST_WAKE,
        [STAGE5_C_LIST_WAIT] = LIST_WAIT,
        [STAGE5_C_LIST_CURVE] = LIST_CURVE,
        [STAGE5_C_LIST_DASH] = LIST_DASH,
        [STAGE5_C_LIST_FLY_TO_STATE_4] = LIST_FLY_TO_STATE_4,
        [STAGE5_C_LIST_FLY_AT_POINT] = LIST_FLY_AT_POINT,
        [STAGE5_C_LIST_THROW] = LIST_THROW,
        [STAGE5_C_LIST_FLY_TO_EDGE] = LIST_FLY_TO_EDGE,
        [STAGE5_C_LIST_SPIT] = LIST_SPIT,
        [STAGE5_C_LIST_LUNGE_AWAY] = LIST_LUNGE_AWAY,
        [STAGE5_C_LIST_FLAME_BURST] = LIST_FLAME_BURST,
        [STAGE5_C_LIST_FLAME_FLY] = LIST_FLAME_FLY,
    };

    return overlay_bytes(places[list]);
}

uint8_t stage5_c_choice_row(uint8_t pick)
{
    return byte_at(CHOICE_ROWS + pick);
}

uint8_t stage5_c_choice_state(uint8_t row)
{
    return byte_at(CHOICE_STATES + row);
}

uint8_t stage5_c_wait(uint8_t pick)
{
    return byte_at(WAITS + pick);
}

uint8_t stage5_c_turn_count(uint8_t pick)
{
    return byte_at(TURN_COUNTS + pick);
}

uint8_t stage5_c_aim_offset(uint8_t row)
{
    return byte_at(AIM_OFFSETS + row);
}

uint8_t stage5_c_aim_wait(uint8_t row)
{
    return byte_at(AIM_WAITS + row);
}

uint16_t stage5_c_drift_speed(unsigned side)
{
    return word_at(DRIFT_SPEEDS + side * 2u);
}

uint16_t stage5_c_dash_speed(unsigned facing)
{
    return word_at(DASH_SPEEDS + facing * 2u);
}

uint16_t stage5_c_beside_offset(unsigned facing)
{
    return word_at(BESIDE_OFFSETS + facing * 2u);
}

uint8_t stage5_c_edge_aim_x(unsigned facing)
{
    return byte_at(EDGE_AIM_XS + facing);
}

uint8_t stage5_c_lunge_turn(unsigned pick)
{
    return byte_at(LUNGE_TURNS + pick);
}

uint8_t stage5_c_spark_time(uint8_t row)
{
    return byte_at(SPARK_TIMES + row);
}

uint8_t stage5_c_flame_burst_box(uint8_t index, unsigned k)
{
    return byte_at(FLAME_BURST_BOXES + index * 4u + k);
}

uint8_t stage5_c_flame_launch_speed(unsigned facing)
{
    return byte_at(FLAME_LAUNCH_SPEEDS + facing);
}

uint8_t stage5_c_flame_launch_angle(unsigned facing)
{
    return byte_at(FLAME_LAUNCH_ANGLES + facing);
}

uint8_t stage5_c_flame_spread(uint8_t number)
{
    return byte_at(FLAME_SPREADS + number);
}

uint8_t stage5_c_head_faces_player(uint8_t state)
{
    return byte_at(HEAD_FACES_PLAYER + state);
}

uint8_t stage5_c_head_box(uint8_t index, unsigned k)
{
    return byte_at(HEAD_BOXES + index * 4u + k);
}

uint8_t stage5_c_body_speed(uint8_t offset)
{
    return byte_at(BODY_SPEEDS + offset);
}
