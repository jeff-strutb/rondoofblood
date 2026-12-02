/*
 * overlay.c: the front end's overlays as the kernel's frame and the scene loader see them (system/overlay.h): which
 * entries a scene's code has, and the call the loader makes of it.
 */
#include <stdint.h>

#include "menu/cutscene.h"
#include "menu/ending.h"
#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/overlay.h"

enum { SCENE_MENU_A = 4, SCENE_ENDING = 7 };              /* the scene whose first read is the title and attract overlay */

/*
 * @routine 00C1:000 TitleEntry
 * @routine 00C1:003 TitleScreenEntry
 * @routine 00C1:006 AttractEntry
 * @routine 00C1:009 SceneObjectsEntry
 * @routine 00C1:00C StageLoadVec800C_00C1 (file_menu.c)
 * WHAT IT DOES: The title overlay's four entries: the title's frame, the screen set-up's, the attract scene's and the
 * scene objects'.
 * @routine 00C5:003 VecEffectStep00C5
 * @routine 00C5:000 VecRunListChannels00C5
 * NOTE: the calls the kernel's frame makes each update before the mode are the code of the overlay's second bank
 * (the palette effects, then the list channels); the stage's object run after the mode is stage 6's, none here.
 */
static const Overlay title_overlay = {
    { title_frame, title_screen_frame, attract_frame, scene_objects_frame, stage_load_frame },
    { effects_frame, list_channels_frame, 0 }
};

const Overlay *scene_overlay_entries(uint8_t scene)
{
    if (scene == SCENE_MENU_A)
        return &title_overlay;
    if (scene == SCENE_ENDING)
        return ending_overlay(scene);
    return cutscene_overlay(scene);
}

/*
 * @routine 0049:100 SceneCallOverlay
 * WHAT IT DOES: The loader's call of the scene overlay's entry 2 with a pointer from the scene call table. The title
 * scene's list of steps makes no such call.
 */
WaitRun scene_overlay_call(uint8_t scene, unsigned offset)
{
    (void)offset;
    if (scene != SCENE_MENU_A)
        menu_unconverted("a scene overlay call (SceneCallOverlay) of a scene past the title's");
    return WAIT_DONE;
}
