/* The routines of object/calls_b5.c. */
#ifndef RONDO_CALLS_B5_H
#define RONDO_CALLS_B5_H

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

bool LandBelow90OrFall10CC(uint8_t slot, uint8_t y);
void abi_LandBelow90OrFall10CC(void);
void ListByWorkEThenState1_117B(uint8_t slot);
void abi_ListByWorkEThenState1_117B(void);
void BreakIntoFive161B(uint8_t slot);
void abi_BreakIntoFive161B(void);
void LoadAndPop0E0C(uint8_t slot);
void abi_LoadAndPop0E0C(void);
bool SpawnAtStep18_13FB(uint8_t slot, uint8_t *y);
void abi_SpawnAtStep18_13FB(void);
void KnockAwayWhenHit13FC(uint8_t slot);
void abi_KnockAwayWhenHit13FC(void);
void LoadAndToss13FD(uint8_t slot);
void abi_LoadAndToss13FD(void);
void MoveThenStartFour18DB(uint8_t slot);
void abi_MoveThenStartFour18DB(void);
void SoundAtCount09EB(uint8_t slot, uint8_t y);
void abi_SoundAtCount09EB(void);
void SoundA0AndSink09EB(uint8_t slot, uint8_t y);
void abi_SoundA0AndSink09EB(void);
void ListThenState5When0B4C(uint8_t slot, uint8_t y);
void abi_ListThenState5When0B4C(void);
void ListThenHover0E0C(uint8_t slot);
void abi_ListThenHover0E0C(void);
void ListCountThenNext0EBD(uint8_t slot);
void abi_ListCountThenNext0EBD(void);
void LoadAndWait101B(uint8_t slot);
void abi_LoadAndWait101B(void);
void LoadAtRandomTop101E(uint8_t slot);
void abi_LoadAtRandomTop101E(void);
void StartCopyOfWorks1020_047(uint8_t slot);
void abi_StartCopyOfWorks1020_047(void);
void StartCopyOfWorks10CD_3D9(uint8_t slot);
void abi_StartCopyOfWorks10CD_3D9(void);
void SpeedByWorkEAndMove117E(uint8_t slot);
void abi_SpeedByWorkEAndMove117E(void);
void SoundScriptEvery180_12DA(uint8_t slot, uint8_t y);
void abi_SoundScriptEvery180_12DA(void);
void LoadAboveAndScript13FB(uint8_t slot);
void abi_LoadAboveAndScript13FB(void);
void FallThenClearOffScreen09EC(uint8_t slot);
void abi_FallThenClearOffScreen09EC(void);
void ListByWorkDThenSlot16_0CAD(uint8_t slot);
void abi_ListByWorkDThenSlot16_0CAD(void);
void ListChannelThenSlot80_0E0B(uint8_t slot, uint8_t y);
void abi_ListChannelThenSlot80_0E0B(void);
void LoadSetBoxAndList0EBD(uint8_t slot);
void abi_LoadSetBoxAndList0EBD(void);
void BurstThenClearPair101D(uint8_t slot);
void abi_BurstThenClearPair101D(void);
void StartInNextThree101F(uint8_t slot);
void abi_StartInNextThree101F(void);
void ListThenBox12DB(uint8_t slot);
void abi_ListThenBox12DB(void);
void SwingAndCountWord13FD(uint8_t slot);
void abi_SwingAndCountWord13FD(void);
void FrameByRiseThenLand0EBE(uint8_t slot);
void abi_FrameByRiseThenLand0EBE(void);
void ListThenProbe117F(uint8_t slot);
void abi_ListThenProbe117F(void);
void NextOfCycle117F_4DA(uint8_t slot);
void abi_NextOfCycle117F_4DA(void);
void NextOfCycle12DD_552(uint8_t slot);
void abi_NextOfCycle12DD_552(void);
void DissolveThenWait12DE(uint8_t slot);
void abi_DissolveThenWait12DE(void);
void DissolveThenBecome29_16CB(uint8_t slot);
void abi_DissolveThenBecome29_16CB(void);
void StartKind2DAt48_18DC(uint8_t slot);
void abi_StartKind2DAt48_18DC(void);
void ListThenBurstOnRow0EC0(uint8_t slot, uint8_t y);
void abi_ListThenBurstOnRow0EC0(void);

#endif
