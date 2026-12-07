/*
 * gen_maria.c: Maria's overlay tables (src/data/maria_data.h), read with the extraction readers (read/data/maria_tables.c).
 *
 * Context: none to load. The overlay is scene 1's first read (16 KB, run at $A000); the extraction reader loads it itself from the
 * scene's assets and reads no bank, so the unit needs no stage. Nothing here depends on the bank fill or the character.
 *
 * Each array's length is the indices its callers (src/player/maria_*.c) can pass; the reason is at each array, and a
 * _Static_assert at the end of the generated file holds each length of the header to the count written here.
 */
#include <string.h>

#include "data/maria_tables.h"
#include "tablegen.h"

#define STATES 18u                      /* MariaState: states 0 to 17 (maria_state_dispatch's eighteen words) */
#define FACINGS 2u                      /* 0 or 1: see src/data/maria_data.h */
#define ITEMS 9u                        /* the item in hand, 0 to 8 (state.h item_in_hand; items.c's change table gives 2 to 8) */
#define CLIMB_WAYS 4u                   /* the climb states 5 to 8, less 5 */
#define FIRST_CLIMB_STATE 5u
#define LAST_CLIMB_STATE 8u
#define ANIMATIONS 48u                  /* the words of the table of animation lists, $BF3D to $BF9C (the first list is at $BF9D) */
#define OBJECT_ANIMATIONS 22u           /* the words of the table of her objects' lists, $DDDD to $DE08 (the first list is at $DE09) */
#define LIST_STEPS_MAX 256u             /* a list's step is a byte (ANIMATION_AT) */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

/* The _Static_asserts: one for each array, printed after the object. */
static char checks[16384];
static size_t checks_len;

static void check(const char *field, unsigned count)
{
    checks_len += (size_t)snprintf(checks + checks_len, sizeof checks - checks_len,
                                   "_Static_assert(sizeof maria_data.%s / sizeof maria_data.%s[0] == %u, \"%s\");\n", field, field,
                                   count, field);
    if (checks_len >= sizeof checks)
        tg_fail("the checks do not fit");
}

static void u8(const char *field, unsigned count, uint8_t (*at)(unsigned i))
{
    tg_u8_array(field, count, at);
    check(field, count);
}

static void i8(const char *field, unsigned count, int8_t (*at)(unsigned i))
{
    tg_i8_array(field, count, at);
    check(field, count);
}

static void i16(const char *field, unsigned count, int16_t (*at)(unsigned i))
{
    tg_i16_array(field, count, at);
    check(field, count);
}

#define B8(name, table) static uint8_t name(unsigned i) { return maria_table8(table, i); }
#define B8S(name, table) static int8_t name(unsigned i) { return (int8_t)maria_table8(table, i); }
#define B16S(name, table) static int16_t name(unsigned i) { return (int16_t)maria_table16(table, i); }

