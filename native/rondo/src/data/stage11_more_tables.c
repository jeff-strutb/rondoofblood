/*
 * stage11_more_tables.c: the readers of stage 11's objects' overlay tables (stage11_more_tables.h) that the kinds of
 * object/stage11_more*.c, stage11_flyer.c and stage11_bank4.c read, and of the stage's bank four tables, over the tables as the game
 * holds them (stage11_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one (a word table by twice the index in a byte: 128 entries), so a reader gives what the original read for every index the
 * game can pass.
 */
#include "data/data_internal.h"
#include "data/stage11_data.h"
#include "data/stage11_more_tables.h"
#include "system/fault.h"

/* ---- kind $25, the flyer ---- */

uint8_t stage11_flyer_wait(unsigned pick) { return stage11_more_data.flyer_waits[pick & 3u]; }

uint16_t stage11_flyer_edge_x(unsigned row, unsigned pick)
{
    return stage11_more_data.flyer_edge_x[fault_index("stage11_flyer_edge_x", "flyer start row", row, STAGE11_FLYER_EDGE_ROWS)][data_index(pick, 8u, __func__)];
}

uint8_t stage11_flyer_edge_y(unsigned pick) { return stage11_more_data.flyer_edge_y[data_index(pick, 4u, __func__)]; }
uint16_t stage11_flyer_weave_wait(unsigned pick) { return stage11_more_data.flyer_weave_waits[data_index(pick, 8u, __func__)]; }
FrameList stage11_flyer_weave_list(void) { return stage11_more_data.flyer_weave_list; }
FrameList stage11_flyer_rise_list(void) { return stage11_more_data.flyer_rise_list; }
FrameList stage11_flyer_walk_list(void) { return stage11_more_data.flyer_walk_list; }
int16_t stage11_flyer_walk_speed(unsigned facing) { return stage11_more_data.flyer_walk_speeds[fault_index("stage11_flyer_walk_speed", "index", facing, 2u)]; }
uint8_t stage11_flyer_choice(unsigned pick) { return stage11_more_data.flyer_choices[data_index(pick, 16u, __func__)]; }
int16_t stage11_flyer_facing_speed(unsigned facing) { return stage11_more_data.flyer_facing_speeds[fault_index("stage11_flyer_facing_speed", "index", facing, 2u)]; }
FrameList stage11_flyer_spit_list(void) { return stage11_more_data.flyer_spit_list; }

int16_t stage11_flyer_bounce_speed(unsigned bounces)
{
    return stage11_more_data.flyer_bounce_speeds[fault_index("stage11_flyer_bounce_speed", "flyer bounce", bounces, 2)];
}

int16_t stage11_flyer_slide_step(unsigned facing) { return stage11_more_data.flyer_slide_steps[fault_index("stage11_flyer_slide_step", "index", facing, 2u)]; }
FrameList stage11_flyer_fall_list(void) { return stage11_more_data.flyer_fall_list; }

/* ---- kinds $26 and $28 (the stage's bank four) ---- */

/* The original masks here: object/enemies_stage0b_temp.c:1356 (the count is masked to its low three bits). */
uint8_t stage11_thrower_piece(unsigned count) { return stage11_more_data.thrower_pieces[count & 7u]; }

uint8_t stage11_thrower_wait(unsigned which)
{
    return stage11_more_data.thrower_waits[fault_index("stage11_thrower_wait", "thrower wait", which, 2)];
}

/* The original masks here: object/enemies_stage0b_temp.c:1855 (the random byte is masked to bit 0). */
Stage11LeaperStart stage11_leaper_start(unsigned angle) { return stage11_more_data.leaper_starts[angle & 1u]; }
uint8_t stage11_leaper_y(unsigned pick) { return stage11_more_data.leaper_y[pick & 3u]; }
FrameList stage11_leaper_list(void) { return stage11_more_data.leaper_list; }
Stage11Speed stage11_leaper_leap(unsigned pick) { return stage11_more_data.leaper_leaps[pick & 7u]; }

