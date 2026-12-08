/*
 * stage6_b_tables.c: the readers of stage 6's second part of the objects' tables (stage6_b_tables.h), over the tables as the game
 * holds them (stage6_b_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one; where the original's index had no bound of its own, the values the callers give (tools/tablegen/gen_stage6_b.c names
 * them), and a reader given another index stops with a message.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage6_b_data.h"
#include "data/stage6_b_tables.h"

#define PARTNER_FIRST_FRAME 1u
#define HITBOX_FIRST_FRAME 0x80u
#define FIRST_BOX_92 0x92u
#define FIRST_BOX_AD 0xADu
#define FACING_STEPS 5u                 /* a leaper's steps 0 to 4 for each facing */

/* An index the callers never give: no table of the game holds an entry for it. */
static unsigned within(unsigned index, unsigned count, const char *what)
{
    if (index >= count) {
        fprintf(stderr, "rondo: stage 6 has no %s %u\n", what, index);
        exit(1);
    }
    return index;
}

/* An index past the end of the table the reader reads: the original read the bytes after the table, which are another table's or code;
   no object of the game does (the limit is the table's own extent in the original's overlay, STAGE6_B_* in stage6_b_data.h). */
static unsigned inside(unsigned index, unsigned count, const char *reader)
{
    if (index >= count) {
        fprintf(stderr, "rondo: %s: index %u, the table has %u entries\n", reader, index, count);
        exit(1);
    }
    return index;
}

/* The side of the scroll speed's sign: 0 right, 1 left. */
uint16_t stage6_scroll_drift_step(unsigned side)
{
    return stage6_b_data.scroll_drift_steps[within(side, 2, "scroll side")];
}

uint8_t stage6_faces_player(uint8_t state)
{
    return stage6_b_data.faces_player[inside(state, STAGE6_B_FACES_PLAYER_STATES, __func__)];
}

uint8_t stage6_flip_by_state(uint8_t state)
{
    return stage6_b_data.flip_by_state[inside(state, STAGE6_B_FLIP_STATES, __func__)];
}

FrameList stage6_walk_list(unsigned phase)
{
    return stage6_b_data.walk_lists[within(phase, 4, "walk phase")];
}

int16_t stage6_phase_walk_speed(unsigned phase)
{
    return stage6_b_data.phase_walk_speeds[within(phase, 4, "walk phase")];
}

uint8_t stage6_move_pick(uint8_t step)
{
    return stage6_b_data.move_picks[within(step, 8, "move step")];
}

uint8_t stage6_move_state(uint8_t pick)
{
    return stage6_b_data.move_states[within(pick, STAGE6_B_MOVE_STATES, "move entry")];
}

uint8_t stage6_move_wait(unsigned roll)
{
    return stage6_b_data.move_waits[roll & 0x03u];
}

FrameList stage6_lunge_list(void)
{
    return stage6_b_data.lunge_list;
}

int8_t stage6_lunge_speed(unsigned facing)
{
    return stage6_b_data.lunge_speeds[within(facing, 2, "facing")];
}

FrameList stage6_shout_list(uint8_t phase)
{
    return stage6_b_data.shout_lists[within(phase, 2, "shout phase")];
}

uint8_t stage6_shout_wait(unsigned roll)
{
    return stage6_b_data.shout_waits[roll & 0x03u];
}

FrameList stage6_armor_list(void)
{
    return stage6_b_data.armor_list;
}

FrameList stage6_pounce_list(void)
{
    return stage6_b_data.pounce_list;
}

/* Two words a frame, one for each facing: the frames $0C and $0D. */
int16_t stage6_pounce_speed(unsigned step, unsigned facing)
{
    return stage6_b_data.pounce_speeds[within(step, 2, "pounce frame") * 2u + within(facing, 2, "facing")];
}

FrameList stage6_flash_list(void)
{
    return stage6_b_data.flash_list;
}

uint8_t stage6_arrow_cue(unsigned index)
{
    return stage6_b_data.arrow_cues[within(index, 8, "arrow cue")];
}

int16_t stage6_arrow_speed(unsigned cue, unsigned axis)
{
    Stage6Offset speed = stage6_b_data.arrow_speeds[within(cue, 8, "arrow cue")];

    return within(axis, 2, "arrow axis") == 0 ? speed.x : speed.y;
}