B8(animation_sounds, MT_ANIMATION_SOUNDS)
B8(foot_y_by_state, MT_FOOT_Y_BY_STATE)
B8(hit_timers, MT_HIT_TIMERS)
B8(crash_kinds, MT_CRASH_KINDS)
B8(crash_sounds, MT_CRASH_SOUNDS)
B8(item4_by_state, MT_ITEM4_BY_STATE)
B8(ledge_states, MT_LEDGE_STATES)
B8(ledge_frames, MT_LEDGE_FRAMES)
B8(ledge_animations, MT_LEDGE_ANIMATIONS)
B8S(ledge_nudge_x, MT_LEDGE_NUDGE_X)
B8S(ledge_nudge_y, MT_LEDGE_NUDGE_Y)
B8S(ledge_nudge_x_behind, MT_LEDGE_NUDGE_X_BEHIND)
B8S(ledge_nudge_y_behind, MT_LEDGE_NUDGE_Y_BEHIND)
B8(climb_pads_a, MT_CLIMB_PADS_A)
B8(climb_pads_b, MT_CLIMB_PADS_B)
B8(climb_pads_c, MT_CLIMB_PADS_C)
B8(climb_turn_pads_a, MT_CLIMB_TURN_PADS_A)
B8(climb_turn_pads_b, MT_CLIMB_TURN_PADS_B)
B8(climb_turn_pads_c, MT_CLIMB_TURN_PADS_C)
B8(climb_turn_animations, MT_CLIMB_TURN_ANIMATIONS)
B8(climb_turn_frames, MT_CLIMB_TURN_FRAMES)
B8(climb_turn_facings, MT_CLIMB_TURN_FACINGS)
B8(climb_turn_states, MT_CLIMB_TURN_STATES)
B8(climb_facings, MT_CLIMB_FACINGS)
B8(climb_turn_pads, MT_CLIMB_TURN_PADS)
B8(climb_frames, MT_CLIMB_FRAMES)
B8(climb_work, MT_CLIMB_WORK)
B8S(slide_ahead, MT_SLIDE_AHEAD)
B8S(column_offsets, MT_COLUMN_OFFSETS)
B8S(wall_reach, MT_WALL_REACH)
/* the lift: the original's low-byte and high-byte tables (MT_WALL_LIFT, MT_WALL_LIFT_HIGH), held as one 16-bit value by column */
static int16_t wall_lifts(unsigned i) { return (int16_t)(maria_table8(MT_WALL_LIFT_HIGH, i) << 8 | maria_table8(MT_WALL_LIFT, i)); }
B8(wall_push_bits, MT_WALL_PUSH_BITS)
B8S(companion_y_offsets, MT_COMPANION_Y_OFFSETS)
B8S(companion_x_offsets, MT_COMPANION_X_OFFSETS)
B8(attack_angles, MT_ATTACK_ANGLES)
B8(frame_by_player_frame, MT_FRAME_BY_PLAYER_FRAME)
static uint8_t frame_by_player_frame_past(unsigned i) { return maria_table8(MT_FRAME_BY_PLAYER_FRAME, 2 + i); }
B16S(walk_speeds, MT_WALK_SPEEDS)
B16S(fall_drift_speeds, MT_FALL_DRIFT_SPEEDS)
B16S(slide_speeds, MT_SLIDE_SPEEDS)
B16S(slide_friction, MT_SLIDE_FRICTION)
B16S(slide_air_speeds, MT_SLIDE_AIR_SPEEDS)
B16S(crawl_speeds, MT_CRAWL_SPEEDS)
B16S(item4_walk_speeds, MT_ITEM4_WALK_SPEEDS)
B16S(object_accel_steps, MT_OBJECT_ACCEL_STEPS)

/* The climb's step speeds, each held whole: the original's table held the high byte of the X and the Y speed (the low byte 0), the X
   at twice (state less 5) and the Y after it. */
static int16_t climb_move_speeds_x(unsigned i) { return (int16_t)(maria_table8(MT_CLIMB_MOVE_SPEEDS, 2u * i) << 8); }
static int16_t climb_move_speeds_y(unsigned i) { return (int16_t)(maria_table8(MT_CLIMB_MOVE_SPEEDS, 2u * i + 1u) << 8); }

/* Tables read by the number of a pair or a record. The original counted bytes: the probe's offset (an even byte of the pair table),
   the places' byte index (twice the slot less 1, plus an even start) and the hitbox's number shifted left by two in a byte (so only
   its low six bits count). Each is held here as the pair's or record's number; the evenness is checked (check_domains). */
static uint8_t climb_low_looks(unsigned i) { return (uint8_t)(maria_table8(MT_CLIMB_LOW_LOOKS, i) / 2u); }
static uint8_t slot_place_by_state(unsigned i) { return (uint8_t)(maria_table8(MT_SLOT_PLACE_BY_STATE, i) / 2u); }
static uint8_t animation_hitbox_index(unsigned i) { return (uint8_t)(maria_table8(MT_ANIMATION_HITBOX_INDEX, i) & 63u); }

/* ---- the counts that come from the values of the game's own tables ---- */

/* The crash sounds: maria_attack.c crash_start reads sound (kind less $0D) of the kind the table gives for the item in hand (0 to 8).
   The table holds the seven crash kinds $0D to $13 (MariaCrashSounds $A3B6 to MariaCrashHandlers $A4F9's seven); the one item whose
   kind is 0 (item 1) has no crash and crash_start stops on it before the read. */
