/*
 * scene.c: LoadSceneScript. No sector, bank or address is named here: a scene's load is its generated VRAM-list calls.
 */
#include "data/data.h"
#include "data/system_lists_tables.h"
#include "data/tally_tables.h"
#include "system/dev_state.h"
#include "system/overlay.h"
#include "system/scene.h"
#include "system/state.h"
#include "video/video.h"
#include "world/place.h"

static uint8_t number;
STATE_KEEP(number);

uint8_t scene_number(void)
{
    return number;
}

/*
 * @routine 0048:7D8 LoadSceneScript
 * @routine 0049:0B1 SceneReadSectors
 * @routine 0049:100 SceneCallOverlay
 * WHAT IT DOES: Loads a scene: the original ran its list of steps, which read sectors into the game's RAM banks, mapped banks,
 * copied tiles and called the overlay.
 * HOW: What the reads, the mappings and the copy put in the banks is generated at build time (tools/tablegen: every table the game
 * reads, in the context of the loads that wrote it), so here only the calls remain, in the order the steps made them (op $80 two,
 * $82 and $83 one each; SceneCallOverlay's $8006 runs the VRAM list, since no scene reads into bank 4 before a call): each runs
 * its VRAM list (data/scene_call_data.h), decoded with the banks as they stood at that call; a stage's third scene's by character. Nothing waits (there is no drive). The
 * scene's overlay is the one the frame calls from here (overlay_set), and the tables picked by the scene loaded are told.
 */
WaitRun scene_load(uint8_t scene)
{
    const Overlay *entries = scene_overlay_entries(scene);
    unsigned calls = scene_call_count(scene);

    number = scene;
    if (entries)
        overlay_set(entries);                   /* a scene whose code is not the frame's keeps the overlay set */
    for (unsigned call = 0; call < calls; call++)
        vram_pieces_run(scene_call(scene, g.character, call));
    sprite_tables_scene_loaded(number, g.character);   /* the sprite tables of the scene that wrote them */
    tally_scene_loaded(number);                         /* and the tally's glyph pictures */
    system_lists_scene_loaded(number);                  /* and the stage VRAM lists' bank $10 bytes */
    return WAIT_DONE;
}


/* What of this is a room's own (world/place.h). */
void scene_place_parts(void)
{
    place_part(&number, sizeof number);
}
