/* The routines of object/stage02_objects_c.c. */
#ifndef RONDO_STAGE02_OBJECTS_C_H
#define RONDO_STAGE02_OBJECTS_C_H

#include <stdbool.h>
#include <stdint.h>
#include "routines.h"

/* StepListByNumber051B: how the frame list stepped, and the Y it leaves (the hit box row). */
typedef struct { FrameStep step; uint8_t y; } ListStep;
/* SpeedByPlayerSide051B: the Y and C it leaves (the speed table's offset, the bit shifted out of it). */
typedef struct { uint8_t y; bool carry; } SpeedSide;

void BurstIntoTwoPieces051B(uint8_t slot);
void abi_BurstIntoTwoPieces051B(void);
void LoadThenByStartArgSign051B(uint8_t slot);
void abi_LoadThenByStartArgSign051B(void);
void SlowAndLandWhileList14_051B(uint8_t slot);
void abi_SlowAndLandWhileList14_051B(void);
void FaceOffThePlayer051B(uint8_t slot);
void abi_FaceOffThePlayer051B(void);
void LandSlowList8_051B(uint8_t slot, uint8_t y, bool carry);
void abi_LandSlowList8_051B(void);
void SlowByFacing051B(uint8_t slot);
void abi_SlowByFacing051B(void);
void List10ThenLand051B(uint8_t slot);
void abi_List10ThenLand051B(void);
void List0AThenLand051B(uint8_t slot);
void abi_List0AThenLand051B(void);
void NextSubstateOnLanding051B(uint8_t slot, uint8_t y, bool carry);
void abi_NextSubstateOnLanding051B(void);
void List0EThenState2_051B(uint8_t slot);
void abi_List0EThenState2_051B(void);
void StartState8_051B(uint8_t slot);
void abi_StartState8_051B(void);
void DecideByDistance051B(uint8_t slot);
void abi_DecideByDistance051B(void);
void StartState7_051B(uint8_t slot);
void abi_StartState7_051B(void);
void WaitWhileCharged051B(uint8_t slot);
void abi_WaitWhileCharged051B(void);
void StartState6_051B(uint8_t slot);
void abi_StartState6_051B(void);
void ReloadWaitThenNext051B(uint8_t slot);
void abi_ReloadWaitThenNext051B(void);
void CountThenState2_051B(uint8_t slot);
void abi_CountThenState2_051B(void);
void List6ThenState2_051B(uint8_t slot);
void abi_List6ThenState2_051B(void);
void BySubstate051BBFCA(uint8_t slot);
void abi_BySubstate051BBFCA(void);
void List0TwiceThenTurn051B(uint8_t slot);
void abi_List0TwiceThenTurn051B(void);
void List2ThenTurnBack051B(uint8_t slot);
void abi_List2ThenTurnBack051B(void);
void MoveLandThenLookOrJump051B(uint8_t slot, uint8_t y, bool carry);
void abi_MoveLandThenLookOrJump051B(void);
void ChooseAttackByPlayer051B(uint8_t slot);
void abi_ChooseAttackByPlayer051B(void);
bool PlayerHeadingToObject051B(uint8_t slot, uint8_t *differs);
void abi_PlayerHeadingToObject051B(void);
SpeedSide SpeedByPlayerSide051B(uint8_t slot);
void abi_SpeedByPlayerSide051B(void);
void BySubstate051BC0D5(uint8_t slot);
void abi_BySubstate051BC0D5(void);
void BreakAndLeapWhenCameraReaches051B(uint8_t slot);
void abi_BreakAndLeapWhenCameraReaches051B(void);
void ListCStateTwoOnLanding051B(uint8_t slot);
void abi_ListCStateTwoOnLanding051B(void);
void StartState2_051B(uint8_t slot);
void abi_StartState2_051B(void);
uint8_t SetHitBoxByFrameTable051B(uint8_t slot);
void abi_SetHitBoxByFrameTable051B(void);
ListStep StepListByNumber051B(uint8_t slot, uint8_t number);
void abi_StepListByNumber051B(void);

#endif