/* ---- kind $29, the carrier ---- */

uint16_t stage11_carrier_range(unsigned arg) { return stage11_more_data.carrier_ranges[fault_index("stage11_carrier_range", "index", arg, 8u)]; }
uint16_t stage11_carrier_pace(unsigned arg) { return stage11_more_data.carrier_paces[fault_index("stage11_carrier_pace", "index", arg, 8u)]; }
uint16_t stage11_carrier_target(unsigned direction) { return stage11_more_data.carrier_targets[fault_index("stage11_carrier_target", "index", direction, 2u)]; }
int16_t stage11_carrier_step(unsigned direction) { return stage11_more_data.carrier_steps[fault_index("stage11_carrier_step", "index", direction, 2u)]; }

/* ---- kind $3A ---- */

FrameList stage11_touch_list(unsigned side)
{
    return stage11_more_data.touch_lists[fault_index("stage11_touch_list", "touch list", side, STAGE11_TOUCH_LISTS)];
}

/* ---- kind $32 ---- */

int16_t stage11_leap_speed(unsigned kind) { return stage11_more_data.leap_speeds[fault_index("stage11_leap_speed", "index", kind, 3u)]; }
int16_t stage11_leap_reach(unsigned reach) { return stage11_more_data.leap_reaches[data_index(reach, 8u, __func__)]; }
Stage11Speed stage11_leap_step(unsigned kind) { return stage11_more_data.leap_steps[fault_index("stage11_leap_step", "index", kind, 3u)]; }
FrameList stage11_leap_list(void) { return stage11_more_data.leap_list; }
Stage11Accel stage11_leap_accel(unsigned row) { return stage11_more_data.leap_accels[fault_index("stage11_leap_accel", "index", row, 2u)]; }

/* ---- kinds $33 and $35 ---- */

int16_t stage11_held_speed(unsigned facing) { return stage11_more_data.held_speeds[fault_index("stage11_held_speed", "index", facing, 2u)]; }
int16_t stage11_arm_speed(unsigned facing) { return stage11_more_data.arm_speeds[fault_index("stage11_arm_speed", "index", facing, 2u)]; }

/* ---- kinds $38, $3C and $3E ---- */

FrameList stage11_wave_list(void) { return stage11_more_data.wave_list; }

uint8_t stage11_piece_wait(unsigned piece)
{
    return stage11_more_data.piece_waits[fault_index("stage11_piece_wait", "head piece", piece, STAGE11_SEGMENT_PIECES)];
}

FrameList stage11_home_list(void) { return stage11_more_data.home_list; }
uint8_t stage11_segment_frame(unsigned number) { return stage11_more_data.segment_frames[fault_index("stage11_segment_frame", "index", number, STAGE11_SEGMENT_PIECES)]; }
/* The original masks here: object/calls_b34.c:1133 (the rate is masked to its low two bits). */
uint16_t stage11_segment_rate(unsigned rate) { return stage11_more_data.segment_rates[rate & 3u]; }

/* ---- kind $2B, the walker ---- */

uint8_t stage11_walker_faces(unsigned state) { return stage11_more_data.walker_faces[fault_index("stage11_walker_faces", "index", state, 8u)]; }

FrameList stage11_walker_list(unsigned which)
{
    return stage11_more_data.walker_lists[fault_index("stage11_walker_list", "walker list", which, STAGE11_WALKER_LISTS)];
}

