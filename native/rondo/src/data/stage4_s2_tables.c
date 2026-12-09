/*
 * stage4_s2_tables.c: the readers of stage 4's second slice's tables (stage4_s2_tables.h), over the tables as the game holds them
 * (stage4_s2_data.h, written by tools/tablegen). A row a reader takes is the byte the original's caller computed (doubled for a
 * table of words); the reader gives the entry that byte names, for every value the callers can pass.
 */
#include "data/stage4_s2_data.h"
#include "data/stage4_s2_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

#define ENTRIES(table) (sizeof(table) / sizeof((table)[0]))

uint16_t stage4_shot_level_speed(uint8_t number)
{
    return stage4_s2_data.shot_level_speeds[data_index(number, 2u, __func__)];
}

/* The word of the distance's 32-pixel step; the distance is a byte, so eight. */
uint16_t stage4_shot_hop_speed(unsigned step)
{
    return stage4_s2_data.shot_hop_speeds[fault_index("stage4_shot_hop_speed", "index", step, ENTRIES(stage4_s2_data.shot_hop_speeds))];
}

Stage4Speed stage4_shot_start(unsigned number)
{
    return stage4_s2_data.shot_starts[data_index(number, 3u, __func__)];
}

FrameList stage4_shot_list(void)
{
    return stage4_s2_data.shot_list;
}

Stage4Steer stage4_steer(unsigned row)
{
    return stage4_s2_data.steers[data_index(row, 2u, __func__)];
}

int16_t stage4_leap_vx(uint8_t facing)
{
    return stage4_s2_data.leap_vxs[data_index(facing, 2u, __func__)];
}

uint16_t stage4_boss_place(unsigned entry)
{
    return stage4_s2_data.boss_places[fault_index("stage4_boss_place", "index", entry, ENTRIES(stage4_s2_data.boss_places))];
}

FrameList stage4_circle_list(void)
{
    return stage4_s2_data.circle_list;
}

uint8_t stage4_spark_time(uint8_t index)
{
    return stage4_s2_data.spark_times[data_index(index, 16u, __func__)];
}

int16_t stage4_spark_vx(uint8_t index)
{
    return stage4_s2_data.spark_vxs[data_index(index, 16u, __func__)];
}

FrameList stage4_water_list(void)
{
    return stage4_s2_data.water_list;
}

uint16_t stage4_water_level(unsigned entry)
{
    return stage4_s2_data.water_levels[fault_index("stage4_water_level", "index", entry, ENTRIES(stage4_s2_data.water_levels))];
}

uint8_t stage4_tail_bob(uint8_t phase)
{
    return stage4_s2_data.tail_bobs[data_index(phase, 2u, __func__)];
}

uint16_t stage4_tail_speed(unsigned side)
{
    return stage4_s2_data.tail_speeds[fault_index("stage4_tail_speed", "index", side, ENTRIES(stage4_s2_data.tail_speeds))];
}

FrameList stage4_tail_list(void)
{
    return stage4_s2_data.tail_list;
}

FrameList stage4_burning_list(void)
{
    return stage4_s2_data.burning_list;
}

uint16_t stage4_burning_level(unsigned count)
{
    return stage4_s2_data.burning_levels[fault_index("stage4_burning_level", "index", count, ENTRIES(stage4_s2_data.burning_levels))];
}

uint8_t stage4_burning_time(uint8_t index)
{
    return stage4_s2_data.burning_times[index & 7u];
}

Stage4Speed stage4_ember_speed(unsigned row)
{
    return stage4_s2_data.ember_speeds[data_index(row, 8u, __func__)];
}

/* Four waits for each of the two arguments: the wait of the argument's pick (0 to 3). */
uint8_t stage4_spawn_wait(unsigned argument, unsigned pick)
{
    pick = fault_index("stage4_spawn_wait", "pick", pick, 4u);
    return stage4_s2_data.spawn_waits[fault_index("stage4_spawn_wait", "index", argument * 4u + pick, ENTRIES(stage4_s2_data.spawn_waits))];
}

/* Two words for each of the two arguments: the word of the argument's facing (0 or 1). */
uint16_t stage4_enter_place(unsigned argument, unsigned facing)
{
    facing = fault_index("stage4_enter_place", "facing", facing, 2u);
    return stage4_s2_data.enter_places[fault_index("stage4_enter_place", "index", argument * 2u + facing, ENTRIES(stage4_s2_data.enter_places))];
}

