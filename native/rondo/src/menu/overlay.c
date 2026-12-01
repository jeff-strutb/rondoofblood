/*
 * overlay.c: the front end's overlays as the kernel's frame and the scene loader see them (system/overlay.h): which
 * entries a scene's code has, and the call the loader makes of it.
 */
#include <stdint.h>

#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "system/overlay.h"

enum { SCENE_MENU_A = 4 };              /* the scene whose first read is the title and attract overlay */

/*
 * @routine 00C1:000 TitleEntry
 * @routine 00C1:003 TitleScreenEntry
 * @routine 00C1:006 AttractEntry
 * @routine 00C1:009 SceneObjectsEntry
 * WHAT IT DOES: The title overlay's four entries: the title's frame, the screen set-up's, the attract scene's and the
 * scene objects'.
 * NOTE: the kernel's frame also calls two entries of the scene's *other* half (the palette effects and the list
 * channels, effects_frame and list_channels_frame in menu.h): in the original those are the code of the overlay's
 * second bank, entered at the same addresses. They are not entries of this table.
 */
static const Overlay title_overlay = {
    { title_frame, title_screen_frame, attract_frame, scene_objects_frame }
};

const Overlay *scene_overlay_entries(uint8_t scene)
{
    return scene == SCENE_MENU_A ? &title_overlay : 0;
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
