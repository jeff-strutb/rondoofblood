/*
 * gen_maria_hurt.c: the tables of Maria's hit state (src/data/maria_hurt_data.h), read with the extraction readers
 * (read/data/maria_hurt_tables.c). Context: none to load: the tables lie in Maria's overlay (scene 1's first read), which the
 * extraction reader loads itself from the scene's assets. The domains are written in the header.
 *
 * The reaction and step tables are words that name routines of the original; the extraction reader turns each into its choice,
 * which is what is printed (a word that is none of them prints the UNKNOWN choice, as the reader gives it).
 */
#include <string.h>

#include "data/maria_hurt_tables.h"
#include "tablegen.h"

#define STATES 18u                      /* the reaction by state, state modulo 18; the throw kind by state 0 to 17 */
#define STEPS 12u                       /* the hurt steps, step modulo 12 */

static void load(unsigned character, uint8_t fill)
{
    (void)character;
    (void)fill;
}

static char checks[2048];
static size_t checks_len;

static void check(const char *field, unsigned count)
{
    checks_len += (size_t)snprintf(checks + checks_len, sizeof checks - checks_len,
                                   "_Static_assert(sizeof maria_hurt_data.%s / sizeof maria_hurt_data.%s[0] == %u, \"%s\");\n",
                                   field, field, count, field);
    if (checks_len >= sizeof checks)
        tg_fail("the checks do not fit");
}

static const char *reaction_name(MariaHurtReaction r)
{
    switch (r) {
    case MARIA_HURT_FROM_STAND: return "MARIA_HURT_FROM_STAND";
    case MARIA_HURT_FROM_CROUCH: return "MARIA_HURT_FROM_CROUCH";
    case MARIA_HURT_IN_AIR: return "MARIA_HURT_IN_AIR";
    case MARIA_HURT_WHILE_CLIMBING: return "MARIA_HURT_WHILE_CLIMBING";
    case MARIA_HURT_KNOCK_UP: return "MARIA_HURT_KNOCK_UP";
    case MARIA_HURT_FROM_ITEM4: return "MARIA_HURT_FROM_ITEM4";
    case MARIA_HURT_FROM_SEQUENCE: return "MARIA_HURT_FROM_SEQUENCE";
    case MARIA_HURT_UNKNOWN: return "MARIA_HURT_UNKNOWN";
    }
    tg_fail("a reaction is none of the enum");
    return "";
}

static const char *step_name(MariaHurtStepKind k)
{
    switch (k) {
    case MARIA_STEP_START: return "MARIA_STEP_START";
    case MARIA_STEP_SLIDE_START: return "MARIA_STEP_SLIDE_START";
    case MARIA_STEP_KNOCKED: return "MARIA_STEP_KNOCKED";
    case MARIA_STEP_RESUME: return "MARIA_STEP_RESUME";
    case MARIA_STEP_DOWN: return "MARIA_STEP_DOWN";
    case MARIA_STEP_THROWN: return "MARIA_STEP_THROWN";
    case MARIA_STEP_THROWN_LANDED: return "MARIA_STEP_THROWN_LANDED";
    case MARIA_STEP_SLIDE: return "MARIA_STEP_SLIDE";
    case MARIA_STEP_UNKNOWN: return "MARIA_STEP_UNKNOWN";
    }
    tg_fail("a step kind is none of the enum");
    return "";
}

static uint8_t throw_kind(unsigned i) { return maria_hurt_throw_kind(i); }
static uint16_t knock_speed(unsigned i) { return maria_knock_speed(i); }
static uint16_t throw_speed_x(unsigned i) { return maria_throw_speed_x(i); }
static uint16_t thrown_land_speed_x(unsigned i) { return maria_thrown_land_speed_x(i); }

static void emit(void)
{
    checks_len = 0;
    checks[0] = '\0';
    tg_print("\nconst MariaHurtData maria_hurt_data = {\n    .reactions = {");
    for (unsigned s = 0; s < STATES; s++)
        tg_print("\n        %s,", reaction_name(maria_hurt_reaction(s)));
    tg_print("\n    },\n    .step_kinds = {");
    for (unsigned s = 0; s < STEPS; s++)
        tg_print("\n        %s,", step_name(maria_hurt_step_kind(s)));
    tg_print("\n    },\n");
    check("reactions", STATES);
    check("step_kinds", STEPS);
    tg_u8_array("throw_kinds", STATES, throw_kind);
    check("throw_kinds", STATES);
    tg_u16_array("knock_speeds", 2, knock_speed);
    check("knock_speeds", 2);
    tg_u16_array("throw_speeds_x", 2, throw_speed_x);
    check("throw_speeds_x", 2);
    tg_u16_array("thrown_land_speeds_x", 2, thrown_land_speed_x);
    check("thrown_land_speeds_x", 2);
    tg_print("};\n\n%s", checks);
}

TG_UNIT(tg_maria_hurt, "maria_hurt_data", "data/maria_hurt_data.h", load, emit, false);
