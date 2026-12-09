/*
 * stage9_tables.c: the readers of stage 9's objects' tables (stage9_tables.h), over the tables as the game holds them
 * (stage9_data.h, written by tools/tablegen). A table that held a count of its own is read by an index checked against that count:
 * an index past it is a fault (system/fault.h) naming the reader, and the reader reads the table's first entry.
 */
#include "data/stage9_data.h"
#include "data/stage9_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AT(reader, array, index) (stage9_data.array[fault_index(reader, #array, (index), COUNT(stage9_data.array))])

/* The list the toss table's word for the piece's list byte (0 to 3) names. */
FrameList stage9_toss_list(unsigned index)
{
    FrameList found = AT("stage9_toss_list", toss_lists, index);

    if (!found) {
        fault("stage9_toss_list", "toss list", index, COUNT(stage9_data.toss_lists));
        found = no_list;
    }
    return found;
}

FrameList stage9_chain_hang_list(void) { return stage9_data.chain_hang_list; }
FrameList stage9_chain_end_list(void) { return stage9_data.chain_end_list; }
FrameList stage9_chain_swing_list(void) { return stage9_data.chain_swing_list; }

/* Shards 0 to 10 (object/stage9_chain.c: the chain's shatter puts up 11). */
Stage9Shard stage9_shard(unsigned piece)
{
    return AT("stage9_shard", shards, piece);
}

uint8_t stage9_shard_frame(unsigned choice) { return AT("stage9_shard_frame", shard_frames, choice); }

FrameList stage9_hanger_list(void) { return stage9_data.hanger_list; }
uint8_t stage9_hanger_shed_kind(unsigned pick) { return stage9_data.hanger_shed_kinds[data_index(pick, 16u, __func__)]; }

int16_t stage9_walker_vx(unsigned facing_left) { return AT("stage9_walker_vx", walker_vxs, facing_left); }
FrameList stage9_walker_list(void) { return stage9_data.walker_list; }

uint8_t stage9_side_wait(unsigned pick) { return AT("stage9_side_wait", side_waits, pick); }
int16_t stage9_side_rise_speed(unsigned pick) { return AT("stage9_side_rise_speed", side_rise_speeds, pick); }
FrameList stage9_side_list(void) { return stage9_data.side_list; }

/* The original masks here: object/calls_b46.c:1024 (the wave step is masked to its low four bits). */
int16_t stage9_raft_wave_step(unsigned step) { return stage9_data.raft_wave_steps[step & 0x0Fu]; }
uint8_t stage9_raft_bob_step(unsigned step) { return AT("stage9_raft_bob_step", raft_bob_steps, step); }
uint16_t stage9_raft_swing_amplitude(unsigned arg) { return AT("stage9_raft_swing_amplitude", raft_swing_amplitudes, arg); }
uint16_t stage9_raft_swing_rate(unsigned arg) { return AT("stage9_raft_swing_rate", raft_swing_rates, arg); }

FrameList stage9_bell_list(void) { return stage9_data.bell_list; }
/* The slope of path 0 to $13. */
uint16_t stage9_bell_slope(unsigned path)
{
    return AT("stage9_bell_slope", bell_slopes, path);
}

/* The path's end for the entry (path - 1) in a byte, as the caller gives it: 0 to $12 for paths 1 to $13; for path 0 the entry is 255,
   where the original (calls_b46.c:325-342 PlankHeight0EBB, index = (path - 1) << 1 in a byte, 254) reads the word at PATH + $FE, past
   the table's 20 words: that word is held apart (bell_path_end_before_first) because the game reads it. */
uint16_t stage9_bell_path_end(unsigned entry)
{
    if (entry == 255u)
        return stage9_data.bell_path_end_before_first;
    return AT("stage9_bell_path_end", bell_path_ends, entry);
}

FrameList stage9_flyer_spin_list(void) { return stage9_data.flyer_spin_list; }
FrameList stage9_flyer_wait_list(void) { return stage9_data.flyer_wait_list; }

