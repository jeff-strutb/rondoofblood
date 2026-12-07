/*
 * gen_stage7s.c: zStage 7's secret route's objects' tables (src/data/stage7s_data.h), read in the secret route's context
 * (StageLoad of stage 7 with the secret flag, the route object/loop.c objects_stage_bind binds stage7s_objects for) with the
 * extraction readers (read/data/stage7s_tables.c). The route loads the long build of the stage overlay at $8000; none of these
 * tables is in it: they all lie in the objects' overlay at $A000 to $DFFF (sector 0CA9).
 */
#include "data/data_internal.h"
#include "data/stage7s_tables.h"
#include "tablegen.h"

#define STAGE 7u
#define RING_LISTS 0xBF66u              /* the ring lists' pointer table (stage7s_tables.c RING_LISTS): the lists follow it */

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

/* ---- the readers as functions of one index, for the array helpers ---- */
static uint8_t block_wait(unsigned i) { return stage7s_block_wait(i); }
static uint8_t eye_shows(unsigned i) { return stage7s_eye_shows((uint8_t)i); }
static int16_t sounded_vx(unsigned i) { return (int16_t)((unsigned)stage7s_sounded_vx_high(i) << 8); }   /* the whole speed: the fraction is 0 at every use */
static uint8_t sounded_sound(unsigned i) { return stage7s_sounded_sound(i); }
static int16_t drifter_vx(unsigned i) { return (int16_t)((unsigned)stage7s_drifter_vx_high(i) << 8); }   /* the whole speed: the fraction is 0 at every use */
static int16_t shard_step(unsigned i) { return stage7s_shard_step(i); }
static int16_t shard_vx(unsigned i) { return stage7s_shard_vx(i); }
static int16_t shard_vy(unsigned i) { return stage7s_shard_vy(i); }
static int16_t bouncer_vx(unsigned i) { return (int16_t)((unsigned)stage7s_bouncer_vx_high(i) << 8); }   /* the whole speed: the fraction is 0 at every use */
static uint16_t bouncer_speed(unsigned i) { return stage7s_bouncer_speed(i); }
static uint8_t bouncer_angle(unsigned i) { return stage7s_bouncer_angle(i); }
static uint8_t bouncer_half_h(unsigned i) { return stage7s_bouncer_half_h(i); }
static uint8_t hunter_turn(unsigned i) { return stage7s_hunter_turn(i); }
static uint8_t ring_angle(unsigned i) { return stage7s_ring_angle(i); }
static uint8_t orbit_angle(unsigned i) { return stage7s_orbit_angle(i); }
static uint8_t cage_item(unsigned i) { return stage7s_cage_item(i); }
static uint8_t boss_frame_list(unsigned i) { return stage7s_boss_frame_list((uint8_t)i); }
static uint8_t boss_drift_wait(unsigned i) { return stage7s_boss_drift_wait(i); }
static uint16_t boss_drift_speed(unsigned i) { return stage7s_boss_drift_speed(i); }
static uint8_t boss_drift_slow(unsigned i) { return stage7s_boss_drift_slow(i); }
static uint8_t boss_drift_pause(unsigned i) { return stage7s_boss_drift_pause(i); }
static uint8_t boss_attack(unsigned i) { return stage7s_boss_attack((uint8_t)i); }
static uint8_t boss_appear_place(unsigned i) { return stage7s_boss_appear_place(i); }
static uint8_t boss_orbit_angle(unsigned i) { return stage7s_boss_orbit_angle(i); }
static uint8_t boss_orbit_sound(unsigned i) { return stage7s_boss_orbit_sound(i); }

/* The sounded piece (kind $28) and the side drifter (kind $26) are numbered by the boss (object/stage7s_boss.c summon_guard: 1 and
   2; send_eyes: 0 to 2); a piece the stage's list starts has its number cleared, 0. The two tables hold three lists each. */
#define SOUNDED_NUMBERS 3u
#define DRIFTER_NUMBERS 3u
/* The orbiters (kind $2C) are numbered by the boss 0 to 7 (send_orbiter's loop). */
#define ORBIT_NUMBERS 8u

/* The rings (kind $2B) are started only by the stage's list (the boss starts none), with a start argument the code does not bound.
   Its lists' table is followed by the lists (the first list's place is the table's end): the table has as many words as lie
   between, which is the number of lists a start argument can pick; it is also the length of the angle table the kind reads by the
   same argument (stage7s_ring_angle's eight bytes before the code at $BEFA). */
static unsigned ring_lists_count(void)
{
    ptrdiff_t bytes = stage7s_ring_list(0) - overlay_bytes(RING_LISTS);

    if (bytes <= 0 || bytes > 256 || (bytes & 1) != 0)
        tg_fail("stage 7's secret route's ring lists do not follow their table");
    if (bytes / 2 != 8)
        tg_fail("stage 7's secret route's ring lists number %d, not the 8 of stage7s_data.h STAGE7S_RINGS", (int)(bytes / 2));
    return (unsigned)bytes / 2u;
}

