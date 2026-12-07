/*
 * gen_stage9s.c: zStage 9's secret route's objects' tables (src/data/stage9s_data.h), read in the secret route's context
 * (StageLoad of stage 9 with the secret flag, the route object/loop.c objects_stage_bind binds stage9s_objects for) with the
 * extraction readers (read/data/stage9s_tables.c). The route loads the long build of the stage overlay at $8000; none of these
 * tables is in it: they all lie in the objects' overlay at $A000 to $DFFF (sector 0F69).
 */
#include "data/stage9s_tables.h"
#include "tablegen.h"

#define STAGE 9u

static void load(unsigned character, uint8_t fill)
{
    tg_load_stage(STAGE, true, character, fill);
}

static Stage9sSpeed break_speed(unsigned i) { return stage9s_break_speed(i); }
static Stage9sSpeed drop_speed(unsigned i) { return stage9s_drop_speed(i); }
static Stage9sSpeed shard_speed(unsigned i) { return stage9s_shard_speed(i); }
static Stage9sSpeed piece_speed(unsigned i) { return stage9s_piece_speed(i); }
static Stage9sSpeed rising_speed(unsigned i) { return stage9s_rising_speed(i); }
static uint8_t hanging_frame(unsigned i) { return stage9s_hanging_frame(i); }
static uint8_t hanging_wait(unsigned i) { return stage9s_hanging_wait(i); }
static uint8_t drop_list(unsigned i) { return stage9s_drop_list(i); }
static uint8_t drop_facing(unsigned i) { return stage9s_drop_facing(i); }
/* The original table bytes are the high bytes of speeds written into an emptied slot (low byte 0): the table holds the whole speed. */
static int16_t drop_step_x(unsigned i) { return (int16_t)(uint16_t)(stage9s_drop_step_x(i) << 8); }
static int16_t drop_spark_vx(unsigned i) { return (int16_t)(uint16_t)(stage9s_drop_spark_vx_high(i) << 8); }
static uint8_t shard_frame(unsigned i) { return stage9s_shard_frame(i); }
static int16_t shard_step_x(unsigned i) { return (int16_t)(uint16_t)(stage9s_shard_step_x(i) << 8); }
static int16_t shard_step_y(unsigned i) { return (int16_t)(uint16_t)(stage9s_shard_step_y(i) << 8); }
static uint8_t piece_frame(unsigned i) { return stage9s_piece_frame(i); }
static uint8_t piece_floor(unsigned i) { return stage9s_piece_floor(i); }
static uint8_t boss_hittable(unsigned i) { return stage9s_boss_hittable(i); }
static uint8_t boss_turns_at(unsigned i) { return stage9s_boss_turns_at((uint8_t)i); }
/* The table's four words, by word number: the extraction reader takes the byte offset. */
static int16_t boss_wall_dx(unsigned i) { return stage9s_boss_wall_dx(i * 2u); }
static int16_t boss_hop_vx(unsigned i) { return stage9s_boss_hop_vx(i); }
static int16_t boss_throw_slowing(unsigned i) { return stage9s_boss_throw_slowing(i); }
static int16_t boss_lunge_slowing(unsigned i) { return stage9s_boss_lunge_slowing(i); }
static int16_t boss_hurt_slowing(unsigned i) { return stage9s_boss_hurt_slowing(i); }

static void speed_array(const char *field, unsigned count, Stage9sSpeed (*at)(unsigned i))
{
    tg_print("    .%s = {", field);
    for (unsigned i = 0; i < count; i++) {
        Stage9sSpeed s = at(i);

        tg_print("%s{ %d, %d },", i % 8 == 0 ? "\n        " : " ", s.vx, s.vy);
    }
    tg_print("\n    },\n");
}

/* The lists the kinds step by their own place 0 (object/stage9s_kinds.c, object/stage9s_flyer.c): the flyer's, 0 (list idle, and
   its place cleared) and 2 (list rise); the thrown piece's (kind $2B), 3, then 4; and the dropping piece's (kind $2C), the list
   the table at $B919 gives for its start argument, which the thrown piece sets 0 to 3 (stage9s_kind_2b's loop of four). Kind $2E's
   place 0 is a count, never a list. */
#define DROP_ARGS 4u
static bool kind_reached[7];