#define CRASH_SOUNDS 7u
static void check_crash_kinds(void)
{
    for (unsigned item = 0; item < ITEMS; item++) {
        unsigned kind = maria_table8(MT_CRASH_KINDS, item);

        if (kind != 0 && (kind < 0x0Du || kind >= 0x0Du + CRASH_SOUNDS))
            tg_fail("item %u gives crash kind $%02X, outside the crash sounds' kinds $0D to $13", item, kind);
    }
}

/* The probe offsets: maria_read_at_offset (maria_climb.c) reads the pair at an offset: the climb low looks (states 5 and 6) and
   (way doubled) plus 4 for the hold behind her (states 7 and 8); each reads the offset and the byte after it. */
static unsigned probe_offset_count(void)
{
    unsigned most = 0;

    for (unsigned way = 0; way < 2u; way++) {
        unsigned look = maria_table8(MT_CLIMB_LOW_LOOKS, way);
        unsigned behind = (way << 1) + 4u;

        if (look + 1u > most)
            most = look + 1u;
        if (behind + 1u > most)
            most = behind + 1u;
    }
    return most + 1u;
}

/* The slot places: maria_object_place_by_state (maria_objects.c) reads the pair at (slot less 1, doubled, in a byte) of slots 1 and
   2, plus the state's first place: 0 or 2, plus a byte of the by-state table for her state 0 to 17, and the byte after. */
static unsigned slot_place_count(void)
{
    unsigned most = 0;

    for (unsigned state = 0; state < STATES; state++) {
        unsigned last = 2u + maria_table8(MT_SLOT_PLACE_BY_STATE, state) + 1u;

        if (last > most)
            most = last;
    }
    return most + 1u;
}

/* The tables that feed her state and facing hold only what the header says. */
static void check_domains(void)
{
    for (unsigned i = 0; i < 4u; i++) {
        unsigned state = maria_table8(MT_LEDGE_STATES, i);

        if (state < FIRST_CLIMB_STATE || state > LAST_CLIMB_STATE)
            tg_fail("MariaLedgeStates %u gives state %u, not a climb state", i, state);
        state = maria_table8(MT_CLIMB_TURN_STATES, i);
        if (state < FIRST_CLIMB_STATE || state > LAST_CLIMB_STATE)
            tg_fail("MariaClimbTurnStates %u gives state %u, not a climb state", i, state);
        if (maria_table8(MT_CLIMB_TURN_FACINGS, i) >= FACINGS)
            tg_fail("MariaClimbTurnFacings %u is not a facing", i);
    }
    for (unsigned i = 0; i < 2u; i++) {
        if (maria_table8(MT_CLIMB_FACINGS, i) >= FACINGS)
            tg_fail("MariaClimbFacings %u is not a facing", i);
        if (maria_table8(MT_PIECE_FACINGS, i) >= FACINGS)
            tg_fail("MariaPieceFacings %u is not a facing", i);
    }
    for (unsigned i = 0; i < 6u; i++)
        if (maria_table8(MT_PIECE_FACINGS, i) >= FACINGS)
            tg_fail("MariaPieceFacings %u is not a facing", i);
    for (unsigned i = 0; i < 2u; i++)
        if (maria_table8(MT_CLIMB_LOW_LOOKS, i) & 1u)
            tg_fail("MariaClimbLowLooks %u is not the start of a pair", i);
    for (unsigned state = 0; state < STATES; state++)
        if (maria_table8(MT_SLOT_PLACE_BY_STATE, state) & 1u)
            tg_fail("MariaSlotPlaceByState %u is not the start of a pair", state);
    if (probe_offset_count() % 2u || slot_place_count() % 2u)
        tg_fail("the probe offsets' or slot places' byte count is not whole pairs");
    check_crash_kinds();
    /* every frame's hitbox number lies inside the table's 16 records (the original's index table holds 88 numbers) */
    for (unsigned frame = 0; frame < 88u; frame++)
        if (animation_hitbox_index(frame) >= 16u)
            tg_fail("frame %u has hitbox number %u, past the 16 records", frame, animation_hitbox_index(frame));
    if (probe_offset_count() != 8u)
        tg_fail("the probe offsets' count is not the header's 8");
    if (slot_place_count() != 20u)
        tg_fail("the slot places' count is not the header's 20");
}