static void pointer_table(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print("\n        [%u] = %s_%u,", i, prefix, i);
    tg_print("\n    },\n");
}

static void list_refs(const char *field, const char *prefix, unsigned count)
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++)
        tg_print(" %s_%u,", prefix, i);
    tg_print(" },\n");
}

static void lists(unsigned ring_count)
{
    char name[48];

    for (unsigned i = 0; i < S7_LISTS; i++) {
        snprintf(name, sizeof name, "list_%u", i);
        tg_frame_list(name, stage7s_list((Stage7sList)i));
    }
    for (unsigned n = 0; n < SOUNDED_NUMBERS; n++) {
        snprintf(name, sizeof name, "sounded_list_%u", n);
        tg_frame_list(name, stage7s_sounded_list(n));
    }
    for (unsigned n = 0; n < DRIFTER_NUMBERS; n++) {
        snprintf(name, sizeof name, "drifter_list_%u", n);
        tg_frame_list(name, stage7s_drifter_list(n));
    }
    for (unsigned a = 0; a < ring_count; a++) {
        snprintf(name, sizeof name, "ring_list_%u", a);
        tg_frame_list(name, stage7s_ring_list(a));
    }
    for (unsigned n = 0; n < ORBIT_NUMBERS; n++) {
        snprintf(name, sizeof name, "orbit_list_%u", n);
        tg_frame_list(name, stage7s_orbit_list(n));
    }
    for (unsigned i = 0; i < S7B_LISTS; i++) {
        snprintf(name, sizeof name, "boss_list_%u", i);
        tg_frame_list(name, stage7s_boss_list((Stage7sBossList)i));
    }
}

static void emit(void)
{
    unsigned ring_count = ring_lists_count();
    MapPlace watch = stage7s_watch_place();

    lists(ring_count);
    tg_print("\nconst Stage7sData stage7s_data = {\n");
    list_refs("lists", "list", S7_LISTS);
    pointer_table("sounded_lists", "sounded_list", SOUNDED_NUMBERS);
    pointer_table("drifter_lists", "drifter_list", DRIFTER_NUMBERS);
    pointer_table("ring_lists", "ring_list", ring_count);
    pointer_table("orbit_lists", "orbit_list", ORBIT_NUMBERS);
    tg_u8_array("block_waits", 4, block_wait);
    tg_u8_array("eye_shows", 64, eye_shows);
    tg_i16_array("sounded_vx", 2, sounded_vx);
    tg_u8_array("sounded_sounds", SOUNDED_NUMBERS, sounded_sound);
    tg_i16_array("drifter_vx", 2, drifter_vx);
    tg_print("    .drifter_speeds = {");
    for (unsigned i = 0; i < DRIFTER_NUMBERS; i++) {
        Stage7sSpeed s = stage7s_drifter_speed(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
    tg_i16_array("shard_steps", 8, shard_step);
    tg_i16_array("shard_vx", 8, shard_vx);
    tg_i16_array("shard_vy", 8, shard_vy);
    tg_i16_array("bouncer_vx", 2, bouncer_vx);
    tg_u16_array("bouncer_speeds", 8, bouncer_speed);
    tg_u8_array("bouncer_angles", 8, bouncer_angle);
    tg_u8_array("bouncer_half_h", 4, bouncer_half_h);
    tg_u8_array("hunter_turns", 4, hunter_turn);
    tg_u8_array("ring_angles", ring_count, ring_angle);
    tg_u8_array("orbit_angles", ORBIT_NUMBERS, orbit_angle);
    tg_u8_array("cage_items", 5, cage_item);
    tg_print("    .watch_place = { %u, %u },\n", watch.column, watch.row);

    list_refs("boss_lists", "boss_list", S7B_LISTS);
    tg_u8_array("boss_frame_lists", 80, boss_frame_list);
    tg_print("    .boss_hitboxes = {");
    for (unsigned i = 0; i < 80u; i++) {
        Stage7sHitbox b = { 0, 0, 0, 0 };
        bool present = stage7s_boss_hitbox((uint8_t)i, &b);

        tg_print("%s{ %u, { %u, %u, %u, %u } },", i % 4 == 0 ? "\n        " : " ", present ? 1u : 0u, b.dx, b.dy, b.half_w, b.half_h);
    }
    tg_print("\n    },\n");
    tg_u8_array("boss_drift_waits", 4, boss_drift_wait);
    tg_u16_array("boss_drift_speeds", 4, boss_drift_speed);
    tg_u8_array("boss_drift_slows", 8, boss_drift_slow);
    tg_u8_array("boss_drift_pauses", 4, boss_drift_pause);
    tg_u8_array("boss_attacks", 48, boss_attack);
    tg_u8_array("boss_appear_places", 8, boss_appear_place);
    tg_u8_array("boss_orbit_angles", 8, boss_orbit_angle);
    tg_u8_array("boss_orbit_sounds", 4, boss_orbit_sound);
    tg_print("};\n");
}

TG_UNIT(tg_stage7s, "stage7s_data", "data/stage7s_data.h", load, emit, false);
