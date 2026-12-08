/*
 * start.c: KernelStart (src/rondo/system/interrupt.c:363). The boot program, the loader, the card's version check and
 * the interrupt vectors are not converted (BOOT.md section 1): what is left is what the kernel did to start the game.
 */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "audio/audio.h"
#include "system/dev_start.h"
#include "system/frame.h"
#include "system/mode.h"
#include "system/scene.h"
#include "system/start.h"
#include "system/state.h"
#include "video/video.h"

#define SCENE_MENU_A 4
#define SCENE_MENU_B 6
#define ADPCM_MENU 0x24
#define MUSIC_NONE 0xFF
#define SCREEN_ROWS_AT_START 240u       /* ex_scrmod's 32 columns by 30 rows */
#define DISPLAY_LINES_AT_START 225u     /* the display's lines once the kernel has set its height (the original's register value $E0, plus one) */
#define LOAD_PASSES_MAX 8

/* A scene loaded before the first frame: the original made these calls before it installed its interrupt, so none of
   their waits could run; they are called until done, and a load that still waits is reported. */
static void scene_load_at_start(uint8_t scene)
{
    for (unsigned pass = 0; pass < LOAD_PASSES_MAX; pass++)
        if (scene_load(scene) == WAIT_DONE)
            return;
    fprintf(stderr, "rondo: scene %u still waits at power-on\n", (unsigned)scene);
}

/*
 * @routine 0043:0F9 KernelStart
 * WHAT IT DOES: Where the loader lands: zeroes RAM, starts the System Card's pad and display services and the sound
 * driver, sets the display and first palette, loads the menu's two scenes and its ADPCM, installs the interrupts.
 * HOW: g, the video state and the sound driver zeroed as the original's RAM was; the screen 32 columns by 30 rows and its
 * height as the register the kernel wrote after it says; the display control's start values; the two scenes and the
 * menu ADPCM; the music asked for set to none. The interrupt vectors have no native form (the frame is update).
 */
void game_start(void)
{
    /* the original zeroed its RAM below the backup file and the menu only: the backup file and the menu's fields above it stay */
    SaveFile kept_file = g.save_file;
    uint8_t kept_menu[sizeof g - offsetof(State, menu_music_playing)];

    memcpy(kept_menu, (uint8_t *)&g + offsetof(State, menu_music_playing), sizeof kept_menu);
    memset(&g, 0, sizeof g);
    g.save_file = kept_file;
    memcpy((uint8_t *)&g + offsetof(State, menu_music_playing), kept_menu, sizeof kept_menu);
    video_reset();
    frame_reset();
    sound_reset();
    screen_mode_set(0);
    screen_rows_set(SCREEN_ROWS_AT_START);
    g.game_mode = MODE_BOOT;
    sound_init();
    display_reset();
    screen_rows_set(DISPLAY_LINES_AT_START);
    scene_load_at_start(SCENE_MENU_A);
    scene_load_at_start(SCENE_MENU_B);
    adpcm_load(ADPCM_MENU);
    g.music_wanted = MUSIC_NONE;
    g.idle_flag = 0;
    if (dev_start_enabled()) {                      /* RONDO_START_STAGE: past the opening, the title and the file menu, straight to the stage load */
        map_shape_set(MAP_SHAPE_BOARD);                       /* as the boot mode leaves it: ex_scrsiz(5), the 64 x 64 map */
        g.character_loaded = 0xFF;
        g.display_delay = 4;
        mode_set(MODE_STAGE_LOAD);
    }
}
