/* The routines of object/calls_b43.c. */
#ifndef RONDO_CALLS_B43_H
#define RONDO_CALLS_B43_H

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

void LoadFrameByArgSet6_0EBB(uint8_t slot);
void abi_LoadFrameByArgSet6_0EBB(void);
void BobByScrollBit0EBC(uint8_t slot);
void abi_BobByScrollBit0EBC(void);
void CallD400InBank12_0EBA(void);
void abi_CallD400InBank12_0EBA(void);
void CallD403InBank12_0EBA(void);
void abi_CallD403InBank12_0EBA(void);
void CallD406InBank12_0EBA(void);
void abi_CallD406InBank12_0EBA(void);
void StateThenFrameByWork0EBD(uint8_t slot);
void abi_StateThenFrameByWork0EBD(void);
void FrameByWorkOrRun0EBD(uint8_t slot, bool fresh);
void abi_FrameByWorkOrRun0EBD(void);
void CountThenKind9B_0EBD(uint8_t slot);
void abi_CountThenKind9B_0EBD(void);
void CountThenHold16CC(uint8_t slot);
void abi_CountThenHold16CC(void);
void FaceThenChoose0EBE(uint8_t slot);
void abi_FaceThenChoose0EBE(void);
void RandomRowThenFall088B(uint8_t slot);
void abi_RandomRowThenFall088B(void);
void LandWithRow4_088B(uint8_t slot);
void abi_LandWithRow4_088B(void);
void LeaveWhenOff088B(uint8_t slot, uint8_t y);
void abi_LeaveWhenOff088B(void);
void LoadHeadingByArg0E0C(uint8_t slot);
void abi_LoadHeadingByArg0E0C(void);
void ListAndMove0E0C_5A8(uint8_t slot);
void abi_ListAndMove0E0C_5A8(void);
void ChaseNear0EBE(uint8_t slot);
void abi_ChaseNear0EBE(void);
void RetreatFar0EBE(uint8_t slot);
void abi_RetreatFar0EBE(void);
void TurnAtEdges0EBE(uint8_t slot, uint8_t y, bool carry);
void abi_TurnAtEdges0EBE(void);
void MoveUntilBothReady13FD(uint8_t slot);
void abi_MoveUntilBothReady13FD(void);
void HomeSpawningThenRest16CB(uint8_t slot);
void abi_HomeSpawningThenRest16CB(void);
void FourPiecesThenCount0EBF(uint8_t slot);
void abi_FourPiecesThenCount0EBF(void);
void PieceWhenDue0EBF(uint8_t slot);
void abi_PieceWhenDue0EBF(void);
void PieceAtLevelEnd0EBF(uint8_t slot);
void abi_PieceAtLevelEnd0EBF(void);
void HomeWithCues16CB(uint8_t slot);
void abi_HomeWithCues16CB(void);
void EndHoming16CB(uint8_t slot, uint8_t y);
void abi_EndHoming16CB(void);
void LoadAimByFacing18DC(uint8_t slot);
void abi_LoadAimByFacing18DC(void);
void FlyAccelDropping18DC(uint8_t slot);
void abi_FlyAccelDropping18DC(void);
void OrbitThenAct13FC(uint8_t slot);
void abi_OrbitThenAct13FC(void);
void OrbitThenAct13FD(uint8_t slot);
void abi_OrbitThenAct13FD(void);
void OrbitCountThenRaster13FC(uint8_t slot);
void abi_OrbitCountThenRaster13FC(void);
void SwoopWhileTimed13FC(uint8_t slot);
void abi_SwoopWhileTimed13FC(void);
void SwoopWhileTimed13FD(uint8_t slot);
void abi_SwoopWhileTimed13FD(void);
void LoadAimScattered10CD(uint8_t slot);
void abi_LoadAimScattered10CD(void);
void ListMoveUntil10CD(uint8_t slot);
void abi_ListMoveUntil10CD(void);
void SpawnByScreenSide0EBC(uint8_t slot);
void abi_SpawnByScreenSide0EBC(void);
uint8_t ListThenScatter0F6B(uint8_t slot);
void abi_ListThenScatter0F6B(void);
void RearmWhileLow10CD(uint8_t slot);
void abi_RearmWhileLow10CD(void);
void DripAbove16CC(uint8_t slot, uint8_t y);
void abi_DripAbove16CC(void);
void LoadOrbiter18DD(uint8_t slot);
void abi_LoadOrbiter18DD(void);
void OrbitSlot16_18DD(uint8_t slot);
void abi_OrbitSlot16_18DD(void);
void LoadThenByWorkOverOrigin088B(uint8_t slot);
void abi_LoadThenByWorkOverOrigin088B(void);

#endif
