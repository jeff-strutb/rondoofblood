/*
 * stage5_shared_tables.c: the tables of the routines zStage 5's objects share (stage5_shared_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_shared_tables.h"

#define MARK_DX 0xB928u
#define GROUP_LISTS 0xBA5Du
#define PHASES 0xBAD5u
#define PHASE_WAITS 0xBAE5u
#define PIECE_PICKS 0xBAF1u
#define STEP_LISTS 0xBB54u
#define NUMBER_LISTS 0xBBE5u
#define EXPIRE_LIST 0xBD63u
#define EXPIRE_BOXES 0xBDA8u
#define THROW_SPEEDS 0xB9A3u
#define TIMER_PAIRS 0xB9B9u
#define ANGLE_PAIRS 0xB9D5u
#define SIDEWAYS_SPEEDS 0xBD32u
#define FACING_LISTS 0xBEFEu
#define DISTANCE_STATES 0xBF57u
#define SPEED_ROWS 0xBFD6u
#define BEAT_SPEEDS 0xC16Fu
#define BEAT_WAITS 0xC173u
#define FACES_PLAYER 0xC293u
#define WALK_LISTS 0xC356u
#define WALK_SPEEDS 0xC35Au
#define HOP_SPEEDS 0xC45Cu
#define PHASE_TIMERS 0xC4CEu
#define LEAP_SPEEDS 0xC569u
#define NEXT_STEP_LIST_B 0xC590u
#define BURST_ROWS 0xC674u
#define BOX_ROW_NUMBERS 0xC6E6u
#define BOX_ROWS 0xC6FFu

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

/* The list a word of a table points at. */
static const uint8_t *list_at(unsigned table, unsigned entry)
{
    return overlay_bytes(word_at(table + entry * 2u));
}

uint8_t stage5_shared_mark_dx(unsigned index)
{
    return byte_at(MARK_DX + index);
}

const uint8_t *stage5_shared_group_list(unsigned side)
{
    return list_at(GROUP_LISTS, side);
}

uint8_t stage5_shared_phase(unsigned index)
{
    return byte_at(PHASES + index);
}

uint8_t stage5_shared_phase_wait(unsigned index)
{
    return byte_at(PHASE_WAITS + index);
}

uint8_t stage5_shared_piece_pick(unsigned bit)
{
    return byte_at(PIECE_PICKS + bit);
}

const uint8_t *stage5_shared_step_list(unsigned entry)
{
    return list_at(STEP_LISTS, entry);
}

const uint8_t *stage5_shared_number_list(unsigned side)
{
    return list_at(NUMBER_LISTS, side);
}

const uint8_t *stage5_shared_expire_list(void)
{
    return overlay_bytes(EXPIRE_LIST);
}

uint8_t stage5_shared_expire_box(unsigned row, unsigned k)
{
    return byte_at(EXPIRE_BOXES + row * 4u + k);
}

uint8_t stage5_shared_throw_speed(unsigned bit)
{
    return byte_at(THROW_SPEEDS + bit);
}

uint8_t stage5_shared_timer_pair(unsigned pair, unsigned k)
{
    return byte_at(TIMER_PAIRS + pair * 2u + k);
}

uint8_t stage5_shared_angle_pair(unsigned pair, unsigned k)
{
    return byte_at(ANGLE_PAIRS + pair * 2u + k);
}

uint8_t stage5_shared_sideways_speed(unsigned facing)
{
    return byte_at(SIDEWAYS_SPEEDS + facing);
}

const uint8_t *stage5_shared_facing_list(unsigned entry)
{
    return list_at(FACING_LISTS, entry);
}

uint8_t stage5_shared_distance_state(unsigned index)
{
    return byte_at(DISTANCE_STATES + index);
}

uint8_t stage5_shared_speed_byte(unsigned row, unsigned k)
{
    return byte_at(SPEED_ROWS + row * 4u + k);
}

uint8_t stage5_shared_beat_speed(unsigned side, unsigned k)
{
    return byte_at(BEAT_SPEEDS + side * 2u + k);
}

uint8_t stage5_shared_beat_wait(unsigned index)
{
    return byte_at(BEAT_WAITS + index);
}

uint8_t stage5_shared_faces_player(unsigned state)
{
    return byte_at(FACES_PLAYER + state);
}

const uint8_t *stage5_shared_walk_list(unsigned entry)
{
    return list_at(WALK_LISTS, entry);
}

uint8_t stage5_shared_walk_speed(unsigned number)
{
    return byte_at(WALK_SPEEDS + number);
}

uint8_t stage5_shared_hop_speed(unsigned number)
{
    return byte_at(HOP_SPEEDS + number);
}

uint8_t stage5_shared_phase_timer(unsigned index)
{
    return byte_at(PHASE_TIMERS + index);
}

uint16_t stage5_shared_leap_speed(unsigned step)
{
    return word_at(LEAP_SPEEDS + step * 2u);
}

const uint8_t *stage5_shared_next_step_list_b(void)
{
    return overlay_bytes(NEXT_STEP_LIST_B);
}

uint8_t stage5_shared_burst_byte(unsigned piece, unsigned k)
{
    return byte_at(BURST_ROWS + piece * 6u + k);
}

uint8_t stage5_shared_box_row(unsigned index)
{
    return byte_at(BOX_ROW_NUMBERS + index);
}

uint8_t stage5_shared_box_byte(unsigned row, unsigned k)
{
    return byte_at(BOX_ROWS + row * 4u + k);
}