/* ---- the animation lists ---- */

/* The animations the game starts for her (slot 0), as the player's lists: every call of maria_animation_set and
   maria_set_animation (stage_flow.c), and the writes of ANIMATION(o) of player/maria_*.c. The file is the caller's. */
/* The idle chain: maria_stand.c stand_frame, step 0 of state 0, when her animation has stopped, with no push on the floor and all
   three columns under her solid, starts the animation whose number is the one that stopped plus one (o->animation++, then
   maria_animation_set: its step 0; the reference's INC8(OBJ->work_a) then MariaSetAnimation, maria_stand.c line 244-246). Which
   animation can have stopped there: state 0 is entered at step 0 only by maria_stand (animation 1) or by the stage's start (animation 0:
   its list ends with $FE, so it never stops); stand_frame's own start of the look is animation 7. So the chain starts at 1 and at 7 and
   goes on from each animation whose list ends with $FF (a list ending with $FE starts over and never stops). */
static unsigned list_steps(const uint8_t *bytes);

static bool idle_chain_started(unsigned animation)
{
    static const uint8_t bases[] = { 1u, 7u };

    for (unsigned b = 0; b < sizeof bases; b++) {
        unsigned n = bases[b];

        while (n < ANIMATIONS) {
            const uint8_t *bytes = maria_animation_list(n);

            if (bytes[2u * (list_steps(bytes) - 1u)] != 0xFFu)
                break;                                          /* an $FE record: it starts over, it does not stop */
            n++;
            if (n == animation)
                return true;
        }
    }
    return false;
}

static bool player_started(unsigned animation)
{
    static const uint8_t constants[] = {
        0x10, 0x0C, 0x14,                                       /* maria_air.c: ANIM_LANDED, ANIM_SECOND_JUMP, ANIM_SECOND_JUMP_UP */
        0x29, 0x20, 0x26, 0x27, 0x2F, 0x2C, 0x2D, 0x00, 0x0A, 0x0B, /* maria_attack.c: sequence, attack, item 4, item 4 walk, crash
                                                                    turn, rise and land, animation 0, jump up, jump across */
        0x2A, 0x2B,                                             /* maria_attack.c crash_start: ANIM_CRASH, ANIM_CRASH_AIR */
        0x13, 0x12, 0x15,                                       /* maria_climb.c: ANIM_GOING_UP, ANIM_TURNED, ANIM_HOLD_UP (and ANIM_ATTACK $20) */
        0x1E, 0x1F, 0x25,                                       /* maria_death.c: the leap and the leap plus KNOCK_FORWARD, the down */
        0x01, 0x0E, 0x0D,                                       /* maria_frame.c: stand, crouch, fall */
        0x21, 0x0F, 0x16, 0x17,                                 /* maria_ground.c: crouch attack, rise, slide held, slide */
        0x22, 0x23, 0x1A, 0x1B, 0x1C, 0x1D, 0x24,               /* maria_hurt.c: knocked and plus KNOCK_FORWARD, down, thrown and
                                                                    plus KNOCK_FORWARD, thrown land, thrown held */
        0x28,                                                   /* maria_item4.c: ANIM_ITEM4_LAND */
        0x18,                                                   /* maria_slide.c: ANIMATION_CRAWL */
        0x00, 0x07                                              /* maria_stand.c: ANIMATION_WALK, ANIMATION_LOOK; system/stage_flow.c: 0 */
    };

    for (unsigned i = 0; i < sizeof constants; i++)
        if (constants[i] == animation)
            return true;
    if (idle_chain_started(animation))                          /* maria_stand.c stand_frame: the animation after the one that stopped */
        return true;
    for (unsigned i = 0; i < 4u; i++)                           /* maria_air.c maria_ledge_pose; maria_climb.c maria_climb_pad */
        if (maria_table8(MT_LEDGE_ANIMATIONS, i) == animation || maria_table8(MT_CLIMB_TURN_ANIMATIONS, i) == animation)
            return true;
    for (unsigned i = 0; i < 2u; i++)                           /* maria_attack.c maria_climb_hold */
        if (maria_table8(MT_CLIMB_WORK, i) == animation)
            return true;
    return false;
}

