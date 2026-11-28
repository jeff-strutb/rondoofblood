/* The kernel's ADPCM read: src/rondo/audio/adpcm_read.c. */
#ifndef RONDO_ADPCM_READ_H
#define RONDO_ADPCM_READ_H

#include <stdint.h>
#include "syscard.h"

CardExit KernelAdpcmRead(void);
uint8_t KernelAdpcmReadByte(void);

#endif
