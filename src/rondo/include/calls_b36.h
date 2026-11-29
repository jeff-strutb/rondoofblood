/* The routines of object/calls_b36.c. */
#ifndef RONDO_CALLS_B36_H
#define RONDO_CALLS_B36_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b.h"
#include "calls_b3.h"

void SoundWhenRouteTwo0EBB(uint8_t slot, uint8_t y);
void abi_SoundWhenRouteTwo0EBB(void);
void DriftUpThenCount0EBB(uint8_t slot);
void abi_DriftUpThenCount0EBB(void);
void CountedDrift0EBB(uint8_t slot);
void abi_CountedDrift0EBB(void);
void ChooseByDistance0EBE(uint8_t slot, bool carry);
void abi_ChooseByDistance0EBE(void);
void ChooseByDistanceAndFacing0EBE(uint8_t slot, bool carry);
void abi_ChooseByDistanceAndFacing0EBE(void);
void RecordWhenRouted161F(uint8_t slot);
void abi_RecordWhenRouted161F(void);
void AimByPlayerSide088B(uint8_t slot);
void abi_AimByPlayerSide088B(void);
void AccelUntilStill088B(uint8_t slot);
void abi_AccelUntilStill088B(void);
void LaunchByArg10CC(uint8_t slot);
void abi_LaunchByArg10CC(void);
void LaunchByMotion10CC(uint8_t slot);
void abi_LaunchByMotion10CC(void);
void ListThenFall10CC(uint8_t slot);
void abi_ListThenFall10CC(void);
void FallToFloorOne161B(uint8_t slot);
void abi_FallToFloorOne161B(void);
void ScatterByFacing161B(uint8_t slot);
void abi_ScatterByFacing161B(void);
void ListAndMove161B(uint8_t slot);
void abi_ListAndMove161B(void);
void StruckDoor12D0(uint8_t slot);
void abi_StruckDoor12D0(void);

#endif
