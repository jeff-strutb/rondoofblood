/* The routines of object/calls_b2.c. */
#ifndef RONDO_CALLS_B2_H
#define RONDO_CALLS_B2_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"

void ListThenStep0CAC_059(uint8_t slot);
void abi_ListThenStep0CAC_059(void);
void ListThenStep0CAC_178(uint8_t slot);
void abi_ListThenStep0CAC_178(void);
void ListThenStep0EBD_536(uint8_t slot);
void abi_ListThenStep0EBD_536(void);
void ListThenStep161B_388(uint8_t slot);
void abi_ListThenStep161B_388(void);
void ListThenStep161C_400(uint8_t slot);
void abi_ListThenStep161C_400(void);
void ListThenStep0EBE_7C2(uint8_t slot);
void abi_ListThenStep0EBE_7C2(void);
void ListThenStep0EBE_7DC(uint8_t slot);
void abi_ListThenStep0EBE_7DC(void);
void ListThenSubstate3_10CC(uint8_t slot);
void abi_ListThenSubstate3_10CC(void);
void ListThenMove117E_10F(uint8_t slot);
void abi_ListThenMove117E_10F(void);
void ListThenMove12DD_1FB(uint8_t slot);
void abi_ListThenMove12DD_1FB(void);
void SoundRestartSubstate0CAB_759(uint8_t slot, uint8_t y);
void abi_SoundRestartSubstate0CAB_759(void);
void SoundRestartSubstate10CC_455(uint8_t slot, uint8_t y);
void abi_SoundRestartSubstate10CC_455(void);
void SoundRestartSubstate12DB_5B5(uint8_t slot, uint8_t y);
void abi_SoundRestartSubstate12DB_5B5(void);
void CountThenSound73_12DB(uint8_t slot, uint8_t y);
void abi_CountThenSound73_12DB(void);
uint8_t FacePlayerInStates117D_496(uint8_t slot);
void abi_FacePlayerInStates117D_496(void);
uint8_t FacePlayerInStates117E_1AF(uint8_t slot);
void abi_FacePlayerInStates117E_1AF(void);
uint8_t FacePlayerInStates117F_296(uint8_t slot);
void abi_FacePlayerInStates117F_296(void);
void LoadAndStartC0_101D(uint8_t slot);
void abi_LoadAndStartC0_101D(void);
void StartKind3DAt17_13FB(uint8_t slot);
void abi_StartKind3DAt17_13FB(void);
uint8_t SpawnEveryFew072C_3C7(uint8_t slot, uint8_t y);
void abi_SpawnEveryFew072C_3C7(void);
uint8_t SpawnEveryFew09EB_3C4(uint8_t slot, uint8_t y);
void abi_SpawnEveryFew09EB_3C4(void);
uint8_t SpawnEveryFew13FB_63F(uint8_t slot, uint8_t y);
void abi_SpawnEveryFew13FB_63F(void);
uint8_t SpawnOnOddFrames12DB(uint8_t slot, uint8_t y);
void abi_SpawnOnOddFrames12DB(void);
uint8_t SpawnAtRandom16CC(uint8_t slot, uint8_t y);
void abi_SpawnAtRandom16CC(void);
uint8_t SpawnWithSound0CAC(uint8_t slot, uint8_t y);
void abi_SpawnWithSound0CAC(void);
void LoadFrame4DWait0B4D_115(uint8_t slot);
void abi_LoadFrame4DWait0B4D_115(void);
void LoadThenWaits12DB(uint8_t slot);
void abi_LoadThenWaits12DB(void);
void LoadFrameByStep0EBB(uint8_t slot);
void abi_LoadFrameByStep0EBB(void);
void LoadFrameByWorkD12DD(uint8_t slot);
void abi_LoadFrameByWorkD12DD(void);
void LoadFrameByArg12D0(uint8_t slot);
void abi_LoadFrameByArg12D0(void);
void LoadAttrByArg0EBE(uint8_t slot);
void abi_LoadAttrByArg0EBE(void);
void HitBoxWhenNear101B(uint8_t slot);
void abi_HitBoxWhenNear101B(void);
void StateOnWhenHitOrNear161D(uint8_t slot);
void abi_StateOnWhenHitOrNear161D(void);
void StateOnWhenClose101D(uint8_t slot);
void abi_StateOnWhenClose101D(void);
void StopOnLandingThen0EBE_312(uint8_t slot, uint8_t y);
void abi_StopOnLandingThen0EBE_312(void);
void StopOnLandingThen117E_24B(uint8_t slot, uint8_t y);
void abi_StopOnLandingThen117E_24B(void);
void MoveAndCount161D(uint8_t slot);
void abi_MoveAndCount161D(void);
void EachOfPatterns05CC_01E(uint8_t slot);
void abi_EachOfPatterns05CC_01E(void);
void EachOfPatterns072C_4E6(uint8_t slot);
void abi_EachOfPatterns072C_4E6(void);
void EachOfPatterns0B4D_164(uint8_t slot);
void abi_EachOfPatterns0B4D_164(void);

#endif
