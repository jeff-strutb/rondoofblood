/* The routines of object/stage04_objects_g.c. */
#ifndef RONDO_STAGE04_OBJECTS_G_H
#define RONDO_STAGE04_OBJECTS_G_H

#include <stdbool.h>
#include <stdint.h>

void FallPaleAndLand07DE(uint8_t slot, uint8_t y);
void abi_FallPaleAndLand07DE(void);
void PictureByRise07DE(uint8_t slot);
void abi_PictureByRise07DE(void);
bool DebrisWithSound07DE(uint8_t slot, uint8_t y);
void abi_DebrisWithSound07DE(void);
void RestThenRise07DE(uint8_t slot, uint8_t y);
void abi_RestThenRise07DE(void);
void RestOffEdge07DE(uint8_t slot, uint8_t y, bool carry);
void abi_RestOffEdge07DE(void);
void WalkThenChoose07DE(uint8_t slot);
void abi_WalkThenChoose07DE(void);
void ChooseGhoulAttack07DE(uint8_t slot);
void abi_ChooseGhoulAttack07DE(void);
void WalkSpeedByFacing07DE(uint8_t slot);
void abi_WalkSpeedByFacing07DE(void);
void ThrowAtListEnd07DE(uint8_t slot, uint8_t y);
void abi_ThrowAtListEnd07DE(void);
void LeapAndBounce07DE(uint8_t slot, uint8_t y, bool carry);
void abi_LeapAndBounce07DE(void);
void SlowAndLandAfterLeap07DE(uint8_t slot);
void abi_SlowAndLandAfterLeap07DE(void);
void DieRisingThenFall07DE(uint8_t slot, uint8_t y);
void abi_DieRisingThenFall07DE(void);
void SinkPaleAndClear07DE(uint8_t slot);
void abi_SinkPaleAndClear07DE(void);
void DroppedBoneRise07DE(uint8_t slot, uint8_t y);
void abi_DroppedBoneRise07DE(void);
void DieCheckThenByState07DE(uint8_t slot);
void abi_DieCheckThenByState07DE(void);
void DieWhenHit07DECFB3(uint8_t slot);
void abi_DieWhenHit07DECFB3(void);
void EnterAtRandomEdge07DE(uint8_t slot);
void abi_EnterAtRandomEdge07DE(void);

#endif
