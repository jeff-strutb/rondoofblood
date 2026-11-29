/* The routines of object/calls_b37.c. */
#ifndef RONDO_CALLS_B37_H
#define RONDO_CALLS_B37_H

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

void OnToD6BA0ECB(void);
void abi_OnToD6BA0ECB(void);
void DissolveThenClear12DC(uint8_t slot);
void abi_DissolveThenClear12DC(void);
void PushBySpeed0EBB(uint8_t slot);
void abi_PushBySpeed0EBB(void);
void ListThenRiseFaster16CC(uint8_t slot);
void abi_ListThenRiseFaster16CC(void);
void LoadThenClearBuffer18DD(uint8_t slot);
void abi_LoadThenClearBuffer18DD(void);
void SpawnThenClearUnless23_0E0C(uint8_t slot);
void abi_SpawnThenClearUnless23_0E0C(void);
void AnimateThenBecome9C_0EBF(uint8_t slot);
void abi_AnimateThenBecome9C_0EBF(void);
FrameStep ListByRowThenBox101C(uint8_t slot, uint8_t row);
void abi_ListByRowThenBox101C(void);
void StockUpWithSound12CF(uint8_t slot, uint8_t y);
void abi_StockUpWithSound12CF(void);
void LoadThenTakeBit7_101C(uint8_t slot);
void abi_LoadThenTakeBit7_101C(void);
void ScriptByScroll117B(uint8_t slot);
void abi_ScriptByScroll117B(void);
void ScriptByScroll161F(uint8_t slot);
void abi_ScriptByScroll161F(void);
void NearStateElseCount0E0B(uint8_t slot);
void abi_NearStateElseCount0E0B(void);
void FarStateElseCount0E0B(uint8_t slot);
void abi_FarStateElseCount0E0B(void);
void ListCheckThenRush117E(uint8_t slot);
void abi_ListCheckThenRush117E(void);
void ListSpawnOrFrame101C(uint8_t slot);
void abi_ListSpawnOrFrame101C(void);
void SubstateUnlessEvent101C(uint8_t slot);
void abi_SubstateUnlessEvent101C(void);
void BobFallThenState2_12DC(uint8_t slot);
void abi_BobFallThenState2_12DC(void);
void BobSpawnWhileList12DC(uint8_t slot);
void abi_BobSpawnWhileList12DC(void);
void push_hit_exit_shim(bool pushed);
bool PushOffWhenHit0EBC(uint8_t slot);
void abi_PushOffWhenHit0EBC(void);
bool PushOnWhenHit0EBC(uint8_t slot);
void abi_PushOnWhenHit0EBC(void);
void VramWriteByArg161E(uint8_t slot);
void abi_VramWriteByArg161E(void);
void VramReadByArg161E(uint8_t slot);
void abi_VramReadByArg161E(void);

#endif
