/*
 * stage9_tables.c: the readers of stage 9's objects' tables (stage9_tables.h), over the tables as the game holds them
 * (stage9_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took one,
 * so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage9_data.h"
#include "data/stage9_tables.h"

/* A list a pick reaches that the tables have none for: a pick no code of the game gives (tools/tablegen gen_stage9.c names the
   picks each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 9 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

/* The word the original read at twice the index, in a byte: 128 words. */
#define WORD_BY(array, index) ((array)[(index) & 0x7Fu])

/* The list the word at twice the index, in a byte, names. */
FrameList stage9_toss_list(unsigned index)
{
    return present(stage9_data.toss_lists[index & 0x7Fu], "toss", index & 0x7Fu);
}

FrameList stage9_chain_hang_list(void) { return stage9_data.chain_hang_list; }
FrameList stage9_chain_end_list(void) { return stage9_data.chain_end_list; }
FrameList stage9_chain_swing_list(void) { return stage9_data.chain_swing_list; }

/* Shards 0 to 10 (object/stage9_chain.c: the chain's shatter puts up 11). */
Stage9Shard stage9_shard(unsigned piece)
{
    return stage9_data.shards[piece % STAGE9_SHARDS];
}

uint8_t stage9_shard_frame(unsigned choice) { return stage9_data.shard_frames[choice & 0xFFu]; }

FrameList stage9_hanger_list(void) { return stage9_data.hanger_list; }
uint8_t stage9_hanger_shed_kind(unsigned pick) { return stage9_data.hanger_shed_kinds[pick & 0x0Fu]; }

int16_t stage9_walker_vx(unsigned facing_left) { return WORD_BY(stage9_data.walker_vxs, facing_left); }
FrameList stage9_walker_list(void) { return stage9_data.walker_list; }

uint8_t stage9_side_wait(unsigned pick) { return stage9_data.side_waits[pick & 0xFFu]; }
int16_t stage9_side_rise_speed(unsigned pick) { return stage9_data.side_rise_speeds[pick & 0xFFu]; }
FrameList stage9_side_list(void) { return stage9_data.side_list; }

int16_t stage9_raft_wave_step(unsigned step) { return stage9_data.raft_wave_steps[step & 0x0Fu]; }
uint8_t stage9_raft_bob_step(unsigned step) { return stage9_data.raft_bob_steps[step & 0xFFu]; }
uint16_t stage9_raft_swing_amplitude(unsigned arg) { return WORD_BY(stage9_data.raft_swing_amplitudes, arg); }
uint16_t stage9_raft_swing_rate(unsigned arg) { return WORD_BY(stage9_data.raft_swing_rates, arg); }

FrameList stage9_bell_list(void) { return stage9_data.bell_list; }
uint16_t stage9_bell_slope(unsigned path) { return WORD_BY(stage9_data.bell_slopes, path); }
uint16_t stage9_bell_path_end(unsigned path) { return WORD_BY(stage9_data.bell_path_ends, path); }

FrameList stage9_flyer_spin_list(void) { return stage9_data.flyer_spin_list; }
FrameList stage9_flyer_wait_list(void) { return stage9_data.flyer_wait_list; }

FrameList stage9_walker_end_list(void) { return stage9_data.walker_end_list; }
uint16_t stage9_walker_side_x(unsigned side) { return stage9_data.walker_sides[side & 1u].x; }
int16_t stage9_walker_side_vx(unsigned side) { return stage9_data.walker_sides[side & 1u].vx; }
uint8_t stage9_walker_height(unsigned pick) { return stage9_data.walker_heights[pick & 0x07u]; }
FrameList stage9_rider_watch_list(void) { return stage9_data.rider_watch_list; }
uint8_t stage9_rider_act(unsigned sixteenths) { return stage9_data.rider_acts[sixteenths & 0x0Fu]; }

/* The speeds by the facing in a byte and the act (0 to 4, object/stage9_walkers.c): the original's row was the facing's first row
   plus four bytes an act. */
static const Stage9Speed *rider_speed(unsigned facing_left, unsigned act)
{
    if (act >= STAGE9_RIDER_ACTS) {
        fprintf(stderr, "rondo: stage 9's rider has no act %u\n", act);
        exit(1);
    }
    return &stage9_data.rider_speeds[facing_left & 0xFFu][act];
}

int16_t stage9_rider_vx(unsigned facing_left, unsigned act) { return rider_speed(facing_left, act)->vx; }
int16_t stage9_rider_vy(unsigned facing_left, unsigned act) { return rider_speed(facing_left, act)->vy; }

uint8_t stage9_rider_frame(unsigned rising) { return stage9_data.rider_frames[rising & 1u]; }

uint8_t stage9_door_frame(unsigned section) { return stage9_data.door_frames[section & 0xFFu]; }

