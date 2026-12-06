/*
 * stage11_more_tables.c: the readers of stage 11's objects' overlay tables (stage11_more_tables.h) that the kinds of
 * object/stage11_more*.c, stage11_flyer.c and stage11_bank4.c read, and of the stage's bank four tables, over the tables as the game
 * holds them (stage11_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one (a word table by twice the index in a byte: 128 entries), so a reader gives what the original read for every index the
 * game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage11_data.h"
#include "data/stage11_more_tables.h"

/* An index a table has no entry for: one the code does not give (tools/tablegen gen_stage11.c names each table's domain). */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: stage 11 has no %s entry %u\n", what, index);
        exit(1);
    }
    return index;
}

/* ---- kind $25, the flyer ---- */

uint8_t stage11_flyer_wait(unsigned pick) { return stage11_more_data.flyer_waits[pick & 3u]; }

uint16_t stage11_flyer_edge_x(unsigned row, unsigned pick)
{
    return stage11_more_data.flyer_edge_x[within(row, STAGE11_FLYER_EDGE_ROWS, "flyer start row")][pick & 7u];
}

uint8_t stage11_flyer_edge_y(unsigned pick) { return stage11_more_data.flyer_edge_y[pick & 3u]; }
uint16_t stage11_flyer_weave_wait(unsigned pick) { return stage11_more_data.flyer_weave_waits[pick & 7u]; }
FrameList stage11_flyer_weave_list(void) { return stage11_more_data.flyer_weave_list; }
FrameList stage11_flyer_rise_list(void) { return stage11_more_data.flyer_rise_list; }
FrameList stage11_flyer_walk_list(void) { return stage11_more_data.flyer_walk_list; }
int16_t stage11_flyer_walk_speed(unsigned facing) { return stage11_more_data.flyer_walk_speeds[facing & 0x7Fu]; }
uint8_t stage11_flyer_choice(unsigned pick) { return stage11_more_data.flyer_choices[pick & 0x0Fu]; }
int16_t stage11_flyer_facing_speed(unsigned facing) { return stage11_more_data.flyer_facing_speeds[facing & 0x7Fu]; }
FrameList stage11_flyer_spit_list(void) { return stage11_more_data.flyer_spit_list; }

int16_t stage11_flyer_bounce_speed(unsigned bounces)
{
    return stage11_more_data.flyer_bounce_speeds[within(bounces, 2, "flyer bounce")];
}

int16_t stage11_flyer_slide_step(unsigned facing) { return stage11_more_data.flyer_slide_steps[facing & 0x7Fu]; }
FrameList stage11_flyer_fall_list(void) { return stage11_more_data.flyer_fall_list; }

/* ---- kinds $26 and $28 (the stage's bank four) ---- */

uint8_t stage11_thrower_piece(unsigned count) { return stage11_more_data.thrower_pieces[count & 7u]; }

uint8_t stage11_thrower_wait(unsigned which)
{
    return stage11_more_data.thrower_waits[within(which, 2, "thrower wait")];
}

Stage11LeaperStart stage11_leaper_start(unsigned angle) { return stage11_more_data.leaper_starts[angle & 1u]; }
uint8_t stage11_leaper_y(unsigned pick) { return stage11_more_data.leaper_y[pick & 3u]; }
FrameList stage11_leaper_list(void) { return stage11_more_data.leaper_list; }
Stage11Speed stage11_leaper_leap(unsigned pick) { return stage11_more_data.leaper_leaps[pick & 7u]; }

/* ---- kind $29, the carrier ---- */

uint16_t stage11_carrier_range(unsigned arg) { return stage11_more_data.carrier_ranges[arg & 0x7Fu]; }
uint16_t stage11_carrier_pace(unsigned arg) { return stage11_more_data.carrier_paces[arg & 0x7Fu]; }
uint16_t stage11_carrier_target(unsigned direction) { return stage11_more_data.carrier_targets[direction & 0x7Fu]; }
int16_t stage11_carrier_step(unsigned direction) { return stage11_more_data.carrier_steps[direction & 0x7Fu]; }

/* ---- kind $3A ---- */

FrameList stage11_touch_list(unsigned side)
{
    return stage11_more_data.touch_lists[within(side, STAGE11_TOUCH_LISTS, "touch list")];
}

/* ---- kind $32 ---- */

int16_t stage11_leap_speed(unsigned kind) { return stage11_more_data.leap_speeds[kind & 0x7Fu]; }
int16_t stage11_leap_reach(unsigned reach) { return stage11_more_data.leap_reaches[reach & 7u]; }
Stage11Speed stage11_leap_step(unsigned kind) { return stage11_more_data.leap_steps[kind & 0x7Fu]; }
FrameList stage11_leap_list(void) { return stage11_more_data.leap_list; }
Stage11Accel stage11_leap_accel(unsigned row) { return stage11_more_data.leap_accels[row & 0x3Fu]; }

