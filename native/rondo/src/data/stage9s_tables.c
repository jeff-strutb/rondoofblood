/*
 * stage9s_tables.c: the readers of stage 9's secret route's objects' tables (stage9s_tables.h), over the tables as the game holds
 * them (stage9s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage9s_data.h"
#include "data/stage9s_tables.h"

/* A list a number reaches that the tables have none for: a number no code of the game gives (tools/tablegen gen_stage9s.c names the
   numbers each table is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 9's secret route has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

/* The word at the number doubled, in a byte. */
FrameList stage9s_list(unsigned index)
{
    return present(stage9s_data.lists[index & 0x7Fu], "kind", index & 0x7Fu);
}

/* The two word tables by the piece doubled, in a byte. */
Stage9sSpeed stage9s_break_speed(unsigned piece) { return stage9s_data.break_speeds[piece & 0x7Fu]; }
uint8_t stage9s_hanging_frame(unsigned arg) { return stage9s_data.hanging_frames[arg & 0xFFu]; }
uint8_t stage9s_hanging_wait(unsigned arg) { return stage9s_data.hanging_waits[arg & 0xFFu]; }
uint8_t stage9s_drop_list(unsigned arg) { return stage9s_data.drop_lists[arg & 0xFFu]; }
uint8_t stage9s_drop_facing(unsigned arg) { return stage9s_data.drop_facings[arg & 0xFFu]; }
int16_t stage9s_drop_step_x(unsigned arg) { return stage9s_data.drop_steps_x[arg & 0xFFu]; }
Stage9sSpeed stage9s_drop_speed(unsigned arg) { return stage9s_data.drop_speeds[arg & 0x7Fu]; }
int16_t stage9s_drop_spark_vx(unsigned arg) { return stage9s_data.drop_spark_vxs[arg & 0xFFu]; }
uint8_t stage9s_shard_frame(unsigned arg) { return stage9s_data.shard_frames[arg & 0xFFu]; }
int16_t stage9s_shard_step_x(unsigned arg) { return stage9s_data.shard_steps_x[arg & 0xFFu]; }
int16_t stage9s_shard_step_y(unsigned arg) { return stage9s_data.shard_steps_y[arg & 0xFFu]; }
Stage9sSpeed stage9s_shard_speed(unsigned arg) { return stage9s_data.shard_speeds[arg & 0x7Fu]; }
uint8_t stage9s_piece_frame(unsigned arg) { return stage9s_data.piece_frames[arg & 0xFFu]; }
Stage9sSpeed stage9s_piece_speed(unsigned arg) { return stage9s_data.piece_speeds[arg & 0x7Fu]; }
uint8_t stage9s_piece_floor(unsigned arg) { return stage9s_data.piece_floors[arg & 0xFFu]; }
Stage9sSpeed stage9s_rising_speed(unsigned pick) { return stage9s_data.rising_speeds[pick & 3u]; }

FrameList stage9s_boss_list(unsigned index)
{
    return present(stage9s_data.boss_lists[index & 0x7Fu], "boss", index & 0x7Fu);
}

uint8_t stage9s_boss_hittable(unsigned state) { return stage9s_data.boss_hittable[state & 0xFFu]; }
Stage9sBox stage9s_boss_box(uint8_t frame) { return stage9s_data.boss_boxes[frame]; }
uint8_t stage9s_boss_turns_at(uint8_t step) { return stage9s_data.boss_turns[step]; }

/* A word at the byte offset the index gives (a byte), so an odd offset reads across two words. */
int16_t stage9s_boss_wall_dx(unsigned index) { return stage9s_data.boss_wall_dx[index & 0xFFu]; }
int16_t stage9s_boss_hop_vx(unsigned band) { return stage9s_data.boss_hop_vx[band & 3u]; }
int16_t stage9s_boss_throw_slowing(unsigned facing_left) { return stage9s_data.boss_throw_slowing[facing_left & 0x7Fu]; }
int16_t stage9s_boss_lunge_slowing(unsigned facing_left) { return stage9s_data.boss_lunge_slowing[facing_left & 0x7Fu]; }
int16_t stage9s_boss_hurt_slowing(unsigned facing_left) { return stage9s_data.boss_hurt_slowing[facing_left & 0x7Fu]; }
