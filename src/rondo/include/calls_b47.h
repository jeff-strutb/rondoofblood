/* The routines of object/calls_b47.c. */
#ifndef RONDO_CALLS_B47_H
#define RONDO_CALLS_B47_H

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

bool StepSideOffsetProbe0F6D(uint8_t *slot, uint8_t *y);
void abi_StepSideOffsetProbe0F6D(void);
void RiseOrCircle0F6B(uint8_t slot);
void abi_RiseOrCircle0F6B(void);
void StandByFrame3_0F6C(uint8_t slot);
void abi_StandByFrame3_0F6C(void);
void BrakeOrThrow0F6C(uint8_t slot);
void abi_BrakeOrThrow0F6C(void);
void FollowPlayer0F6C(uint8_t slot);
void abi_FollowPlayer0F6C(void);
void FallThenHop0F6C(uint8_t slot);
void abi_FallThenHop0F6C(void);
void LandThenChooseHop0F6C(uint8_t slot);
void abi_LandThenChooseHop0F6C(void);
void LeapBack0F6C(uint8_t slot);
void abi_LeapBack0F6C(void);
void HopInTwo0F6D(uint8_t slot);
void abi_HopInTwo0F6D(void);
void AttackRounds0F6D(uint8_t slot, uint8_t y);
void abi_AttackRounds0F6D(void);

#endif
