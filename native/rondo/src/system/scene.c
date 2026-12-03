/*
 * scene.c: LoadSceneScript and its steps. No sector, bank or address is named here: the steps come from data/, which also
 * performs each read and copy into the game's loaded memory.
 */
#include "data/data.h"
#include "system/overlay.h"
#include "system/scene.h"
#include "video/video.h"

#define STEPS_MAX 64
/* The pointer offsets the original gave SceneCallOverlay (disc_load.c:21), and the scene numbers whose op $82 picks
   another (scene_call_offset, disc_load.c:925). */
#define CALL_FIRST 0
#define CALL_ONE 2
#define CALL_SECOND 4
#define CALL_OTHER 0x10

static uint8_t number;
static SceneStep steps[STEPS_MAX];
static unsigned step_count;
static unsigned step_at;                /* the step the load has reached (a wait inside a call keeps it) */
static uint8_t loading;                 /* 1 while a load runs, so a waiting call resumes rather than begins again */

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
static void run_call_list(unsigned offset)
{
    vram_list_run(scene_call_list(offset));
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
            scene_map_banks(number, step_at);
            break;
        case SCENE_STEP_READ:
            scene_read_step(number, step);
            break;
        case SCENE_STEP_COPY_TILES:
            scene_copy_tiles();
            break;
        case SCENE_STEP_CALL_TWO:               /* op $80: the first call, then the second */
            run_call_list(CALL_FIRST);          /* both lists lie in the kernel: SceneCallOverlay runs the VRAM list runner with them */
            run_call_list(CALL_SECOND);
            break;
        case SCENE_STEP_CALL_BY_SCENE:          /* op $82 */
            offset = call_offset_by_scene(number);
            if (offset == CALL_OTHER) {
                run_call_list(offset);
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

