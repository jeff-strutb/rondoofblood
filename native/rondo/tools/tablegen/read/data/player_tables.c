/*
 * player_tables.c: Richter's tables, read from the player overlay by their places in it. This is the one file that knows
 * where each table lies (player_tables.h).
 *
 * The overlay is scene 0's first read: eight sectors, 16 KB, run at $A000 to $DFFF. A table lies at the offset its run
 * address gives from $A000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/player_tables.h"
#include "system/dev_state.h"

enum { PLAYER_SCENE = 0, OVERLAY_BYTES = 8 * 2048, BASE = 0xA000, ANIMATION_LISTS = 0xBC1B };

/* Each table's run address, in the order of PlayerTable's byte tables and then its word tables. */
static const uint16_t byte_at[PT_BYTE_TABLES] = {
    [PT_FOOT_Y_BY_STATE] = 0xA0FF, [PT_HIT_INVULNERABLE_FRAMES] = 0xA2DC, [PT_ATTACK_ANIMATIONS] = 0xA51D,
    [PT_LEDGE_NUDGE] = 0xA5EE, [PT_LEDGE_NUDGE_B] = 0xA5F0, [PT_AIR_STEP3_FRAMES] = 0xAAFD,
    [PT_AIR_STEP3_ANIMATIONS] = 0xAAFF, [PT_AIR_ATTACK_ANIMATIONS] = 0xAC81, [PT_LAND_ATTACK_ANIMATIONS] = 0xAD08,
    [PT_CLIMB_LAND_ATTACK_ANIMATIONS] = 0xAD0C, [PT_CLIMB_LAND_STATES] = 0xAE42, [PT_CLIMB_LAND_FRAMES] = 0xAE46,
    [PT_CLIMB_LAND_ANIMATIONS] = 0xAE4A, [PT_CLIMB_LAND_STEPS_RIGHT] = 0xAE4E, [PT_CLIMB_LAND_STEPS_LEFT] = 0xAE56,
    [PT_CRASH_FRAMES] = 0xAF4C, [PT_CLIMB_STEP_SPEEDS] = 0xAF8F, [PT_CLIMB_PAD_ON] = 0xB017,
    [PT_CLIMB_PAD_ON_ACROSS] = 0xB01B, [PT_CLIMB_PAD_ON_UP_DOWN] = 0xB01F, [PT_CLIMB_PAD_BACK] = 0xB023,
    [PT_CLIMB_PAD_BACK_ACROSS] = 0xB027, [PT_CLIMB_PAD_BACK_UP_DOWN] = 0xB02B, [PT_CLIMB_BACK_ANIMATIONS] = 0xB02F,
    [PT_CLIMB_BACK_FRAMES] = 0xB033, [PT_CLIMB_BACK_FACINGS] = 0xB037, [PT_CLIMB_BACK_STATES] = 0xB03B,
    [PT_CLIMB_ANIMATIONS] = 0xB03F, [PT_CLIMB_LOW_OFFSETS] = 0xB09E, [PT_CLIMB_REACH_FACINGS] = 0xB1A0,
    [PT_CLIMB_PULL_STEPS] = 0xB1A2, [PT_CLIMB_PULL_PADS] = 0xB1A4, [PT_CRASH_END_FRAMES] = 0xB1A6,
    [PT_CRASH_END_ANIMATIONS] = 0xB1A8, [PT_CLIMB_STEPS_HURT_AS_STANDING] = 0xB37D,
    [PT_HURT_FROM_AIR_STATES] = 0xB428, [PT_HURT_RESUME_FRAMES] = 0xB5D5, [PT_TURN_STATES] = 0xB72D,
    [PT_INVINCIBLE_SCRIPTS] = 0xB792, [PT_INVINCIBLE_MARKS] = 0xB798, [PT_PROBE_OFFSETS] = 0xB7B1,
    [PT_ITEM_COSTS] = 0xB84D, [PT_ITEM_CRASH_LISTS] = 0xB856, [PT_ITEM_CRASH_SCRIPTS] = 0xB85F,
    [PT_ITEM_THIRD_COSTS] = 0xBA0B, [PT_ITEM_SECOND_COSTS] = 0xBA14, [PT_ITEM_USE_COSTS] = 0xBA1D,
    [PT_ITEM_USE_LISTS] = 0xBA26, [PT_ITEM_USE_SCRIPTS] = 0xBA2F, [PT_ITEM_ATTACKS] = 0xBA38,
    [PT_COLUMN_OFFSETS] = 0xBB4D, [PT_WALL_REACH] = 0xBB57, [PT_WALL_LIFT] = 0xBB59, [PT_WALL_LIFT_HIGH] = 0xBB5F,
    [PT_WALL_PUSH_BITS] = 0xBB65, [PT_ANIMATION_SOUNDS] = 0xBE8E, [PT_ANIMATION_HITBOX_INDEX] = 0xBF08,
    [PT_ANIMATION_HITBOX] = 0xBF84, [PT_DEATH_PIECE_Y_SPEED] = 0xC1E8, [PT_DEATH_PIECE_X_OFFSET] = 0xC218,
    [PT_DEATH_PIECE_Y_OFFSET] = 0xC228, [PT_COMPANION_PLACE_Y] = 0xC2EF, [PT_COMPANION_PLACE_X] = 0xC2F3,
    [PT_WHIP_ANIMATIONS] = 0xC505, [PT_CHARGE_PADS] = 0xC4EB, [PT_FLASH_FLAGS] = 0xC4F9, [PT_FRAME_HITBOXES] = 0xDD56,
    [PT_OBJECT_HITBOXES] = 0xDDE8
};

