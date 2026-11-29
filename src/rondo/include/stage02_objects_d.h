/* The routines of object/stage02_objects_d.c. */
#ifndef RONDO_STAGE02_OBJECTS_D_H
#define RONDO_STAGE02_OBJECTS_D_H

#include <stdbool.h>
#include <stdint.h>

void FallingRubble051B(uint8_t slot);
void abi_FallingRubble051B(void);
void RisingPuff051B(uint8_t slot);
void abi_RisingPuff051B(void);
void LoadPictureByStartArg051B(uint8_t slot);
void abi_LoadPictureByStartArg051B(void);
void FadeOutWhenDoorHit051B(uint8_t slot);
void abi_FadeOutWhenDoorHit051B(void);
void EndAfterScripts051B(uint8_t slot);
void abi_EndAfterScripts051B(void);
void StepListByStartArg051B(uint8_t slot);
void abi_StepListByStartArg051B(void);
void FlickerColoursThenDrawWater051B(uint8_t slot);
void abi_FlickerColoursThenDrawWater051B(void);
void DrawWaterTiles051B(uint8_t slot);
void abi_DrawWaterTiles051B(void);
void CopyEightWordsToVram051B(uint8_t row);
void abi_CopyEightWordsToVram051B(void);
void MergeEightWordsToVram051B(uint8_t row);
void abi_MergeEightWordsToVram051B(void);
void LoadAndRecordFlipped051B(uint8_t slot);
void abi_LoadAndRecordFlipped051B(void);
void CloseScrollOnce051B(uint8_t slot);
void abi_CloseScrollOnce051B(void);
void MarkOtherWhenFlag051B(uint8_t slot);
void abi_MarkOtherWhenFlag051B(void);
void StartScriptWhenOtherAdvances051B(uint8_t slot);
void abi_StartScriptWhenOtherAdvances051B(void);
void RaftOnWater051B(uint8_t slot);
void abi_RaftOnWater051B(void);
void SwingAndDrift051B(uint8_t slot);
void abi_SwingAndDrift051B(void);
void CarryTouchingPlayer051B(uint8_t slot);
void abi_CarryTouchingPlayer051B(void);
void SinkAndThrowOnTouch051B(uint8_t slot);
void abi_SinkAndThrowOnTouch051B(void);
void StartPiece4CBeside051B(uint8_t slot, uint8_t to);
void abi_StartPiece4CBeside051B(void);
void SetKindAndPlaceOfY051B(uint8_t slot, uint8_t to, uint8_t kind);
void abi_SetKindAndPlaceOfY051B(void);
void BreakRaftIntoSix051B(uint8_t slot);
void abi_BreakRaftIntoSix051B(void);
void DebrisFall051B(uint8_t slot);
void abi_DebrisFall051B(void);
void FallAndClearBelow051B(uint8_t slot);
void abi_FallAndClearBelow051B(void);

#endif
