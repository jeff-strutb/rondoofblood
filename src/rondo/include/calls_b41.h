/* The routines of object/calls_b41.c. */
#ifndef RONDO_CALLS_B41_H
#define RONDO_CALLS_B41_H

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

/* What AimTrailThenSteer12DC leaves for the fall its caller makes next. */
typedef struct { uint8_t y; bool carry; } SteerEnd;

void steer_exit_shim(SteerEnd end);
void RearmInPlay101F(uint8_t slot);
void abi_RearmInPlay101F(void);
void RideThrowing0B4C(uint8_t slot);
void abi_RideThrowing0B4C(void);
void DrawColumnWhenReady161E(uint8_t slot);
void abi_DrawColumnWhenReady161E(void);
void TurnThenTrail101E(uint8_t slot, uint8_t y);
void abi_TurnThenTrail101E(void);
SteerEnd AimTrailThenSteer12DC(uint8_t slot, uint8_t y);
void abi_AimTrailThenSteer12DC(void);
void AimAheadOfOwner161D(uint8_t slot);
void abi_AimAheadOfOwner161D(void);
void FaceOrCharge101B(uint8_t slot);
void abi_FaceOrCharge101B(void);
void ChooseByPlayer101B(uint8_t slot);
void abi_ChooseByPlayer101B(void);
void MoveThenPounceOrChoose101B(uint8_t slot, uint8_t y, bool carry);
void abi_MoveThenPounceOrChoose101B(void);
void LandThenChoose101B(uint8_t slot);
void abi_LandThenChoose101B(void);
void OrbitTowardPoint12DB(uint8_t slot, uint8_t y);
void abi_OrbitTowardPoint12DB(void);
void CircleUntilSignal101D(uint8_t slot);
void abi_CircleUntilSignal101D(void);

#endif
