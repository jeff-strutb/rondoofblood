/*
 * native_data_bank.c: `data_bank`, which system/scene.c owns in the game (the banks the scenes' reads fill), for the unit
 * groups whose native routines read the stage's data through it (hud, player). Native side: no header of the record or of
 * native/rondo/src.
 *
 * The native game numbers those banks from the RAM base: bank b is the machine's bank $68 + b (the Super System Card's
 * RAM from $68). Here a bank is the machine's own memory, live, so what a case's record side staged there (the stage
 * map, a demo's record) is what the native routine reads, and nothing is copied. A bank past the machine's RAM is zeros.
 * The signature and the bank rule are scene.c's (data_bank(uint8_t) returning the bank's 8 KB).
 */
#include <stdint.h>

#include "harness.h"

static const uint8_t no_bank[8192];

const uint8_t *data_bank(uint8_t bank)
{
    uint8_t *p = machine_bank_memory((uint8_t)(0x68u + (bank & 0x7Fu)));

    return p ? p : no_bank;
}
