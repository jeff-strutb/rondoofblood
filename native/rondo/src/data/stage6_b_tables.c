/*
 * stage6_b_tables.c: the readers of stage 6's second part of the objects' tables (stage6_b_tables.h), over the tables as the game
 * holds them (stage6_b_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where
 * it took one; where the original's index had no bound of its own, the values the callers give (tools/tablegen/gen_stage6_b.c names
 * them), and a reader given another index takes it as a fault (system/fault.h) and reads the table's first entry.
 */
#include "data/stage6_b_data.h"
#include "data/stage6_b_tables.h"
#include "system/fault.h"

#define PARTNER_FIRST_FRAME 1u
#define HITBOX_FIRST_FRAME 0x80u
#define FIRST_BOX_92 0x92u
#define FIRST_BOX_AD 0xADu
#define FACING_STEPS 5u                 /* a leaper's steps 0 to 4 for each facing */

/* The side of the scroll speed's sign: 0 right, 1 left. */
uint16_t stage6_scroll_drift_step(unsigned side)
{
    return stage6_b_data.scroll_drift_steps[fault_index("stage6_scroll_drift_step", "scroll side", side, 2)];
}

uint8_t stage6_faces_player(uint8_t state)
{
    return stage6_b_data.faces_player[fault_index("stage6_faces_player", "index", state, STAGE6_B_FACES_PLAYER_STATES)];
}

uint8_t stage6_flip_by_state(uint8_t state)
{
    return stage6_b_data.flip_by_state[fault_index("stage6_flip_by_state", "index", state, STAGE6_B_FLIP_STATES)];
}

FrameList stage6_walk_list(unsigned phase)
{
    return stage6_b_data.walk_lists[fault_index("stage6_walk_list", "walk phase", phase, 4)];
}

int16_t stage6_phase_walk_speed(unsigned phase)
{
    return stage6_b_data.phase_walk_speeds[fault_index("stage6_phase_walk_speed", "walk phase", phase, 4)];
}

uint8_t stage6_move_pick(uint8_t step)
{
    return stage6_b_data.move_picks[fault_index("stage6_move_pick", "move step", step, 8)];
}

uint8_t stage6_move_state(uint8_t pick)
{
    return stage6_b_data.move_states[fault_index("stage6_move_state", "move entry", pick, STAGE6_B_MOVE_STATES)];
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
    return stage6_b_data.lunge_speeds[fault_index("stage6_lunge_speed", "facing", facing, 2)];
}

FrameList stage6_shout_list(uint8_t phase)
{
    return stage6_b_data.shout_lists[fault_index("stage6_shout_list", "shout phase", phase, 2)];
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
    return stage6_b_data.pounce_speeds[fault_index("stage6_pounce_speed", "pounce frame", step, 2) * 2u + fault_index("stage6_pounce_speed", "facing", facing, 2)];
}

FrameList stage6_flash_list(void)
{
    return stage6_b_data.flash_list;
}

uint8_t stage6_arrow_cue(unsigned index)
{
    return stage6_b_data.arrow_cues[fault_index("stage6_arrow_cue", "arrow cue", index, 8)];
}

int16_t stage6_arrow_speed(unsigned cue, unsigned axis)
{
    Stage6Offset speed = stage6_b_data.arrow_speeds[fault_index("stage6_arrow_speed", "arrow cue", cue, 8)];

    return fault_index("stage6_arrow_speed", "arrow axis", axis, 2) == 0 ? speed.x : speed.y;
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
    return stage6_b_data.x_ranges[fault_index("stage6_x_range", "index", arg, STAGE6_B_X_RANGES)];
}

int16_t stage6_walk_way_speed(unsigned way)
{
    return stage6_b_data.walk_way_speeds[fault_index("stage6_walk_way_speed", "way", way, 2)];
}

uint8_t stage6_attack_wait(unsigned arg, unsigned round)
{
    return stage6_b_data.attack_waits[fault_index("stage6_attack_wait", "index", (uint8_t)((uint8_t)(arg << 2) + (round & 0x03u)), STAGE6_B_ATTACK_WAITS)];
}

int16_t stage6_jump_speed(unsigned way)
{
    return stage6_b_data.jump_speeds[fault_index("stage6_jump_speed", "way", way, 2)];
}

/* Four bytes a record, at four times the step plus the facing's base (0 or 20), in a byte: the steps 0 to 4 of each facing. */
Stage6Velocity stage6_facing_speed(unsigned facing, uint8_t step)
{
    return stage6_b_data.facing_speeds[fault_index("stage6_facing_speed", "facing", facing, 2) * FACING_STEPS + fault_index("stage6_facing_speed", "leaper step", step, FACING_STEPS)];
}

uint8_t stage6_hitbox_dx(uint8_t frame)
{
    return stage6_b_data.hitbox_dx[fault_index("stage6_hitbox_dx", "index", (uint8_t)(frame - HITBOX_FIRST_FRAME), STAGE6_B_HITBOX_DX)];
}

int16_t stage6_throw_speed(unsigned bit)
{
    return stage6_b_data.throw_speeds[fault_index("stage6_throw_speed", "start argument bit", bit, 2)];
}

uint16_t stage6_timer(unsigned pair)
{
    return stage6_b_data.timers[fault_index("stage6_timer", "timer pair", pair, 4)];
}

uint16_t stage6_angle(unsigned pair)
{
    return stage6_b_data.angles[fault_index("stage6_angle", "angle pair", pair, 4)];
}

uint8_t stage6_drop_wait(unsigned roll)
{
    return stage6_b_data.drop_waits[roll & 0x03u];
}

Stage6Box stage6_hit_box_92(uint8_t frame)
{
    return stage6_b_data.hit_boxes_92[fault_index("stage6_hit_box_92", "index", (uint8_t)(frame - FIRST_BOX_92), STAGE6_B_HIT_BOXES_92)];
}

/* HitBoxByFrame0A9F_5F4 (@routine 0A9F:5F4, objects/leaf_c.c:545): the row's offset is (uint8_t)((uint8_t)(frame - $AD) << 2), a byte, so the row is
   the frame less $AD within 64 rows: kind $36's first frame (frame 0, before its record is loaded) is row 19. The table has 32 rows ($DC3D to
   $DCBD, then code); a row past them reads code bytes there. */
Stage6Box stage6_hit_box_ad(uint8_t frame)
{
    return stage6_b_data.hit_boxes_ad[fault_index("stage6_hit_box_ad", "index", (uint8_t)(frame - FIRST_BOX_AD) & 0x3Fu, STAGE6_B_HIT_BOXES_AD)];
}

uint8_t stage6_staggers_in_state(uint8_t state)
{
    return stage6_b_data.staggers_in_state[fault_index("stage6_staggers_in_state", "index", state, STAGE6_B_STAGGER_STATES)];
}

uint8_t stage6_pattern_substate(unsigned step)
{
    return stage6_b_data.pattern_substates[step & 0x07u];
}

uint8_t stage6_pattern_pose(uint8_t substate)
{
    return stage6_b_data.pattern_poses[fault_index("stage6_pattern_pose", "pattern substate", substate, STAGE6_B_POSES)];
}

FrameList stage6_lunge_frames_list(void)
{
    return stage6_b_data.lunge_frames_list;
}

int16_t stage6_lunge_frames_speed(unsigned facing)
{
    return stage6_b_data.lunge_frames_speeds[fault_index("stage6_lunge_frames_speed", "facing", facing, 2)];
}
