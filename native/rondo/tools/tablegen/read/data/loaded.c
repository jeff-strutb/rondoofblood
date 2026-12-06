/*
 * loaded.c: the game's loaded memory. The scenes' reads fill the original's RAM banks (8 KB each, three of them mapped at a
 * time at the windows from $8000); this file keeps the banks, how the three windows are mapped, and the places the scenes' ops
 * put things. The readers of the other data/ files take their bytes from here (loaded_bank, loaded_window_at in
 * data_internal.h); the rest of the game never sees a bank, a window or an address in them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "data/data_internal.h"
#include "system/dev_state.h"

#define TILE_COPY_BYTES (5u * 1024u)
#define SCENE_OVERLAY_BANK 4            /* the bank the tile copy goes to (SceneCopyTo's window is mapped to it) */
#define TILE_COPY_WINDOW 2              /* and comes from the third window (SceneCopyFrom) */
#define CALL_LIST_BYTES 160             /* room for the call table's list: ten entries of seven bytes and its end */

static uint8_t bank_ram[DATA_BANKS][BANK_BYTES];    /* the game's RAM banks the scenes read into, by bank number */
STATE_KEEP(bank_ram);
static uint8_t window_bank[SCENE_WINDOWS];          /* the banks the last mapping step put at the three windows */
STATE_KEEP(window_bank);

/* tablegen: every bank filled with `value`, so that a table read from a byte no load wrote shows (tablegen.c). */
void loaded_fill(uint8_t value)
{
    memset(bank_ram, value, sizeof bank_ram);
    memset(window_bank, 0, sizeof window_bank);
}

const uint8_t *loaded_bank(uint8_t bank)
{
    return bank_ram[bank % DATA_BANKS];
}

void loaded_bank_put(uint8_t bank, unsigned offset, const uint8_t *bytes, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        bank_ram[bank % DATA_BANKS][(offset + i) % BANK_BYTES] = bytes[i];
}

const uint8_t *loaded_window_at(uint16_t address)
{
    unsigned place;

    if (address < WINDOW_BASE || address - WINDOW_BASE >= SCENE_WINDOWS * BANK_BYTES)
        return 0;
    place = address - WINDOW_BASE;
    return bank_ram[window_bank[place / BANK_BYTES] % DATA_BANKS] + place % BANK_BYTES;
}

/* The bank-mapping step of a scene's list: maps the three banks the scene's op list names at step `index` at the three windows. */
void scene_map_banks(unsigned scene, unsigned index)
{
    (void)scene_step_banks(scene, index, window_bank);
}

/*
 * The read step of a scene's list: reads the step's sectors into the scene image at the place its op names, spread over the banks the three windows
 * map: the windows follow one another, 8 KB each.
 */
void scene_read_step(unsigned scene, const SceneStep *step)
{
    static uint8_t bytes[SCENE_IMAGE_BYTES];
    uint32_t at = scene_read_offset(step->destination);
    uint32_t got;

    if (at == UINT32_MAX) {
        fprintf(stderr, "rondo: scene %u reads to a place outside its windows (op %u)\n", scene, (unsigned)step->destination);
        return;
    }
    got = scene_read(step, bytes, SCENE_IMAGE_BYTES - at);
    if (getenv("RONDO_DEV_TRACE")) {          /* a development aid: what each read put where */
        unsigned set = 0;

        for (uint32_t i = 0; i < got; i++)
            set += bytes[i] != 0;
        fprintf(stderr, "trace: scene %u read op %u: %u bytes, %u non-zero, windows (banks) %u %u %u, at %u\n", scene,
                (unsigned)step->destination, (unsigned)got, set, (unsigned)window_bank[0], (unsigned)window_bank[1],
                (unsigned)window_bank[2], (unsigned)at);
    }
    for (uint32_t i = 0; i < got; i++) {
        uint32_t place = at + i;

        bank_ram[window_bank[place / BANK_BYTES] % DATA_BANKS][place % BANK_BYTES] = bytes[i];
    }
}

/*
 * The tile copy step of a scene's list: copies the scene's tiles ($1400 bytes) from the third window's bank to the bank the copy goes to.
 */
void scene_copy_tiles(void)
{
    memcpy(bank_ram[SCENE_OVERLAY_BANK], bank_ram[window_bank[TILE_COPY_WINDOW] % DATA_BANKS], TILE_COPY_BYTES);
}

/*
 * @routine 25D3:1C0 SceneCommandLoadBanks (and the ending's and each cutscene overlay's copy)
 * WHAT IT DOES: The part of command 15 that lands in RAM: block `block` of ADPCM memory goes to the banks from $10 past the
 * game's first RAM bank, two to a block (the original mapped bank $10 + 2 x block at MPR5 and the next at MPR6, read to $A000).
 */
#define ADPCM_FIRST_BANK 0x10u
void scene_banks_from_adpcm(unsigned block, const uint8_t *bytes)
{
    unsigned bank = ADPCM_FIRST_BANK + 2u * block;

    memcpy(bank_ram[bank % DATA_BANKS], bytes, BANK_BYTES);
    memcpy(bank_ram[(bank + 1u) % DATA_BANKS], bytes + BANK_BYTES, BANK_BYTES);
}

/* The list lies in the kernel's own bytes: a copy is kept for the caller to run (one list at a time). */
VramList scene_call_list(unsigned offset)
{
    static uint8_t list[CALL_LIST_BYTES];
    VramList none = { 0 };

    if (kernel_bytes(scene_call_pointer(offset), list, sizeof list) == 0)
        return none;
    return (VramList){ list };
}
