/* The routines of object/calls_b35.c. */
#ifndef RONDO_CALLS_B35_H
#define RONDO_CALLS_B35_H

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

void PounceChoice101B(uint8_t slot);
void abi_PounceChoice101B(void);
uint8_t ThrowBarrels0EBC(uint8_t slot, uint8_t y);
void abi_ThrowBarrels0EBC(void);
void LeapingFish101C(uint8_t slot);
void abi_LeapingFish101C(void);
void ShieldOnSlot10_12DE(uint8_t slot);
void abi_ShieldOnSlot10_12DE(void);
void StartRingByArg161F(uint8_t slot);
void abi_StartRingByArg161F(void);
void BouncingOrb088B(uint8_t slot, uint8_t y);
void abi_BouncingOrb088B(void);
void HopThenFall18DB(uint8_t slot);
void abi_HopThenFall18DB(void);
void SwoopingBird161E(uint8_t slot);
void abi_SwoopingBird161E(void);
void SwingingPlatform0EBC(uint8_t slot);
void abi_SwingingPlatform0EBC(void);

#endif
