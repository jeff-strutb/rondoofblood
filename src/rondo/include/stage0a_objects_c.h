/* The routines of object/stage0a_objects_c.c. */
#ifndef RONDO_STAGE0A_OBJECTS_C_H
#define RONDO_STAGE0A_OBJECTS_C_H

#include <stdint.h>

void SetUpStageScrollTwice100E(void);
void abi_SetUpStageScrollTwice100E(void);
void SlowPlayB971AndLand101B(void);
void abi_SlowPlayB971AndLand101B(void);
void LandSlowPlayB913_101B(void);
void abi_LandSlowPlayB913_101B(void);
void LandByRow16ThenLand101B(void);
void abi_LandByRow16ThenLand101B(void);
void FacePlayerIntoState8_101B(void);
void abi_FacePlayerIntoState8_101B(void);
void PlayB8E2ThenRestart101B(void);
void abi_PlayB8E2ThenRestart101B(void);
void LandTwiceThenChoose101B(void);
void abi_LandTwiceThenChoose101B(void);
void PlayerMovesAsFacing101B(uint8_t slot);
void abi_PlayerMovesAsFacing101B(void);
void FacePlayerNextIfNear101C(uint8_t slot);
void abi_FacePlayerNextIfNear101C(void);
void WalkOnFrameChange101C(void);
void abi_WalkOnFrameChange101C(void);
void CountWorkFThenState3_101C(uint8_t slot);
void abi_CountWorkFThenState3_101C(void);
void ToState3_101C(uint8_t slot);
void abi_ToState3_101C(void);
void CountDownWorkF101C(uint8_t slot);
void abi_CountDownWorkF101C(void);
void BySubstateUnlessWorkL101C(uint8_t slot);
void abi_BySubstateUnlessWorkL101C(void);
void CountAnimTimerThenNextState101C(uint8_t slot);
void abi_CountAnimTimerThenNextState101C(void);
void HopBackOrWalk101C(void);
void abi_HopBackOrWalk101C(void);
void SetSpeedAwayFromPlayer101D(uint8_t slot);
void abi_SetSpeedAwayFromPlayer101D(void);
void MoveXAndAccelerate101D(uint8_t slot);
void abi_MoveXAndAccelerate101D(void);
void StartBySlotThenFall101D(void);
void abi_StartBySlotThenFall101D(void);
void PlayC792AndFall101D(void);
void abi_PlayC792AndFall101D(void);
void StartInState0_101D(uint8_t slot);
void abi_StartInState0_101D(void);
void RestartAndCountWorkN101E(uint8_t slot);
void abi_RestartAndCountWorkN101E(void);
void ByStateWhileSlot10IsC1_101E(uint8_t slot);
void abi_ByStateWhileSlot10IsC1_101E(void);
void StartBySlotFrom11_101E(void);
void abi_StartBySlotFrom11_101E(void);
void SpawnInTurnAndFall101E(void);
void abi_SpawnInTurnAndFall101E(void);
void ShiftAwayFromPlayer101F(void);
void abi_ShiftAwayFromPlayer101F(void);
void BurstAfterHitsThenBecomeKind101F(void);
void abi_BurstAfterHitsThenBecomeKind101F(void);
void StartWithFrameFromArg101F(uint8_t slot);
void abi_StartWithFrameFromArg101F(void);
void TriggerWithHalfHeight4_101F(void);
void abi_TriggerWithHalfHeight4_101F(void);
void CrossFromRandomSide101F(void);
void abi_CrossFromRandomSide101F(void);
void StartAtOffsetByWorkG1020(uint8_t slot);
void abi_StartAtOffsetByWorkG1020(void);
void DriftUpWavingUntilTile1020(void);
void abi_DriftUpWavingUntilTile1020(void);

#endif