FrameList stage9_walker_end_list(void) { return stage9_data.walker_end_list; }
uint16_t stage9_walker_side_x(unsigned side) { return stage9_data.walker_sides[side & 1u].x; }
int16_t stage9_walker_side_vx(unsigned side) { return stage9_data.walker_sides[side & 1u].vx; }
uint8_t stage9_walker_height(unsigned pick) { return stage9_data.walker_heights[data_index(pick, 8u, __func__)]; }
FrameList stage9_rider_watch_list(void) { return stage9_data.rider_watch_list; }
uint8_t stage9_rider_act(unsigned sixteenths) { return stage9_data.rider_acts[data_index(sixteenths, 16u, __func__)]; }

/* The speeds by the facing in a byte and the act (0 to 4, object/stage9_walkers.c): the original's row was the facing's first row
   plus four bytes an act. */
static const Stage9Speed *rider_speed(unsigned facing_left, unsigned act)
{
    act = fault_index("rider_speed", "act", act, STAGE9_RIDER_ACTS);
    facing_left = fault_index("rider_speed", "facing", facing_left, COUNT(stage9_data.rider_speeds));
    return &stage9_data.rider_speeds[facing_left][act];
}

int16_t stage9_rider_vx(unsigned facing_left, unsigned act) { return rider_speed(facing_left, act)->vx; }
int16_t stage9_rider_vy(unsigned facing_left, unsigned act) { return rider_speed(facing_left, act)->vy; }

uint8_t stage9_rider_frame(unsigned rising) { return stage9_data.rider_frames[rising & 1u]; }

uint8_t stage9_door_frame(unsigned section) { return AT("stage9_door_frame", door_frames, section); }

int16_t stage9_leap_vx(unsigned band) { return AT("stage9_leap_vx", leap_vxs, band); }
FrameList stage9_leap_list(void) { return stage9_data.leap_list; }

uint16_t stage9_diver_spot_x(unsigned spot) { return stage9_data.diver_spots[spot & 3u]; }
FrameList stage9_diver_pace_list(bool argued) { return stage9_data.diver_pace_lists[argued ? 1 : 0]; }
/* The frame step is the frame less $41, 0 to 3: X, then Y. */
uint8_t stage9_diver_box_dx(unsigned frame_step) { return AT("stage9_diver_box_dx", diver_boxes, frame_step).first; }
uint8_t stage9_diver_box_dy(unsigned frame_step) { return AT("stage9_diver_box_dy", diver_boxes, frame_step).second; }
int16_t stage9_diver_pace_speed(unsigned facing_left) { return AT("stage9_diver_pace_speed", diver_pace_speeds, facing_left); }
int16_t stage9_diver_turn_speed(unsigned facing_left) { return AT("stage9_diver_turn_speed", diver_turn_speeds, facing_left); }
int16_t stage9_diver_hop_speed(unsigned step) { return AT("stage9_diver_hop_speed", diver_hop_speeds, step); }
int16_t stage9_diver_dive_speed(unsigned frame_step) { return AT("stage9_diver_dive_speed", diver_dive_speeds, frame_step); }
int16_t stage9_diver_drift_speed(unsigned side) { return AT("stage9_diver_drift_speed", diver_drift_speeds, side); }

FrameList stage9_diver_list(unsigned pick)
{
    FrameList found = stage9_data.diver_lists[pick & 3u];

    if (!found) {
        fault("stage9_diver_list", "diver list", pick, 4u);
        found = no_list;
    }
    return found;
}

uint8_t stage9_diver_wait(unsigned throws) { return stage9_data.diver_waits[throws & 0x03u]; }
int16_t stage9_diver_leap_speed(unsigned half) { return stage9_data.diver_leap_speeds[data_index(half, 2u, __func__)]; }

/* The six pieces it bursts into, 0 to 5. */
Stage9Piece stage9_diver_piece(unsigned piece)
{
    return AT("stage9_diver_piece", diver_pieces, piece);
}

FrameList stage9_ambusher_list(void) { return stage9_data.ambusher_list; }

