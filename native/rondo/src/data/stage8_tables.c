/*
 * stage8_tables.c: the readers of stage 8's objects' tables (stage8_tables.h), over the tables as the game holds them
 * (stage8_data.h, written by tools/tablegen). A table that held a count of its own is read by an index checked against that count:
 * an index past it stops the run with a message naming the reader, the index and the count. A table whose index the original
 * masked to its size (a count of two, four, eight or sixteen) keeps the mask.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage8_data.h"
#include "data/stage8_tables.h"
#include "data/data_internal.h"

#define LEAPS 5
#define CARRIER_LISTS 4
#define LOBBER_LISTS 4
#define LIFT_ROOM_FIRST_SLOT 0x10u
#define LIFT_ROOM_PIECES 16u
#define BONES_FIRST_BOX_FRAME 0x5Au
#define BURNER_FIRST_BOX_FRAME 0x9Cu
#define CARRIER_FIRST_FRAME 0x43u
#define GROWER_FIRST_FRAME 3u
#define THROWER_PART_FIRST_FRAME 0x1Eu
#define PILLAR_FIRST_FRAME 0x8Au

/* An index past a table's own entries: the original has no entry there. Say which reader, the index and the entry count, and stop. */
static unsigned within(const char *reader, unsigned index, unsigned count)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u is past the table's %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AT(reader, array, index) (stage8_data.array[within(reader, (index), COUNT(stage8_data.array))])

/* ---- the leaper ---- */

FrameList stage8_leaper_list(void)
{
    return stage8_data.leaper_list;
}

uint8_t stage8_leaper_choice(unsigned distance_step)
{
    return stage8_data.leaper_choices[data_index(distance_step, 16u, __func__)];
}

/* The leaps are 0 to 4 (stage8_leaper.c sets no other). */
Stage8Speed stage8_leaper_leap(unsigned facing_left, unsigned leap)
{
    return stage8_data.leaper_leaps[facing_left & 1u][data_index(leap, LEAPS, __func__)];
}

uint8_t stage8_leaper_frame(bool rising)
{
    return stage8_data.leaper_frames[rising ? 1 : 0];
}

/* ---- the nest and its whip ---- */

uint8_t stage8_nest_turn_column(unsigned arg)
{
    return AT("stage8_nest_turn_column", nest_turn_columns, arg);
}

/* A word for each bounce: the table has four words, of which the game reads the first three. */
int16_t stage8_nest_bounce(unsigned bounce)
{
    return AT("stage8_nest_bounce", nest_bounces, bounce);
}

FrameList stage8_nest_open_list(void)
{
    return stage8_data.nest_open_list;
}

FrameList stage8_nest_home_list(void)
{
    return stage8_data.nest_home_list;
}

uint8_t stage8_nest_burst_wait(unsigned piece)
{
    return stage8_data.nest_burst_waits[data_index(piece, STAGE8_WHIP_PIECES, __func__)];
}

uint8_t stage8_whip_frame(unsigned piece)
{
    return AT("stage8_whip_frame", whip_frames, piece);
}

uint16_t stage8_whip_phase_step(unsigned phase)
{
    return stage8_data.whip_phase_steps[phase & 3u];
}

FrameList stage8_decoration_list(void)
{
    return stage8_data.decoration_list;
}

FrameList stage8_grower_list(void)
{
    return stage8_data.grower_list;
}

uint8_t stage8_grower_half_height(uint8_t frame)
{
    return AT("stage8_grower_half_height", grower_half_heights, (uint8_t)(frame - GROWER_FIRST_FRAME));
}

FrameList stage8_rider_list(void)
{
    return stage8_data.rider_list;
}

/* ---- the thrower, its axe and its part ---- */

FrameList stage8_thrower_list(Stage8ThrowerList list)
{
    return stage8_data.thrower_lists[list];
}

bool stage8_thrower_faces_in_state(uint8_t state)
{
    return AT("stage8_thrower_faces_in_state", thrower_faces_in_state, state) != 0;
}

/* A word for each facing. */
int16_t stage8_thrower_walk_speed(unsigned left)
{
    return AT("stage8_thrower_walk_speed", thrower_walk_speeds, left);
}

int16_t stage8_thrower_stride_speed(unsigned left)
{
    return AT("stage8_thrower_stride_speed", thrower_stride_speeds, left);
}

uint8_t stage8_thrower_wait(uint8_t arg, uint8_t count)
{
    return AT("stage8_thrower_wait", thrower_waits, ((unsigned)arg << 3) + (count & 7u));
}

