#include "data/data_internal.h"
#include "data/system_tables.h"

#define SCENE_READ_DESTINATIONS 0x70F8u         /* a word an op: where the read goes */
#define SCENE_CALL_TABLE 0x72C8u                /* a word a call */
#define ATTRACT_STAGE_TABLE 0x51B1u             /* a byte a step */
#define IMAGE_BASE 0x8000u                      /* the first scene bank's address */

uint32_t scene_read_offset(unsigned op)
{
    uint32_t address = kernel16(SCENE_READ_DESTINATIONS + 2u * op);

    if (address < IMAGE_BASE || address - IMAGE_BASE >= SCENE_IMAGE_BYTES)
        return UINT32_MAX;
    return address - IMAGE_BASE;
}

uint16_t scene_call_pointer(unsigned offset)
{
    return kernel16(SCENE_CALL_TABLE + offset);
}

uint8_t attract_stage(unsigned step)
{
    return kernel8(ATTRACT_STAGE_TABLE + (step % ATTRACT_STAGES));
}
