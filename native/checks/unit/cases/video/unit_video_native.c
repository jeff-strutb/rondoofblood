/*
 * unit_video_native.c: the native side of unit_video.c's units. Only the native headers are included here.
 */
#include <stdint.h>

#include "video/video.h"

void native_bands_copy_start(const uint32_t *in, uint32_t *out)
{
    (void)out;
    bands_copy_start((uint8_t)in[0]);
}
