/* The routines of object/stage08_bank4_objects.c. */
#ifndef RONDO_STAGE08_BANK4_OBJECTS_H
#define RONDO_STAGE08_BANK4_OBJECTS_H

#include <stdint.h>

void CarrierByState0D52(uint8_t slot);
void abi_CarrierByState0D52(void);
void CarrierStart0D52(uint8_t slot);
void abi_CarrierStart0D52(void);
void LoadOwnRecord0D52(uint8_t slot);
void abi_LoadOwnRecord0D52(void);
void CarrierApproach0D52(uint8_t slot);
void abi_CarrierApproach0D52(void);
void CarrierWaitForRider0D52(uint8_t slot);
void abi_CarrierWaitForRider0D52(void);
void CarrierPickUp0D52(uint8_t slot);
void abi_CarrierPickUp0D52(void);
void CarrierWalkAway0D52(uint8_t slot);
void abi_CarrierWalkAway0D52(void);
void ForgetLostLoad0D52(uint8_t slot);
void abi_ForgetLostLoad0D52(void);
void CarrierPutDown0D52(uint8_t slot);
void abi_CarrierPutDown0D52(void);
void CarrierFrames0D52(uint8_t slot, uint8_t which);
void abi_CarrierFrames0D52(void);
void SetUpLiftRoom0D52(uint8_t slot);
void abi_SetUpLiftRoom0D52(void);
void PlatformByState0D53(uint8_t slot);
void abi_PlatformByState0D53(void);
void PlatformSpeedByState0D53(uint8_t slot);
void abi_PlatformSpeedByState0D53(void);
void PlatformStart0D53(uint8_t slot);
void abi_PlatformStart0D53(void);
void PlatformTravel0D53(uint8_t slot);
void abi_PlatformTravel0D53(void);
void PlatformSwing0D53(uint8_t slot);
void abi_PlatformSwing0D53(void);
void PlatformReturn0D53(uint8_t slot);
void abi_PlatformReturn0D53(void);
void PlatformCarryPlayer0D53(uint8_t slot);
void abi_PlatformCarryPlayer0D53(void);
void PlatformStepList0D53(uint8_t slot);
void abi_PlatformStepList0D53(void);
void SpawnPlatformLow0D53(uint8_t slot);
void abi_SpawnPlatformLow0D53(void);
void SpawnPlatformHigh0D53(uint8_t slot);
void abi_SpawnPlatformHigh0D53(void);
void BlockByState0D53(uint8_t slot);
void abi_BlockByState0D53(void);
void BlockStart0D53(uint8_t slot);
void abi_BlockStart0D53(void);
void BlockWaitForEvent0D53(uint8_t slot);
void abi_BlockWaitForEvent0D53(void);
void BlockFall0D53(uint8_t slot);
void abi_BlockFall0D53(void);
void BlockDone0D53(uint8_t slot);
void abi_BlockDone0D53(void);
void BlockDrawTiles0D53(uint8_t slot);
void abi_BlockDrawTiles0D53(void);
void ActByState284InBank19_0D5A(uint8_t slot);
void abi_ActByState284InBank19_0D5A(void);
void RunBlockInBank4_0D5A(uint8_t slot);
void abi_RunBlockInBank4_0D5A(void);
void RunCarrierInBank4_0D5A(uint8_t slot);
void abi_RunCarrierInBank4_0D5A(void);
void RestoreBank3At8000_0D5A(uint8_t slot);
void abi_RestoreBank3At8000_0D5A(void);
void RunPlatformInBank4_0D5A(uint8_t slot);
void abi_RunPlatformInBank4_0D5A(void);
void RunLiftRoomInBank4_0D5A(uint8_t slot);
void abi_RunLiftRoomInBank4_0D5A(void);

#endif
