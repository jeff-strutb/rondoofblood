/* The routines of object/stage_loose_c.c. */
#ifndef RONDO_STAGE_LOOSE_C_H
#define RONDO_STAGE_LOOSE_C_H

#include <stdint.h>

void HitTilePiece101A(uint8_t slot);
void abi_HitTilePiece101A(void);
void BounceThenOpen101A(uint8_t slot);
void abi_BounceThenOpen101A(void);
void HitTilePiece117A(uint8_t slot);
void abi_HitTilePiece117A(void);
void HitTilePiece12DA(uint8_t slot);
void abi_HitTilePiece12DA(void);
void BounceThenOpen12DA(uint8_t slot);
void abi_BounceThenOpen12DA(void);
void HitTilePiece161A(uint8_t slot);
void abi_HitTilePiece161A(void);
void GateLaterStates101F(uint8_t slot, uint8_t state);
void abi_GateLaterStates101F(void);

#endif
