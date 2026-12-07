/*
 * gen_player_hurt.c: the hurt state's two dispatch tables and the stage programs' demo records (src/data/player_hurt_data.h), read
 * with the extraction readers (read/data/player_hurt_tables.c).
 *
 * Context: the dispatch tables are read from the player overlay, which the old reader loads itself from the assets (scene 0's first
 * read), whatever character plays and whatever the banks hold. The demo records lie in bank 8 and the next, which a stage's load
 * fills with the stage's objects overlay: each stage program's record is read after tg_load_stage of a stage that runs the program
 * (the old player_stage_program names them), with the character and fill the run was given. So load() only keeps the two, and the
 * emit loads each stage in turn; the text cannot differ by character or by fill, and a program that two stages share must read the
 * same pairs in both (the unit stops if not).
 *
 * Domains: the reactions are indexed by the state he was hit in, 0 to 12, and the step kinds by the step, 0 to 11: the readers took
 * the index modulo the length of the original's table, which the header keeps. A demo record is the pairs of (frames, pad) up to
 * the first pair of 0 frames, or the end of the bytes the record lies in (the old reader's window, the two banks from the record's
 * address on): exactly the pairs the demo's play walks, so the arrays hold those and the demo ends at the end of its run.
 */
#include "data/player_hurt_tables.h"
#include "tablegen.h"

#define STATES 13u
#define STEPS 12u
#define PROGRAMS PLAYER_STAGE_PROGRAMS
#define PAIRS_MAX 16384u                /* the most pairs the unit holds while it counts; the total is checked against the header's */

static unsigned load_character;
static uint8_t load_fill;

static void load(unsigned character, uint8_t fill)
{
    load_character = character;
    load_fill = fill;
}

static const char *reaction_name(HurtReaction r)
{
    switch (r) {
    case HURT_REACTION_FROM_STAND:
        return "HURT_REACTION_FROM_STAND";
    case HURT_REACTION_FROM_CROUCH:
        return "HURT_REACTION_FROM_CROUCH";
    case HURT_REACTION_IN_AIR:
        return "HURT_REACTION_IN_AIR";
    case HURT_REACTION_WHILE_CLIMBING:
        return "HURT_REACTION_WHILE_CLIMBING";
    }
    tg_fail("hurt reaction %d has no name", (int)r);
    return "";
}

static const char *step_name(HurtStepKind k)
{
    switch (k) {
    case HURT_STEP_START:
        return "HURT_STEP_START";
    case HURT_STEP_SLIDE_START:
        return "HURT_STEP_SLIDE_START";
    case HURT_STEP_KNOCKED:
        return "HURT_STEP_KNOCKED";
    case HURT_STEP_RESUME:
        return "HURT_STEP_RESUME";
    case HURT_STEP_DOWN:
        return "HURT_STEP_DOWN";
    case HURT_STEP_THROWN:
        return "HURT_STEP_THROWN";
    case HURT_STEP_THROWN_LANDED:
        return "HURT_STEP_THROWN_LANDED";
    case HURT_STEP_SLIDE:
        return "HURT_STEP_SLIDE";
    }
    tg_fail("hurt step kind %d has no name", (int)k);
    return "";
}

/* The old reader's default for an address it does not name is the climbing handler: the generator holds that this is the states
   5 to 8 (the climb's: player_data.h), and no other. */
static void check_reactions(void)
{
    for (unsigned s = 0; s < STATES; s++) {
        bool climbing = player_hurt_reaction(s) == HURT_REACTION_WHILE_CLIMBING;

        if (climbing != (s >= 5 && s <= 8))
            tg_fail("hurt reaction of state %u is %s climbing: the climb's states are 5 to 8", s, climbing ? "" : "not");
    }
}

typedef struct Pair {
    uint8_t frames, pad;
} Pair;

static Pair pairs[PAIRS_MAX];
static unsigned run_first[PROGRAMS], run_count[PROGRAMS], total;

/* The pairs the record of `program` holds now: up to the first pair of 0 frames or the end of its bytes (an odd last byte is
   no pair, as the demo's play held). */
