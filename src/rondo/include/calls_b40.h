/* The routines of object/calls_b40.c. */
#ifndef RONDO_CALLS_B40_H
#define RONDO_CALLS_B40_H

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

void LoadByArgTables16CC(uint8_t slot, uint8_t y);
void abi_LoadByArgTables16CC(void);
void SpawnFallThenWait16CC(uint8_t slot, uint8_t state, uint8_t y);
void abi_SpawnFallThenWait16CC(void);
void LoadArcBySlot10CD(uint8_t slot);
void abi_LoadArcBySlot10CD(void);
void HomeArc10CD(uint8_t slot);
void abi_HomeArc10CD(void);
void WalkByList117D(uint8_t slot);
void abi_WalkByList117D(void);
void DropOnFrame117D(uint8_t slot);
void abi_DropOnFrame117D(void);
void LoadRandomFall0E0C(uint8_t slot, uint8_t y);
void abi_LoadRandomFall0E0C(void);
void FallUntilFloor0E0C(uint8_t slot, uint8_t y);
void abi_FallUntilFloor0E0C(void);
void LoadShard161C(uint8_t slot);
void abi_LoadShard161C(void);
void FallShedding161C(uint8_t slot);
void abi_FallShedding161C(void);
void LoadCarrier117B(uint8_t slot);
void abi_LoadCarrier117B(void);
void RunCarrier117B(uint8_t slot);
void abi_RunCarrier117B(void);
void ThrowAndRise117D(uint8_t slot);
void abi_ThrowAndRise117D(void);
void RideWaterThrowing09EB(uint8_t slot);
void abi_RideWaterThrowing09EB(void);
void AimUpUntilTop0CAC(uint8_t slot);
void abi_AimUpUntilTop0CAC(void);
void LoadSplash12DB(uint8_t slot);
void abi_LoadSplash12DB(void);
void ListSink12DB(uint8_t slot);
void abi_ListSink12DB(void);
void RiseThenAim12DB(uint8_t slot);
void abi_RiseThenAim12DB(void);
void SpillThenEnd101F(uint8_t slot, uint8_t y);
void abi_SpillThenEnd101F(void);
void ThrowWhileCounting12DB(uint8_t slot);
void abi_ThrowWhileCounting12DB(void);
void HomeForAWhile101D(uint8_t slot);
void abi_HomeForAWhile101D(void);
void FallShedByArg101D(uint8_t slot);
void abi_FallShedByArg101D(void);
void LoadScatter13FC(uint8_t slot);
void abi_LoadScatter13FC(void);
void ListMoveY13FC(uint8_t slot);
void abi_ListMoveY13FC(void);
void LoadWaver18DC(uint8_t slot);
void abi_LoadWaver18DC(void);
void Waver18DC(uint8_t slot);
void abi_Waver18DC(void);
void HomeBobbing117F(uint8_t slot);
void abi_HomeBobbing117F(void);
void ScatterFromSlot16_12DD(uint8_t slot);
void abi_ScatterFromSlot16_12DD(void);
void SlowingFlight12DD(uint8_t slot);
void abi_SlowingFlight12DD(void);
void ScatterFromWork088D(uint8_t slot);
void abi_ScatterFromWork088D(void);

#endif
