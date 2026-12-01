/*
 * overlay.c: the front end's overlays as the kernel's frame and the scene loader see them (system/overlay.h): which
 * entries a scene's code has, and the call the loader makes of it.
 */
#include <stdint.h>

#include "menu/menu.h"
#include "menu/menu_internal.h"
#include "data/menu_tables.h"
#include "data/system_tables.h"
#include "system/overlay.h"
#include "video/video.h"

enum { SCENE_MENU_A = 4, SCENE_MENU_B = 6, CALL_GRAPHICS = 0x10 };              /* the scene whose first read is the title and attract overlay */

/*
 * @routine 00C1:000 TitleEntry
 * @routine 00C1:003 TitleScreenEntry
 * @routine 00C1:006 AttractEntry
 * @routine 00C1:009 SceneObjectsEntry
 * WHAT IT DOES: The title overlay's four entries: the title's frame, the screen set-up's, the attract scene's and the
 * scene objects'.
 * @routine 00C5:003 VecEffectStep00C5
 * @routine 00C5:000 VecRunListChannels00C5
 * NOTE: the calls the kernel's frame makes each update before the mode are the code of the overlay's second bank
 * (the palette effects, then the list channels); the stage's object run after the mode is stage 6's, none here.
 */
static const Overlay title_overlay = {
    { title_frame, title_screen_frame, attract_frame, scene_objects_frame },
    { effects_frame, list_channels_frame, 0 }
};

const Overlay *scene_overlay_entries(uint8_t scene)
{
    return scene == SCENE_MENU_A ? &title_overlay : 0;
}

/*
 * @routine 0049:100 SceneCallOverlay
 * WHAT IT DOES: The loader's call of the scene overlay's entry 2 with a pointer from the scene call table. The title
 * overlay's second bank has at that entry a jump to the video-memory list runner: the call runs the list the pointer
 * names, which for the menu's second scene (offset $10, after its first three reads) copies the title's graphics to
 * video memory. Other scenes' calls are not converted.
 * WAITS: no.
 */
WaitRun scene_overlay_call(uint8_t scene, unsigned offset)
{
    if (scene == SCENE_MENU_B && offset == CALL_GRAPHICS)
        vram_list_run(menu_kernel_list(scene_call_pointer(offset)));
    else
        menu_unconverted("a scene overlay call (SceneCallOverlay) of a scene past the menu's");
    return WAIT_DONE;
}
