/* The routines of object/calls_b48.c. */
#ifndef RONDO_CALLS_B48_H
#define RONDO_CALLS_B48_H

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

void LeapFromPlayer0F6D(uint8_t slot);
void abi_LeapFromPlayer0F6D(void);
void ShedAndBurst0F6D(uint8_t slot);
void abi_ShedAndBurst0F6D(void);
void MapThenFadeB10BD(void);
void abi_MapThenFadeB10BD(void);
void MapThenFade10BD(void);
void abi_MapThenFade10BD(void);
void ScrollStepInBanks13EE(void);
void abi_ScrollStepInBanks13EE(void);
void StepThenBank8_13EE(void);
void abi_StepThenBank8_13EE(void);
void LoadLevelStream13EE(void);
void abi_LoadLevelStream13EE(void);
void HomeBesidePlayer13FC(uint8_t slot, uint8_t y);
void abi_HomeBesidePlayer13FC(void);
void LoadScatterByArg18DC(uint8_t slot);
void abi_LoadScatterByArg18DC(void);
void LoadThenList18DC_54D(uint8_t slot);
void abi_LoadThenList18DC_54D(void);
void ShadeToGauge18DD(uint8_t slot);
void abi_ShadeToGauge18DD(void);

#endif
