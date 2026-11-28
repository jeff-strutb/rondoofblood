/*
 * The build of the boot program that nothing loads: sector 02B1, and the same bytes at 02C1, 0321, 03D1 and 53 other
 * sectors. It is linked at $3000 as sector 2 is (system/boot_program.c), whose bodies it runs with what differs: no
 * cd_base calls, the old-card read of 8 sectors from $03, a load table at $3111 and sectors counted from $0E06.
 * Nothing is known to reach it.
 */
#include "machine.h"
#include "boot_program.h"

enum { PROGRAM_ENTRY = 0x4000 };

/* JMP $4000: into whatever this build's read put there. */
static void program_entry(void)
{
    run_routine(PROGRAM_ENTRY);
}

static const BootBuild BOOT_02B1 = {
    false, 0x03, 0x08,
    0x302D, 0x3069, 0x3071, 0x3060, 0x3087, 0x310A,
    0x3111, 0x000E06,
    abi_LoadBootBlocks02B1, program_entry, program_entry
};

/*
 * @routine 02B1:000 BootStart02B1
 * @run F8:3000
 * WHAT IT DOES: BootStart of another build: writes zeros to VRAM $1100 to $110F and the VDC's control register's high
 * byte, fills VRAM from 0 with 4096 words of $0110, asks the card's version. Below 3.0, or when ex_memopen has no RAM
 * to give, it maps the CD RAM banks from $FFF5, reads 8 sectors from $03 to $4000 until cd_read answers zero and jumps
 * there. Otherwise the card's bank goes to zRamBaseBank, LoadBootBlocks02B1 reads the first record of the load table,
 * the bank above goes to MPR2 and the next to MPR3, and it jumps to $4000.
 * HOW: BootStartAt.
 * WAITS: yes, in the card's entries (cd_read until it answers zero).
 * Entry: from a boot block; nothing is known to reach it. Exit: never: a jump to $4000.
 */
void BootStart02B1(void)
{
    BootStartAt(&BOOT_02B1);
}

void abi_BootStart02B1(void)
{
    BootStart02B1();
}

/*
 * @routine 02B1:07E LoadBootBlocks02B1
 * @run F8:307E
 * WHAT IT DOES: LoadBootBlocks with the load table at $3111 and the record's sector less $0E06.
 * HOW: LoadBootBlocksAt.
 * WAITS: yes, in the card's cd_read.
 * Entry: A the record. Exit: as LoadBootBlocks.
 */
BootLoad LoadBootBlocks02B1(uint8_t record)
{
    return LoadBootBlocksAt(&BOOT_02B1, record);
}

void abi_LoadBootBlocks02B1(void)
{
    abi_boot_load_exit(LoadBootBlocks02B1(cpu.a));
}