/* ---- kinds $33 and $35 ---- */

int16_t stage11_held_speed(unsigned facing) { return stage11_more_data.held_speeds[facing & 0xFFu]; }
int16_t stage11_arm_speed(unsigned facing) { return stage11_more_data.arm_speeds[facing & 0x7Fu]; }

/* ---- kinds $38, $3C and $3E ---- */

FrameList stage11_wave_list(void) { return stage11_more_data.wave_list; }

uint8_t stage11_piece_wait(unsigned piece)
{
    return stage11_more_data.piece_waits[within(piece, STAGE11_SEGMENT_PIECES, "head piece")];
}

FrameList stage11_home_list(void) { return stage11_more_data.home_list; }
uint8_t stage11_segment_frame(unsigned number) { return stage11_more_data.segment_frames[number & 0xFFu]; }
uint16_t stage11_segment_rate(unsigned rate) { return stage11_more_data.segment_rates[rate & 3u]; }

/* ---- kind $2B, the walker ---- */

uint8_t stage11_walker_faces(unsigned state) { return stage11_more_data.walker_faces[state & 0xFFu]; }

FrameList stage11_walker_list(unsigned which)
{
    return stage11_more_data.walker_lists[within(which, STAGE11_WALKER_LISTS, "walker list")];
}

int16_t stage11_walker_speed(unsigned side) { return stage11_more_data.walker_speeds[side & 0xFFu]; }
int16_t stage11_walker_hop_speed(unsigned facing) { return stage11_more_data.walker_hop_speeds[facing & 0xFFu]; }
uint8_t stage11_walker_count(unsigned cycle) { return stage11_more_data.walker_counts[cycle & 3u]; }
int16_t stage11_walker_step_speed(unsigned side) { return stage11_more_data.walker_step_speeds[side & 0xFFu]; }
FrameList stage11_walker_step_list(void) { return stage11_more_data.walker_step_list; }
int16_t stage11_walker_leap(unsigned reach) { return stage11_more_data.walker_leaps[reach & 7u]; }
FrameList stage11_walker_crouch_list(void) { return stage11_more_data.walker_crouch_list; }
FrameList stage11_walker_land_list(void) { return stage11_more_data.walker_land_list; }
int16_t stage11_walker_side_speed(unsigned side) { return stage11_more_data.walker_side_speeds[side & 1u]; }

Stage11WalkerPiece stage11_walker_piece(unsigned piece)
{
    return stage11_more_data.walker_pieces[within(piece, STAGE11_WALKER_PIECES, "walker piece")];
}

Stage11Box stage11_walker_box(unsigned frame_row) { return stage11_more_data.walker_boxes[frame_row & 0xFFu]; }

/* ---- kind $2F, the guard ---- */

uint8_t stage11_guard_faces(unsigned state) { return stage11_more_data.guard_faces[state & 0xFFu]; }

Stage11GuardWalk stage11_guard_walk(unsigned kind)
{
    return stage11_more_data.guard_walks[within(kind, STAGE11_GUARD_WALKS, "guard walk")];
}

uint8_t stage11_guard_next_state(unsigned picks) { return stage11_more_data.guard_next_states[picks & 7u]; }
uint8_t stage11_guard_wait(unsigned sum) { return stage11_more_data.guard_waits[sum & 3u]; }
int16_t stage11_guard_lunge(unsigned facing) { return stage11_more_data.guard_lunges[facing & 0xFFu]; }
FrameList stage11_guard_lunge_list(void) { return stage11_more_data.guard_lunge_list; }
uint8_t stage11_guard_stomp_wait(unsigned sum) { return stage11_more_data.guard_stomp_waits[sum & 3u]; }

FrameList stage11_guard_stomp_list(unsigned above)
{
    return stage11_more_data.guard_stomp_lists[within(above, STAGE11_GUARD_STOMP_LISTS, "guard stomp list")];
}

FrameList stage11_guard_pace_list(void) { return stage11_more_data.guard_pace_list; }

/* The byte offset four a frame and two a facing, in a byte, over words. */
int16_t stage11_guard_strike_speed(unsigned along, unsigned facing)
{
    return stage11_more_data.guard_strike_speeds[(((along << 2) + (facing << 1)) & 0xFFu) >> 1];
}

FrameList stage11_guard_strike_list(void) { return stage11_more_data.guard_strike_list; }
FrameList stage11_guard_shed_list(void) { return stage11_more_data.guard_shed_list; }