static const uint16_t word_at[PT_WORD_TABLES - PT_WALK_SPEEDS] = {
    [PT_WALK_SPEEDS - PT_WALK_SPEEDS] = 0xA490, [PT_BACKSTEP_SPEEDS - PT_WALK_SPEEDS] = 0xA4A6,
    [PT_JUMP_SPEEDS - PT_WALK_SPEEDS] = 0xA4AA, [PT_KNOCK_SPEEDS - PT_WALK_SPEEDS] = 0xA6C1,
    [PT_FALL_DRIFT_SPEEDS - PT_WALK_SPEEDS] = 0xAA0D, [PT_AIR_TURN_SPEEDS - PT_WALK_SPEEDS] = 0xAB85,
    [PT_THROW_SPEEDS_X - PT_WALK_SPEEDS] = 0xB435, [PT_THROWN_LAND_SPEEDS_X - PT_WALK_SPEEDS] = 0xB4C1,
    [PT_KNOCK_SPEEDS_X - PT_WALK_SPEEDS] = 0xB5AA, [PT_LEAP_SPEEDS - PT_WALK_SPEEDS] = 0xC072,
    [PT_OBJECT_SPEEDS_Y - PT_WALK_SPEEDS] = 0xBFCB, [PT_OBJECT_SPEEDS_X - PT_WALK_SPEEDS] = 0xBFEC,
    [PT_DEATH_PIECE_X_SPEED - PT_WALK_SPEEDS] = 0xC1F8
};

static uint8_t overlay[OVERLAY_BYTES];
STATE_KEEP(overlay);
static int loaded;
STATE_KEEP(loaded);

static void load(void)
{
    SceneStep steps[32];
    unsigned count, i;

    if (loaded)
        return;
    count = scene_steps(PLAYER_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (scene_read(&steps[i], overlay, OVERLAY_BYTES) != OVERLAY_BYTES) {
            fprintf(stderr, "player: the player overlay is short: run tools/extract_assets.py again\n");
            exit(1);
        }
        loaded = 1;
        return;
    }
    fprintf(stderr, "player: the player overlay is not in the assets: run tools/extract_assets.py again\n");
    exit(1);
}

static uint8_t at(unsigned address)
{
    load();
    if (address < BASE || address - BASE >= OVERLAY_BYTES) {
        fprintf(stderr, "player: a read outside the player overlay\n");
        exit(1);
    }
    return overlay[address - BASE];
}

uint8_t player_table8(PlayerTable table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t player_table16(PlayerTable table, unsigned index)
{
    unsigned address = word_at[table - PT_WALK_SPEEDS] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}

const uint8_t *player_animation_list(unsigned animation)
{
    unsigned entry = ANIMATION_LISTS + 2 * animation;
    unsigned list = at(entry) | at(entry + 1) << 8;

    at(list);
    return &overlay[list - BASE];
}

const uint8_t *player_overlay_image(unsigned *base)
{
    load();
    *base = BASE;
    return overlay;
}
