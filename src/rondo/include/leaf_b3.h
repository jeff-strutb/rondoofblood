/* The routines of object/leaf_b3.c. */
#ifndef RONDO_LEAF_B3_H
#define RONDO_LEAF_B3_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"

bool FarOffScreenX117B(uint8_t slot);
void abi_FarOffScreenX117B(void);
bool LevelXBefore150_0EBE(uint8_t slot);
void abi_LevelXBefore150_0EBE(void);
void CalmSlots11To26_072C(uint8_t slot);
void abi_CalmSlots11To26_072C(void);
bool CountThenState4_161D(uint8_t slot);
void abi_CountThenState4_161D(void);
void LaunchUpByFacing12DC(uint8_t slot);
void abi_LaunchUpByFacing12DC(void);
void DriftWithScroll0EBF(uint8_t slot);
void abi_DriftWithScroll0EBF(void);
void StartByRoute0EBB(uint8_t slot);
void abi_StartByRoute0EBB(void);
uint8_t ClampAngle088B(uint8_t angle);
void clamp_angle_exit_shim(uint8_t angle);
void leaf_b3_carry_exit_shim(bool answer);
void abi_ClampAngle088B(void);
bool NotePlaceAbovePrevious0EBC(uint8_t slot);
void abi_NotePlaceAbovePrevious0EBC(void);
void BobByTable0EBC(uint8_t slot);
void abi_BobByTable0EBC(void);
void HitBoxByAnimationStep18DB(uint8_t slot);
void abi_HitBoxByAnimationStep18DB(void);
void WaitThenState3_101B(uint8_t slot);
void abi_WaitThenState3_101B(void);
bool CountToState4_12DC(uint8_t slot);
void abi_CountToState4_12DC(void);
bool CountToState4_101E(uint8_t slot);
void abi_CountToState4_101E(void);
void MoveWithScrollY1020(uint8_t slot);
void abi_MoveWithScrollY1020(void);
void NextWaitToState3_117F(uint8_t slot);
void abi_NextWaitToState3_117F(void);
void SlowByFacing101B(uint8_t slot);
void abi_SlowByFacing101B(void);
void StartWhenSlot18Step7_18DB(uint8_t slot);
void abi_StartWhenSlot18Step7_18DB(void);
void StartAtLevelX100_18DB(uint8_t slot);
void abi_StartAtLevelX100_18DB(void);
void HitToState5_13FB(uint8_t slot);
void abi_HitToState5_13FB(void);
void RasterWhenLow12DB(uint8_t slot);
void abi_RasterWhenLow12DB(void);
bool InWindow0CAC(uint8_t slot);
void abi_InWindow0CAC(void);
void ThrowUp12DC(uint8_t slot);
void abi_ThrowUp12DC(void);
void NextSubstateOfEight12DC(uint8_t slot);
void abi_NextSubstateOfEight12DC(void);
bool CountOnScreenToState4_117F(uint8_t slot);
void abi_CountOnScreenToState4_117F(void);
void FallUpToSpeed7_0EBB(uint8_t slot);
void abi_FallUpToSpeed7_0EBB(void);
void SpinCount12DC(uint8_t slot);
void abi_SpinCount12DC(void);
void NextSubstateOrState2_12DB(uint8_t slot);
void abi_NextSubstateOrState2_12DB(void);
void RestartWhenAboveSlot12_10CC(uint8_t slot);
void abi_RestartWhenAboveSlot12_10CC(void);

#endif
