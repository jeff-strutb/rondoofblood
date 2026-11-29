/* The routines of object/calls_b42.c. */
#ifndef RONDO_CALLS_B42_H
#define RONDO_CALLS_B42_H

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

void FollowSlot16ThenHold16CC(uint8_t slot);
void abi_FollowSlot16ThenHold16CC(void);
void HoldPlayer16CC(uint8_t slot);
void abi_HoldPlayer16CC(void);
void TimeThenHome16CB(uint8_t slot);
void abi_TimeThenHome16CB(void);
uint8_t HomeOnPoint16CB(uint8_t slot);
void abi_HomeOnPoint16CB(void);
void HomeAboveSlot16_0E0C(uint8_t slot);
void abi_HomeAboveSlot16_0E0C(void);
void LoadAboveByWork10CD(uint8_t slot);
void abi_LoadAboveByWork10CD(void);
void FlutterUpUntilOff10CD(uint8_t slot);
void abi_FlutterUpUntilOff10CD(void);
void TimeThenOrbit13FC(uint8_t slot);
void abi_TimeThenOrbit13FC(void);
void HomeAroundSlot16_13FC(uint8_t slot);
void abi_HomeAroundSlot16_13FC(void);

#endif
