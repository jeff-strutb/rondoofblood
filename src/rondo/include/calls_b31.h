/* The routines of object/calls_b31.c. */
#ifndef RONDO_CALLS_B31_H
#define RONDO_CALLS_B31_H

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

void StartSixDrifting1020(uint8_t slot);
void abi_StartSixDrifting1020(void);
void SpitNumbered161C(uint8_t slot);
void abi_SpitNumbered161C(void);
void PaceTowardUnlessLeader13FB(uint8_t slot);
void abi_PaceTowardUnlessLeader13FB(void);
void OrbitUntilLanding101E(uint8_t slot);
void abi_OrbitUntilLanding101E(void);
void StopOffscreenThenTurn117C(uint8_t slot);
void abi_StopOffscreenThenTurn117C(void);
void StepThenCarry0EC0(uint8_t slot);
void abi_StepThenCarry0EC0(void);
void OpenVerticalShaft10CD(uint8_t slot, uint8_t y);
void abi_OpenVerticalShaft10CD(void);

#endif
