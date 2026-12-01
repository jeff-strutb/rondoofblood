/*
 * scene.c: LoadSceneScript and its steps. No sector, bank or address is named here: the steps come from data/, and the
 * places the reads land from data/system_tables.h.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "system/overlay.h"
#include "system/scene.h"
#include "video/video.h"

#define STEPS_MAX 64
#define LIST_BYTES_MAX 160              /* room for the call table's list: ten entries of seven bytes and its end */
#define WINDOW_BASE (32u * 1024u)             /* the first window's address, which the original's pointers into the scene hold */
#define TILE_COPY_BYTES (5u * 1024u)
#define SCENE_OVERLAY_BANK 4            /* the bank the tile copy goes to (SceneCopyTo's window is mapped to it) */
#define TILE_COPY_WINDOW 2              /* and comes from the third window (SceneCopyFrom) */
/* The pointer offsets the original gave SceneCallOverlay (disc_load.c:21), and the scene numbers whose op $82 picks
   another (scene_call_offset, disc_load.c:925). */
#define CALL_FIRST 0
#define CALL_ONE 2
#define CALL_SECOND 4
#define CALL_OTHER 0x10

static uint8_t bank_ram[DATA_BANKS][BANK_BYTES];   /* the game's RAM banks the scenes read into, by bank number */
static uint8_t window_bank[SCENE_WINDOWS];      /* the banks the last mapping step put at the three windows */
static uint8_t number;
static SceneStep steps[STEPS_MAX];
static unsigned step_count;
static unsigned step_at;                /* the step the load has reached (a wait inside a call keeps it) */
static uint8_t part;                   /* which of op $80's two calls a wait is in */
static uint8_t loading;                 /* 1 while a load runs, so a waiting call resumes rather than begins again */

const uint8_t *scene_window(unsigned index)
{
    return bank_ram[window_bank[index % SCENE_WINDOWS] % DATA_BANKS];
}

const uint8_t *data_bank(uint8_t bank)
{
    return bank_ram[bank % DATA_BANKS];
}

uint8_t scene_number(void)
{
    return number;
}

/*
 *  0049:100 SceneCallOverlay
 * WHAT IT DOES: The loader's call for the scenes the table has no entry for: the overlay mapped by the scene's bank 4 (the
 * VRAM list runner's) runs the VRAM list whose pointer the call table gives, which lies in the kernel's own bytes: ten
 * copies that put the title's tiles and the other graphics every scene shares into video memory. Run here, at the op's
 * place in the scene's list (after its first reads, before its later ones), with the banks as they stand then.
 */
static void run_kernel_list(uint16_t pointer)
{
    static uint8_t list[LIST_BYTES_MAX];

    if (kernel_bytes(pointer, list, sizeof list) == 0)
        return;
    vram_list_run(list);
}

static unsigned call_offset_by_scene(uint8_t scene)
{
    static const struct { uint8_t scene; uint8_t offset; } cases[] = {
        { 0x02, 0x0C }, { 0x58, 0x0C }, { 0x5A, 0x0C }, { 0x5C, 0x0C },
        { 0x0E, 0x06 }, { 0x0C, 0x0A }, { 0x0A, 0x08 }, { 0x08, 0x0E }
    };

    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++)
        if (scene == cases[i].scene)
            return cases[i].offset;
    return CALL_OTHER;
}