int16_t stage11_walker_speed(unsigned side) { return stage11_more_data.walker_speeds[fault_index("stage11_walker_speed", "index", side, 2u)]; }
int16_t stage11_walker_hop_speed(unsigned facing) { return stage11_more_data.walker_hop_speeds[fault_index("stage11_walker_hop_speed", "index", facing, 2u)]; }
/* The original masks here: object/calls_b6.c:933 (the cycle is masked to its low two bits). */
uint8_t stage11_walker_count(unsigned cycle) { return stage11_more_data.walker_counts[cycle & 3u]; }
int16_t stage11_walker_step_speed(unsigned side) { return stage11_more_data.walker_step_speeds[fault_index("stage11_walker_step_speed", "index", side, 2u)]; }
FrameList stage11_walker_step_list(void) { return stage11_more_data.walker_step_list; }
int16_t stage11_walker_leap(unsigned reach) { return stage11_more_data.walker_leaps[data_index(reach, 8u, __func__)]; }
FrameList stage11_walker_crouch_list(void) { return stage11_more_data.walker_crouch_list; }
FrameList stage11_walker_land_list(void) { return stage11_more_data.walker_land_list; }
int16_t stage11_walker_side_speed(unsigned side) { return stage11_more_data.walker_side_speeds[data_index(side, 2u, __func__)]; }

Stage11WalkerPiece stage11_walker_piece(unsigned piece)
{
    return stage11_more_data.walker_pieces[fault_index("stage11_walker_piece", "walker piece", piece, STAGE11_WALKER_PIECES)];
}

/* The hit box of the frame less $29: frames $29 to $41 (the 25 row bytes at $C2B9 to $C2D2). The handler (117C:653) takes it on every call,
   the first of them in state 0 with the frame 0 of a slot just cleared, where the original's index (frame - $29 in a byte, 215) reads
   the row byte at $C2B9 + 215 = $C390 ($10) and from it the four bytes at $C2D2 + $40 = $C312: $04 $0B $09 $04 (X offset, Y offset,
   half width, half height; enemies_stage0b_temp.c:1450-1464 SetHitboxFromFrameRowsC). The dispatcher
   (checked_jump_b.c:419-431, 117C:653) runs that routine and then the state's handler, which for state 0 is $BEF1
   (enemies_stage0b_temp.c:770-790 StartAndMakeNeighbourB: LoadObjectRecord first), and LoadObjectRecord (spawn.c:30-69) writes
   hitbox_half_w, hitbox_half_h from the record and hitbox_dx, hitbox_dy 0. The handler runs enter_state_7_if_gone_or_dead (Y high byte
   not 0, or bit 7 of the hit status) before the box, and in state 7 the load is skipped, so the box could survive: the reader returns the
   bytes the original has there, the named entry past the table at $C312. Any other index outside the table is a fault, and the first entry. */
Stage11Box stage11_walker_box(unsigned frame_row)
{
    if (frame_row == (uint8_t)(0u - 0x29u)) {
        Stage11Box past_the_table = { 0x04, 0x0B, 0x09, 0x04 }; /* $C312 */

        return past_the_table;
    }
    return stage11_more_data.walker_boxes[fault_index("stage11_walker_box", "index", frame_row, 25u)];
}

/* ---- kind $2F, the guard ---- */

uint8_t stage11_guard_faces(unsigned state) { return stage11_more_data.guard_faces[fault_index("stage11_guard_faces", "index", state, 12u)]; }

Stage11GuardWalk stage11_guard_walk(unsigned kind)
{
    return stage11_more_data.guard_walks[fault_index("stage11_guard_walk", "guard walk", kind, STAGE11_GUARD_WALKS)];
}

/* The original masks here: object/calls_b22.c:939 (the picks count is masked to its low three bits). */
uint8_t stage11_guard_next_state(unsigned picks) { return stage11_more_data.guard_next_states[picks & 7u]; }
uint8_t stage11_guard_wait(unsigned sum) { return stage11_more_data.guard_waits[sum & 3u]; }
int16_t stage11_guard_lunge(unsigned facing) { return stage11_more_data.guard_lunges[fault_index("stage11_guard_lunge", "index", facing, 2u)]; }
FrameList stage11_guard_lunge_list(void) { return stage11_more_data.guard_lunge_list; }
/* The original masks here: object/calls_b28.c:321 (the distance sum is masked to its low two bits). */
uint8_t stage11_guard_stomp_wait(unsigned sum) { return stage11_more_data.guard_stomp_waits[sum & 3u]; }

