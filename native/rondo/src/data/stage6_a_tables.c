/*
 * stage6_a_tables.c: the tables of zStage 6's first part of the objects' overlay (stage6_a_tables.h), at the addresses the
 * original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/object_tables.h"
#include "data/stage6_a_tables.h"

#define SIDE_LISTS 0xB489u
#define FACE_LISTS 0xC983u
#define SHARD_LISTS 0xCC38u
#define ALTERNATE_LISTS 0xCE6Eu
#define THROW_LISTS 0xCF65u
#define GROUP_LISTS 0xCFF6u
#define FALL_LISTS 0xD0E2u
#define TIMED_LISTS 0xD209u

#define RING_PLACES 0xAF74u
#define LAST_PART_PICKS 0xAFF5u
#define DIRECTION_SPEEDS_HIGH 0xB0D8u
#define DIRECTION_SPEEDS_LOW 0xB1D8u
#define DIRECTION_ROUNDS 0xB0B5u
#define DROP_SPEEDS 0xB0D6u
#define LEVEL_Y_STEPS 0xB3C8u
#define START_SPEEDS 0xB411u
#define LIGHT_FRAMES 0xB554u
#define LIGHT_WAITS 0xB556u
#define LIGHT_KINDS 0xB557u
#define LIGHT_BOXES 0xB558u
#define ARC_FRAMES 0xB80Fu
#define ARC_SPEEDS_X 0xB812u
#define ARC_SPEEDS_Y 0xB818u

#define STEER_POINTS 0xB950u
#define FLIP_BY_SIDE 0xB9A8u
#define RANDOM_KINDS 0xBA54u
#define ACTIONS_BY_DISTANCE 0xC824u

#define FALL_FRAMES 0xC8F3u
#define BURST_SHARDS 0xCB65u
#define LEAP_SPEEDS 0xCBD0u
#define THROW_PICKS 0xCEE6u
#define THROW_REPEATS 0xCEF6u
#define THROW_SETS 0xCF02u
#define THROWN_KINDS 0xCF46u

#define FLIGHT_SPEEDS 0xD075u
#define SHOT_SPEEDS 0xD143u
#define CARRY_OFFSETS 0xD2A0u
#define DROP_KINDS 0xD328u
#define WALK_SPEEDS 0xD3ACu
#define JUMP_SPEEDS 0xD3FAu
#define FACES_PLAYER 0xD597u
#define BOUNCE_SPEEDS_HIGH 0xD6CAu
#define ROUND_WAITS 0xD7ADu
#define LEAP_FACING_SPEEDS 0xD820u

#define HOP_FIRST_SPEEDS 0xD97Fu
#define HOP_SPEEDS 0xD981u
#define FOLLOW_BOXES 0xDA18u
#define HAND_OFFSETS 0xDB17u
#define BOUNCE_REST_SPEEDS 0xDB85u
#define WIPE_BLOCKS 0xDBDFu

static const uint16_t list_places[] = {
    [STAGE6_A_LIST_FIXED] = 0xB7B8u,
    [STAGE6_A_LIST_STEER] = 0xB94Bu,
    [STAGE6_A_LIST_SPAWN_SOUND] = 0xBA5Cu,
    [STAGE6_A_LIST_BREAK] = 0xBAB4u,
    [STAGE6_A_LIST_BOB] = 0xC6EFu,
    [STAGE6_A_LIST_FACE_UNTIL_NEAR] = 0xC7BEu,
    [STAGE6_A_LIST_LEAP_FLY] = 0xC9B9u,
    [STAGE6_A_LIST_BOXED] = 0xD174u,
    [STAGE6_A_LIST_FACE_WALK] = 0xD3BCu,
    [STAGE6_A_LIST_UNTIL_LANDED] = 0xD42Fu,
    [STAGE6_A_LIST_WALK_RIGHT] = 0xD493u,
    [STAGE6_A_LIST_RISE_FIRST] = 0xD51Fu,
    [STAGE6_A_LIST_FLY_SPAWN] = 0xD528u,
    [STAGE6_A_LIST_MOVE_Y] = 0xD531u,
    [STAGE6_A_LIST_RISE_SECOND] = 0xD66Bu,
    [STAGE6_A_LIST_BOUNCE] = 0xD6CCu,
    [STAGE6_A_LIST_THROW_FRAME] = 0xD77Cu,
    [STAGE6_A_LIST_WAIT_FALL] = 0xD870u,
    [STAGE6_A_LIST_NEXT_ROUND] = 0xD896u,
    [STAGE6_A_LIST_QUARTER] = 0xD8E6u,
    [STAGE6_A_LIST_LAND_WIPE] = 0xD90Du,
    [STAGE6_A_LIST_HOP_FLY] = 0xD9A2u,
    [STAGE6_A_LIST_ARM] = 0xDD22u,
    [STAGE6_A_LIST_TURN_CHASE] = 0xDD89u
};

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

/* The word at `address` as a signed speed (8.8). */
static int16_t speed_at(unsigned address)
{
    return (int16_t)word_at(address);
}

