/* The routines of object/stage04_objects_a.c. */
#ifndef RONDO_STAGE04_OBJECTS_A_H
#define RONDO_STAGE04_OBJECTS_A_H

#include <stdbool.h>
#include <stdint.h>

bool BounceOffWallsHigh07DA(uint8_t slot, uint8_t y);
void abi_BounceOffWallsHigh07DA(void);
void ByState07DAABDD(uint8_t slot);
void abi_ByState07DAABDD(void);
void LoadAndLockPlayer07DA(uint8_t slot);
void abi_LoadAndLockPlayer07DA(void);
void StopSoundWhenTimeRuns07DA(uint8_t slot, uint8_t y);
void abi_StopSoundWhenTimeRuns07DA(void);
uint8_t FlickerThenShatter07DA(uint8_t slot);
void abi_FlickerThenShatter07DA(void);
void FlickerThenDrop07DA(uint8_t slot);
void abi_FlickerThenDrop07DA(void);
uint8_t ThrowShards07DA(uint8_t slot);
void abi_ThrowShards07DA(void);
void FallAfterWaitList07DA(uint8_t slot);
void abi_FallAfterWaitList07DA(void);
void FloatingLanterns07DA(uint8_t slot);
void abi_FloatingLanterns07DA(void);
void PaletteSwapEveryThird07DA(uint8_t slot);
void abi_PaletteSwapEveryThird07DA(void);
void ByState07DAAF5D(uint8_t slot);
void abi_ByState07DAAF5D(void);
void LoadShard07DA(uint8_t slot);
void abi_LoadShard07DA(void);
void CountOutWhenFlagged07DA(uint8_t slot, uint8_t entry_y);
void abi_CountOutWhenFlagged07DA(void);
void FallWithListByArgument07DA(uint8_t slot);
void abi_FallWithListByArgument07DA(void);
void TrailedOrbit07DB(uint8_t slot);
void abi_TrailedOrbit07DB(void);
void ShiftAngleHistory07DB(uint8_t slot);
void abi_ShiftAngleHistory07DB(void);
void DampSwingAtTurn07DB(uint8_t slot);
void abi_DampSwingAtTurn07DB(void);
void DampSwingAtBottom07DB(uint8_t slot);
void abi_DampSwingAtBottom07DB(void);
void ClampSwingAngle07DB(uint8_t slot);
void abi_ClampSwingAngle07DB(void);
void LinkLoadThenFollow07DB(uint8_t slot);
void abi_LinkLoadThenFollow07DB(void);
void LinkFollowChain07DB(uint8_t slot);
void abi_LinkFollowChain07DB(void);
void ByState07DAB1F0(uint8_t slot);
void abi_ByState07DAB1F0(void);
void BobOnList07DAB234(uint8_t slot);
void abi_BobOnList07DAB234(void);
void SinkToLineBC07DB(uint8_t slot);
void abi_SinkToLineBC07DB(void);
void ByState07DAB261(uint8_t slot);
void abi_ByState07DAB261(void);
void WaitForPlayerState07DB(uint8_t slot);
void abi_WaitForPlayerState07DB(void);
void FadeCdAtListEnd07DB(uint8_t slot);
void abi_FadeCdAtListEnd07DB(void);
void EndStageAfterCount07DB(uint8_t slot);
void abi_EndStageAfterCount07DB(void);
void ExpandListsForPart3_07DB(uint8_t slot);
void abi_ExpandListsForPart3_07DB(void);
void CountCheckThenByState07DB(uint8_t slot, uint8_t y);
void abi_CountCheckThenByState07DB(void);

#endif