static unsigned record_pairs(unsigned program, const Pair **at)
{
    DemoPadRecord record = player_stage_demo_pad(program);
    unsigned n = 0;

    *at = (const Pair *)(const void *)record.pairs;
    while (2u * n + 1u < record.bytes && record.pairs[2u * n] != 0)
        n++;
    /* A record's own end is its 0-frame pair (the demo's play stops there); one that ran to the end of the window would hold
       neighbouring bytes as pairs, so the unit stops. */
    if (record.bytes != 0 && 2u * n + 1u >= record.bytes)
        tg_fail("stage program %u: the demo record has no 0-frame pair before the end of the window", program);
    return n;
}

static void read_programs(void)
{
    bool done[PROGRAMS] = { false };

    total = 0;
    for (unsigned secret = 0; secret < 2; secret++)
        for (unsigned stage = 0; stage < (secret ? 15u : 17u); stage++) {
            int program = player_stage_program(stage, secret != 0);
            const Pair *at;
            unsigned n;

            if (program < 0)
                continue;
            tg_load_stage(stage, secret != 0, load_character, load_fill);
            n = record_pairs((unsigned)program, &at);
            if (!done[program]) {
                if (total + n > PAIRS_MAX)
                    tg_fail("the demo records hold more than %u pairs", PAIRS_MAX);
                run_first[program] = total;
                run_count[program] = n;
                for (unsigned i = 0; i < n; i++)
                    pairs[total + i] = at[i];
                total += n;
                done[program] = true;
                continue;
            }
            if (n != run_count[program])
                tg_fail("stage program %d: stage %u (secret %u) reads %u pairs, an earlier stage of it %u", program, stage, secret, n,
                        run_count[program]);
            for (unsigned i = 0; i < n; i++)
                if (at[i].frames != pairs[run_first[program] + i].frames || at[i].pad != pairs[run_first[program] + i].pad)
                    tg_fail("stage program %d: stage %u (secret %u) reads another pair at %u", program, stage, secret, i);
        }
    for (unsigned p = 0; p < PROGRAMS; p++)
        if (!done[p])
            tg_fail("no stage runs stage program %u", p);
}

static void emit(void)
{
    check_reactions();
    read_programs();
    tg_print("\nconst PlayerHurtData player_hurt_data = {\n    .reactions = {");
    for (unsigned s = 0; s < STATES; s++)
        tg_print("\n        %s,", reaction_name(player_hurt_reaction(s)));
    tg_print("\n    },\n    .step_kinds = {");
    for (unsigned s = 0; s < STEPS; s++)
        tg_print("\n        %s,", step_name(player_hurt_step_kind(s)));
    tg_print("\n    },\n    .demo_runs = {");
    for (unsigned p = 0; p < PROGRAMS; p++)
        tg_print("\n        { %u, %u },", run_first[p], run_count[p]);
    tg_print("\n    },\n    .demo_pairs = {");
    for (unsigned i = 0; i < total; i++)
        tg_print("%s{ 0x%02X, 0x%02X },", i % 6 == 0 ? "\n        " : " ", pairs[i].frames, pairs[i].pad);
    tg_print("\n    },\n};\n\n");
    tg_print("_Static_assert(sizeof player_hurt_data.reactions / sizeof player_hurt_data.reactions[0] == %u, \"reactions\");\n", STATES);
    tg_print("_Static_assert(sizeof player_hurt_data.step_kinds / sizeof player_hurt_data.step_kinds[0] == %u, \"step_kinds\");\n", STEPS);
    tg_print("_Static_assert(sizeof player_hurt_data.demo_runs / sizeof player_hurt_data.demo_runs[0] == %u, \"demo_runs\");\n", PROGRAMS);
    tg_print("_Static_assert(sizeof player_hurt_data.demo_pairs / sizeof player_hurt_data.demo_pairs[0] == %u, \"demo_pairs\");\n", total);
}

TG_UNIT(tg_player_hurt, "player_hurt_data", "data/player_hurt_data.h", load, emit, false);