const uint8_t *stage6_a_list(Stage6AList list)
{
    return overlay_bytes(list_places[list]);
}

const uint8_t *stage6_side_list(unsigned side)
{
    return overlay_bytes(word_at(SIDE_LISTS + 2u * side));
}

const uint8_t *stage6_face_list(unsigned list)
{
    return overlay_bytes(word_at(FACE_LISTS + 2u * list));
}

const uint8_t *stage6_shard_list(unsigned pick)
{
    return overlay_bytes(word_at(SHARD_LISTS + 2u * pick));
}

const uint8_t *stage6_alternate_list(unsigned round)
{
    return overlay_bytes(word_at(ALTERNATE_LISTS + 2u * round));
}

const uint8_t *stage6_throw_list(uint8_t pick, uint8_t set)
{
    return overlay_bytes(word_at(THROW_LISTS + (uint8_t)((pick << 1) + set)));
}

const uint8_t *stage6_group_list(unsigned round)
{
    return overlay_bytes(word_at(GROUP_LISTS + 2u * round));
}

const uint8_t *stage6_fall_list(unsigned pick)
{
    return overlay_bytes(word_at(FALL_LISTS + 2u * pick));
}

const uint8_t *stage6_timed_list(unsigned pick)
{
    return overlay_bytes(word_at(TIMED_LISTS + 2u * pick));
}

Stage6Place stage6_ring_place(unsigned pick)
{
    unsigned at = RING_PLACES + 4u * pick;
    Stage6Place place;

    place.x_low = byte_at(at);
    place.y = (uint16_t)(byte_at(at + 1u) << 8 | byte_at(at + 2u));
    place.direction = byte_at(at + 3u);
    return place;
}

uint8_t stage6_last_part_pick(unsigned pick)
{
    return byte_at(LAST_PART_PICKS + pick);
}

/* The speed of a direction: the original's index is the direction doubled in a byte (X at it, Y at the next byte), the high bytes
   in one table and the low bytes in another a page on. */
int16_t stage6_direction_speed_x(uint8_t direction)
{
    unsigned index = (uint8_t)(direction << 1);

    return (int16_t)(byte_at(DIRECTION_SPEEDS_HIGH + index) << 8 | byte_at(DIRECTION_SPEEDS_LOW + index));
}

int16_t stage6_direction_speed_y(uint8_t direction)
{
    unsigned index = (uint8_t)(direction << 1) + 1u;

    return (int16_t)(byte_at(DIRECTION_SPEEDS_HIGH + index) << 8 | byte_at(DIRECTION_SPEEDS_LOW + index));
}

uint8_t stage6_direction_round(unsigned bit)
{
    return byte_at(DIRECTION_ROUNDS + bit);
}

uint8_t stage6_drop_speed(unsigned facing)
{
    return byte_at(DROP_SPEEDS + facing);
}

uint16_t stage6_level_y_step(unsigned step)
{
    return word_at(LEVEL_Y_STEPS + 2u * step);
}

uint8_t stage6_start_speed(uint8_t arg)
{
    return byte_at(START_SPEEDS + arg);
}

uint8_t stage6_light_frame(uint8_t arg)
{
    return byte_at(LIGHT_FRAMES + arg);
}

uint8_t stage6_light_frame_wait(uint8_t arg)
{
    return byte_at(LIGHT_FRAMES + 1u + arg);
}

uint8_t stage6_light_wait(uint8_t arg)
{
    return byte_at(LIGHT_WAITS + arg);
}

uint8_t stage6_light_become_kind(uint8_t arg)
{
    return byte_at(LIGHT_KINDS + arg);
}

Stage6HitBox stage6_light_box(uint8_t arg)
{
    unsigned at = LIGHT_BOXES + (uint8_t)(arg << 1);
    Stage6HitBox box;

    box.half_width = byte_at(at);
    box.half_height = byte_at(at + 1u);
    box.x_offset = byte_at(at + 2u);
    box.y_offset = byte_at(at + 3u);
    return box;
}

uint8_t stage6_arc_frame(uint8_t pick)
{
    return byte_at(ARC_FRAMES + pick);
}

int16_t stage6_arc_speed_x(uint8_t pick)
{
    return speed_at(ARC_SPEEDS_X + (uint8_t)(pick << 1));
}

int16_t stage6_arc_speed_y(uint8_t pick)
{
    return speed_at(ARC_SPEEDS_Y + (uint8_t)(pick << 1));
}

Stage6Point stage6_steer_point(unsigned point)
{
    unsigned at = STEER_POINTS + 4u * point;
    Stage6Point p;

    p.x_offset = speed_at(at);
    p.y_offset = speed_at(at + 2u);
    return p;
}

uint8_t stage6_flip_by_side(unsigned side)
{
    return byte_at(FLIP_BY_SIDE + side);
}

uint8_t stage6_random_kind(unsigned pick)
{
    return byte_at(RANDOM_KINDS + pick);
}

