/*
 * object_stubs.c: what the object group's native sources ask of areas the group does not link (native side only).
 *
 * The stage's banks are read in unit_object_native.c (its own static bank function: the HUD group already defines data_bank).
 * sound_play and list_channel_start (weak: another group may link the real ones): the kinds under test that call them are not in the group's cases (the record's routine
 * reaches outside the resident sectors there); these answer the link and do nothing.
 */
#include <stdint.h>

__attribute__((weak)) void sound_play(uint8_t command)
{
    (void)command;
}

__attribute__((weak)) void list_channel_start(uint8_t channel, uint8_t kind, uint8_t list)
{
    (void)channel;
    (void)kind;
    (void)list;
}
