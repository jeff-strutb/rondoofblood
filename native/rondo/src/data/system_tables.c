#include <stdbool.h>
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

/* ---- the banks a scene's script maps (the op that maps three banks, disc_load.c:996) ---- */
#define SCENE_RECORDS 0x74D1u
#define SCENE_RECORD_BYTES 5u
#define SCENE_WALK_MAX 256u
enum { OP_BANKS = 0, OP_GOTO = 0xC0, OP_CALL_TWO = 0x80, OP_COPY_TILES = 0x81, OP_CALL_BY_SCENE = 0x82, OP_CALL_ONE = 0x83 };

/* Walks the scene's op list as data/ does (data.h scene_steps: a jump op follows and is not a step, an op the loader
   does not know ends the list) to step number `index`. */
bool scene_step_banks(unsigned scene, unsigned index, uint8_t banks[3])
{
    uint32_t list = kernel16(SCENE_RECORDS + scene * SCENE_RECORD_BYTES + 3);
    unsigned step = 0;

    for (unsigned visited = 0; visited < SCENE_WALK_MAX; visited++) {
        uint8_t op = kernel8(list);

        if (op == OP_GOTO) {
            list = kernel16(list + 1);
            continue;
        }
        if (op == OP_BANKS) {
            if (step == index) {
                banks[0] = kernel8(list + 1);
                banks[1] = kernel8(list + 2);
                banks[2] = kernel8(list + 3);
                return true;
            }
            list += 4;
        } else if (op < 0x80) {
            list += 3;
        } else if (op == OP_CALL_TWO || op == OP_COPY_TILES || op == OP_CALL_BY_SCENE || op == OP_CALL_ONE) {
            list += 1;
        } else {
            return false;
        }
        if (step++ == index)
            return false;
    }
    return false;
}

/* A run of the resident kernel's bytes from the address the original's pointer holds (a VRAM list the scene loader runs
   lies there); returns how many bytes were copied (up to `max`, and to the kernel's end). */
unsigned kernel_bytes(uint16_t address, uint8_t *out, unsigned max)
{
    unsigned n = 0;

    while (n < max && address + n < KERNEL_END) {
        out[n] = kernel8(address + n);
        n++;
    }
    return n;
}

#include "system/scene.h"

/* The first stage's spawn tables, five parallel tables of eight rows in its overlay (bank 3 above the RAM base, run at $8000). */
#define STAGE_BANK 3
#define OVERLAY_FIRST 0x8000u
#define SPAWN_SLOTS 0x93D0u
#define SPAWN_FRAMES 0x93D8u
#define SPAWN_SPRITE_SETS 0x93E0u
#define SPAWN_X_LO 0x93E8u
#define SPAWN_Y_LO 0x93F0u
#define SPAWN_ROWS 8u

bool stage_spawn_row_values(unsigned row, uint8_t *slot, uint8_t *frame, uint8_t *sprite_set, uint8_t *x_lo, uint8_t *y_lo)
{
    const uint8_t *bank = data_bank(STAGE_BANK);

    if (row >= SPAWN_ROWS)
        return false;
    *slot = bank[SPAWN_SLOTS - OVERLAY_FIRST + row];
    *frame = bank[SPAWN_FRAMES - OVERLAY_FIRST + row];
    *sprite_set = bank[SPAWN_SPRITE_SETS - OVERLAY_FIRST + row];
    *x_lo = bank[SPAWN_X_LO - OVERLAY_FIRST + row];
    *y_lo = bank[SPAWN_Y_LO - OVERLAY_FIRST + row];
    return true;
}
