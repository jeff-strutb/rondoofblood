/*
 * stage6_b_tables.c: the tables of stage 6's objects of the overlay at sectors 0A99 to 0AA0 that the second half of its routines read
 * (stage6_b_tables.h), at the addresses the original's code read them at, in the objects' overlay.
 */
#include "data/data_internal.h"
#include "data/stage6_b_tables.h"

#define SCROLL_DRIFT 0xAFB3u
#define FACES_PLAYER 0xC00Fu
#define FLIP_BY_STATE 0xC767u
#define WALK_PHASES 0xC0EDu             /* four bytes a phase: the frame list's address, the X speed */
#define MOVE_PICKS 0xC21Bu
#define MOVE_STATES 0xC223u
#define MOVE_WAITS 0xC226u
#define LUNGE_SPEEDS 0xC25Eu
#define LUNGE_LIST 0xC260u
#define SHOUT_WAITS 0xC2E0u
#define SHOUT_LISTS 0xC2E4u
#define ARMOR_LIST 0xC347u
#define POUNCE_SPEEDS 0xC3BDu
#define POUNCE_LIST 0xC3C5u
#define FLASH_LIST 0xC401u
#define ARROW_CUES 0xC43Bu
#define ARROW_SPEEDS 0xC443u
#define PARTNER_BOXES 0xC4AAu
#define X_RANGES 0xC626u                /* four bytes a start argument: from, to */
#define WALK_WAY_SPEEDS 0xC96Cu
#define ATTACK_WAITS 0xCA8Fu
#define JUMP_SPEEDS 0xCAF7u
#define FACING_BASES 0xC8ABu
#define FACING_SPEEDS 0xC8ADu           /* four bytes a record: X speed, Y speed */
#define HITBOX_DX 0xCD39u
#define THROW_SPEEDS 0xCDB4u
#define TIMER_PAIRS 0xCDCAu
#define ANGLE_PAIRS 0xCDE6u
#define DROP_WAITS 0xD2FBu
#define BOXES_92 0xD1B9u
#define BOXES_AD 0xDC3Du
#define STAGGER_STATES 0xD5C2u
#define PATTERN_SUBSTATES 0xD743u
#define PATTERN_WORK_C 0xD74Bu
#define LUNGE_FRAMES_LIST 0xD7E1u
#define LUNGE_FRAMES_SPEEDS 0xD7FCu

static uint8_t byte_at(unsigned address)
{
    return *overlay_bytes((uint16_t)address);
}

static uint16_t word_at(unsigned address)
{
    return (uint16_t)(byte_at(address) | byte_at(address + 1u) << 8);
}

static Stage6Box box_at(unsigned address)
{
    Stage6Box box = { byte_at(address), byte_at(address + 1u), byte_at(address + 2u), byte_at(address + 3u) };

    return box;
}

uint16_t stage6_scroll_drift_step(unsigned side)
{
    return word_at(SCROLL_DRIFT + 2u * side);
}

uint8_t stage6_faces_player(uint8_t state)
{
    return byte_at(FACES_PLAYER + state);
}

uint8_t stage6_flip_by_state(uint8_t state)
{
    return byte_at(FLIP_BY_STATE + state);
}

const uint8_t *stage6_walk_list(unsigned phase)
{
    return overlay_bytes(word_at(WALK_PHASES + 4u * phase));
}

int16_t stage6_phase_walk_speed(unsigned phase)
{
    return (int16_t)word_at(WALK_PHASES + 4u * phase + 2u);
}

uint8_t stage6_move_pick(uint8_t step)
{
    return byte_at(MOVE_PICKS + step);
}

uint8_t stage6_move_state(uint8_t pick)
{
    return byte_at(MOVE_STATES + pick);
}

uint8_t stage6_move_wait(unsigned roll)
{
    return byte_at(MOVE_WAITS + (roll & 0x03u));
}

const uint8_t *stage6_lunge_list(void)
{
    return overlay_bytes(LUNGE_LIST);
}

int8_t stage6_lunge_speed(unsigned facing)
{
    return (int8_t)byte_at(LUNGE_SPEEDS + facing);
}

