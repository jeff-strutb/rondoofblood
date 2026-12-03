/*
 * stage5_e_tables.c: the tables of zStage 5's objects of stage05_objects_e (stage5_e_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_e_tables.h"

#define MINION_KINDS 0xD86Du
#define SPLASH_LIST 0xD904u
#define SPLASH_DX 0xD925u
#define TRAIL_LIST 0xD963u
#define TRAIL_OFFSETS 0xD98Cu
#define DRIFT_LIST 0xDB15u
#define DRIFT_ENDS 0xDB1Eu
#define FISH_YS 0xDD3Eu
#define FISH_XS 0xDD42u
#define FISH_FLIGHT_LIST 0xDDADu
#define FISH_SINK_LIST 0xDDD9u

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

uint8_t stage5_minion_kind(uint8_t pick)
{
    return byte_at(MINION_KINDS + pick);
}

const uint8_t *stage5_splash_list(void)
{
    return overlay_bytes(SPLASH_LIST);
}

uint8_t stage5_splash_dx(uint8_t row)
{
    return byte_at(SPLASH_DX + row);
}

const uint8_t *stage5_trail_list(void)
{
    return overlay_bytes(TRAIL_LIST);
}

uint8_t stage5_trail_offset(uint8_t row, unsigned k)
{
    return byte_at(TRAIL_OFFSETS + row + k);
}

const uint8_t *stage5_drift_list(void)
{
    return overlay_bytes(DRIFT_LIST);
}

uint8_t stage5_drift_end_frame(uint8_t start_arg)
{
    return byte_at(DRIFT_ENDS + start_arg);
}

uint8_t stage5_fish_y(uint8_t pick)
{
    return byte_at(FISH_YS + pick);
}

uint8_t stage5_fish_x(uint8_t pick)
{
    return byte_at(FISH_XS + pick);
}

const uint8_t *stage5_fish_flight_list(void)
{
    return overlay_bytes(FISH_FLIGHT_LIST);
}

const uint8_t *stage5_fish_sink_list(void)
{
    return overlay_bytes(FISH_SINK_LIST);
}