/* The animations the game starts for her objects (slots 1 to 15): every call of maria_object_set_animation and
   maria_object_start_animation, a cleared object's 0, and the two writes of ANIMATION(o) of an object (item 3's next
   animation, kind 19's three back). */
static bool object_started(unsigned animation)
{
    static const uint8_t constants[] = {
        0x07, 0x08, 0x09, 0x00, 0x0B,                           /* maria_items.c: FALL7, I3 (and its next, $09), item 6 pieces, I6 land */
        0x04, 0x05, 0x0A,                                       /* maria_kind2.c: air, drop, step (and walk 0) */
        0x14,                                                   /* maria_kind23.c: K24_ANIMATION */
        0x01, 0x02,                                             /* maria_objects_attack.c: turn, return (and start 0) */
        0x12,                                                   /* maria_objects_kind15.c: KIND15_ANIMATION */
        0x15,                                                   /* maria_objects_kind19.c: KIND11_ANIMATION */
        0x03, 0x13                                              /* maria_objects_slots.c: companion, kind 4 */
    };

    for (unsigned i = 0; i < sizeof constants; i++)
        if (constants[i] == animation)
            return true;
    for (unsigned i = 0; i < 8u; i++)                           /* maria_items.c item 8: MariaItem8Animations by slot less 5 */
        if (maria_table8(MT_ITEM8_ANIMATIONS, i) == animation)
            return true;
    for (unsigned i = 0; i < 10u; i++) {                        /* maria_objects_kind19.c: kind 19's animations, and each less 3 */
        unsigned start = maria_table8(MT_KIND19_ANIMATIONS, i);

        if (start == animation || (uint8_t)(start - 3u) == animation)
            return true;
    }
    return false;
}

/* The records of a list from its start: pairs to the first whose first byte is $FF or $FE, that record included. */
static unsigned list_steps(const uint8_t *bytes)
{
    for (unsigned n = 0; n < LIST_STEPS_MAX; n++)
        if (bytes[2u * n] == 0xFFu || bytes[2u * n] == 0xFEu)
            return n + 1u;
    tg_fail("an animation list has no $FF or $FE record in %u steps", LIST_STEPS_MAX);
    return 0;
}

/* The steps the walk can read. The original read a step at twice the step, in a byte (MariaAnimationPoint: OBJ_SCROLL_BAND
   doubled into Y), whatever the list's $FF or $FE record said.
   - Her own lists: the climb, the ledge, the attack and the hold up change her animation and keep the step (maria_climb.c,
     maria_air.c, maria_attack.c), so a step from a longer list reads on past the new list's record. These print the 128 steps
     from the list's start, all within the overlay's one read.
   - Her objects' lists: the step is set only by MariaObjectSetAnimation (step 0), by the tick (which stops at $FF and goes back
     to 0 at $FE, so never passes the record) and by kind 19 (step 2, which check_steps holds within the list). No step passes
     the record, so these print to it. */
#define ANIMATION_STEPS 128u
#define MARIA_OVERLAY_BYTES (8u * 2048u)        /* read/data/maria_tables.c */

static unsigned printed_steps(const uint8_t *bytes, bool player)
{
    unsigned base;
    const uint8_t *image = maria_overlay_image(&base);

    (void)base;
    if (!player)
        return list_steps(bytes);
    (void)list_steps(bytes);
    if (bytes < image || (size_t)(bytes - image) + 2u * ANIMATION_STEPS > MARIA_OVERLAY_BYTES)
        tg_fail("one of her animation lists' 128 steps run past her overlay");
    return ANIMATION_STEPS;
}

static void print_list(const char *name, const uint8_t *bytes, bool player)
{
    unsigned count = printed_steps(bytes, player);

    tg_print("static const MariaAnimationStep %s[] = {", name);
    for (unsigned i = 0; i < count; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 8 == 0 ? "\n    " : " ", bytes[2u * i], bytes[2u * i + 1u]);
    tg_print("\n};\n");
}

/* Two animations the code starts at a step it does not start at 0: kind 19's (animation less 3, at step 2) and the climb's hold
   up (animation $15, entered at step 1 when animation 0's first hold ends): their lists reach that step. */
