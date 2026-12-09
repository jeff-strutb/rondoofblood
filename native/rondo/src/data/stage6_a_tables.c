/*
 * stage6_a_tables.c: the readers of zStage 6's first part of the objects' tables (stage6_a_tables.h), over the tables as the game
 * holds them (stage6_a_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one; where the original's index had no bound of its own, the values the callers give (tools/tablegen/gen_stage6_a.c names
 * them), and a reader given another index takes it as a fault (system/fault.h) and reads the table's first entry.
 */
#include "data/stage6_a_data.h"
#include "data/stage6_a_tables.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

#define CARRY_FIRST_FRAME 0x9Cu
#define FOLLOW_FIRST_FRAME 0xADu

FrameList stage6_a_list(Stage6AList list)
{
    return stage6_a_data.lists[fault_index("stage6_a_list", "list", (unsigned)list, STAGE6_A_LISTS)];
}

/* The side the player pushed from: 0 or 1 (stage6_contact_while_player_moves_y stores bit 0 of the side). */
FrameList stage6_side_list(unsigned side)
{
    return stage6_a_data.side_lists[fault_index("stage6_side_list", "side", side, 2)];
}

FrameList stage6_face_list(unsigned list)
{
    return stage6_a_data.face_lists[fault_index("stage6_face_list", "face", list, 4)];
}

/* The piece's pick: 0, or one of the picks of the burst's six records. */
FrameList stage6_shard_list(unsigned pick)
{
    FrameList found = stage6_a_data.shard_lists[fault_index("stage6_shard_list", "shard pick", pick, STAGE6_A_SHARD_PICKS)];

    if (!found) {
        fault("stage6_shard_list", "shard list", pick, STAGE6_A_SHARD_PICKS);
        found = no_list;
    }
    return found;
}

FrameList stage6_alternate_list(unsigned round)
{
    return stage6_a_data.alternate_lists[fault_index("stage6_alternate_list", "round", round, 2)];
}

/* The list the word at twice the pick plus the set, in a byte, names: the words are at the offsets 0, 2, ... 10, so the offset halved
   indexes them; an odd offset names no word. */
FrameList stage6_throw_list(uint8_t pick, uint8_t set)
{
    unsigned at = (uint8_t)((pick << 1) + set);
    FrameList found;

    if (at & 1u) {                      /* no word: the empty list */
        fault("stage6_throw_list", "word offset (odd)", at, STAGE6_A_THROW_LISTS * 2u);
        return no_list;
    }
    found = stage6_a_data.throw_lists[fault_index("stage6_throw_list", "word offset halved", at >> 1, STAGE6_A_THROW_LISTS)];
    if (!found) {
        fault("stage6_throw_list", "throw list", at >> 1, STAGE6_A_THROW_LISTS);
        found = no_list;
    }
    return found;
}

FrameList stage6_group_list(unsigned round)
{
    return stage6_a_data.group_lists[fault_index("stage6_group_list", "round", round, 2)];
}

FrameList stage6_fall_list(unsigned pick)
{
    return stage6_a_data.fall_lists[fault_index("stage6_fall_list", "fall pick", pick, STAGE6_A_FLAME_PICKS)];
}

FrameList stage6_timed_list(unsigned pick)
{
    return stage6_a_data.timed_lists[fault_index("stage6_timed_list", "flame pick", pick, STAGE6_A_FLAME_PICKS)];
}

Stage6Place stage6_ring_place(unsigned pick)
{
    return stage6_a_data.ring_places[fault_index("stage6_ring_place", "ring place", pick, 8)];
}

uint8_t stage6_last_part_pick(unsigned pick)
{
    return stage6_a_data.last_part_picks[fault_index("stage6_last_part_pick", "last part pick", pick, 4)];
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
    return stage6_a_data.direction_rounds[fault_index("stage6_direction_round", "direction bit", bit, 2)];
}

int16_t stage6_drop_speed(unsigned facing)
{
    return stage6_a_data.drop_speeds[fault_index("stage6_drop_speed", "facing", facing, 2)];
}

uint16_t stage6_level_y_step(unsigned step)
{
    return stage6_a_data.level_y_steps[fault_index("stage6_level_y_step", "level step", step, 4)];
}

int16_t stage6_start_speed(uint8_t arg)
{
    return stage6_a_data.start_speeds[fault_index("stage6_start_speed", "index", arg, STAGE6_A_START_SPEEDS)];
}

