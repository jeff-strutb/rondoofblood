/*
 * unit_hud_native.c: the native side of unit_hud.c's unit. Only the native headers are included here.
 *
 * The native demo reads its record from the game's banks (data_bank, which the scenes' reads fill) and hands the pad to
 * pad_override, which this file defines (system/pad.c is not linked into the unit) so that what it is given can be
 * compared. A case clears the demo's two banks and writes the unit's pairs where the stage's start put the pointer.
 */
#include <stdint.h>
#include <string.h>

#include "hud/hud.h"
#include "system/scene.h"
#include "system/state.h"

#define DEMO_BANK 8
#define DEMO_WINDOW 0xA000u
#define DEMO_RECORD 0xC20Du

static uint8_t given_now, given_trigger;

void pad_override(unsigned pad, uint8_t held, uint8_t pressed)
{
    if (pad == 0) {
        given_now = held;
        given_trigger = pressed;
    }
}

/* in: running, frames left, the pad kept, mode done, count 0, pad 0, count 1, pad 1 */
void native_demo_pad_step(const uint32_t *in, uint32_t *out)
{
    uint8_t *record = (uint8_t *)data_bank(DEMO_BANK);

    memset(record, 0, 2u * BANK_BYTES);
    record[DEMO_RECORD - DEMO_WINDOW + 0] = (uint8_t)in[4];
    record[DEMO_RECORD - DEMO_WINDOW + 1] = (uint8_t)in[5];
    record[DEMO_RECORD - DEMO_WINDOW + 2] = (uint8_t)in[6];
    record[DEMO_RECORD - DEMO_WINDOW + 3] = (uint8_t)in[7];
    given_now = given_trigger = 0;
    demo_pad_start(DEMO_RECORD);
    stage_demo_pad_step();
    out[0] = given_now;
    out[1] = given_trigger;
}