uint16_t stage4_walk_speed(unsigned facing)
{
    return stage4_s2_data.walk_speeds[fault_index("stage4_walk_speed", "index", facing, ENTRIES(stage4_s2_data.walk_speeds))];
}

/* The list of the start argument. */
FrameList stage4_walk_list(unsigned argument)
{
    return stage4_s2_data.walk_lists[fault_index("stage4_walk_list", "index", argument, ENTRIES(stage4_s2_data.walk_lists))];
}

FrameList stage4_spark_list(void)
{
    return stage4_s2_data.spark_list;
}

uint16_t stage4_emit_wait(unsigned number)
{
    return stage4_s2_data.emit_waits[fault_index("stage4_emit_wait", "index", number, ENTRIES(stage4_s2_data.emit_waits))];
}

FrameList stage4_step_list(void)
{
    return stage4_s2_data.step_list;
}

uint8_t stage4_chain_power(uint8_t link)
{
    return stage4_s2_data.chain_powers[data_index(link, 6u, __func__)];
}

uint8_t stage4_rider_place(uint8_t argument)
{
    return stage4_s2_data.rider_places[fault_index("stage4_rider_place", "index", argument, ENTRIES(stage4_s2_data.rider_places))];
}

uint16_t stage4_bounce_speed(unsigned bounce)
{
    return stage4_s2_data.bounce_speeds[fault_index("stage4_bounce_speed", "index", bounce, ENTRIES(stage4_s2_data.bounce_speeds))];
}

FrameList stage4_raise_list(void)
{
    return stage4_s2_data.raise_list;
}

FrameList stage4_homing_list(void)
{
    return stage4_s2_data.homing_list;
}

uint8_t stage4_thrower_faces(uint8_t state)
{
    return stage4_s2_data.thrower_faces[data_index(state, 6u, __func__)];
}

uint16_t stage4_thrower_walk_speed(unsigned way)
{
    return stage4_s2_data.thrower_walk_speeds[fault_index("stage4_thrower_walk_speed", "index", way, ENTRIES(stage4_s2_data.thrower_walk_speeds))];
}

FrameList stage4_thrower_walk_list(void)
{
    return stage4_s2_data.thrower_walk_list;
}

/* Eight waits for each of the three numbers: the wait of the number's move (0 to 7). */
uint8_t stage4_thrower_wait(unsigned number, unsigned move)
{
    move = fault_index("stage4_thrower_wait", "move", move, 8u);
    return stage4_s2_data.thrower_waits[fault_index("stage4_thrower_wait", "index", number * 8u + move, ENTRIES(stage4_s2_data.thrower_waits))];
}

/* Sixteen substates for each of the three numbers: the substate of the number's move (0 to 15). */
uint8_t stage4_thrower_move(unsigned number, unsigned move)
{
    move = fault_index("stage4_thrower_move", "move", move, 16u);
    return stage4_s2_data.thrower_moves[fault_index("stage4_thrower_move", "index", number * 16u + move, ENTRIES(stage4_s2_data.thrower_moves))];
}

FrameList stage4_thrower_list(unsigned which)
{
    return stage4_s2_data.thrower_lists[data_index(which, 3u, __func__)];
}

FrameList stage4_thrower_dash_list(void)
{
    return stage4_s2_data.thrower_dash_list;
}

uint16_t stage4_thrower_dash_speed(unsigned facing)
{
    return stage4_s2_data.thrower_dash_speeds[fault_index("stage4_thrower_dash_speed", "index", facing, ENTRIES(stage4_s2_data.thrower_dash_speeds))];
}

uint16_t stage4_thrower_bounce(unsigned bounce)
{
    return stage4_s2_data.thrower_bounces[data_index(bounce, 7u, __func__)];
}

FrameList stage4_thrower_burning_list(void)
{
    return stage4_s2_data.thrower_burning_list;
}

uint8_t stage4_thrower_spark_time(uint8_t index)
{
    return stage4_s2_data.thrower_spark_times[data_index(index, 8u, __func__)];
}

Stage4Speed stage4_thrower_spark_speed(unsigned row)
{
    return stage4_s2_data.thrower_spark_speeds[data_index(row, 8u, __func__)];
}

/* Two bytes a frame at twice the frame less 1, in a byte. */
Stage4Speed stage4_thrower_throw_speed(unsigned frame_less_1)
{
    return stage4_s2_data.thrower_throws[fault_index("stage4_thrower_throw_speed", "index", frame_less_1, ENTRIES(stage4_s2_data.thrower_throws))];
}
