/*
 * The boot program (system/boot_program.c): sector 2, read by the boot block to $3000. Declared here, not in
 * routines.h.
 */
#ifndef RONDO_BOOT_PROGRAM_H
#define RONDO_BOOT_PROGRAM_H

#include "machine.h"
#include "routines.h"

/* How LoadBootBlocks ended: the op byte that ended the list (bit 7 set), the Y the last op left, and the last add
 * of the list pointer's high byte (or of the record pointer's, when the list was empty), whose C and V stand. */
typedef struct {
    uint8_t end;
    uint8_t y;
    Sum last;
} BootLoad;

/* What differs between the builds of the boot program: the loaded one (sector 2) and the one nothing loads (02B1 and
 * its 56 copies, system/boot_program_02b1.c). Each *_ret is the address after a JSR of that build. */
typedef struct {
    bool asks_cd_base;            /* the two cd_base calls before ex_getver */
    uint8_t old_card_sector;      /* zBiosDl of the old-card read */
    uint8_t old_card_count;       /* sectors it reads */
    uint16_t getver_ret, memopen_ret, load_ret, old_read_ret, mul_ret, read_ret;
    uint16_t load_table;          /* five bytes a record */
    uint32_t track_start;         /* taken off a record's sector */
    void (*load_blocks)(void);    /* the build's abi_LoadBootBlocks */
    void (*old_card)(void);       /* where the old-card read jumps */
    void (*kernel)(void);         /* where the kernel read jumps */
} BootBuild;

void BootStartAt(const BootBuild *build);
BootLoad LoadBootBlocksAt(const BootBuild *build, uint8_t record);
void abi_boot_load_exit(BootLoad r);

void BootStart02B1(void);
void abi_BootStart02B1(void);
BootLoad LoadBootBlocks02B1(uint8_t record);
void abi_LoadBootBlocks02B1(void);

void BootStart(void);
void abi_BootStart(void);
BootLoad LoadBootBlocks(uint8_t record);
void abi_LoadBootBlocks(void);

#endif