/* The row for the frame less $45, 0 to 6 (the table at $CE8F holds seven rows; code follows). */
Stage9Box stage9_hopper_box(unsigned frame_step)
{
    return AT("stage9_hopper_box", hopper_boxes, frame_step);
}

FrameList stage9_hopper_watch_list(void) { return stage9_data.hopper_watch_list; }
uint8_t stage9_hopper_phase(unsigned pick) { return stage9_data.hopper_phases[pick & 0x0Fu]; }

FrameList stage9_hopper_air_list(unsigned hop)
{
    FrameList found = AT("stage9_hopper_air_list", hopper_air_lists, hop);

    if (!found) {
        fault("stage9_hopper_air_list", "hopper air list", hop, COUNT(stage9_data.hopper_air_lists));
        found = no_list;
    }
    return found;
}

FrameList stage9_hopper_rest_list(unsigned which) { return stage9_data.hopper_rest_lists[which ? 1 : 0]; }

/* The spark 0 to 5. */
Stage9Spark stage9_swooper_spark(unsigned spark)
{
    return AT("stage9_swooper_spark", swooper_sparks, spark);
}

FrameList stage9_swooper_list(unsigned pick)
{
    FrameList found = AT("stage9_swooper_list", swooper_lists, pick);

    if (!found) {
        fault("stage9_swooper_list", "swooper list", pick, COUNT(stage9_data.swooper_lists));
        found = no_list;
    }
    return found;
}

/* The original masks here: object/calls_b7.c:820 (the distance sum is masked to its low four bits). */
uint8_t stage9_swooper_state(unsigned pick) { return stage9_data.swooper_states[pick & 0x0Fu]; }
/* The row 0 to 15: X speed, then Y speed. */
int16_t stage9_swooper_row_vx(unsigned row) { return AT("stage9_swooper_row_vx", swooper_rows, row).vx; }
int16_t stage9_swooper_row_vy(unsigned row) { return AT("stage9_swooper_row_vy", swooper_rows, row).vy; }
int16_t stage9_swooper_pull(unsigned side) { return stage9_data.swooper_pulls[data_index(side, 2u, __func__)]; }
int16_t stage9_swooper_away(unsigned side) { return stage9_data.swooper_aways[side & 1u]; }
uint8_t stage9_swooper_delay(unsigned pick) { return stage9_data.swooper_delays[data_index(pick, 8u, __func__)]; }

int16_t stage9_hoverer_vx(unsigned side) { return stage9_data.hoverer_sides[side & 1u].vx; }
uint16_t stage9_hoverer_x(unsigned side) { return stage9_data.hoverer_sides[side & 1u].x; }
uint8_t stage9_hoverer_y(unsigned pick) { return stage9_data.hoverer_heights[pick & 0x03u]; }
FrameList stage9_hoverer_list(void) { return stage9_data.hoverer_list; }
int16_t stage9_hoverer_swoop_vx(unsigned pick) { return stage9_data.hoverer_swoops[data_index(pick, 8u, __func__)].vx; }
int16_t stage9_hoverer_swoop_vy(unsigned pick) { return stage9_data.hoverer_swoops[data_index(pick, 8u, __func__)].vy; }
FrameList stage9_fall_clear_list(void) { return stage9_data.fall_clear_list; }