uint8_t stage11_guard_shed_count(unsigned entry)
{
    return stage11_more_data.guard_shed_counts[within(entry, STAGE11_SHED_COUNTS, "guard shed count")];
}

Stage11Speed stage11_guard_shed_speed(unsigned entry)
{
    return stage11_more_data.guard_shed_speeds[within(entry, STAGE11_SHED_COUNTS, "guard shed speed")];
}

/* ---- kind $31, the keeper ---- */

uint8_t stage11_keeper_faces(unsigned state) { return stage11_more_data.keeper_faces[state & 0xFFu]; }
Stage11Speed stage11_keeper_hold_offset(unsigned frame_row) { return stage11_more_data.keeper_hold_offsets[frame_row & 0x7Fu]; }
int16_t stage11_keeper_walk_speed(unsigned side) { return stage11_more_data.keeper_walk_speeds[side & 0x7Fu]; }
FrameList stage11_keeper_walk_list(void) { return stage11_more_data.keeper_walk_list; }
uint8_t stage11_keeper_wait(unsigned pattern) { return stage11_more_data.keeper_waits[pattern & 7u]; }
uint8_t stage11_keeper_cycle(unsigned at) { return stage11_more_data.keeper_cycles[at & 0xFFu]; }

FrameList stage11_keeper_cast_list(unsigned cast)
{
    return stage11_more_data.keeper_cast_lists[within(cast, STAGE11_KEEPER_CASTS, "keeper cast list")];
}

FrameList stage11_keeper_step_list(void) { return stage11_more_data.keeper_step_list; }
int16_t stage11_keeper_step_speed(unsigned facing) { return stage11_more_data.keeper_step_speeds[facing & 0x7Fu]; }
int16_t stage11_keeper_hop(unsigned hops) { return stage11_more_data.keeper_hops[hops & 0x7Fu]; }
FrameList stage11_keeper_rise_list(void) { return stage11_more_data.keeper_rise_list; }

uint8_t stage11_keeper_throw_count(unsigned entry)
{
    return stage11_more_data.keeper_throw_counts[within(entry, STAGE11_SHED_COUNTS, "keeper throw count")];
}

Stage11Speed stage11_keeper_throw_speed(unsigned entry)
{
    return stage11_more_data.keeper_throw_speeds[within(entry, STAGE11_SHED_COUNTS, "keeper throw speed")];
}

/* ---- kind $34, the boss ---- */

uint8_t stage11_boss_faces(unsigned state) { return stage11_more_data.boss_faces[state & 0xFFu]; }
Stage11Box stage11_boss_box(unsigned frame_row) { return stage11_more_data.boss_boxes[frame_row & 0xFFu]; }
Stage11Speed stage11_boss_hold_offset(unsigned frame_row) { return stage11_more_data.boss_hold_offsets[frame_row & 0x7Fu]; }
uint8_t stage11_boss_cycle(unsigned cycle) { return stage11_more_data.boss_cycles[cycle & 7u]; }
int16_t stage11_boss_dash_speed(unsigned heading) { return stage11_more_data.boss_dash_speeds[heading & 0xFFu]; }
FrameList stage11_boss_walk_list(void) { return stage11_more_data.boss_walk_list; }
FrameList stage11_boss_charge_list(void) { return stage11_more_data.boss_charge_list; }
int16_t stage11_boss_charge_speed(unsigned facing) { return stage11_more_data.boss_charge_speeds[facing & 0xFFu]; }
FrameList stage11_boss_run_list(void) { return stage11_more_data.boss_run_list; }
int16_t stage11_boss_run_speed(unsigned facing) { return stage11_more_data.boss_run_speeds[facing & 0xFFu]; }
int16_t stage11_boss_ram_speed(unsigned facing) { return stage11_more_data.boss_ram_speeds[facing & 0xFFu]; }
FrameList stage11_boss_ram_list(void) { return stage11_more_data.boss_ram_list; }
FrameList stage11_boss_throw_list(void) { return stage11_more_data.boss_throw_list; }
uint8_t stage11_boss_wait(unsigned rounds) { return stage11_more_data.boss_waits[rounds & 3u]; }
FrameList stage11_boss_shed_list(void) { return stage11_more_data.boss_shed_list; }

uint8_t stage11_boss_shed_count(unsigned entry)
{
    return stage11_more_data.boss_shed_counts[within(entry, STAGE11_SHED_COUNTS, "boss shed count")];
}

Stage11Speed stage11_boss_shed_speed(unsigned entry)
{
    return stage11_more_data.boss_shed_speeds[within(entry, STAGE11_SHED_COUNTS, "boss shed speed")];
}
