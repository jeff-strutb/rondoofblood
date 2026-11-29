/* The routines of object/stage04_objects_e.c. */
#ifndef RONDO_STAGE04_OBJECTS_E_H
#define RONDO_STAGE04_OBJECTS_E_H

#include <stdbool.h>
#include <stdint.h>

void SparkOnFirstScreen07DD(uint8_t slot);
void abi_SparkOnFirstScreen07DD(void);
void EmitAfterWait07DD(uint8_t slot);
void abi_EmitAfterWait07DD(void);
void StepThenByState07DDC5EB(uint8_t slot);
void abi_StepThenByState07DDC5EB(void);
FrameStep StepList07DDC610(uint8_t slot);
void abi_StepList07DDC610(void);
bool ScrollShortOfRightEnd07DD(uint8_t *last, uint8_t *compared);
void abi_ScrollShortOfRightEnd07DD(void);
void EnterBySideOrFloat07DD(uint8_t slot);
void abi_EnterBySideOrFloat07DD(void);
void PlaceRightWalkingLeft07DD(uint8_t slot);
void abi_PlaceRightWalkingLeft07DD(void);
void PlaceAbovePlayer07DD(uint8_t slot);
void abi_PlaceAbovePlayer07DD(void);
void BobOnCosine07DD(uint8_t slot);
void abi_BobOnCosine07DD(void);
void HitThenByState07DDC6E1(uint8_t slot);
void abi_HitThenByState07DDC6E1(void);
void BreakChainOnHit07DD(uint8_t slot);
void abi_BreakChainOnHit07DD(void);
void LoadWithRider07DD(uint8_t slot);
void abi_LoadWithRider07DD(void);
void BySubstate07DDC770(uint8_t slot);
void abi_BySubstate07DDC770(void);
void StopAtPlaceOfRider07DD(uint8_t slot, uint8_t y);
void abi_StopAtPlaceOfRider07DD(void);
void BounceToRest07DD(uint8_t slot);
void abi_BounceToRest07DD(void);
void StartState2_07DD(uint8_t slot);
void abi_StartState2_07DD(void);
void DriftAwayWhenFar07DD(uint8_t slot);
void abi_DriftAwayWhenFar07DD(void);
void BobSlowlyOnCosine07DD(uint8_t slot);
void abi_BobSlowlyOnCosine07DD(void);

#endif
