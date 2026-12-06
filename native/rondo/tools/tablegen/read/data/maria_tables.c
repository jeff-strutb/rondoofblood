/*
 * maria_tables.c: Maria's tables, read from her overlay by their places in it. This is the one file that knows where each
 * table lies (maria_tables.h).
 *
 * The overlay is scene 1's first read: eight sectors, 16 KB, run at $A000 to $DFFF. A table lies at the offset its run
 * address gives from $A000.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/data.h"
#include "data/maria_tables.h"
#include "system/dev_state.h"

enum { MARIA_SCENE = 1, OVERLAY_BYTES = 8 * 2048, BASE = 0xA000, ANIMATION_LISTS = 0xBF3D, OBJECT_ANIMATIONS = 0xDDDD,
       MT_WORD_FIRST = 0x100 };

static const uint16_t byte_at[MT_BYTE_TABLES] = {
    [MT_FOOT_Y_BY_STATE] = 0xA118,
    [MT_HIT_TIMERS] = 0xA35E,
    [MT_CRASH_KINDS] = 0xA3AD,
    [MT_CRASH_SOUNDS] = 0xA3B6,
    [MT_ITEM4_BY_STATE] = 0xA4B2,
    [MT_LEDGE_STATES] = 0xABF3,
    [MT_LEDGE_FRAMES] = 0xABF7,
    [MT_LEDGE_ANIMATIONS] = 0xABFB,
    [MT_LEDGE_NUDGE_X] = 0xABFF,
    [MT_LEDGE_NUDGE_Y] = 0xAC07,
    [MT_LEDGE_NUDGE_X_BEHIND] = 0xAC0F,
    [MT_LEDGE_NUDGE_Y_BEHIND] = 0xAC17,
    [MT_CLIMB_MOVE_SPEEDS] = 0xAD5B,
    [MT_CLIMB_PADS_A] = 0xADDC,
    [MT_CLIMB_PADS_B] = 0xADE0,
    [MT_CLIMB_PADS_C] = 0xADE4,
    [MT_CLIMB_TURN_PADS_A] = 0xADE8,
    [MT_CLIMB_TURN_PADS_B] = 0xADEC,
    [MT_CLIMB_TURN_PADS_C] = 0xADF0,
    [MT_CLIMB_TURN_ANIMATIONS] = 0xADF4,
    [MT_CLIMB_TURN_FRAMES] = 0xADF8,
    [MT_CLIMB_TURN_FACINGS] = 0xADFC,
    [MT_CLIMB_TURN_STATES] = 0xAE00,
    [MT_CLIMB_LOW_LOOKS] = 0xAE64,
    [MT_CLIMB_FACINGS] = 0xAF27,
    [MT_CLIMB_TURN_PADS] = 0xAF2B,
    [MT_CLIMB_FRAMES] = 0xAF2D,
    [MT_CLIMB_WORK] = 0xAF2F,
    [MT_SLIDE_AHEAD] = 0xB095,
    [MT_HURT_THROW_KINDS] = 0xB4B3,
    [MT_PAD_SEQUENCE_DIRECTIONS] = 0xB96B,
    [MT_TURN_STATES] = 0xBA54,
    [MT_INVINCIBLE_SCRIPTS] = 0xBABB,
    [MT_INVINCIBLE_MARKS] = 0xBAC1,
    [MT_PROBE_OFFSETS] = 0xBADA,
    [MT_ITEM_SECOND_COSTS] = 0xBCD5,
    [MT_ITEM_THROW_COSTS] = 0xBCDE,
    [MT_ITEM_THROW_LISTS] = 0xBCE7,
    [MT_ITEM_THROW_SCRIPTS] = 0xBCF0,
    [MT_ITEM_COSTS] = 0xBD4A,
    [MT_ITEM_CRASH_LISTS] = 0xBD53,
    [MT_ITEM_CRASH_SCRIPTS] = 0xBD5C,
    [MT_COLUMN_OFFSETS] = 0xBE69,
    [MT_WALL_REACH] = 0xBE73,
    [MT_WALL_LIFT] = 0xBE75,
    [MT_WALL_LIFT_HIGH] = 0xBE7B,
    [MT_WALL_PUSH_BITS] = 0xBE81,
    [MT_ANIMATION_SOUNDS] = 0xC1A8,
    [MT_ANIMATION_HITBOX_INDEX] = 0xC200,
    [MT_ANIMATION_HITBOX] = 0xC258,
    [MT_COMPANION_Y_OFFSETS] = 0xC63D,
    [MT_COMPANION_X_OFFSETS] = 0xC641,
    [MT_SLOT_PLACES] = 0xC6BD,
    [MT_SLOT_PLACE_BY_STATE] = 0xC6D1,
    [MT_ATTACK_ANGLES] = 0xC823,
    [MT_KIND2_WALL_AHEAD] = 0xCA6D,
    [MT_KIND2_DROP_AHEAD] = 0xCAD4,
    [MT_KIND2_FLOOR_AHEAD] = 0xCAD6,
    [MT_KIND2_STEP_AHEAD] = 0xCBDD,
    [MT_ITEM3_ANGLES] = 0xCF8D,
    [MT_ITEM3_TURNS] = 0xCFC6,
    [MT_PIECE_FACINGS] = 0xD16A,
    [MT_PIECE_VY_LO] = 0xD170,
    [MT_PIECE_VY_HI] = 0xD176,
    [MT_PIECE_VX] = 0xD17C,
    [MT_ITEM8_ADDS] = 0xD24B,
    [MT_ITEM8_TIMERS] = 0xD253,
    [MT_ITEM8_ANGLES] = 0xD25B,
    [MT_ITEM8_ANIMATIONS] = 0xD263,
    [MT_CRASH1_SOUNDS] = 0xD305,
    [MT_FRAME_BY_PLAYER_FRAME] = 0xD3D1,
    [MT_CRASH0_PIECE_FRAMES] = 0xD57C,
    [MT_KIND15_START_PLACES] = 0xD9E5,
    [MT_KIND15_RIDE_SPEEDS_HI] = 0xD9E9,
    [MT_KIND15_START_PLACES_LEFT] = 0xD9ED,
    [MT_KIND15_RAIN_PLACES] = 0xDA05,
    [MT_KIND19_TARGETS_X] = 0xDBB5,
    [MT_KIND19_TARGETS_Y] = 0xDBBF,
    [MT_KIND19_ANIMATIONS] = 0xDBC9,
    [MT_KIND19_WAITS] = 0xDBD3,
    [MT_KIND23_SPEEDS_Y_LO] = 0xDCEF,
    [MT_KIND23_SPEEDS_Y_HI] = 0xDCF8,
    [MT_KIND23_SPEEDS_X_LO] = 0xDD01,
    [MT_KIND23_SPEEDS_X_HI] = 0xDD0A,
};

static const uint16_t word_at[MT_WORD_TABLES - MT_WORD_FIRST] = {
    [MT_WALK_SPEEDS - MT_WORD_FIRST] = 0xA6C4,
    [MT_AIR_TURN_SPEEDS - MT_WORD_FIRST] = 0xA9C1,
    [MT_TURN_SPEEDS - MT_WORD_FIRST] = 0xA9C5,
    [MT_FALL_DRIFT_SPEEDS - MT_WORD_FIRST] = 0xAD16,
    [MT_SLIDE_SPEEDS - MT_WORD_FIRST] = 0xB0FF,
    [MT_SLIDE_FRICTION - MT_WORD_FIRST] = 0xB1AB,
    [MT_SLIDE_AIR_SPEEDS - MT_WORD_FIRST] = 0xB1B1,
    [MT_CRAWL_SPEEDS - MT_WORD_FIRST] = 0xB21E,
    [MT_THROW_SPEEDS_X - MT_WORD_FIRST] = 0xB4C4,
    [MT_THROWN_LAND_SPEEDS_X - MT_WORD_FIRST] = 0xB56A,
    [MT_KNOCK_SPEEDS - MT_WORD_FIRST] = 0xB653,
    [MT_ITEM4_WALK_SPEEDS - MT_WORD_FIRST] = 0xB809,
    [MT_OBJECT_SPEEDS_Y - MT_WORD_FIRST] = 0xC29A,
    [MT_OBJECT_SPEEDS_X - MT_WORD_FIRST] = 0xC2ED,
    [MT_OBJECT_ACCEL_STEPS - MT_WORD_FIRST] = 0xC8A2,
    [MT_PIECE_SPEEDS_X - MT_WORD_FIRST] = 0xCD96,
    [MT_CRASH1_SIDES - MT_WORD_FIRST] = 0xD3CD,
    [MT_CRASH0_PIECE_PLACES - MT_WORD_FIRST] = 0xD580,
    [MT_KIND15_START_SPEEDS_X - MT_WORD_FIRST] = 0xD9F5,
    [MT_KIND15_START_SPEEDS_Y - MT_WORD_FIRST] = 0xD9FD,
    [MT_KIND24_SPEEDS - MT_WORD_FIRST] = 0xDD74,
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
    count = scene_steps(MARIA_SCENE, steps, sizeof steps / sizeof steps[0]);
    for (i = 0; i < count && i < sizeof steps / sizeof steps[0]; i++) {
        if (steps[i].kind != SCENE_STEP_READ)
            continue;
        if (scene_read(&steps[i], overlay, OVERLAY_BYTES) != OVERLAY_BYTES) {
            fprintf(stderr, "maria: Maria's overlay is short: run tools/extract_assets.py again\n");
            exit(1);
        }
        loaded = 1;
        return;
    }
    fprintf(stderr, "maria: Maria's overlay is not in the assets: run tools/extract_assets.py again\n");
    exit(1);
}

static uint8_t at(unsigned address)
{
    load();
    if (address < BASE || address - BASE >= OVERLAY_BYTES) {
        fprintf(stderr, "maria: a read outside Maria's overlay\n");
        exit(1);
    }
    return overlay[address - BASE];
}

uint8_t maria_table8(MariaTable table, unsigned index)
{
    return at(byte_at[table] + index);
}

uint16_t maria_table16(MariaTable table, unsigned index)
{
    unsigned address = word_at[table - MT_WORD_FIRST] + 2 * index;

    return (uint16_t)(at(address) | at(address + 1) << 8);
}

static const uint8_t *list_at(unsigned table, unsigned animation)
{
    unsigned entry = table + 2 * animation;
    unsigned list = at(entry) | at(entry + 1) << 8;

    at(list);
    return &overlay[list - BASE];
}

const uint8_t *maria_animation_list(unsigned animation)
{
    return list_at(ANIMATION_LISTS, animation);
}

const uint8_t *maria_object_animation_list(unsigned animation)
{
    return list_at(OBJECT_ANIMATIONS, animation);
}

const uint8_t *maria_overlay_image(unsigned *base)
{
    load();
    *base = BASE;
    return overlay;
}
