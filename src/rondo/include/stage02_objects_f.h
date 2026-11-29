/* The routines of object/stage02_objects_f.c. */
#ifndef RONDO_STAGE02_OBJECTS_F_H
#define RONDO_STAGE02_OBJECTS_F_H

#include <stdbool.h>
#include <stdint.h>
#include "routines.h"

TileRead TerrainTileRead(void);                /* object/terrain.c: the Stage 02 overlay's, at $967F */

void SetUpSegmentChain051B(uint8_t slot);
void abi_SetUpSegmentChain051B(void);
void SegmentChainFollow051B(uint8_t slot, uint8_t state);
void abi_SegmentChainFollow051B(void);
void HeadAttacks051B(uint8_t slot);
void abi_HeadAttacks051B(void);
FrameStep StepHeadList051B(uint8_t slot, uint8_t *exit_y);
void abi_StepHeadList051B(void);
void SpeedSwings051B(uint8_t slot);
void abi_SpeedSwings051B(void);
void ThrowFromMouth051B(uint8_t slot);
void abi_ThrowFromMouth051B(void);
void ThrowFromSlotPool051B(uint8_t slot);
void abi_ThrowFromSlotPool051B(void);
void SetHeadHitBox051B(uint8_t slot);
void abi_SetHeadHitBox051B(void);
void SetHeadHitBoxOpen051B(uint8_t slot);
void abi_SetHeadHitBoxOpen051B(void);
void SegmentDies051B(uint8_t slot);
void abi_SegmentDies051B(void);
void ThrowRemains051B(uint8_t slot);
void abi_ThrowRemains051B(void);
void BouncingShot051B(uint8_t slot);
void abi_BouncingShot051B(void);
void ClearOffFirstScreen051B(uint8_t slot);
void abi_ClearOffFirstScreen051B(void);
void FallingShot051B(uint8_t slot);
void abi_FallingShot051B(void);
bool TerrainAtPlace051B(uint8_t slot);
void abi_TerrainAtPlace051B(void);
void WobblingShot051B(uint8_t slot);
void abi_WobblingShot051B(void);

#endif