uint8_t stage8_thrower_move(uint8_t arg, uint8_t count)
{
    return AT("stage8_thrower_move", thrower_moves, ((unsigned)arg << 4) + (count & 0x0Fu));
}

/* Two bytes a frame from $1E: frames $1E to $34. */
Stage8Kick stage8_thrower_part_kick(uint8_t frame)
{
    return AT("stage8_thrower_part_kick", thrower_part_kicks, (uint8_t)(frame - THROWER_PART_FIRST_FRAME));
}

int16_t stage8_thrower_bounce(unsigned bounce)
{
    return AT("stage8_thrower_bounce", thrower_bounces, bounce);
}

uint8_t stage8_thrower_piece_count(unsigned index)
{
    return stage8_data.thrower_piece_counts[data_index(index, STAGE8_DYING_PIECES, __func__)];
}

Stage8Kick stage8_thrower_piece_kick(unsigned index)
{
    return stage8_data.thrower_piece_kicks[data_index(index, STAGE8_DYING_PIECES, __func__)];
}

Stage8Kick stage8_axe_first_kick(unsigned throw_kind)
{
    return AT("stage8_axe_first_kick", axe_first_kicks, throw_kind);
}

int16_t stage8_axe_speed(unsigned throw_kind)
{
    return AT("stage8_axe_speed", axe_speeds, throw_kind);
}

int16_t stage8_axe_lob_speed(unsigned distance_step)
{
    return AT("stage8_axe_lob_speed", axe_lob_speeds, distance_step);
}

/* Four bytes a facing. */
Stage8Ease stage8_axe_return(unsigned left)
{
    return AT("stage8_axe_return", axe_returns, left);
}

int16_t stage8_part_leap_speed(unsigned left)
{
    return AT("stage8_part_leap_speed", part_leap_speeds, left);
}

/* ---- the bone pile ---- */

uint8_t stage8_bones_first_frame(bool bit4)
{
    return stage8_data.bones_first_frames[bit4 ? 1 : 0];
}

FrameList stage8_bones_rise_list(bool bit4)
{
    return stage8_data.bones_rise_lists[bit4 ? 1 : 0];
}

/* Four bytes a start argument (its low four bits, of which the table has two) and two a way: the word at twice the start argument
   plus the way. */
int16_t stage8_bones_walk_speed(uint8_t arg, unsigned left)
{
    return AT("stage8_bones_walk_speed", bones_walk_speeds, ((arg & 0x0Fu) << 1) + left);
}

FrameList stage8_bones_fall_list(uint8_t arg)
{
    return AT("stage8_bones_fall_list", bones_fall_lists, arg & 0x0Fu);
}

FrameList stage8_bones_rise_again_list(uint8_t arg)
{
    return AT("stage8_bones_rise_again_list", bones_rise_again_lists, arg & 0x0Fu);
}

FrameList stage8_bones_walk_list(void)
{
    return stage8_data.bones_walk_list;
}

/* Four bytes a frame from $5A: frames $5A to $60. */
Stage8Box stage8_bones_box(uint8_t frame)
{
    return AT("stage8_bones_box", bones_boxes, (uint8_t)(frame - BONES_FIRST_BOX_FRAME));
}

uint8_t stage8_section_by_side(unsigned left)
{
    return stage8_data.sections_by_side[left & 1u];
}

/* ---- the senders, the follower and the roamer ---- */

/* A word each by the start argument. */
uint16_t stage8_spawner_wait(uint8_t arg)
{
    return AT("stage8_spawner_wait", spawner_waits, arg);
}

uint16_t stage8_spawner_retry(uint8_t arg)
{
    return AT("stage8_spawner_retry", spawner_retries, arg);
}

FrameList stage8_follower_list(uint8_t pick)
{
    return AT("stage8_follower_list", follower_lists, pick);
}

uint8_t stage8_sender_min_x(uint8_t arg)
{
    return AT("stage8_sender_min_x", sender_min_xs, arg);
}

uint8_t stage8_sender_min_y(uint8_t arg)
{
    return AT("stage8_sender_min_y", sender_min_ys, arg);
}

/* The row the scroll's Y over 8 gives: the four place tables have 65 rows. */
Stage8SendPlace stage8_sender_place(uint8_t row)
{
    return AT("stage8_sender_place", sender_places, row);
}

/* Four bytes a point. */
Stage8Offset stage8_roamer_offset(unsigned pick)
{
    return AT("stage8_roamer_offset", roamer_offsets, pick);
}

uint8_t stage8_roamer_part_delay(unsigned part)
{
    return AT("stage8_roamer_part_delay", roamer_part_delays, part);
}

/* ---- the lift's program ---- */

