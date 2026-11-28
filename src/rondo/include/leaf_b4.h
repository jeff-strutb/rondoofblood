/* The routines of object/leaf_b4.c. */
#ifndef RONDO_LEAF_B4_H
#define RONDO_LEAF_B4_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"

void CountDown161D_3E3(uint8_t slot);
void abi_CountDown161D_3E3(void);
void CountDown088B_573(uint8_t slot);
void abi_CountDown088B_573(void);
void CountDown088C_035(uint8_t slot);
void abi_CountDown088C_035(void);
void CountDown18DB_21D(uint8_t slot);
void abi_CountDown18DB_21D(void);
void CountDown18DB_63F(uint8_t slot);
void abi_CountDown18DB_63F(void);
void CountDown18DD_1DF(uint8_t slot);
void abi_CountDown18DD_1DF(void);
/* A tile handler step's exit: A is $81; Y and the add's C and V where the step makes them. */
typedef struct { uint8_t y; bool y_set; Sum add; bool add_set; } TileStep;

void tile_step_exit_shim(TileStep step);
void leaf_b4_carry_exit_shim(bool answer);
void left_of_slot16_exit_shim(uint8_t answer);
TileStep TileRowStore12D0(uint8_t row);
void abi_TileRowStore12D0(void);
TileStep TileRowFromIndex12D0(uint8_t index);
void abi_TileRowFromIndex12D0(void);
TileStep TileRowStep12D0_431(void);
void abi_TileRowStep12D0_431(void);
TileStep TileRowStep12D0_2DE(void);
void abi_TileRowStep12D0_2DE(void);
TileStep TileRowStep12D0_2CD(void);
void abi_TileRowStep12D0_2CD(void);
TileStep TileRowStep12D0_282(void);
void abi_TileRowStep12D0_282(void);
TileStep TileRowStep12D0_271(void);
void abi_TileRowStep12D0_271(void);
TileStep TileColumnAdd12D0_2C0(void);
void abi_TileColumnAdd12D0_2C0(void);
TileStep TileColumnAdd12D0_264(void);
void abi_TileColumnAdd12D0_264(void);
void AddWhileNotAt12DD(uint8_t slot);
void abi_AddWhileNotAt12DD(void);
void StartOnScreen3_13FB(uint8_t slot);
void abi_StartOnScreen3_13FB(void);
void StartOnSlot16Frame0B4D(uint8_t slot);
void abi_StartOnSlot16Frame0B4D(void);
void SubstateByWorkK13FB(uint8_t slot);
void abi_SubstateByWorkK13FB(void);
bool Slot16FrameIn74To76_12DF(void);
void abi_Slot16FrameIn74To76_12DF(void);
bool Slot18HitIs6Or9_10CC(void);
void abi_Slot18HitIs6Or9_10CC(void);
void Frame5Wait128_16CB(uint8_t slot);
void abi_Frame5Wait128_16CB(void);
void HitToState5_101E(uint8_t slot);
void abi_HitToState5_101E(void);
void RasterByScreenSide0EBC(uint8_t slot);
void abi_RasterByScreenSide0EBC(void);
void SetWorkDOfSlots18To21_088B(void);
void abi_SetWorkDOfSlots18To21_088B(void);
uint8_t LeftOfSlot16_18DD(uint8_t slot);
void abi_LeftOfSlot16_18DD(void);
void RasterFromLineBF_12DD(uint8_t slot);
void abi_RasterFromLineBF_12DD(void);
void HalveWorkKOnHit101E(uint8_t slot);
void abi_HalveWorkKOnHit101E(void);
void LowerSlotInY20_0EBD(uint8_t slot);
void abi_LowerSlotInY20_0EBD(void);
void WaitThenSubstate13FC_663(uint8_t slot);
void abi_WaitThenSubstate13FC_663(void);
void WaitThenSubstate13FC_53A(uint8_t slot);
void abi_WaitThenSubstate13FC_53A(void);
void WaitThenSubstate12DB_578(uint8_t slot);
void abi_WaitThenSubstate12DB_578(void);
void StateOnWhenSlot30Free101F(uint8_t slot);
void abi_StateOnWhenSlot30Free101F(void);
void LoopFlagBit00EBC_18C(uint8_t slot);
void abi_LoopFlagBit00EBC_18C(void);
void LoopFlagBit00EBC_183(uint8_t slot);
void abi_LoopFlagBit00EBC_183(void);
void CountWord_FG_0EBC(uint8_t slot);
void abi_CountWord_FG_0EBC(void);
void Raster1A_18DD(uint8_t slot);
void abi_Raster1A_18DD(void);
void RasterBack_18DD(uint8_t slot);
void abi_RasterBack_18DD(void);
void SubstateOn12DD(uint8_t slot);
void abi_SubstateOn12DD(void);
void StoreYHigh0E0C(uint8_t slot, uint8_t high);
void abi_StoreYHigh0E0C(void);

#endif