static void read_step(const SceneStep *step)
{
    static uint8_t bytes[SCENE_IMAGE_BYTES];
    uint32_t at = scene_read_offset(step->destination);
    uint32_t got;

    if (at == UINT32_MAX) {
        fprintf(stderr, "rondo: scene %u reads to a place outside its windows (op %u)\n", (unsigned)number,
                (unsigned)step->destination);
        return;
    }
    got = scene_read(step, bytes, SCENE_IMAGE_BYTES - at);
    if (getenv("RONDO_DEV_TRACE")) {          /* a development aid: what each read put where */
        unsigned set = 0;

        for (uint32_t i = 0; i < got; i++)
            set += bytes[i] != 0;
        fprintf(stderr, "trace: scene %u read op %u: %u bytes, %u non-zero, windows (banks) %u %u %u, at %u\n", (unsigned)number,
                (unsigned)step->destination, (unsigned)got, set, (unsigned)window_bank[0], (unsigned)window_bank[1],
                (unsigned)window_bank[2], (unsigned)at);
    }
    for (uint32_t i = 0; i < got; i++) {          /* the windows follow one another: 8 KB each, by the bank each maps */
        uint32_t place = at + i;

        bank_ram[window_bank[place / BANK_BYTES] % DATA_BANKS][place % BANK_BYTES] = bytes[i];
    }
}

/*
 * @routine 0048:7D8 LoadSceneScript
 * @routine 0049:0B1 SceneReadSectors
 * @routine 0049:100 SceneCallOverlay
 * WHAT IT DOES: Loads a scene: runs its list of steps, which read sectors from the disc into the scene's image, copy
 * its tiles, and call the scene's overlay, until the list ends.
 * HOW: The steps are the scene's op list as data/ reads it. A read is done when it returns (there is no drive); the
 * bank-mapping step is nothing; the calls go to the scene's own code (scene_overlay_call), which can wait, and the load
 * goes on from the step it was at. Once the reads have run the scene's overlay is the one the frame calls
 * (overlay_set), as the original's banks were mapped by then.
 */
WaitRun scene_load(uint8_t scene)
{
    if (!loading) {
        const Overlay *entries;

        number = scene;
        step_count = scene < SCENES ? scene_steps(scene, steps, STEPS_MAX) : 0;
        if (step_count > STEPS_MAX)
            step_count = STEPS_MAX;
        step_at = 0;
        part = 0;
        loading = 1;
        entries = scene_overlay_entries(scene);
        if (entries)
            overlay_set(entries);               /* a scene whose code is not the frame's (the original mapped fixed banks for the frame) keeps the overlay set */
    }
    while (step_at < step_count) {
        const SceneStep *step = &steps[step_at];
        WaitRun run;
        unsigned offset;

        switch (step->kind) {
        case SCENE_STEP_MAP_BANKS:
            (void)scene_step_banks(number, step_at, window_bank);
            break;
        case SCENE_STEP_READ:
            read_step(step);
            break;
        case SCENE_STEP_COPY_TILES:
            memcpy(bank_ram[SCENE_OVERLAY_BANK], bank_ram[window_bank[TILE_COPY_WINDOW] % DATA_BANKS], TILE_COPY_BYTES);
            break;
        case SCENE_STEP_CALL_TWO:               /* op $80: the first call, then the second */
            if (part == 0) {
                run = scene_overlay_call(number, CALL_FIRST);
                if (run == WAIT_ON)
                    return WAIT_ON;
                part = 1;
            }
            run = scene_overlay_call(number, CALL_SECOND);
            if (run == WAIT_ON)
                return WAIT_ON;
            part = 0;
            break;
        case SCENE_STEP_CALL_BY_SCENE:          /* op $82 */
            offset = call_offset_by_scene(number);
            if (offset == CALL_OTHER) {
                run_kernel_list(scene_call_pointer(offset));
                break;
            }
            run = scene_overlay_call(number, offset);
            if (run == WAIT_ON)
                return WAIT_ON;
            break;
        case SCENE_STEP_CALL_ONE:               /* op $83 */
            run = scene_overlay_call(number, CALL_ONE);
            if (run == WAIT_ON)
                return WAIT_ON;
            break;
        }
        step_at++;
    }
    loading = 0;
    return WAIT_DONE;
}

const uint8_t *scene_at(uint16_t address)
{
    unsigned place;

    if (address < WINDOW_BASE || address - WINDOW_BASE >= SCENE_WINDOWS * BANK_BYTES)
        return 0;
    place = address - WINDOW_BASE;
    return bank_ram[window_bank[place / BANK_BYTES] % DATA_BANKS] + place % BANK_BYTES;
}