const uint8_t *stage6_shout_list(uint8_t phase)
{
    return overlay_bytes(word_at(SHOUT_LISTS + (uint8_t)(phase << 1)));
}

uint8_t stage6_shout_wait(unsigned roll)
{
    return byte_at(SHOUT_WAITS + (roll & 0x03u));
}

const uint8_t *stage6_armor_list(void)
{
    return overlay_bytes(ARMOR_LIST);
}

const uint8_t *stage6_pounce_list(void)
{
    return overlay_bytes(POUNCE_LIST);
}

int16_t stage6_pounce_speed(unsigned step, unsigned facing)
{
    return (int16_t)word_at(POUNCE_SPEEDS + (uint8_t)((step << 2) + (facing << 1)));
}

const uint8_t *stage6_flash_list(void)
{
    return overlay_bytes(FLASH_LIST);
}

uint8_t stage6_arrow_cue(unsigned index)
{
    return byte_at(ARROW_CUES + index);
}

int8_t stage6_arrow_speed(unsigned cue, unsigned axis)
{
    return (int8_t)byte_at(ARROW_SPEEDS + (uint8_t)(cue << 1) + axis);
}

Stage6Box stage6_partner_box(uint8_t frame)
{
    return box_at(PARTNER_BOXES + (uint8_t)((uint8_t)(frame - 1u) << 2));
}

Stage6XRange stage6_x_range(uint8_t arg)
{
    unsigned at = X_RANGES + (uint8_t)(arg << 2);
    Stage6XRange range = { word_at(at), word_at(at + 2u) };

    return range;
}

int8_t stage6_walk_way_speed(unsigned way)
{
    return (int8_t)byte_at(WALK_WAY_SPEEDS + way);
}

uint8_t stage6_attack_wait(unsigned arg, unsigned round)
{
    return byte_at(ATTACK_WAITS + (uint8_t)((uint8_t)(arg << 2) + (round & 0x03u)));
}

int8_t stage6_jump_speed(unsigned way)
{
    return (int8_t)byte_at(JUMP_SPEEDS + way);
}

Stage6Velocity stage6_facing_speed(unsigned facing, uint8_t step)
{
    unsigned at = FACING_SPEEDS + (uint8_t)((uint8_t)(step << 2) + byte_at(FACING_BASES + facing));
    Stage6Velocity speed = { (int16_t)word_at(at), (int16_t)word_at(at + 2u) };

    return speed;
}

uint8_t stage6_hitbox_dx(uint8_t frame)
{
    return byte_at(HITBOX_DX + (uint8_t)(frame - 0x80u));
}

int8_t stage6_throw_speed(unsigned bit)
{
    return (int8_t)byte_at(THROW_SPEEDS + bit);
}

uint8_t stage6_timer_pair(unsigned pair, unsigned k)
{
    return byte_at(TIMER_PAIRS + 2u * pair + k);
}

uint8_t stage6_angle_pair(unsigned pair, unsigned k)
{
    return byte_at(ANGLE_PAIRS + 2u * pair + k);
}

uint8_t stage6_drop_wait(unsigned roll)
{
    return byte_at(DROP_WAITS + (roll & 0x03u));
}

Stage6Box stage6_hit_box_92(uint8_t frame)
{
    return box_at(BOXES_92 + (uint8_t)((uint8_t)(frame - 0x92u) << 2));
}

Stage6Box stage6_hit_box_ad(uint8_t frame)
{
    return box_at(BOXES_AD + (uint8_t)((uint8_t)(frame - 0xADu) << 2));
}

uint8_t stage6_staggers_in_state(uint8_t state)
{
    return byte_at(STAGGER_STATES + state);
}

uint8_t stage6_pattern_substate(unsigned step)
{
    return byte_at(PATTERN_SUBSTATES + (step & 0x07u));
}

uint8_t stage6_pattern_pose(uint8_t substate)
{
    return byte_at(PATTERN_WORK_C + substate);
}

const uint8_t *stage6_lunge_frames_list(void)
{
    return overlay_bytes(LUNGE_FRAMES_LIST);
}

int8_t stage6_lunge_frames_speed(unsigned facing)
{
    return (int8_t)byte_at(LUNGE_FRAMES_SPEEDS + facing);
}
