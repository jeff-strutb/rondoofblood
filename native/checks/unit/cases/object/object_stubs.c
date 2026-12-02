/*
 * object_stubs.c: what the object group's native sources ask of areas the group does not link (native side only).
 *
 * data_bank: the stage's banks as the record's side of the same case holds them (the machine's memory), 8 KB a bank, by the number
 * the scene scripts use (the game's RAM banks counted from hex 68). The native readers of data/object_tables.c read through it.
 * sound_play and list_channel_start: the kinds under test that call them are not in the group's cases (the record's routine
 * reaches outside the resident sectors there); these answer the link and do nothing.
 */
#include <stdint.h>

uint8_t machine_peek(uint8_t bank, uint16_t addr);      /* the harness's machine: harness.h */

#define FIRST_RAM_BANK 0x68u
#define BANK_BYTES 0x2000u
#define BANKS_HELD 0x20u

const uint8_t *data_bank(uint8_t bank)
{
    static uint8_t image[BANKS_HELD][BANK_BYTES];
    uint8_t *p = image[bank % BANKS_HELD];

    for (unsigned i = 0; i < BANK_BYTES; i++)
        p[i] = machine_peek((uint8_t)(FIRST_RAM_BANK + bank), (uint16_t)i);
    return p;
}

void sound_play(uint8_t command)
{
    (void)command;
}

void list_channel_start(uint8_t channel, uint8_t kind, uint8_t list)
{
    (void)channel;
    (void)kind;
    (void)list;
}
