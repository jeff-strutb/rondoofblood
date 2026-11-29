/* The routines of object/calls_b34.c. */
#ifndef RONDO_CALLS_B34_H
#define RONDO_CALLS_B34_H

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

void StalkNear101E(uint8_t slot);
void abi_StalkNear101E(void);
void StalkNearOrbit101E(uint8_t slot);
void abi_StalkNearOrbit101E(void);
void RetreatFar101E(uint8_t slot);
void abi_RetreatFar101E(void);
void StalkNear12DC(uint8_t slot);
void abi_StalkNear12DC(void);
void RetreatFar12DC(uint8_t slot);
void abi_RetreatFar12DC(void);
void PlatformUnlessCaught0EC0(uint8_t slot);
void abi_PlatformUnlessCaught0EC0(void);
void GuardThenRush117E(uint8_t slot);
void abi_GuardThenRush117E(void);
void CountDownThenSpreadStates161E(uint8_t slot);
void abi_CountDownThenSpreadStates161E(void);
void FlyThenDive0EBD(uint8_t slot);
void abi_FlyThenDive0EBD(void);
void ChaseTillNear12DE(uint8_t slot);
void abi_ChaseTillNear12DE(void);
void OrbitTurn12DD(uint8_t slot);
void abi_OrbitTurn12DD(void);
void LaunchAtListEnd12DD(uint8_t slot);
void abi_LaunchAtListEnd12DD(void);
void DropMarkerAtPlayer13FC(uint8_t slot);
void abi_DropMarkerAtPlayer13FC(void);
void ListSpitThenStart18DB(uint8_t slot);
void abi_ListSpitThenStart18DB(void);
void ChannelByFrameBoss13FB(uint8_t slot);
void abi_ChannelByFrameBoss13FB(void);
void HitCheckByState161C(uint8_t slot);
void abi_HitCheckByState161C(void);
void HopFall0EC0(uint8_t slot, uint8_t y);
void abi_HopFall0EC0(void);
void ListSpitState4_117C(uint8_t slot, uint8_t y);
void abi_ListSpitState4_117C(void);
void WeaveThenDive117C(uint8_t slot);
void abi_WeaveThenDive117C(void);
void SwoopOrbWhenWounded10CB(uint8_t slot, uint8_t y);
void abi_SwoopOrbWhenWounded10CB(void);
void HomingHead161B(uint8_t slot);
void abi_HomingHead161B(void);
void HomingBit12DC(uint8_t slot);
void abi_HomingBit12DC(void);
void ArmOfSlot10_10CC(uint8_t slot);
void abi_ArmOfSlot10_10CC(void);
void OrbitingSkull117F(uint8_t slot);
void abi_OrbitingSkull117F(void);
void ConveyorLift161F(uint8_t slot);
void abi_ConveyorLift161F(void);
void CircleOnWater09EB(uint8_t slot);
void abi_CircleOnWater09EB(void);

#endif
