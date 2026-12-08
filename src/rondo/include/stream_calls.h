#ifndef RONDO_STREAM_CALLS_H
#define RONDO_STREAM_CALLS_H

#include "machine.h"
#include "enemy_objects.h"

void StreamSetField92(void);
void abi_StreamSetField92(void);
void StreamSelectRasterStage1(void);
void abi_StreamSelectRasterStage1(void);
void StreamPlayerHitTestOn(void);
void abi_StreamPlayerHitTestOn(void);
CommandCall StreamFadeMusic(uint8_t slot, uint8_t y_entry);
void abi_StreamFadeMusic(void);
Ended StreamNudgeSlot41(void);
void abi_StreamNudgeSlot41(void);

#endif
