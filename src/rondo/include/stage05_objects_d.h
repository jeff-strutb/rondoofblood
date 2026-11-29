/* The routines of object/stage05_objects_d.c. */
#ifndef RONDO_STAGE05_OBJECTS_D_H
#define RONDO_STAGE05_OBJECTS_D_H

#include <stdint.h>

void SetUpRidersAround093F(uint8_t slot);
void abi_SetUpRidersAround093F(void);
void NextOnFirstScreen093F(uint8_t slot);
void abi_NextOnFirstScreen093F(void);
void WalkLeftUntilMap720_093F(uint8_t slot);
void abi_WalkLeftUntilMap720_093F(void);
void StepAndPickSpeed093F(uint8_t slot);
void abi_StepAndPickSpeed093F(void);
void MoveTurningAtWalls093F(uint8_t slot, uint8_t column);
void abi_MoveTurningAtWalls093F(void);
void CountPauseThenState4_093F(uint8_t slot);
void abi_CountPauseThenState4_093F(void);
void WalkRightUntilMap8A0_093F(uint8_t slot);
void abi_WalkRightUntilMap8A0_093F(void);
void BySubstate093FD184(uint8_t slot);
void abi_BySubstate093FD184(void);
void PickNextAttack093F(uint8_t slot);
void abi_PickNextAttack093F(void);
void SlashForward093F(uint8_t slot);
void abi_SlashForward093F(void);
void BackStepWaiting093F(uint8_t slot);
void abi_BackStepWaiting093F(void);
void ThrustForward093F(uint8_t slot);
void abi_ThrustForward093F(void);
void ThrowRepeatedly093F(uint8_t slot);
void abi_ThrowRepeatedly093F(void);
void EndAttack093F(uint8_t slot);
void abi_EndAttack093F(void);
void BySubstate093FD344(uint8_t slot);
void abi_BySubstate093FD344(void);
void RoarThenWait093F(uint8_t slot);
void abi_RoarThenWait093F(void);
void RainDown093F(uint8_t slot);
void abi_RainDown093F(void);
void RainAtCounts093F(uint8_t slot);
void abi_RainAtCounts093F(void);
void DissolveThenBurst093F(uint8_t slot);
void abi_DissolveThenBurst093F(void);
void DissolveStrips093F(uint8_t slot, uint8_t step);
void abi_DissolveStrips093F(void);
void MakeDissolveMask093F(uint8_t step);
void abi_MakeDissolveMask093F(void);
void DissolveStripX093F(uint8_t strip);
void abi_DissolveStripX093F(void);
void DissolveWords093F(void);
void abi_DissolveWords093F(void);
void ThrownDagger093F(uint8_t slot);
void abi_ThrownDagger093F(void);
void ByState093FD526(uint8_t slot);
void abi_ByState093FD526(void);
void HopFromFacing093F(uint8_t slot);
void abi_HopFromFacing093F(void);
void FallStep093F(uint8_t slot);
void abi_FallStep093F(void);
void ShieldOnHolder093F(uint8_t slot);
void abi_ShieldOnHolder093F(void);
void ByState093FD745(uint8_t slot);
void abi_ByState093FD745(void);
void LoadThenWaitByArgument093F(uint8_t slot);
void abi_LoadThenWaitByArgument093F(void);
void WaitByArgument093F(uint8_t slot);
void abi_WaitByArgument093F(void);
void WalkLeftOnLanding093F(uint8_t slot);
void abi_WalkLeftOnLanding093F(void);
void WalkAndPause093F(uint8_t slot);
void abi_WalkAndPause093F(void);
void TurnBack093F(uint8_t slot);
void abi_TurnBack093F(void);
void FlyDagger093F(uint8_t slot);
void abi_FlyDagger093F(void);

#endif
