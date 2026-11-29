/* The routines of object/calls_b38.c. */
#ifndef RONDO_CALLS_B38_H
#define RONDO_CALLS_B38_H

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

/* What a throw on a count leaves: the object, Y and C. */
typedef struct { uint8_t slot; uint8_t y; bool carry; } ThrowEnd;

void throw_exit_shim(ThrowEnd end);
void FallToPushLine0EBB(uint8_t slot, uint8_t y);
void abi_FallToPushLine0EBB(void);
void CarryThenByState12DD(uint8_t slot, uint8_t y);
void abi_CarryThenByState12DD(void);
void ChecksThenByState161C(uint8_t slot);
void abi_ChecksThenByState161C(void);
void HitCheckThenByState0EBD(uint8_t slot);
void abi_HitCheckThenByState0EBD(void);
void ChooseActByDistance0EBE(uint8_t slot);
void abi_ChooseActByDistance0EBE(void);
void CopyRowsThenClear117B(uint8_t slot);
void abi_CopyRowsThenClear117B(void);
bool MoveFallLand0F6D(uint8_t slot, uint8_t y);
void abi_MoveFallLand0F6D(void);
void LandThenRestart101B(uint8_t slot);
void abi_LandThenRestart101B(void);
void PlayRow14ThenRestart101B(uint8_t slot);
void abi_PlayRow14ThenRestart101B(void);
void StopOnLandingThenStep101B(uint8_t slot, uint8_t y, bool carry);
void abi_StopOnLandingThenStep101B(void);
void LandInTwoSteps101B(uint8_t slot);
void abi_LandInTwoSteps101B(void);
void BobWhileList101E(uint8_t slot);
void abi_BobWhileList101E(void);
void RearmWhenAllStarted101F(uint8_t slot);
void abi_RearmWhenAllStarted101F(void);
void ListThenAimOnCount16CC(uint8_t slot);
void abi_ListThenAimOnCount16CC(void);
void AimAtPoint088B(uint8_t slot);
void abi_AimAtPoint088B(void);
ThrowEnd ThrowOnCounts0B4C(uint8_t slot);
void abi_ThrowOnCounts0B4C(void);
ThrowEnd ThrowOnCounts117D(uint8_t slot);
void abi_ThrowOnCounts117D(void);
ThrowEnd ThrowOnCounts12DB(uint8_t slot);
void abi_ThrowOnCounts12DB(void);
void FallShedding0E0C(uint8_t slot);
void abi_FallShedding0E0C(void);
void DripThenAim12DB(uint8_t slot);
void abi_DripThenAim12DB(void);
void SpillThenClear101D(uint8_t slot);
void abi_SpillThenClear101D(void);
void AimUntilInWindow0CAC(uint8_t slot);
void abi_AimUntilInWindow0CAC(void);
void MoveTurningToSlot0_13FD(uint8_t slot);
void abi_MoveTurningToSlot0_13FD(void);
void FillFourColumns161E(uint8_t slot);
void abi_FillFourColumns161E(void);

#endif