int16_t stage9_leap_vx(unsigned band) { return WORD_BY(stage9_data.leap_vxs, band); }
FrameList stage9_leap_list(void) { return stage9_data.leap_list; }

uint16_t stage9_diver_spot_x(unsigned spot) { return stage9_data.diver_spots[spot & 3u]; }
FrameList stage9_diver_pace_list(bool argued) { return stage9_data.diver_pace_lists[argued ? 1 : 0]; }
/* Two bytes a frame step at twice it, in a byte: X, then Y. */
uint8_t stage9_diver_box_dx(unsigned frame_step) { return stage9_data.diver_boxes[frame_step & 0x7Fu].first; }
uint8_t stage9_diver_box_dy(unsigned frame_step) { return stage9_data.diver_boxes[frame_step & 0x7Fu].second; }
int16_t stage9_diver_pace_speed(unsigned facing_left) { return stage9_data.diver_pace_speeds[facing_left & 0xFFu]; }
int16_t stage9_diver_turn_speed(unsigned facing_left) { return stage9_data.diver_turn_speeds[facing_left & 0xFFu]; }
int16_t stage9_diver_hop_speed(unsigned step) { return stage9_data.diver_hop_speeds[step & 0xFFu]; }
int16_t stage9_diver_dive_speed(unsigned frame_step) { return stage9_data.diver_dive_speeds[frame_step & 0xFFu]; }
int16_t stage9_diver_drift_speed(unsigned side) { return stage9_data.diver_drift_speeds[side & 0xFFu]; }
FrameList stage9_diver_list(unsigned pick) { return present(stage9_data.diver_lists[pick & 3u], "diver", pick & 3u); }
uint8_t stage9_diver_wait(unsigned throws) { return stage9_data.diver_waits[throws & 0x03u]; }
int16_t stage9_diver_leap_speed(unsigned half) { return stage9_data.diver_leap_speeds[half & 1u]; }

/* Eight bytes a piece at eight times the piece, in a byte. */
Stage9Piece stage9_diver_piece(unsigned piece)
{
    return stage9_data.diver_pieces[piece & 0x1Fu];
}

FrameList stage9_ambusher_list(void) { return stage9_data.ambusher_list; }

/* Four bytes a row at four times the frame step, in a byte. */
Stage9Box stage9_hopper_box(unsigned frame_step)
{
    return stage9_data.hopper_boxes[frame_step & 0x3Fu];
}

FrameList stage9_hopper_watch_list(void) { return stage9_data.hopper_watch_list; }
uint8_t stage9_hopper_phase(unsigned pick) { return stage9_data.hopper_phases[pick & 0x0Fu]; }

FrameList stage9_hopper_air_list(unsigned hop)
{
    return present(WORD_BY(stage9_data.hopper_air_lists, hop), "hopper air", hop & 0x7Fu);
}

FrameList stage9_hopper_rest_list(unsigned which) { return stage9_data.hopper_rest_lists[which ? 1 : 0]; }

/* Four bytes a spark at four times the spark, in a byte. */
Stage9Spark stage9_swooper_spark(unsigned spark)
{
    return stage9_data.swooper_sparks[spark & 0x3Fu];
}

FrameList stage9_swooper_list(unsigned pick)
{
    return present(WORD_BY(stage9_data.swooper_lists, pick), "swooper", pick & 0x7Fu);
}

uint8_t stage9_swooper_state(unsigned pick) { return stage9_data.swooper_states[pick & 0x0Fu]; }
/* Four bytes a row at four times the row, in a byte: X speed, then Y speed. */
int16_t stage9_swooper_row_vx(unsigned row) { return stage9_data.swooper_rows[row & 0x3Fu].vx; }
int16_t stage9_swooper_row_vy(unsigned row) { return stage9_data.swooper_rows[row & 0x3Fu].vy; }
int16_t stage9_swooper_pull(unsigned side) { return stage9_data.swooper_pulls[side & 1u]; }
int16_t stage9_swooper_away(unsigned side) { return stage9_data.swooper_aways[side & 1u]; }
uint8_t stage9_swooper_delay(unsigned pick) { return stage9_data.swooper_delays[pick & 0x07u]; }

int16_t stage9_hoverer_vx(unsigned side) { return stage9_data.hoverer_sides[side & 1u].vx; }
uint16_t stage9_hoverer_x(unsigned side) { return stage9_data.hoverer_sides[side & 1u].x; }
uint8_t stage9_hoverer_y(unsigned pick) { return stage9_data.hoverer_heights[pick & 0x03u]; }
FrameList stage9_hoverer_list(void) { return stage9_data.hoverer_list; }
int16_t stage9_hoverer_swoop_vx(unsigned pick) { return stage9_data.hoverer_swoops[pick & 7u].vx; }
int16_t stage9_hoverer_swoop_vy(unsigned pick) { return stage9_data.hoverer_swoops[pick & 7u].vy; }
FrameList stage9_fall_clear_list(void) { return stage9_data.fall_clear_list; }