/* Four bytes a frame at four times (frame less 1), in a byte. */
/* The original masks here: object/enemies_stage0a_temp.c:1802 (the row is the byte of the frame difference shifted left twice, so bits 6 and 7 fall off (64 rows)). */
Stage6Box stage6_partner_box(uint8_t frame)
{
    return stage6_b_data.partner_boxes[(uint8_t)(frame - PARTNER_FIRST_FRAME) & 0x3Fu];
}

/* Four bytes an argument, at the argument quadrupled in the original. */
Stage6XRange stage6_x_range(uint8_t arg)
{
    return stage6_b_data.x_ranges[inside(arg, STAGE6_B_X_RANGES, __func__)];
}

int16_t stage6_walk_way_speed(unsigned way)
{
    return stage6_b_data.walk_way_speeds[within(way, 2, "way")];
}

uint8_t stage6_attack_wait(unsigned arg, unsigned round)
{
    return stage6_b_data.attack_waits[inside((uint8_t)((uint8_t)(arg << 2) + (round & 0x03u)), STAGE6_B_ATTACK_WAITS, __func__)];
}

int16_t stage6_jump_speed(unsigned way)
{
    return stage6_b_data.jump_speeds[within(way, 2, "way")];
}

/* Four bytes a record, at four times the step plus the facing's base (0 or 20), in a byte: the steps 0 to 4 of each facing. */
Stage6Velocity stage6_facing_speed(unsigned facing, uint8_t step)
{
    return stage6_b_data.facing_speeds[within(facing, 2, "facing") * FACING_STEPS + within(step, FACING_STEPS, "leaper step")];
}

uint8_t stage6_hitbox_dx(uint8_t frame)
{
    return stage6_b_data.hitbox_dx[inside((uint8_t)(frame - HITBOX_FIRST_FRAME), STAGE6_B_HITBOX_DX, __func__)];
}

int16_t stage6_throw_speed(unsigned bit)
{
    return stage6_b_data.throw_speeds[within(bit, 2, "start argument bit")];
}

uint16_t stage6_timer(unsigned pair)
{
    return stage6_b_data.timers[within(pair, 4, "timer pair")];
}

uint16_t stage6_angle(unsigned pair)
{
    return stage6_b_data.angles[within(pair, 4, "angle pair")];
}

uint8_t stage6_drop_wait(unsigned roll)
{
    return stage6_b_data.drop_waits[roll & 0x03u];
}

Stage6Box stage6_hit_box_92(uint8_t frame)
{
    return stage6_b_data.hit_boxes_92[inside((uint8_t)(frame - FIRST_BOX_92), STAGE6_B_HIT_BOXES_92, __func__)];
}

/* HitBoxByFrame0A9F_5F4 (@routine 0A9F:5F4, objects/leaf_c.c:545): the row's offset is (uint8_t)((uint8_t)(frame - $AD) << 2), a byte, so the row is
   the frame less $AD within 64 rows: kind $36's first frame (frame 0, before its record is loaded) is row 19. The table has 32 rows ($DC3D to
   $DCBD, then code); a row past them reads code bytes there. */
Stage6Box stage6_hit_box_ad(uint8_t frame)
{
    return stage6_b_data.hit_boxes_ad[inside((uint8_t)(frame - FIRST_BOX_AD) & 0x3Fu, STAGE6_B_HIT_BOXES_AD, __func__)];
}

uint8_t stage6_staggers_in_state(uint8_t state)
{
    return stage6_b_data.staggers_in_state[inside(state, STAGE6_B_STAGGER_STATES, __func__)];
}

uint8_t stage6_pattern_substate(unsigned step)
{
    return stage6_b_data.pattern_substates[step & 0x07u];
}

uint8_t stage6_pattern_pose(uint8_t substate)
{
    return stage6_b_data.pattern_poses[within(substate, STAGE6_B_POSES, "pattern substate")];
}

FrameList stage6_lunge_frames_list(void)
{
    return stage6_b_data.lunge_frames_list;
}

int16_t stage6_lunge_frames_speed(unsigned facing)
{
    return stage6_b_data.lunge_frames_speeds[within(facing, 2, "facing")];
}