uint8_t stage6_light_frame(uint8_t arg)
{
    return stage6_a_data.light_frames[fault_index("stage6_light_frame", "index", arg, STAGE6_A_LIGHT_FRAMES)];
}

uint8_t stage6_light_frame_wait(uint8_t arg)
{
    return stage6_a_data.light_frame_waits[fault_index("stage6_light_frame_wait", "index", arg, STAGE6_A_LIGHT_FRAME_WAITS)];
}

uint8_t stage6_light_wait(uint8_t arg)
{
    return stage6_a_data.light_waits[fault_index("stage6_light_wait", "index", arg, STAGE6_A_LIGHT_WAITS)];
}

uint8_t stage6_light_become_kind(uint8_t arg)
{
    return stage6_a_data.light_become_kinds[fault_index("stage6_light_become_kind", "index", arg, STAGE6_A_LIGHT_KINDS)];
}

/* Four bytes at twice the argument in the original: the one box. */
Stage6HitBox stage6_light_box(uint8_t arg)
{
    return stage6_a_data.light_boxes[fault_index("stage6_light_box", "index", arg, STAGE6_A_LIGHT_BOXES)];
}

uint8_t stage6_arc_frame(uint8_t pick)
{
    return stage6_a_data.arc_frames[fault_index("stage6_arc_frame", "index", pick, STAGE6_A_ARC_FRAMES)];
}

/* A word at the pick doubled in the original. */
int16_t stage6_arc_speed_x(uint8_t pick)
{
    return stage6_a_data.arc_speeds_x[fault_index("stage6_arc_speed_x", "index", pick, STAGE6_A_ARC_SPEEDS)];
}

int16_t stage6_arc_speed_y(uint8_t pick)
{
    return stage6_a_data.arc_speeds_y[fault_index("stage6_arc_speed_y", "index", pick, STAGE6_A_ARC_SPEEDS)];
}

Stage6Point stage6_steer_point(unsigned point)
{
    return stage6_a_data.steer_points[fault_index("stage6_steer_point", "steer point", point, 16)];
}

uint8_t stage6_flip_by_side(unsigned side)
{
    return stage6_a_data.flip_by_side[fault_index("stage6_flip_by_side", "side", side, 2)];
}

uint8_t stage6_random_kind(unsigned pick)
{
    return stage6_a_data.random_kinds[fault_index("stage6_random_kind", "random kind", pick, 8)];
}

uint8_t stage6_action_by_distance(unsigned band)
{
    return stage6_a_data.actions_by_distance[fault_index("stage6_action_by_distance", "distance band", band, 16)];
}

uint8_t stage6_fall_frame(unsigned rising)
{
    return stage6_a_data.fall_frames[fault_index("stage6_fall_frame", "fall frame", rising, 2)];
}

Stage6Shard stage6_burst_shard(unsigned number)
{
    return stage6_a_data.burst_shards[fault_index("stage6_burst_shard", "burst shard", number, 6)];
}

int16_t stage6_leap_speed(unsigned band)
{
    return stage6_a_data.leap_speeds[fault_index("stage6_leap_speed", "leap band", band, 8)];
}

uint8_t stage6_throw_pick(unsigned pick)
{
    return stage6_a_data.throw_picks[fault_index("stage6_throw_pick", "throw pick", pick, 16)];
}

uint8_t stage6_throw_repeats(unsigned index)
{
    return stage6_a_data.throw_repeats[fault_index("stage6_throw_repeats", "throw repeats", index, STAGE6_A_THROW_REPEATS)];
}

uint8_t stage6_throw_set(unsigned round)
{
    return stage6_a_data.throw_sets[fault_index("stage6_throw_set", "round", round, 2)];
}

uint8_t stage6_thrown_kind(unsigned pick)
{
    return stage6_a_data.thrown_kinds[fault_index("stage6_thrown_kind", "thrown kind pick", pick, STAGE6_A_THROW_PICKS)];
}

/* A flight's speeds: four bytes (X low, X high, Y low, Y high), two entries for each pick, one for each facing. */
int16_t stage6_flight_speed_x(uint8_t pick, unsigned facing)
{
    return stage6_a_data.flight_speeds[fault_index("stage6_flight_speed_x", "flight pick", pick, 2) * 2u + fault_index("stage6_flight_speed_x", "facing", facing, 2)].vx;
}

int16_t stage6_flight_speed_y(uint8_t pick, unsigned facing)
{
    return stage6_a_data.flight_speeds[fault_index("stage6_flight_speed_y", "flight pick", pick, 2) * 2u + fault_index("stage6_flight_speed_y", "facing", facing, 2)].vy;
}