uint8_t stage6_action_by_distance(unsigned band)
{
    return byte_at(ACTIONS_BY_DISTANCE + band);
}

uint8_t stage6_fall_frame(unsigned rising)
{
    return byte_at(FALL_FRAMES + rising);
}

Stage6Shard stage6_burst_shard(unsigned number)
{
    unsigned at = BURST_SHARDS + 8u * number;
    Stage6Shard shard;

    shard.pick = byte_at(at);
    shard.life = byte_at(at + 1u);
    shard.vx = (int16_t)(byte_at(at + 2u) << 8 | byte_at(at + 3u));
    shard.vy = (int16_t)(byte_at(at + 4u) << 8 | byte_at(at + 5u));
    return shard;
}

int16_t stage6_leap_speed(unsigned band)
{
    return speed_at(LEAP_SPEEDS + 2u * band);
}

uint8_t stage6_throw_pick(unsigned pick)
{
    return byte_at(THROW_PICKS + pick);
}

uint8_t stage6_throw_repeats(unsigned index)
{
    return byte_at(THROW_REPEATS + index);
}

uint8_t stage6_throw_set(unsigned round)
{
    return byte_at(THROW_SETS + round);
}

uint8_t stage6_thrown_kind(unsigned pick)
{
    return byte_at(THROWN_KINDS + pick);
}

/* A flight's speeds: four bytes (X low, X high, Y low, Y high), two entries for each pick, one for each facing. */
int16_t stage6_flight_speed_x(uint8_t pick, unsigned facing)
{
    return speed_at(FLIGHT_SPEEDS + (uint8_t)((pick << 3) + (facing << 2)));
}

int16_t stage6_flight_speed_y(uint8_t pick, unsigned facing)
{
    return speed_at(FLIGHT_SPEEDS + (uint8_t)((pick << 3) + (facing << 2)) + 2u);
}

uint8_t stage6_shot_speed(unsigned facing)
{
    return byte_at(SHOT_SPEEDS + facing);
}

uint8_t stage6_carry_offset_x(uint8_t frame)
{
    return byte_at(CARRY_OFFSETS + (uint8_t)((uint8_t)(frame - 0x9Cu) << 1));
}

uint8_t stage6_carry_offset_y(uint8_t frame)
{
    return byte_at(CARRY_OFFSETS + 1u + (uint8_t)((uint8_t)(frame - 0x9Cu) << 1));
}

uint8_t stage6_drop_kind(uint8_t item)
{
    return byte_at(DROP_KINDS + item);
}

int16_t stage6_walk_speed(uint8_t row, unsigned facing)
{
    return speed_at(WALK_SPEEDS + (uint8_t)((row << 2) + (facing << 1)));
}

int16_t stage6_jump_speed_x(unsigned pick)
{
    return speed_at(JUMP_SPEEDS + 4u * pick);
}

int16_t stage6_jump_speed_y(unsigned pick)
{
    return speed_at(JUMP_SPEEDS + 4u * pick + 2u);
}

uint8_t stage6_faces_player_in_state(uint8_t state)
{
    return byte_at(FACES_PLAYER + state);
}

uint8_t stage6_bounce_speed_high(unsigned side)
{
    return byte_at(BOUNCE_SPEEDS_HIGH + side);
}

uint8_t stage6_round_wait(unsigned round)
{
    return byte_at(ROUND_WAITS + round);
}

uint8_t stage6_leap_facing_speed(unsigned facing)
{
    return byte_at(LEAP_FACING_SPEEDS + facing);
}

uint8_t stage6_hop_first_speed(unsigned facing)
{
    return byte_at(HOP_FIRST_SPEEDS + facing);
}

int16_t stage6_hop_speed(unsigned band)
{
    return speed_at(HOP_SPEEDS + 2u * band);
}

Stage6HitBox stage6_follow_box(uint8_t frame)
{
    unsigned at = FOLLOW_BOXES + (uint8_t)((uint8_t)(frame - 0xADu) << 2);
    Stage6HitBox box;

    box.x_offset = byte_at(at);
    box.y_offset = byte_at(at + 1u);
    box.half_width = byte_at(at + 2u);
    box.half_height = byte_at(at + 3u);
    return box;
}

uint8_t stage6_hand_offset_x(uint8_t frame)
{
    return byte_at(HAND_OFFSETS + (uint8_t)((uint8_t)(frame - 0xADu) << 1));
}

uint8_t stage6_hand_offset_y(uint8_t frame)
{
    return byte_at(HAND_OFFSETS + 1u + (uint8_t)((uint8_t)(frame - 0xADu) << 1));
}

int16_t stage6_bounce_rest_speed(unsigned bounce)
{
    return speed_at(BOUNCE_REST_SPEEDS + 2u * bounce);
}

TileWord stage6_wipe_block(unsigned block)
{
    return tile_word_of(word_at(WIPE_BLOCKS + 2u * block));
}