uint8_t stage9_riser_weave(unsigned pick) { return stage9_data.riser_weaves[pick & 0x03u]; }
uint8_t stage9_riser_x(unsigned pick) { return stage9_data.riser_xs[pick & 0x07u]; }
uint8_t stage9_riser_y(unsigned pick) { return stage9_data.riser_ys[pick & 0x03u]; }
int16_t stage9_riser_drift(unsigned scroll_left) { return stage9_data.riser_drifts[scroll_left & 1u]; }
/* A word at the even pick, 0 to 14. */
uint16_t stage9_riser_long_wait(unsigned pick) { return stage9_data.riser_long_waits[(pick & 0x0Eu) >> 1]; }
FrameList stage9_riser_weave_list(void) { return stage9_data.riser_weave_list; }
FrameList stage9_riser_rise_list(void) { return stage9_data.riser_rise_list; }
FrameList stage9_riser_walk_list(void) { return stage9_data.riser_walk_list; }
int16_t stage9_riser_walk_vx(unsigned facing_left) { return WORD_BY(stage9_data.riser_walk_vxs, facing_left); }
uint8_t stage9_riser_choice(unsigned pick) { return stage9_data.riser_choices[pick & 0x0Fu]; }
int16_t stage9_riser_slide_vx(unsigned facing_left) { return WORD_BY(stage9_data.riser_slide_vxs, facing_left); }
FrameList stage9_riser_spawn_list(void) { return stage9_data.riser_spawn_list; }
int16_t stage9_riser_bounce_vy(unsigned bounce) { return WORD_BY(stage9_data.riser_bounce_vys, bounce); }
int16_t stage9_riser_drag(unsigned facing_left) { return WORD_BY(stage9_data.riser_drags, facing_left); }

FrameList stage9_side_hopper_list(void) { return stage9_data.side_hopper_list; }
uint16_t stage9_side_hopper_x(unsigned side) { return stage9_data.side_hopper_xs[side & 1u]; }
int16_t stage9_side_hopper_drag(unsigned facing_left) { return WORD_BY(stage9_data.side_hopper_drags, facing_left); }

FrameList stage9_switch_step_list(void) { return stage9_data.switch_step_list; }
uint8_t stage9_switch_release_kind(unsigned switches) { return stage9_data.switch_release_kinds[switches & 0xFFu]; }
uint8_t stage9_switch_release_by_item(unsigned holds_item_7) { return stage9_data.switch_release_by_item[holds_item_7 & 1u]; }

/* A column of a set (object/stage9_water.c: 23 columns in the first set, 20 in the second, the bound of every loop over them). */
static const Stage9Ripple *ripple_column(bool second_set, unsigned column)
{
    if (column >= (second_set ? STAGE9_RIPPLE_SET_B : STAGE9_RIPPLE_SET_A)) {
        fprintf(stderr, "rondo: stage 9's ripple set has no column %u\n", column);
        exit(1);
    }
    return second_set ? &stage9_data.ripple_b[column] : &stage9_data.ripple_a[column];
}

uint16_t stage9_ripple_dx(bool second_set, unsigned column) { return ripple_column(second_set, column)->dx; }
uint16_t stage9_ripple_dy(bool second_set, unsigned column) { return ripple_column(second_set, column)->dy; }

unsigned stage9_ripple_cells(bool second_set, bool up, unsigned column, uint16_t *out, unsigned max)
{
    const Stage9Ripple *c = ripple_column(second_set, column);
    const Stage9Cells *cells = up ? &c->up : &c->down;
    unsigned n = cells->count < max ? cells->count : max;

    for (unsigned i = 0; i < n; i++)
        out[i] = cells->words[i];
    return n;
}

/* The text the start argument names: the original's word at twice it, in a byte, named the text's place. */
uint16_t stage9_message_text(uint8_t arg)
{
    unsigned text = arg & 0x7Fu;

    if (!stage9_data.message_texts[text].codes) {
        fprintf(stderr, "rondo: stage 9 has no message text %u\n", text);
        exit(1);
    }
    return (uint16_t)text;
}

/* The pair at glyph `glyph` of the text: the caller stops at the pair whose high byte is 0, which the text holds last. */
uint16_t stage9_message_code(unsigned text, unsigned glyph)
{
    return stage9_data.message_texts[text & 0x7Fu].codes[glyph];
}

TileWord stage9_message_glyph_place(uint8_t glyph) { return stage9_data.message_glyph_places[glyph & 0x7Fu]; }

FrameList stage9_ring_list(void) { return stage9_data.ring_list; }

uint8_t stage9_piece_kind(unsigned count) { return stage9_data.piece_kinds[count & 0x07u]; }