/* The address of the kind's record is the table's word at the kind less one in 7 bits (the table has 96 words); the kinds the lift's
   program loads one for are $3F, $47 and $49 (object/stage8_lift.c load_own_record), each with or without bit 7. */
Stage8OwnRecord stage8_own_record(uint8_t kind)
{
    unsigned index = within("stage8_own_record", (kind - 1u) & 0x7Fu, COUNT(stage8_data.own_records));

    if (!stage8_data.own_records[index].present) {
        fprintf(stderr, "rondo: stage 8 has no lift program record for kind $%02X\n", kind);
        exit(1);
    }
    return stage8_data.own_records[index].record;
}

FrameList stage8_carrier_list(unsigned list)
{
    return stage8_data.carrier_lists[data_index(list, CARRIER_LISTS, __func__)];
}

/* Frames $43 to $51. */
Stage8CarrierBox stage8_carrier_box(uint8_t frame)
{
    return AT("stage8_carrier_box", carrier_boxes, (uint8_t)(frame - CARRIER_FIRST_FRAME));
}

/* The three speed tables have three bytes each, for the states 0 to 2; the lift's state 3 reads the byte after each table, which is
   the next table's first byte (lift_speeds_past). */
Stage8LiftSpeed stage8_lift_speed(uint8_t state)
{
    unsigned tables = COUNT(stage8_data.lift_speeds);

    if (state >= tables)
        return AT("stage8_lift_speed", lift_speeds_past, state - tables);
    return stage8_data.lift_speeds[state];
}

FrameList stage8_lift_list(void)
{
    return stage8_data.lift_list;
}

/* The slots $10 to $1F. */
Stage8LiftPiece stage8_lift_room_piece(unsigned slot)
{
    return stage8_data.lift_room_pieces[data_index((slot - LIFT_ROOM_FIRST_SLOT), LIFT_ROOM_PIECES, __func__)];
}

uint8_t stage8_block_line(uint8_t number)
{
    return stage8_data.block_lines[data_index(number, STAGE8_BLOCKS, __func__)];
}

uint8_t stage8_block_wait(uint8_t number)
{
    return stage8_data.block_waits[data_index(number, STAGE8_BLOCKS, __func__)];
}

uint8_t stage8_block_tile_kind(unsigned which)
{
    return stage8_data.block_tile_kinds[data_index(which, 2u, __func__)];
}

MapPlace stage8_block_tiles_place(uint8_t number)
{
    return stage8_data.block_tiles_places[data_index(number, STAGE8_BLOCKS, __func__)];
}

/* ---- the stage's bank $19 ---- */

uint8_t stage8_chain_wait(uint8_t arg, uint8_t link)
{
    return AT("stage8_chain_wait", chain_waits, ((unsigned)arg << 3) + link);
}

uint16_t stage8_chain_follow_speed(uint8_t link)
{
    return AT("stage8_chain_follow_speed", chain_follow_speeds, link);
}

uint16_t stage8_chain_swing(uint8_t arg)
{
    return AT("stage8_chain_swing", chain_swings, arg);
}

int16_t stage8_chain_drop(uint8_t link)
{
    return AT("stage8_chain_drop", chain_drops, link);
}

Stage8HiddenRecord stage8_hidden_record(uint8_t record)
{
    return AT("stage8_hidden_record", hidden_records, record);
}

uint8_t stage8_hidden_key_of_item(uint8_t item)
{
    return AT("stage8_hidden_key_of_item", hidden_keys_by_item, item);
}

/* ---- the stage's bank $0C ---- */

/* The lists the scene draws: the table's seven words. */
unsigned stage8_block_list_cells(unsigned list, Stage8MapCell *out, unsigned max)
{
    Stage8CellList cells = AT("stage8_block_list_cells", block_lists, list);
    unsigned n;

    n = cells.count < max ? cells.count : max;
    for (unsigned i = 0; i < n; i++)
        out[i] = cells.cells[i];
    return n;
}

/* The records are the wall's rows, 0 to $11 (object/stage8_bank0c.c). */
Stage8TileMask stage8_tile_mask(uint8_t record, unsigned which)
{
    return stage8_data.tile_masks[data_index(record, STAGE8_MASK_RECORDS, __func__)][data_index(which, 3u, __func__)];
}

uint16_t stage8_scene_level_word(unsigned step)
{
    return stage8_data.scene_level_words[step & 7u];
}

bool stage8_scene_step_sounds(void)
{
    return stage8_data.scene_step_sounds;
}

int16_t stage8_scene_debris_step(uint8_t arg)
{
    return stage8_data.scene_debris_steps[arg & 0x0Fu];
}

