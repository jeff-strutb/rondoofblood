/* The routines of object/calls_b45.c. */
#ifndef RONDO_CALLS_B45_H
#define RONDO_CALLS_B45_H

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

void OnToD409_0ECB(void);
void abi_OnToD409_0ECB(void);
void OnToD987_0ECB(void);
void abi_OnToD987_0ECB(void);
void RippleUnderPlayer0ECB(uint8_t slot);
void abi_RippleUnderPlayer0ECB(void);
void RippleUnderPlayerB0ECB(uint8_t slot);
void abi_RippleUnderPlayerB0ECB(void);
void StepColumns0ECB(void);
void abi_StepColumns0ECB(void);
void StepColumnsB0ECB(void);
void abi_StepColumnsB0ECB(void);
void ColumnStep0ECB(uint8_t column);
void abi_ColumnStep0ECB(void);
void ColumnStepB0ECB(uint8_t column);
void abi_ColumnStepB0ECB(void);
void ColumnUp0ECB(uint8_t column);
void abi_ColumnUp0ECB(void);
void ColumnDown0ECB(uint8_t column);
void abi_ColumnDown0ECB(void);
void ColumnUpB0ECB(uint8_t column);
void abi_ColumnUpB0ECB(void);
void ColumnDownB0ECB(uint8_t column);
void abi_ColumnDownB0ECB(void);
void ColumnPoint0ECB(uint8_t column);
void abi_ColumnPoint0ECB(void);
void ColumnPointB0ECB(uint8_t column);
void abi_ColumnPointB0ECB(void);
void StopAtWall0EC0(uint8_t slot, uint8_t y, bool carry);
void abi_StopAtWall0EC0(void);
void WalkUntilCount0EC0(uint8_t slot);
void abi_WalkUntilCount0EC0(void);
void ChooseAfterWalk0EC0(uint8_t slot);
void abi_ChooseAfterWalk0EC0(void);
void SpeedByFacing0EC0(uint8_t slot);
void abi_SpeedByFacing0EC0(void);
void ListSpawnThenState4_0EC0(uint8_t slot, uint8_t y);
void abi_ListSpawnThenState4_0EC0(void);
void BounceThenSlide0EC0(uint8_t slot, uint8_t y);
void abi_BounceThenSlide0EC0(void);
void SlideToStop0EC0(uint8_t slot);
void abi_SlideToStop0EC0(void);
void SevenFromFrame2_0F6B(uint8_t slot);
void abi_SevenFromFrame2_0F6B(void);
void SideOfLevelEnds10CC(uint8_t slot);
void abi_SideOfLevelEnds10CC(void);
void TurnHop10CC(uint8_t slot);
void abi_TurnHop10CC(void);
void LandUnlessPast10CC(uint8_t slot, uint8_t y);
void abi_LandUnlessPast10CC(void);
void ResetKernelWords13ED(void);
void abi_ResetKernelWords13ED(void);
void LimitThenSink13FB(uint8_t slot);
void abi_LimitThenSink13FB(void);
void BySubstate13FB(uint8_t slot);
void abi_BySubstate13FB(void);
void HideThenWait13FC(uint8_t slot);
void abi_HideThenWait13FC(void);
void TimedCry13FD(uint8_t slot);
void abi_TimedCry13FD(void);
void ThenLaunch16CB(uint8_t slot, uint8_t y);
void abi_ThenLaunch16CB(void);
void RestartWithSlot18Step7_18DB(uint8_t slot);
void abi_RestartWithSlot18Step7_18DB(void);
void CountRoundsThenState6_18DC(uint8_t slot);
void abi_CountRoundsThenState6_18DC(void);
void CountThenState6_18DC(uint8_t slot);
void abi_CountThenState6_18DC(void);
void CountThenHold18DC(uint8_t slot);
void abi_CountThenHold18DC(void);

#endif