int16_t stage6_shot_speed(unsigned facing)
{
    return stage6_a_data.shot_speeds[fault_index("stage6_shot_speed", "facing", facing, 2)];
}

int8_t stage6_carry_offset_x(uint8_t frame)
{
    return stage6_a_data.carry_offsets_x[fault_index("stage6_carry_offset_x", "index", (uint8_t)(frame - CARRY_FIRST_FRAME), STAGE6_A_CARRY_OFFSETS)];
}

int8_t stage6_carry_offset_y(uint8_t frame)
{
    return stage6_a_data.carry_offsets_y[fault_index("stage6_carry_offset_y", "index", (uint8_t)(frame - CARRY_FIRST_FRAME), STAGE6_A_CARRY_OFFSETS)];
}

uint8_t stage6_drop_kind(uint8_t item)
{
    return stage6_a_data.drop_kinds[fault_index("stage6_drop_kind", "index", item, STAGE6_A_DROP_KINDS)];
}

/* Two bytes a facing and four bytes a row, in a byte. */
int16_t stage6_walk_speed(uint8_t row, unsigned facing)
{
    return stage6_a_data.walk_speeds[fault_index("stage6_walk_speed", "walk row", row, 4) * 2u + fault_index("stage6_walk_speed", "facing", facing, 2)];
}

int16_t stage6_jump_speed_x(unsigned pick)
{
    return stage6_a_data.jump_speeds[fault_index("stage6_jump_speed_x", "jump pick", pick, 4)].vx;
}

int16_t stage6_jump_speed_y(unsigned pick)
{
    return stage6_a_data.jump_speeds[fault_index("stage6_jump_speed_y", "jump pick", pick, 4)].vy;
}

uint8_t stage6_faces_player_in_state(uint8_t state)
{
    return stage6_a_data.faces_player_in_state[fault_index("stage6_faces_player_in_state", "index", state, STAGE6_A_FACES_PLAYER_STATES)];
}

int16_t stage6_bounce_speed(unsigned side)
{
    return stage6_a_data.bounce_speeds[fault_index("stage6_bounce_speed", "side", side, 2)];
}

uint8_t stage6_round_wait(unsigned round)
{
    return stage6_a_data.round_waits[fault_index("stage6_round_wait", "round", round, 4)];
}

int16_t stage6_leap_facing_speed(unsigned facing)
{
    return stage6_a_data.leap_facing_speeds[fault_index("stage6_leap_facing_speed", "facing", facing, 2)];
}

int16_t stage6_hop_first_speed(unsigned facing)
{
    return stage6_a_data.hop_first_speeds[fault_index("stage6_hop_first_speed", "facing", facing, 2)];
}

int16_t stage6_hop_speed(unsigned band)
{
    return stage6_a_data.hop_speeds[fault_index("stage6_hop_speed", "hop band", band, 8)];
}

/* Four bytes a frame at four times (frame less $AD) in the original. */
Stage6HitBox stage6_follow_box(uint8_t frame)
{
    return stage6_a_data.follow_boxes[fault_index("stage6_follow_box", "index", (uint8_t)(frame - FOLLOW_FIRST_FRAME), STAGE6_A_FOLLOW_BOXES)];
}

/* Two bytes a frame at twice (frame less $AD) in the original. */
int16_t stage6_hand_offset_x(uint8_t frame)
{
    return stage6_a_data.hand_offsets_x[fault_index("stage6_hand_offset_x", "index", (uint8_t)(frame - FOLLOW_FIRST_FRAME), STAGE6_A_HAND_OFFSETS)];
}

int16_t stage6_hand_offset_y(uint8_t frame)
{
    return stage6_a_data.hand_offsets_y[fault_index("stage6_hand_offset_y", "index", (uint8_t)(frame - FOLLOW_FIRST_FRAME), STAGE6_A_HAND_OFFSETS)];
}

int16_t stage6_bounce_rest_speed(unsigned bounce)
{
    return stage6_a_data.bounce_rest_speeds[fault_index("stage6_bounce_rest_speed", "bounce", bounce, STAGE6_A_BOUNCE_REST_SPEEDS)];
}

TileWord stage6_wipe_block(unsigned block)
{
    return stage6_a_data.wipe_blocks[fault_index("stage6_wipe_block", "wipe block", block, STAGE6_A_WIPE_BLOCKS)];
}
