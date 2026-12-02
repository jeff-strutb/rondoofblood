/*
 * object_stubs.c: what the object group's native sources ask of areas the group does not link (native side only).
 *
 * The stage's banks are read in unit_object_native.c (its own static bank function: the HUD group already defines data_bank).
 * sound_play (weak; the build sets it aside for the harness's logging stub): the kinds under test that call them are not in the group's cases (the record's routine
 * reaches outside the resident sectors there); these answer the link and do nothing.
 */
#include <stdint.h>

__attribute__((weak)) void sound_play(uint8_t command)
{
    (void)command;
}
