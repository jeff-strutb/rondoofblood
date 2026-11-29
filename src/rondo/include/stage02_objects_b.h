/* The routines of object/stage02_objects_b.c. */
#ifndef RONDO_STAGE02_OBJECTS_B_H
#define RONDO_STAGE02_OBJECTS_B_H

#include <stdbool.h>
#include <stdint.h>

void SoundThenNextSubstate051B(uint8_t slot, uint8_t y);
void abi_SoundThenNextSubstate051B(void);
void SoundAtStepNine051B(uint8_t slot);
void abi_SoundAtStepNine051B(void);
void BySubstate051BBA7A(uint8_t slot);
void abi_BySubstate051BBA7A(void);
void StartFortyCountAndCountNext051B(uint8_t slot);
void abi_StartFortyCountAndCountNext051B(void);
uint8_t SinkWhileCounting051B(uint8_t slot);
void abi_SinkWhileCounting051B(void);
uint8_t DripByWaveCounter051B(uint8_t slot);
void abi_DripByWaveCounter051B(void);
void ByState051BBB29(uint8_t slot);
void abi_ByState051BBB29(void);
void LoadWithBoxAndCount051BBB41(uint8_t slot);
void abi_LoadWithBoxAndCount051BBB41(void);
void FollowTwoBelowAndStep051B(uint8_t slot);
void abi_FollowTwoBelowAndStep051B(void);
void RiseAndExpire051B(uint8_t slot);
void abi_RiseAndExpire051B(void);
void WaterLevelByDistance051B(uint8_t slot);
void abi_WaterLevelByDistance051B(void);
void ByState051BBBF1(uint8_t slot);
void abi_ByState051BBBF1(void);
void LaunchByStartArgAngle051B(uint8_t slot);
void abi_LaunchByStartArgAngle051B(void);
void FlyUntilTerrain051B(uint8_t slot, uint8_t y);
void abi_FlyUntilTerrain051B(void);
void StepThenClear051BBC75(uint8_t slot);
void abi_StepThenClear051BBC75(void);
void SpawnWhileSlot16Absent051B(uint8_t slot);
void abi_SpawnWhileSlot16Absent051B(void);
void StepThenByState051BBCD9(uint8_t slot);
void abi_StepThenByState051BBCD9(void);
void StepListBCFE051B(uint8_t slot);
void abi_StepListBCFE051B(void);
bool ScrollShortOfRightEnd051B(uint8_t *last, uint8_t *compared);
void abi_ScrollShortOfRightEnd051B(void);
void EnterFromEdgeBySide051B(uint8_t slot);
void abi_EnterFromEdgeBySide051B(void);
void BobOnCosine051B(uint8_t slot);
void abi_BobOnCosine051B(void);
void CountHitThenByState051BBD9E(uint8_t slot);
void abi_CountHitThenByState051BBD9E(void);
void State11WhenHit051BBDCE(uint8_t slot);
void abi_State11WhenHit051BBDCE(void);

#endif