Stage8Speed stage8_scene_piece_speed(unsigned slot)
{
    return stage8_data.scene_piece_speeds[slot & 3u];
}

/* Two bytes a row: the 18 rows. */
Stage8Step stage8_scene_piece_step(uint8_t row)
{
    return AT("stage8_scene_piece_step", scene_piece_steps, row);
}

/* ---- the cart ---- */

uint8_t stage8_cart_wall_push(uint8_t across)
{
    return AT("stage8_cart_wall_push", cart_wall_pushes, across);
}

uint8_t stage8_cart_height(unsigned distance_step)
{
    return stage8_data.cart_heights[data_index(distance_step, 16u, __func__)];
}

/* ---- the bone pillar ---- */

/* Frames $8A to $8F. Frame 0, a slot's first tick before its record is loaded, is the one frame below them the original reads (a byte
   past the table that the record's load overwrites in the same tick): it has its own entry. */
uint8_t stage8_pillar_hit_dx(uint8_t frame)
{
    if (frame == 0)
        return stage8_data.pillar_hit_dx_before_first;
    return AT("stage8_pillar_hit_dx", pillar_hit_dx, (uint8_t)(frame - PILLAR_FIRST_FRAME));
}

int16_t stage8_pillar_shift(unsigned bit)
{
    return stage8_data.pillar_shifts[bit & 1u];
}

uint16_t stage8_pillar_wait(unsigned pick)
{
    return stage8_data.pillar_waits[data_index(pick, 4u, __func__)];
}

uint16_t stage8_pillar_turn_wait(unsigned pick)
{
    return stage8_data.pillar_turn_waits[pick & 3u];
}

FrameList stage8_pillar_turn_list(unsigned bit)
{
    return stage8_data.pillar_turn_lists[bit & 1u];
}

uint8_t stage8_pillar_breath(unsigned pick)
{
    return stage8_data.pillar_breaths[pick & 0x0Fu];
}

uint8_t stage8_pillar_repeats(uint8_t index)
{
    return AT("stage8_pillar_repeats", pillar_repeats, index);
}

uint8_t stage8_pillar_variant(unsigned bit)
{
    return stage8_data.pillar_variants[bit & 1u];
}

uint8_t stage8_pillar_breath_kind(uint8_t breath)
{
    return AT("stage8_pillar_breath_kind", pillar_breath_kinds, breath);
}

/* The list the entry names (the breath plus the variant: the table has six). */
FrameList stage8_pillar_breath_list(unsigned entry)
{
    return AT("stage8_pillar_breath_list", pillar_breath_lists, entry);
}

FrameList stage8_pillar_dying_list(unsigned bit)
{
    return stage8_data.pillar_dying_lists[bit & 1u];
}

/* ---- the flier and the burner ---- */

/* Eight bytes a pick and four a facing: a speed pair for each pick and facing. */
Stage8Speed stage8_flier_speed(uint8_t pick, unsigned left)
{
    return AT("stage8_flier_speed", flier_speeds, ((unsigned)pick << 1) + left);
}

FrameList stage8_flier_list(uint8_t pick)
{
    return AT("stage8_flier_list", flier_lists, pick);
}

int16_t stage8_burner_step(unsigned left)
{
    return AT("stage8_burner_step", burner_steps, left);
}

FrameList stage8_burner_list(void)
{
    return stage8_data.burner_list;
}

/* Four bytes a frame from $9C: frames $9C to $A2. */
Stage8Box stage8_burner_box(uint8_t frame)
{
    return AT("stage8_burner_box", burner_boxes, (uint8_t)(frame - BURNER_FIRST_BOX_FRAME));
}

/* ---- the lobber ---- */

uint8_t stage8_lobber_first_wait(uint8_t arg)
{
    return AT("stage8_lobber_first_wait", lobber_first_waits, arg);
}

int16_t stage8_lobber_step_speed(unsigned way)
{
    return AT("stage8_lobber_step_speed", lobber_step_speeds, way);
}

FrameList stage8_lobber_list(Stage8LobberList list)
{
    return stage8_data.lobber_lists[data_index((unsigned)list, LOBBER_LISTS, __func__)];
}

uint8_t stage8_lobber_rest(unsigned throws)
{
    return stage8_data.lobber_rests[throws & 3u];
}

int16_t stage8_lobber_leap_speed(unsigned way)
{
    return AT("stage8_lobber_leap_speed", lobber_leap_speeds, way);
}

/* Eight bytes a piece: the six pieces. */
Stage8LobberPiece stage8_lobber_piece(unsigned piece)
{
    return AT("stage8_lobber_piece", lobber_pieces, piece);
}
