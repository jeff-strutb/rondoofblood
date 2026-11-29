/* The routines of object/calls_b44.c. */
#ifndef RONDO_CALLS_B44_H
#define RONDO_CALLS_B44_H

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

bool CarryIfOffSides05CC(uint8_t slot);
void abi_CarryIfOffSides05CC(void);
void StopAndFlag05CB(uint8_t slot);
void abi_StopAndFlag05CB(void);
void AttrByWork05CB(uint8_t slot);
void abi_AttrByWork05CB(void);
void SinkThrowThenFall05CB(uint8_t slot);
void abi_SinkThrowThenFall05CB(void);
void HideThenFall072C(uint8_t slot);
void abi_HideThenFall072C(void);
void ScatterBySlot09EC(uint8_t slot);
void abi_ScatterBySlot09EC(void);
void FallThenClear09EC_170(uint8_t slot);
void abi_FallThenClear09EC_170(void);
uint8_t FourMaskedRows088C(uint8_t mask_index, uint8_t column);
void abi_FourMaskedRows088C(void);
void DotsRowByA088C(uint8_t row, uint8_t x);
void abi_DotsRowByA088C(void);
void DotsUntil37_088B(uint8_t slot);
void abi_DotsUntil37_088B(void);
void DotsUntilB7ThenHand088B(uint8_t slot);
void abi_DotsUntilB7ThenHand088B(void);
void NearElsePatrol088A(uint8_t slot);
void abi_NearElsePatrol088A(void);
void FarElsePatrol088B(uint8_t slot);
void abi_FarElsePatrol088B(void);
void PatrolThenNextState088A(uint8_t slot);
void abi_PatrolThenNextState088A(void);
void CircleOrChoose088B(uint8_t slot);
void abi_CircleOrChoose088B(void);
void RiseAcross088B(uint8_t slot, bool carry);
void abi_RiseAcross088B(void);
void FallWithRow6_088B(uint8_t slot);
void abi_FallWithRow6_088B(void);
void LeapThenLand088B(uint8_t slot, uint8_t y);
void abi_LeapThenLand088B(void);
void AimAtPlayerAcross088B(uint8_t slot);
void abi_AimAtPlayerAcross088B(void);
void FlyRow16_088B(uint8_t slot);
void abi_FlyRow16_088B(void);
void LandWithBurst088B(uint8_t slot, uint8_t y);
void abi_LandWithBurst088B(void);
void HopAtPlayer088B(uint8_t slot, uint8_t y);
void abi_HopAtPlayer088B(void);
void SoundAndArmourFrom5_0B4C(uint8_t slot, uint8_t count, uint8_t y);
void abi_SoundAndArmourFrom5_0B4C(void);
void ListThenState5_0B4C(uint8_t slot);
void abi_ListThenState5_0B4C(void);
void WaterLineAtFrame26_0E0B(uint8_t slot);
void abi_WaterLineAtFrame26_0E0B(void);
void DripShootAndWater0E0B(uint8_t slot);
void abi_DripShootAndWater0E0B(void);
void CountThenRasterOff0E0B(uint8_t slot);
void abi_CountThenRasterOff0E0B(void);

#endif
