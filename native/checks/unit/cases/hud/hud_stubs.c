/*
 * hud_stubs.c: what hud/demo.c asks of the scene loader, for the HUD unit group (native side, no record headers).
 *
 * demo.c reads the demo's record through data_bank(bank), the game's RAM banks the scenes' reads fill (system/scene.c
 * owns them, with the loader and the video area, which the group does not link). The harness holds the banks itself:
 * 0x80 banks of 8 KB, zero at the start, which unit_hud_native.c fills with the pairs of a case before it runs the demo.
 * The signature and the bank rule (bank modulo 0x80) are scene.c's.
 */
#include <stdint.h>

#define DATA_BANKS 0x80u
#define BANK_BYTES (8u * 1024u)

static uint8_t bank_ram[DATA_BANKS][BANK_BYTES];

const uint8_t *data_bank(uint8_t bank)
{
    return bank_ram[bank % DATA_BANKS];
}
