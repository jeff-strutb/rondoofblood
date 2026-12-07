/*
 * stage6_a_tables.c: the readers of zStage 6's first part of the objects' tables (stage6_a_tables.h), over the tables as the game
 * holds them (stage6_a_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one; where the original's index had no bound of its own, the values the callers give (tools/tablegen/gen_stage6_a.c names
 * them), and a reader given another index stops with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage6_a_data.h"
#include "data/stage6_a_tables.h"

#define CARRY_FIRST_FRAME 0x9Cu
#define FOLLOW_FIRST_FRAME 0xADu

/* An index the callers never give: no table of the game holds an entry for it. */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: stage 6 has no %s %u\n", what, index);
        exit(1);
    }
    return index;
}

/* An index past the end of the table the reader reads: the original read the bytes after the table, which are another table's or code;
   no object of the game does (the limit is the table's own extent in the original's overlay, STAGE6_A_* in stage6_a_data.h). */
static unsigned inside(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

/* A list a pick reaches that the tables have none for. */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 6 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

FrameList stage6_a_list(Stage6AList list)
{
    return stage6_a_data.lists[within((unsigned)list, STAGE6_A_LISTS, "routine's")];
}

/* The side the player pushed from: 0 or 1 (stage6_contact_while_player_moves_y stores bit 0 of the side). */
FrameList stage6_side_list(unsigned side)
{
    return stage6_a_data.side_lists[within(side, 2, "side")];
}

FrameList stage6_face_list(unsigned list)
{
    return stage6_a_data.face_lists[within(list, 4, "face")];
}

/* The piece's pick: 0, or one of the picks of the burst's six records. */
FrameList stage6_shard_list(unsigned pick)
{
    return present(stage6_a_data.shard_lists[within(pick, STAGE6_A_SHARD_PICKS, "shard pick")], "shard", pick);
}

FrameList stage6_alternate_list(unsigned round)
{
    return stage6_a_data.alternate_lists[within(round, 2, "round")];
}

/* The list the word at twice the pick plus the set, in a byte, names: the words are at the offsets 0, 2, ... 10, so the offset halved
   indexes them; an odd offset names no word. */
FrameList stage6_throw_list(uint8_t pick, uint8_t set)
{
    unsigned at = (uint8_t)((pick << 1) + set);

    if (at & 1u) {
        fprintf(stderr, "rondo: %s: word offset %u is odd, the table's words are at the even offsets\n", __func__, at);
        exit(1);
    }
    return present(stage6_a_data.throw_lists[inside(at >> 1, STAGE6_A_THROW_LISTS, __func__)], "throw", at);
}

FrameList stage6_group_list(unsigned round)
{
    return stage6_a_data.group_lists[within(round, 2, "round")];
}

FrameList stage6_fall_list(unsigned pick)
{
    return stage6_a_data.fall_lists[within(pick, STAGE6_A_FLAME_PICKS, "fall pick")];
}

FrameList stage6_timed_list(unsigned pick)
{
    return stage6_a_data.timed_lists[within(pick, STAGE6_A_FLAME_PICKS, "flame pick")];
}

Stage6Place stage6_ring_place(unsigned pick)
{
    return stage6_a_data.ring_places[within(pick, 8, "ring place")];
}

uint8_t stage6_last_part_pick(unsigned pick)
{
    return stage6_a_data.last_part_picks[within(pick, 4, "last part pick")];
}

/* The speed of a direction: the original's index is the direction doubled in a byte (X at it, Y at the next byte), so bit 7 of the
   direction is not read (reference object/stage06_calls_c.c:475 `index = (uint8_t)(direction << 1)`; the callers pass the whole direction
   and test its bit 7 themselves). The tables are 128 entries: the high bytes $B0D8 to $B1D7 and the low bytes from $B1D8 are 256 bytes each. */
int16_t stage6_direction_speed_x(uint8_t direction)
{
    return stage6_a_data.direction_speeds_x[direction & 0x7Fu];
}

int16_t stage6_direction_speed_y(uint8_t direction)
{
    return stage6_a_data.direction_speeds_y[direction & 0x7Fu];
}

uint8_t stage6_direction_round(unsigned bit)
{
    return stage6_a_data.direction_rounds[within(bit, 2, "direction bit")];
}

int16_t stage6_drop_speed(unsigned facing)
{
    return stage6_a_data.drop_speeds[within(facing, 2, "facing")];
}

uint16_t stage6_level_y_step(unsigned step)
{
    return stage6_a_data.level_y_steps[within(step, 4, "level step")];
}

int16_t stage6_start_speed(uint8_t arg)
{
    return stage6_a_data.start_speeds[inside(arg, STAGE6_A_START_SPEEDS, __func__)];
}

uint8_t stage6_light_frame(uint8_t arg)
{
    return stage6_a_data.light_frames[inside(arg, STAGE6_A_LIGHT_FRAMES, __func__)];
}

uint8_t stage6_light_frame_wait(uint8_t arg)
{
    return stage6_a_data.light_frame_waits[inside(arg, STAGE6_A_LIGHT_FRAME_WAITS, __func__)];
}

uint8_t stage6_light_wait(uint8_t arg)
{
    return stage6_a_data.light_waits[inside(arg, STAGE6_A_LIGHT_WAITS, __func__)];
}

uint8_t stage6_light_become_kind(uint8_t arg)
{
    return stage6_a_data.light_become_kinds[inside(arg, STAGE6_A_LIGHT_KINDS, __func__)];
}

/* Four bytes at twice the argument in the original: the one box. */
Stage6HitBox stage6_light_box(uint8_t arg)
{
    return stage6_a_data.light_boxes[inside(arg, STAGE6_A_LIGHT_BOXES, __func__)];
}

uint8_t stage6_arc_frame(uint8_t pick)
{
    return stage6_a_data.arc_frames[inside(pick, STAGE6_A_ARC_FRAMES, __func__)];
}

/* A word at the pick doubled in the original. */
int16_t stage6_arc_speed_x(uint8_t pick)
{
    return stage6_a_data.arc_speeds_x[inside(pick, STAGE6_A_ARC_SPEEDS, __func__)];
}

int16_t stage6_arc_speed_y(uint8_t pick)
{
    return stage6_a_data.arc_speeds_y[inside(pick, STAGE6_A_ARC_SPEEDS, __func__)];
}

Stage6Point stage6_steer_point(unsigned point)
{
    return stage6_a_data.steer_points[within(point, 16, "steer point")];
}

uint8_t stage6_flip_by_side(unsigned side)
{
    return stage6_a_data.flip_by_side[within(side, 2, "side")];
}

uint8_t stage6_random_kind(unsigned pick)
{
    return stage6_a_data.random_kinds[within(pick, 8, "random kind")];
}

uint8_t stage6_action_by_distance(unsigned band)
{
    return stage6_a_data.actions_by_distance[within(band, 16, "distance band")];
}

uint8_t stage6_fall_frame(unsigned rising)
{
    return stage6_a_data.fall_frames[within(rising, 2, "fall frame")];
}

Stage6Shard stage6_burst_shard(unsigned number)
{
    return stage6_a_data.burst_shards[within(number, 6, "burst shard")];
}

int16_t stage6_leap_speed(unsigned band)
{
    return stage6_a_data.leap_speeds[within(band, 8, "leap band")];
}

uint8_t stage6_throw_pick(unsigned pick)
{
    return stage6_a_data.throw_picks[within(pick, 16, "throw pick")];
}

uint8_t stage6_throw_repeats(unsigned index)
{
    return stage6_a_data.throw_repeats[within(index, STAGE6_A_THROW_REPEATS, "throw repeats")];
}

uint8_t stage6_throw_set(unsigned round)
{
    return stage6_a_data.throw_sets[within(round, 2, "round")];
}

uint8_t stage6_thrown_kind(unsigned pick)
{
    return stage6_a_data.thrown_kinds[within(pick, STAGE6_A_THROW_PICKS, "thrown kind pick")];
}

/* A flight's speeds: four bytes (X low, X high, Y low, Y high), two entries for each pick, one for each facing. */
int16_t stage6_flight_speed_x(uint8_t pick, unsigned facing)
{
    return stage6_a_data.flight_speeds[within(pick, 2, "flight pick") * 2u + within(facing, 2, "facing")].vx;
}

int16_t stage6_flight_speed_y(uint8_t pick, unsigned facing)
{
    return stage6_a_data.flight_speeds[within(pick, 2, "flight pick") * 2u + within(facing, 2, "facing")].vy;
}

int16_t stage6_shot_speed(unsigned facing)
{
    return stage6_a_data.shot_speeds[within(facing, 2, "facing")];
}

int8_t stage6_carry_offset_x(uint8_t frame)
{
    return stage6_a_data.carry_offsets_x[inside((uint8_t)(frame - CARRY_FIRST_FRAME), STAGE6_A_CARRY_OFFSETS, __func__)];
}

int8_t stage6_carry_offset_y(uint8_t frame)
{
    return stage6_a_data.carry_offsets_y[inside((uint8_t)(frame - CARRY_FIRST_FRAME), STAGE6_A_CARRY_OFFSETS, __func__)];
}

uint8_t stage6_drop_kind(uint8_t item)
{
    return stage6_a_data.drop_kinds[inside(item, STAGE6_A_DROP_KINDS, __func__)];
}

/* Two bytes a facing and four bytes a row, in a byte. */
int16_t stage6_walk_speed(uint8_t row, unsigned facing)
{
    return stage6_a_data.walk_speeds[within(row, 4, "walk row") * 2u + within(facing, 2, "facing")];
}

int16_t stage6_jump_speed_x(unsigned pick)
{
    return stage6_a_data.jump_speeds[within(pick, 4, "jump pick")].vx;
}

int16_t stage6_jump_speed_y(unsigned pick)
{
    return stage6_a_data.jump_speeds[within(pick, 4, "jump pick")].vy;
}

uint8_t stage6_faces_player_in_state(uint8_t state)
{
    return stage6_a_data.faces_player_in_state[inside(state, STAGE6_A_FACES_PLAYER_STATES, __func__)];
}

int16_t stage6_bounce_speed(unsigned side)
{
    return stage6_a_data.bounce_speeds[within(side, 2, "side")];
}

uint8_t stage6_round_wait(unsigned round)
{
    return stage6_a_data.round_waits[within(round, 4, "round")];
}

int16_t stage6_leap_facing_speed(unsigned facing)
{
    return stage6_a_data.leap_facing_speeds[within(facing, 2, "facing")];
}

int16_t stage6_hop_first_speed(unsigned facing)
{
    return stage6_a_data.hop_first_speeds[within(facing, 2, "facing")];
}

int16_t stage6_hop_speed(unsigned band)
{
    return stage6_a_data.hop_speeds[within(band, 8, "hop band")];
}

/* Four bytes a frame at four times (frame less $AD) in the original. */
Stage6HitBox stage6_follow_box(uint8_t frame)
{
    return stage6_a_data.follow_boxes[inside((uint8_t)(frame - FOLLOW_FIRST_FRAME), STAGE6_A_FOLLOW_BOXES, __func__)];
}

/* Two bytes a frame at twice (frame less $AD) in the original. */
int16_t stage6_hand_offset_x(uint8_t frame)
{
    return stage6_a_data.hand_offsets_x[inside((uint8_t)(frame - FOLLOW_FIRST_FRAME), STAGE6_A_HAND_OFFSETS, __func__)];
}

int16_t stage6_hand_offset_y(uint8_t frame)
{
    return stage6_a_data.hand_offsets_y[inside((uint8_t)(frame - FOLLOW_FIRST_FRAME), STAGE6_A_HAND_OFFSETS, __func__)];
}

int16_t stage6_bounce_rest_speed(unsigned bounce)
{
    return stage6_a_data.bounce_rest_speeds[within(bounce, STAGE6_A_BOUNCE_REST_SPEEDS, "bounce")];
}

TileWord stage6_wipe_block(unsigned block)
{
    return stage6_a_data.wipe_blocks[within(block, STAGE6_A_WIPE_BLOCKS, "wipe block")];
}
