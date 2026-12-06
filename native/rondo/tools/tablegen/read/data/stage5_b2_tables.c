/*
 * stage5_b2_tables.c: the tables of zStage 5's kinds $2B, $2C and $2E (stage5_b2_tables.h), at the addresses the original's code
 * read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage5_b2_tables.h"

#define PULLS 0xC0BCu
#define SLASH_SPEEDS 0xC50Au
#define SLASH_LIST 0xC50Cu
#define LAND_LIST 0xC5BAu
#define HOP_SPEEDS 0xC602u
#define FACES_PLAYER 0xC80Du
#define GRABS 0xC842u
#define HITBOX_ROWS 0xCF4Au
#define HITBOX_BYTES 0xCF61u

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

uint16_t stage5_b2_pull(unsigned side)
{
    return word_at(PULLS + side * 2u);
}

uint8_t stage5_b2_slash_speed(uint8_t number)
{
    return byte_at(SLASH_SPEEDS + number);
}

const uint8_t *stage5_b2_slash_list(void)
{
    return overlay_bytes(SLASH_LIST);
}

const uint8_t *stage5_b2_land_list(void)
{
    return overlay_bytes(LAND_LIST);
}

uint16_t stage5_b2_hop_speed(unsigned side)
{
    return word_at(HOP_SPEEDS + side * 2u);
}

uint8_t stage5_b2_faces_player(uint8_t state)
{
    return byte_at(FACES_PLAYER + state);
}

uint8_t stage5_b2_grabs(uint8_t state)
{
    return byte_at(GRABS + state);
}

uint8_t stage5_b2_hitbox_row(uint8_t index)
{
    return byte_at(HITBOX_ROWS + index);
}

uint8_t stage5_b2_hitbox_byte(uint8_t offset, unsigned k)
{
    return byte_at(HITBOX_BYTES + offset + k);
}
