/* The routines of object/calls_b46.c. */
#ifndef RONDO_CALLS_B46_H
#define RONDO_CALLS_B46_H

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

void AboveAll0EBB(void);
void abi_AboveAll0EBB(void);
uint8_t HalveAbove0EBB(uint8_t y);
void abi_HalveAbove0EBB(void);
void PlankHeight0EBB(uint8_t offset);
void abi_PlankHeight0EBB(void);
bool BellEndBelow0EBB(uint8_t slot);
void abi_BellEndBelow0EBB(void);
bool BellEndAfter0EBB(uint8_t slot);
void abi_BellEndAfter0EBB(void);
void CarryPlayerY0EBB(uint8_t slot);
void abi_CarryPlayerY0EBB(void);
void BounceUp0EBB(uint8_t slot);
void abi_BounceUp0EBB(void);
void UnpushThenMoveX0EBB(uint8_t slot);
void abi_UnpushThenMoveX0EBB(void);
void StopPush0EBB(uint8_t slot);
void abi_StopPush0EBB(void);
void RollTowardEnd0EBB(uint8_t slot);
void abi_RollTowardEnd0EBB(void);
void PushBackAtEnd0EBB(uint8_t slot);
void abi_PushBackAtEnd0EBB(void);
void SlopeStep0EBB(uint8_t slot);
void abi_SlopeStep0EBB(void);
void FollowSlope0EBB(uint8_t slot);
void abi_FollowSlope0EBB(void);
void NextPlankOnScreen0EBB(uint8_t slot);
void abi_NextPlankOnScreen0EBB(void);
void NextPlankByScroll0EBB(uint8_t slot);
void abi_NextPlankByScroll0EBB(void);
void PathSetUp0EBB(uint8_t slot);
void abi_PathSetUp0EBB(void);
void StruckDoor0EBB(uint8_t slot);
void abi_StruckDoor0EBB(void);
void RouteAfterDoor0EBB(uint8_t slot);
void abi_RouteAfterDoor0EBB(void);
void LoadWithStage4Setup0EBB(uint8_t slot);
void abi_LoadWithStage4Setup0EBB(void);
void RunBell0EBB(uint8_t slot, uint8_t y);
void abi_RunBell0EBB(void);
void RideBell0EBB(uint8_t slot, uint8_t y);
void abi_RideBell0EBB(void);
uint8_t NudgeByWave0EBC(uint8_t slot, uint8_t y);
void abi_NudgeByWave0EBC(void);
void PlaceByOffsets0EBC(uint8_t slot, bool carry);
void abi_PlaceByOffsets0EBC(void);
void StartBellAbove0EBC(uint8_t slot);
void abi_StartBellAbove0EBC(void);
void HangByRope0EBC(uint8_t slot);
void abi_HangByRope0EBC(void);
void BellRiseTo0EBC(uint8_t slot);
void abi_BellRiseTo0EBC(void);
void SwingingBell0EBC(uint8_t slot);
void abi_SwingingBell0EBC(void);
uint8_t DropOrNudge0EBC(uint8_t slot, uint8_t y);
void abi_DropOrNudge0EBC(void);
void BellDownTo0EBC(uint8_t slot);
void abi_BellDownTo0EBC(void);
void RideRaft0EBC(uint8_t slot, uint8_t y);
void abi_RideRaft0EBC(void);
void SwingRaft0EBC(uint8_t slot, uint8_t y);
void abi_SwingRaft0EBC(void);
void StartChainAfter0EBC(uint8_t slot);
void abi_StartChainAfter0EBC(void);
void ChainWait0EBC(uint8_t slot);
void abi_ChainWait0EBC(void);
void ChainFall0EBC(uint8_t slot);
void abi_ChainFall0EBC(void);
void ChainSwing0EBC(uint8_t slot);
void abi_ChainSwing0EBC(void);
void ChainEnd0EBC(uint8_t slot);
void abi_ChainEnd0EBC(void);

#endif