static void check_steps(void)
{
    for (unsigned i = 0; i < 10u; i++) {
        unsigned back = (uint8_t)(maria_table8(MT_KIND19_ANIMATIONS, i) - 3u);

        if (back >= OBJECT_ANIMATIONS)
            tg_fail("kind 19's animation less 3 is %u, past the object lists", back);
        if (list_steps(maria_object_animation_list(back)) < 3u)
            tg_fail("object animation %u has no step 2 (kind 19 enters it there)", back);
    }
    if (list_steps(maria_animation_list(0x15)) < 2u)
        tg_fail("animation $15 has no step 1 (maria_climb_low_frame enters it from animation 0)");
}

static void lists(void)
{
    char name[32];

    check_steps();
    for (unsigned a = 0; a < 256u; a++) {
        if (player_started(a)) {
            if (a >= ANIMATIONS)
                tg_fail("animation $%02X is past the table of %u lists", a, ANIMATIONS);
            snprintf(name, sizeof name, "animation_%02X", a);
            print_list(name, maria_animation_list(a), true);
        }
        if (object_started(a)) {
            if (a >= OBJECT_ANIMATIONS)
                tg_fail("object animation $%02X is past the table of %u lists", a, OBJECT_ANIMATIONS);
            snprintf(name, sizeof name, "object_animation_%02X", a);
            print_list(name, maria_object_animation_list(a), false);
        }
    }
}

static void list_table(const char *field, const char *prefix, unsigned count, bool (*started)(unsigned), const uint8_t *(*list)(unsigned),
                       bool player)
{
    tg_print("    .%s = {", field);
    for (unsigned a = 0; a < count; a++)
        if (started(a))
            tg_print("\n        [0x%02X] = { %s_%02X, %u },", a, prefix, a, printed_steps(list(a), player));
    tg_print("\n    },\n");
    check(field, count);
}

/* Tables of pairs or records, printed as typed structs from the original's bytes: `per` bytes a record, the first two as signed
   values (`signed_fields` says how many of the first fields are signed). */
static void records(const char *field, unsigned count, unsigned per, unsigned signed_fields, MariaTable table)
{
    tg_print("    .%s = {", field);
    for (unsigned n = 0; n < count; n++) {
        tg_print("\n        { ");
        for (unsigned f = 0; f < per; f++) {
            unsigned byte = maria_table8(table, n * per + f);

            if (f < signed_fields)
                tg_print("%d%s", (int)(int8_t)byte, f + 1u < per ? ", " : " ");
            else
                tg_print("%u%s", byte, f + 1u < per ? ", " : " ");
        }
        tg_print("},");
    }
    tg_print("\n    },\n");
    check(field, count);
}

