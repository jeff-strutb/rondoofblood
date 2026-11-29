/* The routines of object/stage04_objects_b.c. */
#ifndef RONDO_STAGE04_OBJECTS_B_H
#define RONDO_STAGE04_OBJECTS_B_H

#include <stdbool.h>
#include <stdint.h>

/* SparkByCount07DB: the X, Y and C it leaves (BurningDebris07DB's StopOnLanding goes on with them). */
typedef struct { uint8_t x, y; bool carry; } SparkExit;

void BySubstate07DAB4A4(uint8_t slot);
void abi_BySubstate07DAB4A4(void);
void SpringAway07DB(uint8_t slot, bool carry);
void abi_SpringAway07DB(void);
void HalveVelocity07DB(uint8_t slot);
void abi_HalveVelocity07DB(void);
void ChaseAndRise07DB(uint8_t slot);
void abi_ChaseAndRise07DB(void);
void HoverNearTop07DB(uint8_t slot);
void abi_HoverNearTop07DB(void);
void CountThenByState07DB6FC(uint8_t slot);
void abi_CountThenByState07DB6FC(void);
void FlagThenByState07DB78E(uint8_t slot);
void abi_FlagThenByState07DB78E(void);
void LandUnlessSlot54_07DB(uint8_t slot, uint8_t y, bool carry);
void abi_LandUnlessSlot54_07DB(void);
void WalkNearOrAttack07DB(uint8_t slot);
void abi_WalkNearOrAttack07DB(void);
void CheckGroundAhead07DB(uint8_t slot, uint8_t y, bool carry);
void abi_CheckGroundAhead07DB(void);
void WalkFarOrRetreat07DB(uint8_t slot);
void abi_WalkFarOrRetreat07DB(void);
void BySubstate07DAB90B(uint8_t slot);
void abi_BySubstate07DAB90B(void);
void StartHopAtListEnd07DB(uint8_t slot);
void abi_StartHopAtListEnd07DB(void);
void NextSubstateOnLanding07DB(uint8_t slot, uint8_t y, bool carry);
void abi_NextSubstateOnLanding07DB(void);
void State3AtListEnd07DB(uint8_t slot);
void abi_State3AtListEnd07DB(void);
uint8_t ThrowFromHandAndMove07DB(uint8_t slot);
void abi_ThrowFromHandAndMove07DB(void);
void FacePlayerInSomeStates07DB(uint8_t slot);
void abi_FacePlayerInSomeStates07DB(void);
void DropThrownAndRecoil07DB(uint8_t slot);
void abi_DropThrownAndRecoil07DB(void);
void SetHitBoxByFrame12_07DB(uint8_t slot);
void abi_SetHitBoxByFrame12_07DB(void);
void ByState07DABB44(uint8_t slot);
void abi_ByState07DABB44(void);
void LoadThrowerWithObject07DB(uint8_t slot);
void abi_LoadThrowerWithObject07DB(void);
void NextStateOnLanding07DC38A(uint8_t slot, uint8_t y, bool carry);
void abi_NextStateOnLanding07DC38A(void);
void WalkUntilNear07DB(uint8_t slot);
void abi_WalkUntilNear07DB(void);
void StepAndWalk07DB(uint8_t slot);
void abi_StepAndWalk07DB(void);
bool AttackWhenWaitOver07DB(uint8_t slot);
void abi_AttackWhenWaitOver07DB(void);
void WalkAwayUntilFar07DB(uint8_t slot);
void abi_WalkAwayUntilFar07DB(void);
void BySubstate07DABC4B(uint8_t slot);
void abi_BySubstate07DABC4B(void);
void ChooseNextMove07DB(uint8_t slot);
void abi_ChooseNextMove07DB(void);
void ThrowAlongList07DB4D5(uint8_t slot);
void abi_ThrowAlongList07DB4D5(void);
void RestartInState3_07DB(uint8_t slot);
void abi_RestartInState3_07DB(void);
void ThrowAtFrameFive07DB(uint8_t slot, uint8_t y);
void abi_ThrowAtFrameFive07DB(void);
void ThrowAlongList07DB528(uint8_t slot);
void abi_ThrowAlongList07DB528(void);
void ThrowAlongList07DB546(uint8_t slot);
void abi_ThrowAlongList07DB546(void);
void DashAlongList07DB(uint8_t slot);
void abi_DashAlongList07DB(void);
uint8_t BurningDebris07DB(uint8_t slot);
void abi_BurningDebris07DB(void);
SparkExit SparkByCount07DB(uint8_t slot);
void abi_SparkByCount07DB(void);

#endif
