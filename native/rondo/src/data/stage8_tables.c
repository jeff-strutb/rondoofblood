/*
 * stage8_tables.c: the readers of stage 8's objects' tables (stage8_tables.h), over the tables as the game holds them
 * (stage8_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it took
 * one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage8_data.h"
#include "data/stage8_tables.h"

#define LEAPS 5
#define CARRIER_LISTS 4
#define LOBBER_LISTS 4
#define LIFT_ROOM_FIRST_SLOT 0x10u
#define LIFT_ROOM_PIECES 16u
#define LEAPER_CHOICE_MASK 0x0Fu
#define BONES_FIRST_BOX_FRAME 0x5Au
#define BURNER_FIRST_BOX_FRAME 0x9Cu
#define CARRIER_FIRST_FRAME 0x43u
#define GROWER_FIRST_FRAME 3u
#define THROWER_PART_FIRST_FRAME 0x1Eu
#define PILLAR_FIRST_FRAME 0x8Au

/* A list a pick or argument reaches that the tables have none for: one no table or stream of the game gives (tools/tablegen
   gen_stage8.c names what each list is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 8 has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

/* ---- the leaper ---- */

FrameList stage8_leaper_list(void)
{
    return stage8_data.leaper_list;
}

uint8_t stage8_leaper_choice(unsigned distance_step)
{
    return stage8_data.leaper_choices[distance_step & LEAPER_CHOICE_MASK];
}

/* The leaps are 0 to 4 (stage8_leaper.c sets no other). */
Stage8Speed stage8_leaper_leap(unsigned facing_left, unsigned leap)
{
    return stage8_data.leaper_leaps[facing_left & 1u][leap % LEAPS];
}

uint8_t stage8_leaper_frame(bool rising)
{
    return stage8_data.leaper_frames[rising ? 1 : 0];
}

/* ---- the nest and its whip ---- */

uint8_t stage8_nest_turn_column(unsigned arg)
{
    return stage8_data.nest_turn_columns[arg & 0x7Fu];
}

/* A word at twice the bounce, in a byte. */
int16_t stage8_nest_bounce(unsigned bounce)
{
    return stage8_data.nest_bounces[bounce & 0x7Fu];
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
    return stage8_data.nest_burst_waits[piece % STAGE8_WHIP_PIECES];
}

uint8_t stage8_whip_frame(unsigned piece)
{
    return stage8_data.whip_frames[piece & 0xFFu];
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
    return stage8_data.grower_half_heights[(uint8_t)(frame - GROWER_FIRST_FRAME)];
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
    return stage8_data.thrower_faces_in_state[state] != 0;
}

/* A word at twice the way, in a byte. */
int16_t stage8_thrower_walk_speed(unsigned left)
{
    return stage8_data.thrower_walk_speeds[(uint8_t)(left << 1) >> 1];
}

int16_t stage8_thrower_stride_speed(unsigned left)
{
    return stage8_data.thrower_stride_speeds[(uint8_t)(left << 1) >> 1];
}

uint8_t stage8_thrower_wait(uint8_t arg, uint8_t count)
{
    return stage8_data.thrower_waits[(uint8_t)((uint8_t)(arg << 3) + (count & 7u))];
}

uint8_t stage8_thrower_move(uint8_t arg, uint8_t count)
{
    return stage8_data.thrower_moves[(uint8_t)((uint8_t)(arg << 4) + (count & 0x0Fu))];
}

/* Two bytes a frame from $1E, at twice the index in a byte. */
Stage8Kick stage8_thrower_part_kick(uint8_t frame)
{
    return stage8_data.thrower_part_kicks[(uint8_t)(frame - THROWER_PART_FIRST_FRAME) & 0x7Fu];
}

int16_t stage8_thrower_bounce(unsigned bounce)
{
    return stage8_data.thrower_bounces[(uint8_t)(bounce << 1) >> 1];
}

uint8_t stage8_thrower_piece_count(unsigned index)
{
    return stage8_data.thrower_piece_counts[index % STAGE8_DYING_PIECES];
}

Stage8Kick stage8_thrower_piece_kick(unsigned index)
{
    return stage8_data.thrower_piece_kicks[index % STAGE8_DYING_PIECES];
}

Stage8Kick stage8_axe_first_kick(unsigned throw_kind)
{
    return stage8_data.axe_first_kicks[(uint8_t)throw_kind & 0x7Fu];
}

int16_t stage8_axe_speed(unsigned throw_kind)
{
    return stage8_data.axe_speeds[(uint8_t)(throw_kind << 1) >> 1];
}

int16_t stage8_axe_lob_speed(unsigned distance_step)
{
    return stage8_data.axe_lob_speeds[(uint8_t)(distance_step << 1) >> 1];
}

/* Four bytes a facing, at four times it in a byte. */
Stage8Ease stage8_axe_return(unsigned left)
{
    return stage8_data.axe_returns[(uint8_t)(left << 2) >> 2];
}

