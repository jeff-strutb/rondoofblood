/*
 * stage7s_tables.c: the readers of stage 7's secret route's objects' tables (stage7s_tables.h), over the tables as the game holds
 * them (stage7s_data.h, written by tools/tablegen). A table that held a count of its own is read by an index checked against that
 * count: an index past it is a fault (system/fault.h) naming the reader, and the reader reads the table's first entry.
 */
#include "data/stage7s_data.h"
#include "data/stage7s_tables.h"
#include "data/data_internal.h"
#include "system/fault.h"

/* The list a reader gives for one the tables have none of: no pairs, so it ends at its first step. */
static const FrameListData no_list[1] = { { NULL, 0, NULL, 0 } };

FrameList stage7s_list(Stage7sList list)
{
    return stage7s_data.lists[list];
}

#define COUNT(a) ((unsigned)(sizeof(a) / sizeof((a)[0])))
#define AT(reader, array, index) (stage7s_data.array[fault_index(reader, #array, (index), COUNT(stage7s_data.array))])

FrameList stage7s_sounded_list(unsigned n)
{
    FrameList found = AT("stage7s_sounded_list", sounded_lists, n);

    if (!found) {
        fault("stage7s_sounded_list", "sounded list", n, COUNT(stage7s_data.sounded_lists));
        found = no_list;
    }
    return found;
}

FrameList stage7s_drifter_list(unsigned n)
{
    FrameList found = AT("stage7s_drifter_list", drifter_lists, n);

    if (!found) {
        fault("stage7s_drifter_list", "drifter list", n, COUNT(stage7s_data.drifter_lists));
        found = no_list;
    }
    return found;
}

FrameList stage7s_ring_list(unsigned arg)
{
    FrameList found = AT("stage7s_ring_list", ring_lists, arg);

    if (!found) {
        fault("stage7s_ring_list", "ring list", arg, COUNT(stage7s_data.ring_lists));
        found = no_list;
    }
    return found;
}

FrameList stage7s_orbit_list(unsigned n)
{
    FrameList found = AT("stage7s_orbit_list", orbit_lists, n);

    if (!found) {
        fault("stage7s_orbit_list", "orbit list", n, COUNT(stage7s_data.orbit_lists));
        found = no_list;
    }
    return found;
}

uint8_t stage7s_block_wait(unsigned arg) { return AT("stage7s_block_wait", block_waits, arg); }
uint8_t stage7s_eye_shows(uint8_t boss_frame) { return AT("stage7s_eye_shows", eye_shows, boss_frame); }
int16_t stage7s_sounded_vx(unsigned facing_left) { return AT("stage7s_sounded_vx", sounded_vx, facing_left); }
uint8_t stage7s_sounded_sound(unsigned n) { return AT("stage7s_sounded_sound", sounded_sounds, n); }
int16_t stage7s_drifter_vx(unsigned facing_left) { return AT("stage7s_drifter_vx", drifter_vx, facing_left); }

Stage7sSpeed stage7s_drifter_speed(unsigned n)
{
    return AT("stage7s_drifter_speed", drifter_speeds, n);
}

int16_t stage7s_shard_step(unsigned pick) { return stage7s_data.shard_steps[data_index(pick, 8u, __func__)]; }
int16_t stage7s_shard_vx(unsigned pick) { return stage7s_data.shard_vx[data_index(pick, 8u, __func__)]; }
int16_t stage7s_shard_vy(unsigned pick) { return stage7s_data.shard_vy[data_index(pick, 8u, __func__)]; }
int16_t stage7s_bouncer_vx(unsigned facing_left) { return AT("stage7s_bouncer_vx", bouncer_vx, facing_left); }
uint16_t stage7s_bouncer_speed(unsigned pick) { return stage7s_data.bouncer_speeds[data_index(pick, 8u, __func__)]; }
uint8_t stage7s_bouncer_angle(unsigned arg) { return AT("stage7s_bouncer_angle", bouncer_angles, arg); }
uint8_t stage7s_bouncer_half_h(unsigned frame_less_17) { return AT("stage7s_bouncer_half_h", bouncer_half_h, frame_less_17); }
uint8_t stage7s_hunter_turn(unsigned pick) { return stage7s_data.hunter_turns[data_index(pick, 4u, __func__)]; }
uint8_t stage7s_ring_angle(unsigned arg) { return AT("stage7s_ring_angle", ring_angles, arg); }
uint8_t stage7s_orbit_angle(unsigned n) { return AT("stage7s_orbit_angle", orbit_angles, n); }

/* The stock is at most 4 (object/stage7s_kinds.c stage7s_kind_22). */
uint8_t stage7s_cage_item(unsigned stock) { return stage7s_data.cage_items[data_index(stock, STAGE7S_CAGE_STOCKS, __func__)]; }

MapPlace stage7s_watch_place(void)
{
    return stage7s_data.watch_place;
}

/* ---- the boss ---- */

FrameList stage7s_boss_list(Stage7sBossList list)
{
    return stage7s_data.boss_lists[list];
}

uint8_t stage7s_boss_frame_list(uint8_t frame)
{
    return AT("stage7s_boss_frame_list", boss_frame_lists, frame);
}

bool stage7s_boss_hitbox(uint8_t frame_less_one, Stage7sHitbox *box)
{
    const Stage7sBossBox *b = &AT("stage7s_boss_hitbox", boss_hitboxes, frame_less_one);

    if (!b->present)
        return false;
    *box = b->box;
    return true;
}

uint8_t stage7s_boss_drift_wait(unsigned pick) { return stage7s_data.boss_drift_waits[data_index(pick, 4u, __func__)]; }
uint16_t stage7s_boss_drift_speed(unsigned count) { return stage7s_data.boss_drift_speeds[data_index(count, 4u, __func__)]; }
uint8_t stage7s_boss_drift_slow(unsigned count) { return stage7s_data.boss_drift_slows[data_index(count, 8u, __func__)]; }
uint8_t stage7s_boss_drift_pause(unsigned pick) { return stage7s_data.boss_drift_pauses[data_index(pick, 4u, __func__)]; }
uint8_t stage7s_boss_attack(uint8_t row_and_count) { return AT("stage7s_boss_attack", boss_attacks, row_and_count); }
uint8_t stage7s_boss_appear_place(unsigned pick) { return stage7s_data.boss_appear_places[data_index(pick, 8u, __func__)]; }

/* The orbiters are numbered 0 to 7 (object/stage7s_boss.c send_orbiter). */
uint8_t stage7s_boss_orbit_angle(unsigned n) { return stage7s_data.boss_orbit_angles[data_index(n, STAGE7S_ORBITERS, __func__)]; }
/* The original masks here: object/calls_b11.c:453 (the index is masked to its low two bits). */
uint8_t stage7s_boss_orbit_sound(unsigned n) { return stage7s_data.boss_orbit_sounds[n & 3u]; }
