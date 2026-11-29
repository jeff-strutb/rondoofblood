/* The routines of object/calls_b32.c. */
#ifndef RONDO_CALLS_B32_H
#define RONDO_CALLS_B32_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b.h"
#include "calls_b3.h"

void LiftWhenRoute0EBB(uint8_t slot, uint8_t y);
void abi_LiftWhenRoute0EBB(void);
void RiderOfSlot0_088C(uint8_t slot);
void abi_RiderOfSlot0_088C(void);
void ShardUpThenRest0F6D(uint8_t slot);
void abi_ShardUpThenRest0F6D(void);
void DripSpawner161B(uint8_t slot);
void abi_DripSpawner161B(void);
void FlyUntilHit101C(uint8_t slot);
void abi_FlyUntilHit101C(void);
void ThrownPiece072B(uint8_t slot);
void abi_ThrownPiece072B(void);
void SpewAndSettle12DA(uint8_t slot);
void abi_SpewAndSettle12DA(void);
void NoteBellPositions0EBC(uint8_t slot);
void abi_NoteBellPositions0EBC(void);

#endif