static void emit(void)
{
    checks_len = 0;
    checks[0] = '\0';
    check_domains();
    lists();
    tg_print("\nconst MariaData maria_data = {\n");
    u8("animation_sounds", 88, animation_sounds);                      /* by her frame ($C1A8 to $C200) */
    u8("foot_y_by_state", STATES, foot_y_by_state);                     /* by her state */
    u8("hit_timers", 8, hit_timers);                                    /* hit_taken & 7 (maria_frame.c HIT_KINDS) */
    u8("crash_kinds", ITEMS, crash_kinds);                              /* the item in hand */
    u8("crash_sounds", CRASH_SOUNDS, crash_sounds);
    u8("item4_by_state", STATES, item4_by_state);                       /* her state (maria_attack.c) */
    u8("ledge_states", 4, ledge_states);                                /* her facing plus 0 or 2: maria_air.c ledge_hold */
    u8("ledge_frames", 4, ledge_frames);
    u8("ledge_animations", 4, ledge_animations);
    i8("ledge_nudge_x", 8, ledge_nudge_x);                            /* g.column_x[0]: the pixel across its tile, 0 to 7 ($ABFF to $AC07, the next three the same) */
    i8("ledge_nudge_y", 8, ledge_nudge_y);
    i8("ledge_nudge_x_behind", 8, ledge_nudge_x_behind);
    i8("ledge_nudge_y_behind", 8, ledge_nudge_y_behind);
    i16("climb_move_speeds_x", CLIMB_WAYS, climb_move_speeds_x);        /* state 5 to 8 less 5 */
    i16("climb_move_speeds_y", CLIMB_WAYS, climb_move_speeds_y);
    u8("climb_pads_a", CLIMB_WAYS, climb_pads_a);                       /* state 5 to 8 less 5: maria_climb_pad, from the two frames */
    u8("climb_pads_b", CLIMB_WAYS, climb_pads_b);
    u8("climb_pads_c", CLIMB_WAYS, climb_pads_c);
    u8("climb_turn_pads_a", CLIMB_WAYS, climb_turn_pads_a);
    u8("climb_turn_pads_b", CLIMB_WAYS, climb_turn_pads_b);
    u8("climb_turn_pads_c", CLIMB_WAYS, climb_turn_pads_c);
    u8("climb_turn_animations", CLIMB_WAYS, climb_turn_animations);
    u8("climb_turn_frames", CLIMB_WAYS, climb_turn_frames);
    u8("climb_turn_facings", CLIMB_WAYS, climb_turn_facings);
    u8("climb_turn_states", CLIMB_WAYS, climb_turn_states);
    u8("climb_low_looks", 2, climb_low_looks);                          /* states 5 and 6 less 5 (maria_climb_low_frame) */
    u8("climb_facings", 2, climb_facings);                              /* state 5, 6 less 5; state 7, 8 less 7 (across_face) */
    u8("climb_turn_pads", 2, climb_turn_pads);                          /* states 5 and 6 less 5 (maria_climb_turn) */
    u8("climb_frames", 2, climb_frames);                                /* (state less 5) / 2, states 5 to 8 (maria_climb_hold) */
    u8("climb_work", 2, climb_work);
    i8("slide_ahead", FACINGS, slide_ahead);
    records("probe_offsets", probe_offset_count() / 2u, 2u, 2u, MT_PROBE_OFFSETS);
    i8("column_offsets", 10, column_offsets);                           /* twice a column (0 to 4) plus her facing */
    i8("wall_reach", 2, wall_reach);                                    /* the side, 0 or 1 (player_camera_move.c) */
    u8("wall_push_bits", 2, wall_push_bits);
    u8("animation_hitbox_index", 88, animation_hitbox_index);           /* her frame (MariaAnimationHitboxIndex $C200 to $C258) */
    records("animation_hitbox", 16, 4u, 2u, MT_ANIMATION_HITBOX);       /* $C258 to $C29A: 16 records of four bytes */
    i8("companion_y_offsets", 4, companion_y_offsets);                  /* (slot less 1) of slots 1 and 2, or'd with bit 1 */
    i8("companion_x_offsets", 4, companion_x_offsets);
    records("slot_places", slot_place_count() / 2u, 2u, 2u, MT_SLOT_PLACES);
    u8("slot_place_by_state", STATES, slot_place_by_state);             /* her state */
    u8("attack_angles", FACINGS, attack_angles);
    u8("frame_by_player_frame", 2, frame_by_player_frame);
    u8("frame_by_player_frame_past", 6, frame_by_player_frame_past);              /* her frame less $53: $D3D1 to MariaCrash0Object at $D3D3 */
    i16("wall_lifts", 6, wall_lifts);                                   /* the wall probe's columns, 0 to 5 (WALL_COLUMNS) */
    i16("walk_speeds", FACINGS, walk_speeds);
    i16("fall_drift_speeds", FACINGS, fall_drift_speeds);
    i16("slide_speeds", FACINGS, slide_speeds);
    i16("slide_friction", FACINGS, slide_friction);
    i16("slide_air_speeds", FACINGS, slide_air_speeds);
    i16("crawl_speeds", FACINGS, crawl_speeds);                         /* 0 right, 1 left (maria_slide.c) */
    i16("item4_walk_speeds", FACINGS, item4_walk_speeds);
    i16("object_accel_steps", FACINGS, object_accel_steps);
    list_table("animations", "animation", ANIMATIONS, player_started, maria_animation_list, true);
    list_table("object_animations", "object_animation", OBJECT_ANIMATIONS, object_started, maria_object_animation_list, false);
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria, "maria_data", "data/maria_data.h", load, emit, false);
