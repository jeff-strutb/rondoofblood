/* The routines of object/calls_b49.c. */
#ifndef RONDO_CALLS_B49_H
#define RONDO_CALLS_B49_H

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

void LoadHanger0EBD(uint8_t slot);
void abi_LoadHanger0EBD(void);
void PlaceUnderPrevious0EBD(uint8_t slot);
void abi_PlaceUnderPrevious0EBD(void);
void HangerLater0EBD(uint8_t slot, uint8_t state);
void abi_HangerLater0EBD(void);
void HangerFalls0EBD(uint8_t slot);
void abi_HangerFalls0EBD(void);
void PacingDiver0EBE(uint8_t slot);
void abi_PacingDiver0EBE(void);
void AppearThenWalk0EBF(uint8_t slot, uint8_t y);
void abi_AppearThenWalk0EBF(void);
void DrawGlyph0ECC(uint8_t slot);
void abi_DrawGlyph0ECC(void);
void NextSectionByRoute10BD(void);
void abi_NextSectionByRoute10BD(void);
void HomeOnPointSpawning10CB(uint8_t slot);
void abi_HomeOnPointSpawning10CB(void);
void ChainHop0EBC(uint8_t slot);
void abi_ChainHop0EBC(void);

#endif