FrameList stage11_guard_stomp_list(unsigned above)
{
    return stage11_more_data.guard_stomp_lists[fault_index("stage11_guard_stomp_list", "guard stomp list", above, STAGE11_GUARD_STOMP_LISTS)];
}

FrameList stage11_guard_pace_list(void) { return stage11_more_data.guard_pace_list; }

/* The word two to a frame along the strike (0 or 1) and one to a facing: the four words at $CD78 to $CD80. */
int16_t stage11_guard_strike_speed(unsigned along, unsigned facing)
{
    return stage11_more_data.guard_strike_speeds[fault_index("stage11_guard_strike_speed", "index", along * 2u + fault_index("stage11_guard_strike_speed", "facing", facing, 2u), 4u)];
}

FrameList stage11_guard_strike_list(void) { return stage11_more_data.guard_strike_list; }
FrameList stage11_guard_shed_list(void) { return stage11_more_data.guard_shed_list; }

uint8_t stage11_guard_shed_count(unsigned entry)
{
    return stage11_more_data.guard_shed_counts[fault_index("stage11_guard_shed_count", "guard shed count", entry, STAGE11_SHED_COUNTS)];
}

Stage11Speed stage11_guard_shed_speed(unsigned entry)
{
    return stage11_more_data.guard_shed_speeds[fault_index("stage11_guard_shed_speed", "guard shed speed", entry, STAGE11_SHED_COUNTS)];
}

/* ---- kind $31, the keeper ---- */

uint8_t stage11_keeper_faces(unsigned state) { return stage11_more_data.keeper_faces[fault_index("stage11_keeper_faces", "index", state, 6u)]; }
Stage11Speed stage11_keeper_hold_offset(unsigned frame_row) { return stage11_more_data.keeper_hold_offsets[fault_index("stage11_keeper_hold_offset", "index", frame_row, 23u)]; }
int16_t stage11_keeper_walk_speed(unsigned side) { return stage11_more_data.keeper_walk_speeds[fault_index("stage11_keeper_walk_speed", "index", side, 2u)]; }
FrameList stage11_keeper_walk_list(void) { return stage11_more_data.keeper_walk_list; }
uint8_t stage11_keeper_wait(unsigned pattern) { return stage11_more_data.keeper_waits[data_index(pattern, 8u, __func__)]; }
uint8_t stage11_keeper_cycle(unsigned at) { return stage11_more_data.keeper_cycles[fault_index("stage11_keeper_cycle", "index", at, 48u)]; }

FrameList stage11_keeper_cast_list(unsigned cast)
{
    return stage11_more_data.keeper_cast_lists[fault_index("stage11_keeper_cast_list", "keeper cast list", cast, STAGE11_KEEPER_CASTS)];
}

FrameList stage11_keeper_step_list(void) { return stage11_more_data.keeper_step_list; }
int16_t stage11_keeper_step_speed(unsigned facing) { return stage11_more_data.keeper_step_speeds[fault_index("stage11_keeper_step_speed", "index", facing, 2u)]; }
int16_t stage11_keeper_hop(unsigned hops) { return stage11_more_data.keeper_hops[fault_index("stage11_keeper_hop", "index", hops, 7u)]; }
FrameList stage11_keeper_rise_list(void) { return stage11_more_data.keeper_rise_list; }

uint8_t stage11_keeper_throw_count(unsigned entry)
{
    return stage11_more_data.keeper_throw_counts[fault_index("stage11_keeper_throw_count", "keeper throw count", entry, STAGE11_SHED_COUNTS)];
}

Stage11Speed stage11_keeper_throw_speed(unsigned entry)
{
    return stage11_more_data.keeper_throw_speeds[fault_index("stage11_keeper_throw_speed", "keeper throw speed", entry, STAGE11_SHED_COUNTS)];
}

/* ---- kind $34, the boss ---- */

