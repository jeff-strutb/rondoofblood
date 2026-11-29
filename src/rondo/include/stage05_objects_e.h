/* The routines of object/stage05_objects_e.c. */
#ifndef RONDO_STAGE05_OBJECTS_E_H
#define RONDO_STAGE05_OBJECTS_E_H

#include <stdint.h>
#include "stage_triggers.h"

void BySubstate0940D81C(uint8_t slot);
void abi_BySubstate0940D81C(void);
void PickMinionKind0940(uint8_t slot);
void abi_PickMinionKind0940(void);
void StartMinion0940(uint8_t slot);
void abi_StartMinion0940(void);
void EndSummon0940(uint8_t slot);
void abi_EndSummon0940(void);
void WaitWhileMinionLives0940(uint8_t slot);
void abi_WaitWhileMinionLives0940(void);
void DripEmitter0940(uint8_t slot);
void abi_DripEmitter0940(void);
void SplashOfDrop0940(uint8_t slot);
void abi_SplashOfDrop0940(void);
void TrailOfDrop0940(uint8_t slot);
void abi_TrailOfDrop0940(void);
void ReadyDoorThenExit0940(uint8_t slot);
void abi_ReadyDoorThenExit0940(void);
TriggerEnd ReadyDoorThenTrigger0940(uint8_t slot);
void abi_ReadyDoorThenTrigger0940(void);
void ByState0940D9AC(uint8_t slot);
void abi_ByState0940D9AC(void);
void ElevatorWaitForRider0940(uint8_t slot);
void abi_ElevatorWaitForRider0940(void);
void HoldPlayerForRide0940(uint8_t slot, uint8_t place);
void abi_HoldPlayerForRide0940(void);
void NextStateOfPlatform0940(uint8_t slot);
void abi_NextStateOfPlatform0940(void);
void HoldPlayerForOtherRide0940(uint8_t slot, uint8_t other);
void abi_HoldPlayerForOtherRide0940(void);
void FloatThenNext0940(uint8_t slot);
void abi_FloatThenNext0940(void);
void RideAndCarryPlayer0940(uint8_t slot);
void abi_RideAndCarryPlayer0940(void);
void DriftWithTheCurrent0940(uint8_t slot);
void abi_DriftWithTheCurrent0940(void);
void MoveAgainstScrollBand0940(uint8_t slot);
void abi_MoveAgainstScrollBand0940(void);
void SpawnAtScreensEnds0940(uint8_t slot);
void abi_SpawnAtScreensEnds0940(void);
void FishLeapOut0940(uint8_t slot);
void abi_FishLeapOut0940(void);
void FishFlight0940(uint8_t slot, uint8_t state);
void abi_FishFlight0940(void);
void FishSink0940(uint8_t slot);
void abi_FishSink0940(void);

#endif