static void kinds_reached(void)
{
    kind_reached[0] = true;
    kind_reached[2] = true;
    kind_reached[3] = true;
    kind_reached[4] = true;
    for (unsigned arg = 0; arg < DROP_ARGS; arg++) {
        unsigned list = stage9s_drop_list(arg);

        if (list >= 7u)
            tg_fail("stage 9's secret route's dropping piece names list %u", list);
        kind_reached[list] = true;
    }
}

/* The boss's lists (object/stage9s_boss.c): its place 0 is 0 before it sets one, and the lists it sets are the enum's: walk 0,
   close in 1, lunge 2, back off 3, recoil 5, recoil land 6, burn 7, lunge land 8, enter $0A, advance $0B, tease $0C, hop $0E, back off
   land $0F. */
static const uint8_t boss_numbers[] = { 0x00, 0x01, 0x02, 0x03, 0x05, 0x06, 0x07, 0x08, 0x0A, 0x0B, 0x0C, 0x0E, 0x0F };

static bool boss_reached(unsigned n)
{
    for (unsigned i = 0; i < sizeof boss_numbers; i++)
        if (boss_numbers[i] == n)
            return true;
    return false;
}

static void lists(void)
{
    char name[48];

    kinds_reached();
    for (unsigned n = 0; n < 16u; n++) {
        if (n < 7u && kind_reached[n]) {
            snprintf(name, sizeof name, "list_%u", n);
            tg_frame_list(name, stage9s_list(n));
        }
        if (boss_reached(n)) {
            snprintf(name, sizeof name, "boss_list_%u", n);
            tg_frame_list(name, stage9s_boss_list(n));
        }
    }
}

static void emit(void)
{
    lists();
    tg_print("\nconst Stage9sData stage9s_data = {\n");
    tg_print("    .lists = {");
    for (unsigned n = 0; n < 7u; n++)
        if (kind_reached[n])
            tg_print("\n        [%u] = list_%u,", n, n);
    tg_print("\n    },\n");
    speed_array("break_speeds", 4, break_speed);
    tg_u8_array("hanging_frames", 5, hanging_frame);
    tg_u8_array("hanging_waits", 5, hanging_wait);
    tg_u8_array("drop_lists", 4, drop_list);
    tg_u8_array("drop_facings", 4, drop_facing);
    tg_i16_array("drop_steps_x", 4, drop_step_x);
    speed_array("drop_speeds", 4, drop_speed);
    tg_i16_array("drop_spark_vxs", 4, drop_spark_vx);
    tg_u8_array("shard_frames", 7, shard_frame);
    tg_i16_array("shard_steps_x", 7, shard_step_x);
    tg_i16_array("shard_steps_y", 7, shard_step_y);
    speed_array("shard_speeds", 7, shard_speed);
    tg_u8_array("piece_frames", 2, piece_frame);
    speed_array("piece_speeds", 2, piece_speed);
    tg_u8_array("piece_floors", 2, piece_floor);
    speed_array("rising_speeds", 4, rising_speed);

    tg_print("    .boss_lists = {");
    for (unsigned n = 0; n < 16u; n++)
        if (boss_reached(n))
            tg_print("\n        [%u] = boss_list_%u,", n, n);
    tg_print("\n    },\n");
    tg_u8_array("boss_hittable", 15, boss_hittable);
    tg_print("    .boss_boxes = {");
    for (unsigned i = 0; i < 48u; i++) {
        Stage9sBox b = stage9s_boss_box((uint8_t)i);

        tg_print("%s{ %u, %u, %u, %u },", i % 4 == 0 ? "\n        " : " ", b.half_w, b.half_h, b.dx, b.dy);
    }
    tg_print("\n    },\n");
    tg_u8_array("boss_turns", 25, boss_turns_at);
    tg_i16_array("boss_wall_dx", 4, boss_wall_dx);
    tg_i16_array("boss_hop_vx", 4, boss_hop_vx);
    tg_i16_array("boss_throw_slowing", 2, boss_throw_slowing);
    tg_i16_array("boss_lunge_slowing", 2, boss_lunge_slowing);
    tg_i16_array("boss_hurt_slowing", 2, boss_hurt_slowing);
    tg_print("};\n");
}

TG_UNIT(tg_stage9s, "stage9s_data", "data/stage9s_data.h", load, emit, false);
