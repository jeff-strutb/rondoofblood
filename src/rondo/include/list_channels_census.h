/* The list channels of the census versions of the ending's effect overlay (list_channels_census.c). */
#ifndef RONDO_LIST_CHANNELS_CENSUS_H
#define RONDO_LIST_CHANNELS_CENSUS_H

#include <stdbool.h>
#include <stdint.h>
#include "machine.h"
#include "vram_update.h"

/* What a list channel leaves: A, X, Y and the flags (N and Z from nz), each register or flag marked kept when the
 * path does not set it; left: a VRAM list went on into original code, and A, Y, C and V are as it left them. */
typedef struct {
    uint8_t a, x, y, nz;
    bool c, v;
    bool y_set, c_set, v_set, left;
} ChannelExit;

ChannelExit RunListChannel0441(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel0441(void);
ChannelExit RunListChannel0651(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel0651(void);
ChannelExit RunListChannel1231(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel1231(void);
ChannelExit RunListChannel1A31(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel1A31(void);
ChannelExit RunListChannel1B91(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel1B91(void);
ChannelExit RunListChannel25F7(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel25F7(void);
ChannelExit RunListChannel1CF1(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel1CF1(void);
ChannelExit RunListChannelBody(uint16_t table, uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void ChannelExitShim(ChannelExit exit);


/* The list programs nothing loads at 14E1, 1531 and 1551. */
VramExit VramListFromTable1531(uint8_t a, uint8_t x, bool overflow);
void abi_VramListFromTable1531(void);
VramExit VramListFromIndex1531(uint8_t a, uint8_t x, bool negative, bool overflow);
void abi_VramListFromIndex1531(void);
VramExit VramListRun1531(uint8_t x, uint8_t y, bool carry, bool overflow);
void abi_VramListRun1531(void);
VramExit VramCommandsFetch1531(bool carry, bool overflow);
void abi_VramCommandsFetch1531(void);
VramExit VramCommandsNext1531(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsNext1531(void);
VramExit VramCommandsRepeat1531(uint8_t a, uint8_t y, bool carry, bool overflow);
void abi_VramCommandsRepeat1531(void);
VramExit VramCommandsPairs1531(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsPairs1531(void);
VramExit VramCommandsAddressAdd1531(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsAddressAdd1531(void);
VramExit VramCommandsAddress1531(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsAddress1531(void);
VramExit VramListFromTable14E1(uint8_t a, uint8_t x, bool overflow);
void abi_VramListFromTable14E1(void);
VramExit VramListFromIndex14E1(uint8_t a, uint8_t x, bool negative, bool overflow);
void abi_VramListFromIndex14E1(void);
VramExit VramListRun14E1(uint8_t x, uint8_t y, bool carry, bool overflow);
void abi_VramListRun14E1(void);
VramExit VramCommandsFetch14E1(bool carry, bool overflow);
void abi_VramCommandsFetch14E1(void);
VramExit VramCommandsNext14E1(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsNext14E1(void);
VramExit VramCommandsRepeat14E1(uint8_t a, uint8_t y, bool carry, bool overflow);
void abi_VramCommandsRepeat14E1(void);
VramExit VramCommandsPairs14E1(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsPairs14E1(void);
VramExit VramCommandsAddressAdd14E1(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsAddressAdd14E1(void);
VramExit VramCommandsAddress14E1(uint8_t y, bool carry, bool overflow);
void abi_VramCommandsAddress14E1(void);
VramExit VramListFromTable1551(uint8_t a, uint8_t x, bool overflow);
void abi_VramListFromTable1551(void);
ChannelExit RunListChannel1531(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel1531(void);
ChannelExit RunListChannel14E1(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel14E1(void);
ChannelExit RunListChannel1551(uint8_t kind, uint8_t slot, uint8_t y, bool c, bool v);
void abi_RunListChannel1551(void);

Sum AddToListWord1531(uint8_t amount, uint8_t entry);
void abi_AddToListWord1531(void);

Sum AddToListWord14E1(uint8_t amount, uint8_t entry);
void abi_AddToListWord14E1(void);

/* The programs' jump table entries. */
VramExit VecVramListRun14E1(uint8_t x, uint8_t y, bool carry, bool overflow);
void abi_VecVramListRun14E1(void);
VramExit VecVramListRun1531(uint8_t x, uint8_t y, bool carry, bool overflow);
void abi_VecVramListRun1531(void);

#endif
