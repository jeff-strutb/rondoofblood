/*
 * stage7s_tables.c: the readers of stage 7's secret route's objects' tables (stage7s_tables.h), over the tables as the game holds
 * them (stage7s_data.h, written by tools/tablegen). Each reader indexes as the original's code did: an index in a byte where it
 * took one, so a reader gives what the original read for every index the game can pass.
 */
#include <stdio.h>
#include <stdlib.h>

#include "data/stage7s_data.h"
#include "data/stage7s_tables.h"

/* A list a number reaches that the tables have none for: a number no code of the game gives (tools/tablegen gen_stage7s.c names the
   numbers each table is written for). */
static FrameList present(FrameList list, const char *what, unsigned index)
{
    if (!list) {
        fprintf(stderr, "rondo: stage 7's secret route has no %s list %u\n", what, index);
        exit(1);
    }
    return list;
}

FrameList stage7s_list(Stage7sList list)
{
    return stage7s_data.lists[list];
}

/* The word at the number doubled, in a byte. */
FrameList stage7s_sounded_list(unsigned n)
{
    return present(stage7s_data.sounded_lists[n & 0x7Fu], "sounded", n & 0x7Fu);
}

FrameList stage7s_drifter_list(unsigned n)
{
    return present(stage7s_data.drifter_lists[n & 0x7Fu], "drifter", n & 0x7Fu);
}

FrameList stage7s_ring_list(unsigned arg)
{
    return present(stage7s_data.ring_lists[arg & 0x7Fu], "ring", arg & 0x7Fu);
}

FrameList stage7s_orbit_list(unsigned n)
{
    return present(stage7s_data.orbit_lists[n & 0x7Fu], "orbit", n & 0x7Fu);
}

uint8_t stage7s_block_wait(unsigned arg) { return stage7s_data.block_waits[arg & 0xFFu]; }
uint8_t stage7s_eye_shows(uint8_t boss_frame) { return stage7s_data.eye_shows[boss_frame]; }
int16_t stage7s_sounded_vx(unsigned facing_left) { return stage7s_data.sounded_vx[facing_left & 0xFFu]; }
uint8_t stage7s_sounded_sound(unsigned n) { return stage7s_data.sounded_sounds[n & 0xFFu]; }
int16_t stage7s_drifter_vx(unsigned facing_left) { return stage7s_data.drifter_vx[facing_left & 0xFFu]; }

/* Four bytes a number, at four times the number in a byte. */
Stage7sSpeed stage7s_drifter_speed(unsigned n)
{
    return stage7s_data.drifter_speeds[n & 0x3Fu];
}

int16_t stage7s_shard_step(unsigned pick) { return stage7s_data.shard_steps[pick & 7u]; }
int16_t stage7s_shard_vx(unsigned pick) { return stage7s_data.shard_vx[pick & 7u]; }
int16_t stage7s_shard_vy(unsigned pick) { return stage7s_data.shard_vy[pick & 7u]; }
int16_t stage7s_bouncer_vx(unsigned facing_left) { return stage7s_data.bouncer_vx[facing_left & 0xFFu]; }
uint16_t stage7s_bouncer_speed(unsigned pick) { return stage7s_data.bouncer_speeds[pick & 7u]; }
uint8_t stage7s_bouncer_angle(unsigned arg) { return stage7s_data.bouncer_angles[arg & 0xFFu]; }
uint8_t stage7s_bouncer_half_h(unsigned frame_less_17) { return stage7s_data.bouncer_half_h[frame_less_17 & 0xFFu]; }
uint8_t stage7s_hunter_turn(unsigned pick) { return stage7s_data.hunter_turns[pick & 3u]; }
uint8_t stage7s_ring_angle(unsigned arg) { return stage7s_data.ring_angles[arg & 0xFFu]; }
uint8_t stage7s_orbit_angle(unsigned n) { return stage7s_data.orbit_angles[n & 0xFFu]; }

/* The stock is at most 4 (object/stage7s_kinds.c stage7s_kind_22). */
uint8_t stage7s_cage_item(unsigned stock) { return stage7s_data.cage_items[stock % STAGE7S_CAGE_STOCKS]; }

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
    return stage7s_data.boss_frame_lists[frame];
}

bool stage7s_boss_hitbox(uint8_t frame_less_one, Stage7sHitbox *box)
{
    const Stage7sBossBox *b = &stage7s_data.boss_hitboxes[frame_less_one];

    if (!b->present)
        return false;
    *box = b->box;
    return true;
}

uint8_t stage7s_boss_drift_wait(unsigned pick) { return stage7s_data.boss_drift_waits[pick & 3u]; }
uint16_t stage7s_boss_drift_speed(unsigned count) { return stage7s_data.boss_drift_speeds[count & 3u]; }
uint8_t stage7s_boss_drift_slow(unsigned count) { return stage7s_data.boss_drift_slows[count & 7u]; }
uint8_t stage7s_boss_drift_pause(unsigned pick) { return stage7s_data.boss_drift_pauses[pick & 3u]; }
uint8_t stage7s_boss_attack(uint8_t row_and_count) { return stage7s_data.boss_attacks[row_and_count]; }
uint8_t stage7s_boss_appear_place(unsigned pick) { return stage7s_data.boss_appear_places[pick & 7u]; }

/* The orbiters are numbered 0 to 7 (object/stage7s_boss.c send_orbiter). */
uint8_t stage7s_boss_orbit_angle(unsigned n) { return stage7s_data.boss_orbit_angles[n % STAGE7S_ORBITERS]; }
uint8_t stage7s_boss_orbit_sound(unsigned n) { return stage7s_data.boss_orbit_sounds[n & 3u]; }
