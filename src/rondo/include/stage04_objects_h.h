/* The routines of object/stage04_objects_h.c. */
#ifndef RONDO_STAGE04_OBJECTS_H_H
#define RONDO_STAGE04_OBJECTS_H_H

#include <stdbool.h>
#include <stdint.h>

void BatSwoop07DF(uint8_t slot);
void abi_BatSwoop07DF(void);
void FallBurstAtLine07DF(uint8_t slot, uint8_t y);
void abi_FallBurstAtLine07DF(void);
void CandleBox07DF(uint8_t slot);
void abi_CandleBox07DF(void);
void BreakWhenHitOrPassed07DF(uint8_t slot);
void abi_BreakWhenHitOrPassed07DF(void);
void StandWithBox07DF(uint8_t slot);
void abi_StandWithBox07DF(void);
void ByState07DFD402(uint8_t slot);
void abi_ByState07DFD402(void);
void LoadBreakable07DF(uint8_t slot);
void abi_LoadBreakable07DF(void);
void CountWhileHit07DF(uint8_t slot);
void abi_CountWhileHit07DF(void);
void ByArgument07DFD465(uint8_t slot);
void abi_ByArgument07DFD465(void);
void BySubstate07DFD477(uint8_t slot);
void abi_BySubstate07DFD477(void);
void StartBreakingByArgument07DF(uint8_t slot);
void abi_StartBreakingByArgument07DF(void);
void RiseThenBecomeByArgument07DF(uint8_t slot);
void abi_RiseThenBecomeByArgument07DF(void);
bool TakeHitByArgument07DF(uint8_t slot);
void abi_TakeHitByArgument07DF(void);
bool PlayerInState2_07DF(uint8_t slot);
void abi_PlayerInState2_07DF(void);
void ByState07DFD52D(uint8_t slot);
void abi_ByState07DFD52D(void);
void LeaveWhenClearedAtEnd07DF(uint8_t slot);
void abi_LeaveWhenClearedAtEnd07DF(void);
void FallingSpikeTrap07E0(uint8_t slot, uint8_t y);
void abi_FallingSpikeTrap07E0(void);
void FlickeringTorch07E0(uint8_t slot);
void abi_FlickeringTorch07E0(void);
void RaisedWhenFlag07E0(uint8_t slot);
void abi_RaisedWhenFlag07E0(void);
void PictureByArgument07E0(uint8_t slot);
void abi_PictureByArgument07E0(void);
void ByState07E0D929(uint8_t slot);
void abi_ByState07E0D929(void);
void ExitDoorWhenHit07E0(uint8_t slot, uint8_t y);
void abi_ExitDoorWhenHit07E0(void);
void NextWhenPart2_07E0(uint8_t slot);
void abi_NextWhenPart2_07E0(void);
void FlagAfterFourWaits07E0(uint8_t slot);
void abi_FlagAfterFourWaits07E0(void);
void SetExitWhenFlagCleared07E0(uint8_t slot);
void abi_SetExitWhenFlagCleared07E0(void);

#endif
