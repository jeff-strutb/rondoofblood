/* The routines of object/calls_b33.c. */
#ifndef RONDO_CALLS_B33_H
#define RONDO_CALLS_B33_H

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

void BrakeSlide0F6C(uint8_t slot);
void abi_BrakeSlide0F6C(void);
void SpewAndSettle13FA(uint8_t slot);
void abi_SpewAndSettle13FA(void);
void ShieldPartByLeader117E(uint8_t slot, uint8_t y);
void abi_ShieldPartByLeader117E(void);
void DoorWithSecret0EBB(uint8_t slot);
void abi_DoorWithSecret0EBB(void);
void ConveyorByCharacter161E(uint8_t slot);
void abi_ConveyorByCharacter161E(void);

#endif
