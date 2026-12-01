/*
 * scene.c: LoadSceneScript and its steps. No sector, bank or address is named here: the steps come from data/, and the
 * places the reads land from data/system_tables.h.
 */
#include <stdio.h>
#include <string.h>

#include "data/data.h"
#include "system/overlay.h"
#include "system/scene.h"

#define STEPS_MAX 64
#define TILE_COPY_BYTES 0x1400u
#define TILE_COPY_FROM 0x4000u          /* the image offsets of SceneCopyFrom and SceneCopyTo, less the image's first address */
#define TILE_COPY_TO 0x2000u
/* The pointer offsets the original gave SceneCallOverlay (disc_load.c:21), and the scene numbers whose op $82 picks
   another (scene_call_offset, disc_load.c:925). */
#define CALL_FIRST 0
#define CALL_ONE 2
#define CALL_SECOND 4
#define CALL_OTHER 0x10

static uint8_t image[SCENE_IMAGE_BYTES];
static uint8_t number;
static SceneStep steps[STEPS_MAX];
static unsigned step_count;
static unsigned step_at;                /* the step the load has reached (a wait inside a call keeps it) */
static uint8_t part;                   /* which of op $80's two calls a wait is in */
static uint8_t loading;                 /* 1 while a load runs, so a waiting call resumes rather than begins again */

const uint8_t *scene_image(void)
{
    return image;
}

uint8_t scene_number(void)
{
    return number;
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
    uint32_t at = scene_read_offset(step->destination);
    uint32_t got;

    if (at == UINT32_MAX) {
        fprintf(stderr, "rondo: scene %u reads to a place outside the scene image (op %u)\n", (unsigned)number,
                (unsigned)step->destination);
        return;
    }
    got = scene_read(step, image + at, SCENE_IMAGE_BYTES - at);
    (void)got;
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
        number = scene;
        step_count = scene < SCENES ? scene_steps(scene, steps, STEPS_MAX) : 0;
        if (step_count > STEPS_MAX)
            step_count = STEPS_MAX;
        step_at = 0;
        part = 0;
        loading = 1;
        overlay_set(scene_overlay_entries(scene));
    }
    while (step_at < step_count) {
        const SceneStep *step = &steps[step_at];
        WaitRun run;

        switch (step->kind) {
        case SCENE_STEP_MAP_BANKS:
            break;
        case SCENE_STEP_READ:
            read_step(step);
            break;
        case SCENE_STEP_COPY_TILES:
            memmove(image + TILE_COPY_TO, image + TILE_COPY_FROM, TILE_COPY_BYTES);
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
            run = scene_overlay_call(number, call_offset_by_scene(number));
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
