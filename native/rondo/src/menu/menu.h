/*
 * menu.h: the front end's code (the scene overlay of the title and the opening) as the rest of the game calls it
 * (docs/rondo/native/BOOT.md section 6).
 *
 * The original ran this code as an overlay: four entries at its start, called once or twice a frame by the kernel's
 * frame interrupt and by the mode handlers. Here each entry is a function that runs one frame of its part. Each
 * wait of the original (a count of frames, or a wait for the video) is a state the routine keeps and returns from, so
 * every function here returns within the frame it is called.
 *
 * What a mode handler reads after a frame is g.mode_done and g.game_sub_mode, as the original's did.
 */
#ifndef RONDO_MENU_H
#define RONDO_MENU_H

#include <stdbool.h>
#include <stdint.h>

#include "system/wait.h"

/* @routine 00C1:000 TitleEntry (entry 0, $8000): one frame of the title (mode 0, and the demo's title, mode 3). */
WaitRun title_frame(void);
/* @routine 00C1:003 TitleScreenEntry (entry 1, $8003): one frame of the screen's setup (the logo mode, 1). */
WaitRun title_screen_frame(void);
/* @routine 00C1:006 AttractEntry (entry 2, $8006): one frame of the attract scene (the title mode, 2). */
WaitRun attract_frame(void);
/* @routine 00C1:009 SceneObjectsEntry (entry 3, $8009): one frame of the scene's objects. */
WaitRun scene_objects_frame(void);

/* @routine 00C1:00C StageLoadVec800C_00C1 (entry 4, $800C -> $91E2 FileMenuFrame): the file menu's frame (mode 4): file_menu.c and
   its pages (file_pages.c, name_entry.c, file_map.c, file_shop.c, file_notice.c). WAIT_ON while a reset waits. */
WaitRun stage_load_frame(void);

/*
 * The two calls the frame makes before the mode's own work, with the scene's effect and list code mapped (the
 * overlay's second half): @routine 00C5:003 VecEffectStep00C5 steps the palette effects (effects.c);
 * @routine 00C5:000 VecRunListChannels00C5 steps the list channels (list_channels.c).
 */
WaitRun effects_frame(void);
WaitRun list_channels_frame(void);

/* The private glyph buffers of the menus' text routines, read only, for the development record (system/dev_record.c): the bytes the
   original keeps at $3B40 and how many. */
const uint8_t *menu_title_glyph_buffer(unsigned *bytes);    /* glyph_objects.c: the title's glyph objects */
const uint8_t *menu_file_glyph_buffer(unsigned *bytes);     /* file_text.c: the file menu's text */
const uint8_t *menu_scene_glyph_buffer(unsigned *bytes);    /* scene_after_text.c: the cutscenes' text */

#endif