uint8_t stage11_boss_faces(unsigned state) { return stage11_more_data.boss_faces[fault_index("stage11_boss_faces", "index", state, 6u)]; }
/* The hit box of the frame less 2: frames 2 to $2C (the 43 row bytes at $D2FD to $D328). The handler (117F:266) takes it on every call, the
   first of them in state 0 with the frame 0 of a slot just cleared, where the original's index (frame - 2 in a byte, 254) reads the row
   byte at $D2FD + 254 = $D3FB ($20) and from it the four bytes at $D8A6 + $80 = $D926: $F0 $F8 $0D $02 (X offset, Y offset, half width
   less 8, half height; leaf_b2.c:219-233 HitBoxByFrameRow117F, half width + 8). The dispatcher
   (stage0b_objects_c.c:1835-1851, 117F:266) runs that routine and then the state's handler, which for state 0 is $D379 (calls_b10.c:
   224-247 LoadWithArms117F: load_record is its first call), and LoadObjectRecord (spawn.c:30-69) writes hitbox_half_w, hitbox_half_h from
   the record and hitbox_dx, hitbox_dy 0. State5WhenDead117F runs before the box (stage0b_objects_c.c:1863-1870: state below 5 and hit
   status bit 7) and would skip the load, so the reader returns the bytes the original has there: the named entry past the table at
   $D926. Any other index outside the table is a fault, and the first entry. */
Stage11Box stage11_boss_box(unsigned frame_row)
{
    if (frame_row == (uint8_t)(0u - 2u)) {
        Stage11Box past_the_table = { 0xF0, 0xF8, 0x0D, 0x02 }; /* $D926 */

        return past_the_table;
    }
    return stage11_more_data.boss_boxes[fault_index("stage11_boss_box", "index", frame_row, 43u)];
}
Stage11Speed stage11_boss_hold_offset(unsigned frame_row) { return stage11_more_data.boss_hold_offsets[fault_index("stage11_boss_hold_offset", "index", frame_row, 37u)]; }
uint8_t stage11_boss_cycle(unsigned cycle) { return stage11_more_data.boss_cycles[data_index(cycle, 8u, __func__)]; }
int16_t stage11_boss_dash_speed(unsigned heading) { return stage11_more_data.boss_dash_speeds[fault_index("stage11_boss_dash_speed", "index", heading, 2u)]; }
FrameList stage11_boss_walk_list(void) { return stage11_more_data.boss_walk_list; }
FrameList stage11_boss_charge_list(void) { return stage11_more_data.boss_charge_list; }
int16_t stage11_boss_charge_speed(unsigned facing) { return stage11_more_data.boss_charge_speeds[fault_index("stage11_boss_charge_speed", "index", facing, 2u)]; }
FrameList stage11_boss_run_list(void) { return stage11_more_data.boss_run_list; }
int16_t stage11_boss_run_speed(unsigned facing) { return stage11_more_data.boss_run_speeds[fault_index("stage11_boss_run_speed", "index", facing, 2u)]; }
int16_t stage11_boss_ram_speed(unsigned facing) { return stage11_more_data.boss_ram_speeds[fault_index("stage11_boss_ram_speed", "index", facing, 2u)]; }
FrameList stage11_boss_ram_list(void) { return stage11_more_data.boss_ram_list; }
FrameList stage11_boss_throw_list(void) { return stage11_more_data.boss_throw_list; }
/* The original masks here: object/leaf_b3.c:501 (the rounds count is masked to its low two bits). */
uint8_t stage11_boss_wait(unsigned rounds) { return stage11_more_data.boss_waits[rounds & 3u]; }
FrameList stage11_boss_shed_list(void) { return stage11_more_data.boss_shed_list; }

uint8_t stage11_boss_shed_count(unsigned entry)
{
    return stage11_more_data.boss_shed_counts[fault_index("stage11_boss_shed_count", "boss shed count", entry, STAGE11_SHED_COUNTS)];
}

Stage11Speed stage11_boss_shed_speed(unsigned entry)
{
    return stage11_more_data.boss_shed_speeds[fault_index("stage11_boss_shed_speed", "boss shed speed", entry, STAGE11_SHED_COUNTS)];
}
