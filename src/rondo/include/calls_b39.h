/* The routines of object/calls_b39.c. */
#ifndef RONDO_CALLS_B39_H
#define RONDO_CALLS_B39_H

#include "throw_end.h"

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

void LoadSoundByArg18DC(uint8_t slot);
void abi_LoadSoundByArg18DC(void);
void HoldThenFlicker18DC(uint8_t slot);
void abi_HoldThenFlicker18DC(void);
void LoadAimByFacing10CC(uint8_t slot);
void abi_LoadAimByFacing10CC(void);
void FallWhenSlot16Ready10CC(uint8_t slot);
void abi_FallWhenSlot16Ready10CC(void);
void LoadBySlot161D(uint8_t slot);
void abi_LoadBySlot161D(void);
void HomeUntilCount161D(uint8_t slot);
void abi_HomeUntilCount161D(void);
void WalkThenCheckNear12DD(uint8_t slot);
void abi_WalkThenCheckNear12DD(void);
void RestThenState4_12DD(uint8_t slot);
void abi_RestThenState4_12DD(void);
void WalkThenCheckNear12DE(uint8_t slot);
void abi_WalkThenCheckNear12DE(void);
void RestThenState4_12DE(uint8_t slot);
void abi_RestThenState4_12DE(void);
void LoadTwoSpeeds09EC(uint8_t slot);
void abi_LoadTwoSpeeds09EC(void);
void ListFallThenClear09EC(uint8_t slot);
void abi_ListFallThenClear09EC(void);
void LoadHopScatter161C(uint8_t slot);
void abi_LoadHopScatter161C(void);
void ListFallMove161C(uint8_t slot);
void abi_ListFallMove161C(void);
void LoadLeapByDistance0EBE(uint8_t slot);
void abi_LoadLeapByDistance0EBE(void);
void ListFall24_0EBE(uint8_t slot);
void abi_ListFall24_0EBE(void);
void LoadLeapByDistance161C(uint8_t slot);
void abi_LoadLeapByDistance161C(void);
void ListFall24_161C(uint8_t slot);
void abi_ListFall24_161C(void);
void LoadAngleByArg18DC(uint8_t slot);
void abi_LoadAngleByArg18DC(void);
void ListMoveChannel18DC(uint8_t slot);
void abi_ListMoveChannel18DC(void);
void LoadAimFromAbove12DE(uint8_t slot, uint8_t y);
void abi_LoadAimFromAbove12DE(void);
void FallThenBurst12DE(uint8_t slot, uint8_t y);
void abi_FallThenBurst12DE(void);
void LoadRandomUp18DC(uint8_t slot);
void abi_LoadRandomUp18DC(void);
void ListMoveSlowing18DC(uint8_t slot);
void abi_ListMoveSlowing18DC(void);
void LoadByArgSpeeds101B(uint8_t slot);
void abi_LoadByArgSpeeds101B(void);
void BeatFallMove101B(uint8_t slot);
void abi_BeatFallMove101B(void);
void AimAwayThenDelay0EBF(uint8_t slot);
void abi_AimAwayThenDelay0EBF(void);
void FlyUntilCount0EBF(uint8_t slot);
void abi_FlyUntilCount0EBF(void);
void LaunchAtPlayerSide117D(uint8_t slot, uint8_t y);
void abi_LaunchAtPlayerSide117D(void);
void LandThenState3_117D(uint8_t slot, uint8_t y);
void abi_LandThenState3_117D(void);
void LoadRandomPiece161B(uint8_t slot);
void abi_LoadRandomPiece161B(void);
void FallUnlimitedThenClear161B(uint8_t slot);
void abi_FallUnlimitedThenClear161B(void);
void LoadPieceByWork12DB(uint8_t slot);
void abi_LoadPieceByWork12DB(void);
void FallUnlimitedThenClear12DB(uint8_t slot);
void abi_FallUnlimitedThenClear12DB(void);
ThrowEnd ThrowOnCounts05CB(uint8_t slot);
void abi_ThrowOnCounts05CB(void);
ThrowEnd ThrowOnCounts09EB(uint8_t slot);
void abi_ThrowOnCounts09EB(void);

#endif