int16_t stage8_part_leap_speed(unsigned left)
{
    return stage8_data.part_leap_speeds[left & 0xFFu];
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

/* Four bytes a start argument (its low four bits) and two a way, as a byte offset into the words. */
int16_t stage8_bones_walk_speed(uint8_t arg, unsigned left)
{
    return stage8_data.bones_walk_speeds[(uint8_t)(((arg & 0x0Fu) << 2) + (uint8_t)(left << 1)) >> 1];
}

FrameList stage8_bones_fall_list(uint8_t arg)
{
    return present(stage8_data.bones_fall_lists[arg & 0x0Fu], "bone pile fall", arg & 0x0Fu);
}

FrameList stage8_bones_rise_again_list(uint8_t arg)
{
    return present(stage8_data.bones_rise_again_lists[arg & 0x0Fu], "bone pile rise-again", arg & 0x0Fu);
}

FrameList stage8_bones_walk_list(void)
{
    return stage8_data.bones_walk_list;
}

/* Four bytes a frame from $5A, at four times it in a byte. */
Stage8Box stage8_bones_box(uint8_t frame)
{
    return stage8_data.bones_boxes[(uint8_t)(frame - BONES_FIRST_BOX_FRAME) & 0x3Fu];
}

uint8_t stage8_section_by_side(unsigned left)
{
    return stage8_data.sections_by_side[left & 1u];
}

/* ---- the senders, the follower and the roamer ---- */

/* A word each by the start argument at twice it, in a byte. */
uint16_t stage8_spawner_wait(uint8_t arg)
{
    return stage8_data.spawner_waits[arg & 0x7Fu];
}

uint16_t stage8_spawner_retry(uint8_t arg)
{
    return stage8_data.spawner_retries[arg & 0x7Fu];
}

FrameList stage8_follower_list(uint8_t pick)
{
    return present(stage8_data.follower_lists[pick & 0x7Fu], "follower", pick & 0x7Fu);
}

uint8_t stage8_sender_min_x(uint8_t arg)
{
    return stage8_data.sender_min_xs[arg];
}

uint8_t stage8_sender_min_y(uint8_t arg)
{
    return stage8_data.sender_min_ys[arg];
}

Stage8SendPlace stage8_sender_place(uint8_t row)
{
    return stage8_data.sender_places[row];
}

/* Four bytes a point, at four times the pick in a byte. */
Stage8Offset stage8_roamer_offset(unsigned pick)
{
    return stage8_data.roamer_offsets[(uint8_t)(pick << 2) >> 2];
}

uint8_t stage8_roamer_part_delay(unsigned part)
{
    return stage8_data.roamer_part_delays[part & 0xFFu];
}

/* ---- the lift's program ---- */

/* The address of the kind's record is the table's word at the kind less one doubled in a byte; the kinds the lift's program loads one
   for are $3F, $47 and $49 (object/stage8_lift.c load_own_record), each with or without bit 7. */
Stage8OwnRecord stage8_own_record(uint8_t kind)
{
    unsigned index = (uint8_t)((uint8_t)(kind - 1u) << 1) >> 1;

    if (!stage8_data.own_records[index].present) {
        fprintf(stderr, "rondo: stage 8 has no lift program record for kind $%02X\n", kind);
        exit(1);
    }
    return stage8_data.own_records[index].record;
}

FrameList stage8_carrier_list(unsigned list)
{
    return stage8_data.carrier_lists[list % CARRIER_LISTS];
}

Stage8CarrierBox stage8_carrier_box(uint8_t frame)
{
    return stage8_data.carrier_boxes[(uint8_t)(frame - CARRIER_FIRST_FRAME)];
}

Stage8LiftSpeed stage8_lift_speed(uint8_t state)
{
    return stage8_data.lift_speeds[state];
}

FrameList stage8_lift_list(void)
{
    return stage8_data.lift_list;
}

/* The slots $10 to $1F. */
Stage8LiftPiece stage8_lift_room_piece(unsigned slot)
{
    return stage8_data.lift_room_pieces[(slot - LIFT_ROOM_FIRST_SLOT) % LIFT_ROOM_PIECES];
}

uint8_t stage8_block_line(uint8_t number)
{
    return stage8_data.block_lines[number % STAGE8_BLOCKS];
}

uint8_t stage8_block_wait(uint8_t number)
{
    return stage8_data.block_waits[number % STAGE8_BLOCKS];
}

MapPlace stage8_block_tiles_place(uint8_t number)
{
    return stage8_data.block_tiles_places[number % STAGE8_BLOCKS];
}

/* ---- the stage's bank $19 ---- */

uint8_t stage8_chain_wait(uint8_t arg, uint8_t link)
{
    return stage8_data.chain_waits[(uint8_t)((uint8_t)(arg << 3) + link)];
}

uint16_t stage8_chain_follow_speed(uint8_t link)
{
    return stage8_data.chain_follow_speeds[link];
}

uint16_t stage8_chain_swing(uint8_t arg)
{
    return stage8_data.chain_swings[arg & 0x7Fu];
}

int16_t stage8_chain_drop(uint8_t link)
{
    return stage8_data.chain_drops[link];
}

Stage8HiddenRecord stage8_hidden_record(uint8_t record)
{
    return stage8_data.hidden_records[record];
}

uint8_t stage8_hidden_key_of_item(uint8_t item)
{
    return stage8_data.hidden_keys_by_item[item];
}

/* ---- the stage's bank $0C ---- */

/* The lists the scene draws: a word at twice the list, in a byte. */
unsigned stage8_block_list_cells(unsigned list, Stage8MapCell *out, unsigned max)
{
    Stage8CellList cells = stage8_data.block_lists[(uint8_t)(list << 1) >> 1];
    unsigned n;

    if (!cells.cells) {
        fprintf(stderr, "rondo: stage 8 has no block list %u\n", list);
        exit(1);
    }
    n = cells.count < max ? cells.count : max;
    for (unsigned i = 0; i < n; i++)
        out[i] = cells.cells[i];
    return n;
}

/* The records are the wall's rows, 0 to $11 (object/stage8_bank0c.c). */
Stage8TileMask stage8_tile_mask(uint8_t record, unsigned which)
{
    return stage8_data.tile_masks[record % STAGE8_MASK_RECORDS][which % 3u];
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

/* Two bytes a row, at twice it in a byte. */
Stage8Step stage8_scene_piece_step(uint8_t row)
{
    return stage8_data.scene_piece_steps[row & 0x7Fu];
}

/* ---- the cart ---- */

uint8_t stage8_cart_wall_push(uint8_t across)
{
    return stage8_data.cart_wall_pushes[across];
}

uint8_t stage8_cart_height(unsigned distance_step)
{
    return stage8_data.cart_heights[distance_step & 0x0Fu];
}

/* ---- the bone pillar ---- */

uint8_t stage8_pillar_hit_dx(uint8_t frame)
{
    return stage8_data.pillar_hit_dx[(uint8_t)(frame - PILLAR_FIRST_FRAME)];
}

int16_t stage8_pillar_shift(unsigned bit)
{
    return stage8_data.pillar_shifts[bit & 1u];
}

uint16_t stage8_pillar_wait(unsigned pick)
{
    return stage8_data.pillar_waits[pick & 3u];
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
    return stage8_data.pillar_repeats[index];
}

uint8_t stage8_pillar_variant(unsigned bit)
{
    return stage8_data.pillar_variants[bit & 1u];
}

uint8_t stage8_pillar_breath_kind(uint8_t breath)
{
    return stage8_data.pillar_breath_kinds[breath];
}

/* The list the word at the byte offset names (twice the breath plus the variant). */
FrameList stage8_pillar_breath_list(uint8_t offset)
{
    return present(stage8_data.pillar_breath_lists[offset], "pillar breath", offset);
}

FrameList stage8_pillar_dying_list(unsigned bit)
{
    return stage8_data.pillar_dying_lists[bit & 1u];
}

/* ---- the flier and the burner ---- */

/* Eight bytes a pick and four a facing, in a byte, over the four of a speed pair. */
Stage8Speed stage8_flier_speed(uint8_t pick, unsigned left)
{
    return stage8_data.flier_speeds[(uint8_t)((uint8_t)(pick << 3) + (uint8_t)(left << 2)) >> 2];
}

FrameList stage8_flier_list(uint8_t pick)
{
    return present(stage8_data.flier_lists[pick & 0x7Fu], "flier", pick & 0x7Fu);
}

int16_t stage8_burner_step(unsigned left)
{
    return stage8_data.burner_steps[left & 0xFFu];
}

FrameList stage8_burner_list(void)
{
    return stage8_data.burner_list;
}

/* Four bytes a frame from $9C, at four times it in a byte. */
Stage8Box stage8_burner_box(uint8_t frame)
{
    return stage8_data.burner_boxes[(uint8_t)(frame - BURNER_FIRST_BOX_FRAME) & 0x3Fu];
}

/* ---- the lobber ---- */

uint8_t stage8_lobber_first_wait(uint8_t arg)
{
    return stage8_data.lobber_first_waits[arg];
}

int16_t stage8_lobber_step_speed(unsigned way)
{
    return stage8_data.lobber_step_speeds[way & 0xFFu];
}

FrameList stage8_lobber_list(Stage8LobberList list)
{
    return stage8_data.lobber_lists[(unsigned)list % LOBBER_LISTS];
}

uint8_t stage8_lobber_rest(unsigned throws)
{
    return stage8_data.lobber_rests[throws & 3u];
}

int16_t stage8_lobber_leap_speed(unsigned way)
{
    return stage8_data.lobber_leap_speeds[(uint8_t)(way << 1) >> 1];
}

/* Eight bytes a piece, at eight times it in a byte. */
Stage8LobberPiece stage8_lobber_piece(unsigned piece)
{
    return stage8_data.lobber_pieces[(uint8_t)(piece << 3) >> 3];
}
