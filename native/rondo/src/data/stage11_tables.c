/*
 * stage11_tables.c: the readers of stage 11's objects' overlay tables (stage11_tables.h), over the tables as the game holds them
 * (stage11_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include "data/stage11_data.h"
#include "data/stage11_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

/* A list the bat does not step: an entry the code does not name (0, 1, 2 and 4 are the ones it steps). */
FrameList stage11_bat_list(unsigned entry)
{
    FrameList list = stage11_data.bat_lists[fault_index("stage11_bat_list", "bat list", entry, STAGE11_BAT_LISTS)];

    if (!list) {
        fault("stage11_bat_list", "bat list", entry, STAGE11_BAT_LISTS);
        list = no_list;
    }
    return list;
}

int16_t stage11_bat_charge_x(unsigned facing)
{
    return stage11_data.bat_charge_x[fault_index("stage11_bat_charge_x", "index", facing, 2u)];
}

/* The original masks the distance sum inside the picking helper,
 * `y = sum & 0x0F` (include/enemy_objects.h:905, pick_state_by_distance, called
 * from object/enemies_stage0b_temp.c:1236 with the table at $B663); the caller
 * passes the whole sum. */
uint8_t stage11_bat_state_by_distance(unsigned sum)
{
    return stage11_data.bat_state_by_distance[sum & 0x0Fu];
}

/* Four bytes a row, work_i 0 to 15 ($B6E2 to $B722). */
Stage11Speed stage11_bat_pick_speed(unsigned row)
{
    return stage11_data.bat_pick_speeds[fault_index("stage11_bat_pick_speed", "index", row, 16u)];
}

int16_t stage11_bat_pull(unsigned side)
{
    return stage11_data.bat_pulls[data_index(side, 2u, __func__)];
}

int16_t stage11_bat_walk_speed(unsigned side)
{
    return stage11_data.bat_walk_speeds[data_index(side, 2u, __func__)];
}

uint8_t stage11_bat_walk_timer(unsigned pick)
{
    return stage11_data.bat_walk_timers[data_index(pick, 8u, __func__)];
}

Stage11BatBurst stage11_bat_piece(unsigned piece)
{
    return stage11_data.bat_pieces[fault_index("stage11_bat_piece", "bat piece", piece, STAGE11_BAT_PIECES)];
}

/* The row the leader's frame less $29 gives, held to $13. */
Stage11Box stage11_follow_box(unsigned row)
{
    return stage11_data.follow_boxes[fault_index("stage11_follow_box", "following box", row, STAGE11_FOLLOW_ROWS)];
}

uint8_t stage11_fall_frame(unsigned picture)
{
    return stage11_data.fall_frames[fault_index("stage11_fall_frame", "index", picture, 5u)];
}

int16_t stage11_spin_speed(unsigned facing)
{
    return stage11_data.spin_speeds[fault_index("stage11_spin_speed", "index", facing, 2u)];
}

FrameList stage11_spin_list(void)
{
    return stage11_data.spin_list;
}

/* The row of four bytes at the frame less $2C (PlayD7B2HitBoxByFrame117F, @routine 117F:780, stage0b_objects_c.c:2062-2075). The reference
   declares the table for frames $2C to $33 ($D966 to $D986), but the list at $D7B2 gives frames to $35 and the original reads on: the
   frames $34 and $35 read the two rows at $D986 to $D98E (spin_boxes_past), where the next routine's code begins. Beyond them a
   fault, and the first of those two rows. */
Stage11Box stage11_spin_box(unsigned row)
{
    unsigned own = sizeof stage11_data.spin_boxes / sizeof stage11_data.spin_boxes[0];

    if (row < own)
        return stage11_data.spin_boxes[row];
    return stage11_data.spin_boxes_past[fault_index("stage11_spin_box", "the part past the table", row - own, sizeof stage11_data.spin_boxes_past / sizeof stage11_data.spin_boxes_past[0])];
}

Stage11Box stage11_arm_box(unsigned row)
{
    return stage11_data.arm_boxes[fault_index("stage11_arm_box", "arm box", row, STAGE11_ARM_ROWS)];
}

uint8_t stage11_copy_byte(unsigned index)
{
    return stage11_data.copy_rows[fault_index("stage11_copy_byte", "copied byte", index, STAGE11_COPY_BYTES)];
}

/* A word at the facing. */
int16_t stage11_launch_speed(unsigned facing)
{
    return stage11_data.launch_speeds[fault_index("stage11_launch_speed", "index", facing, 2u)];
}

FrameList stage11_launch_list(void)
{
    return stage11_data.launch_list;
}

FrameList stage11_pass_list(void)
{
    return stage11_data.pass_list;
}

Stage11Box stage11_shield_box(unsigned row)
{
    return stage11_data.shield_boxes[fault_index("stage11_shield_box", "shield box", row, STAGE11_SHIELD_ROWS)];
}
