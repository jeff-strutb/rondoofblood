/*
 * gen_standins_done.c: the masks of the bit the stage's rows clear (src/data/standins_done_data.h), read with the extraction reader
 * (read/data/standins_done_tables.c).
 *
 * Context (METHOD.md rule 1): the two 16-byte tables (StageClearBitLo $9327 and StageClearBitHi $932F) are in the stage overlay
 * (relative bank 3, run at $8000), which every stage's load holds; both lie before $933F, so the first and the long build have them at the
 * same places. stage_clear_bit_rows (system/standins_done.c) is called from every stage's code (player/player_death.c, the boss of the
 * secret stage 9, player/maria_objects_probe.c), so it is read in stage 12's context and the unit stops unless every stage the game
 * loads with scenes of its own (secret or not) gives the same 16 words.
 *
 * Domain (rule 2): the reader masks the entry with STAGE_CLEAR_BIT_ENTRIES - 1: 16 entries.
 */
#include "data/data.h"
#include "data/standins_done_tables.h"
#include "tablegen.h"

#define STAGE 12u

static unsigned chosen_character;
static uint8_t chosen_fill;

static void load(unsigned character, uint8_t fill)
{
    chosen_character = character;
    chosen_fill = fill;
    tg_load_stage(STAGE, false, character, fill);
}

static void check_other_stages(const uint16_t *masks)
{
    for (unsigned secret = 0; secret < 2; secret++)
        for (unsigned stage = 0; stage < (secret ? SECRET_STAGES : STAGES); stage++) {
            if (stage_scene_base(stage, secret != 0) == 0)
                continue;
            tg_load_stage(stage, secret != 0, chosen_character, chosen_fill);
            for (unsigned i = 0; i < STAGE_CLEAR_BIT_ENTRIES; i++)
                if (stage_clear_bit_mask(i) != masks[i])
                    tg_fail("clear-bit mask %u differs in stage %u%s", i, stage, secret ? " (secret)" : "");
        }
}

static void emit(void)
{
    uint16_t masks[STAGE_CLEAR_BIT_ENTRIES];

    for (unsigned i = 0; i < STAGE_CLEAR_BIT_ENTRIES; i++)
        masks[i] = stage_clear_bit_mask(i);
    check_other_stages(masks);
    tg_print("_Static_assert(STAGE_CLEAR_BIT_ENTRIES == %uu, \"entries\");\n", (unsigned)STAGE_CLEAR_BIT_ENTRIES);
    tg_print("\nconst StandinsDoneData standins_done_data = {\n    .clear_bit_masks = {");
    for (unsigned i = 0; i < STAGE_CLEAR_BIT_ENTRIES; i++)
        tg_print("%s0x%04X,", i % 8 == 0 ? "\n        " : " ", masks[i]);
    tg_print("\n    },\n};\n");
}

TG_UNIT(tg_standins_done, "standins_done_data", "data/standins_done_data.h", load, emit, false);
