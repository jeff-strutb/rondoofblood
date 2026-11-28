/* The routines of object/leaf_b.c. */
#ifndef RONDO_LEAF_B_H
#define RONDO_LEAF_B_H

#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"

/* The row HitBoxByFrameRow101B took: the frame's subtract, the row and the last byte stored. */
typedef struct { Sum index; uint8_t row; uint8_t last; } HitBoxRow;

HitBoxRow HitBoxByFrameRow101B(uint8_t slot);
void hit_box_row_exit_shim(HitBoxRow r);
void abi_HitBoxByFrameRow101B(void);
void HitBoxByFrameRange161C(uint8_t slot);
void abi_HitBoxByFrameRange161C(void);
void MoveXWithScrollBand117B(uint8_t slot);
void abi_MoveXWithScrollBand117B(void);
bool SumXVelocity0EBC(uint8_t slot);
void sum_x_velocity_exit_shim(bool carry);
void abi_SumXVelocity0EBC(void);
void StopWhenSlot16Marked0E0C(uint8_t slot);
void abi_StopWhenSlot16Marked0E0C(void);

#endif