uint8_t stage9_riser_weave(unsigned pick) { return stage9_data.riser_weaves[pick & 0x03u]; }
uint8_t stage9_riser_x(unsigned pick) { return stage9_data.riser_xs[pick & 0x07u]; }
uint8_t stage9_riser_y(unsigned pick) { return stage9_data.riser_ys[pick & 0x03u]; }
int16_t stage9_riser_drift(unsigned scroll_left) { return stage9_data.riser_drifts[data_index(scroll_left, 2u, __func__)]; }
/* The word `entry`, 0 to 7 (the original's byte offset is the entry doubled, object/calls_b27.c:309). */
uint16_t stage9_riser_long_wait(unsigned entry) { return stage9_data.riser_long_waits[data_index(entry, 8u, __func__)]; }
FrameList stage9_riser_weave_list(void) { return stage9_data.riser_weave_list; }
FrameList stage9_riser_rise_list(void) { return stage9_data.riser_rise_list; }
FrameList stage9_riser_walk_list(void) { return stage9_data.riser_walk_list; }
int16_t stage9_riser_walk_vx(unsigned facing_left) { return AT("stage9_riser_walk_vx", riser_walk_vxs, facing_left); }
uint8_t stage9_riser_choice(unsigned pick) { return stage9_data.riser_choices[data_index(pick, 16u, __func__)]; }
int16_t stage9_riser_slide_vx(unsigned facing_left) { return AT("stage9_riser_slide_vx", riser_slide_vxs, facing_left); }
FrameList stage9_riser_spawn_list(void) { return stage9_data.riser_spawn_list; }
int16_t stage9_riser_bounce_vy(unsigned bounce) { return AT("stage9_riser_bounce_vy", riser_bounce_vys, bounce); }
int16_t stage9_riser_drag(unsigned facing_left) { return AT("stage9_riser_drag", riser_drags, facing_left); }

FrameList stage9_side_hopper_list(void) { return stage9_data.side_hopper_list; }
uint16_t stage9_side_hopper_x(unsigned side) { return stage9_data.side_hopper_xs[side & 1u]; }
int16_t stage9_side_hopper_drag(unsigned facing_left) { return AT("stage9_side_hopper_drag", side_hopper_drags, facing_left); }

FrameList stage9_switch_step_list(void) { return stage9_data.switch_step_list; }
uint8_t stage9_switch_release_kind(unsigned switches) { return AT("stage9_switch_release_kind", switch_release_kinds, switches); }
uint8_t stage9_switch_release_by_item(unsigned holds_item_7) { return stage9_data.switch_release_by_item[data_index(holds_item_7, 2u, __func__)]; }

/* A column of a set (object/stage9_water.c: 23 columns in the first set, 20 in the second, the bound of every loop over them). */
static const Stage9Ripple *ripple_column(bool second_set, unsigned column)
{
    column = fault_index("ripple_column", "column", column, second_set ? STAGE9_RIPPLE_SET_B : STAGE9_RIPPLE_SET_A);
    return second_set ? &stage9_data.ripple_b[column] : &stage9_data.ripple_a[column];
}

int16_t stage9_ripple_dx(bool second_set, unsigned column) { return ripple_column(second_set, column)->dx; }
int16_t stage9_ripple_dy(bool second_set, unsigned column) { return ripple_column(second_set, column)->dy; }

unsigned stage9_ripple_cells(bool second_set, bool up, unsigned column, uint16_t *out, uint8_t *kinds, unsigned max)
{
    const Stage9Ripple *c = ripple_column(second_set, column);
    const Stage9Cells *cells = up ? &c->up : &c->down;
    unsigned n = cells->count < max ? cells->count : max;

    for (unsigned i = 0; i < n; i++) {
        out[i] = cells->words[i];
        kinds[i] = cells->kinds[i];
    }
    return n;
}

/* The text the start argument (0 to 3) names. */
uint16_t stage9_message_text(uint8_t arg)
{
    if (!AT("stage9_message_text", message_texts, arg).codes) {
        fault("stage9_message_text", "message text", arg, COUNT(stage9_data.message_texts));
        return 0;
    }
    return (uint16_t)arg;
}

/* The pair at glyph `glyph` of the text: the caller stops at the pair whose high byte is 0, which the text holds last. A text with
   no pairs is a fault and gives that end pair at once. */
uint16_t stage9_message_code(unsigned text, unsigned glyph)
{
    const uint16_t *codes = AT("stage9_message_code", message_texts, text).codes;

    if (!codes) {
        fault("stage9_message_code", "message text", text, COUNT(stage9_data.message_texts));
        return 0;
    }
    return codes[glyph];
}

TileWord stage9_message_glyph_place(uint8_t glyph) { return AT("stage9_message_glyph_place", message_glyph_places, glyph); }

FrameList stage9_ring_list(void) { return stage9_data.ring_list; }

uint8_t stage9_piece_kind(unsigned count) { return stage9_data.piece_kinds[count & 0x07u]; }
