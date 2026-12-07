/*
 * mode.c: the game's modes (src/rondo/system/game_mode.c): the boot (the opening scene's frame), the logo, the title and its
 * demo loop here; the modes of play and after (stage load, stage, cleared, dead, game over, screen, ending) through mode_run's table,
 * their handlers in stage_modes.c and mode_screens.c.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/system_tables.h"
#include "system/dev_state.h"
#include "system/mode.h"
#include "system/mode_screens.h"
#include "system/overlay.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"
#include "video/video.h"

#define SCENE_COMMON 5
#define SCENE_SCREENS_A 7
#define SCENE_SCREENS_B 8
#define SCENE_SCREENS_C 9
#define BOOT_DISPLAY_DELAY 4
#define BOOT_SUB_MODE 3
#define BOOT_MAP_COLUMNS 64             /* the map the boot mode leaves: 64 x 64 */
#define BOOT_MAP_ROWS 64
#define CHARACTER_NONE 0xFF
#define GAME_OVER_WAIT 0x40
#define STAGES_ATTRACT 5
#define DONE_NEGATIVE 0x80

/*
 * @routine 0045:124 ModeBoot
 * WHAT IT DOES: Mode 0: the boot overlay's frame, then the display off, the screen size set and on to the title; a
 * negative zModeDone goes on to the title's sub-mode 3.
 * WAITS: yes, for the blank (display off): the frame after the overlay's says done is the wait's.
 */
static WaitRun mode_boot(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    static uint8_t answer;
    STATE_KEEP_LOCAL(answer);

    if (at == 0) {
        WaitRun run = overlay_entry(0);

        if (run == WAIT_ON)
            return run;
        if (g.mode_done == 0)
            return WAIT_DONE;
        answer = g.mode_done;
        display_off();
        at = 1;
        return wait_frames(1);
    }
    at = 0;
    g.display_delay = BOOT_DISPLAY_DELAY;
    map_size_set(BOOT_MAP_COLUMNS, BOOT_MAP_ROWS);  /* ex_scrsiz(5): the 64 x 64 map */
    g.stage = 0;
    g.character_loaded = CHARACTER_NONE;
    g.character = 0;
    mode_set(MODE_TITLE);
    if (answer & DONE_NEGATIVE)
        g.game_sub_mode = BOOT_SUB_MODE;
    return WAIT_DONE;
}

/*
 * @routine 0045:14F ModeLogo
 * WHAT IT DOES: Mode 1: the overlay's frame at its second entry, then the stage's load.
 */
static WaitRun mode_logo(void)
{
    WaitRun run = overlay_entry(1);

    if (run == WAIT_ON)
        return run;
    if (g.mode_done != 0) {
        g.mode_step = 0;
        mode_set(MODE_STAGE_LOAD);
    }
    return WAIT_DONE;
}

/* The title's three scenes and the fixed ADPCM, as two paths load them (load_screens, game_mode.c:196). */
WaitRun screens_load(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    static const uint8_t scenes[] = { SCENE_SCREENS_A, SCENE_SCREENS_B, SCENE_SCREENS_C };
    WaitRun run;

    if (at == 0) {
        g.music_wanted = 0;
        at = 1;
    }
    if (at == 1) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    while (at >= 2 && at < 2 + sizeof scenes) {
        run = scene_load(scenes[at - 2]);
        if (run == WAIT_ON)
            return run;
        at++;
    }
    adpcm_load_fixed();
    at = 0;
    return WAIT_DONE;
}

/*
 * @routine 0045:15E ModeAttract
 * WHAT IT DOES: Mode 2: the title's frame. The overlay's answer picks what comes next: zero runs the overlay's other
 * entry; positive restarts the attract's load; negative starts the next demo stage, or on the first pass loads the
 * title's scenes.
 * WAITS: through the loads it calls (ResetGameState's waits, the scene overlay's calls).
 */
static WaitRun mode_attract(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    static uint8_t path;                /* 0 the frame, 1 the other entry, 2 the title's scenes, 3 the demo */
    STATE_KEEP_LOCAL(path);
    WaitRun run;

    switch (at) {
    case 0:
        run = overlay_entry(2);
        if (run == WAIT_ON)
            return run;
        if (!(g.mode_done & DONE_NEGATIVE)) {
            if (g.mode_done == 0) {
                at = 1;
                break;
            }
            mode_set(MODE_ATTRACT_LOAD);
            return WAIT_DONE;
        }
        path = g.attract_step == 0 ? 2 : 3;
        if (path == 2)
            g.attract_step++;
        at = 2;
        break;
    default:
        break;
    }
    if (at == 1) {                      /* the tail jump to the overlay's entry 3 */
        run = overlay_entry(3);
        if (run == WAIT_ON)
            return run;
        at = 0;
        return WAIT_DONE;
    }
    if (path == 2) {
        run = screens_load();
        if (run == WAIT_ON)
            return run;
        (void)mode_next();
        at = 0;
        return WAIT_DONE;
    }
    /* the demo: the common scene, then the stage the step names (stage 6's StageEnter) */
    if (at == 2) {
        score_reset();
        g.character = 0;
        at = 3;
    }
    if (at == 3) {
        run = scene_load(SCENE_COMMON);
        if (run == WAIT_ON)
            return run;
        g.stage = attract_stage(g.attract_step);
        at = 4;
    }
    run = stage_enter();
    if (run == WAIT_ON)
        return run;
    g.attract_step++;
    if (g.attract_step == STAGES_ATTRACT)
        g.attract_step = 0;
    g.game_running++;
    (void)mode_next();
    at = 0;
    return WAIT_DONE;
}

/*
 * @routine 0045:1B6 ModeAttractPlay
 * WHAT IT DOES: Mode 3: a demo's title frames; Run or the overlay's end stops the demo, fades the CD and goes to mode 8.
 */
static WaitRun mode_attract_play(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        if ((pad_pressed(0) & PAD_RUN) == 0) {
            run = overlay_entry(0);
            if (run == WAIT_ON)
                return run;
            if (g.mode_done == 0)
                return WAIT_DONE;
        }
        g.game_running = 0;
        sound_fade_music();
        music_fade(MUSIC_FADE_CD_SHORT);
        g.wait_timer[0] = GAME_OVER_WAIT;
        at = 1;
    }
    run = game_reset();
    if (run == WAIT_ON)
        return run;
    at = 0;
    mode_set(MODE_GAME_OVER);
    return WAIT_DONE;
}


/*
 * @routine 0045:105 FrameModeDispatch
 * WHAT IT DOES: Runs this frame's game mode.
 * HOW: Counts g.frame_tick, then calls the handler of g.game_mode (the original's GameModeHandlers has eleven; the
 * game's own modes never pass them). A handler that waits is called again when the wait has run out, without the count
 * or the choice of mode again: the mode the wait began in is the one that goes on.
 */
WaitRun mode_run(void)
{
    static WaitRun (*const handlers[GAME_MODES])(void) = {
        mode_boot, mode_logo, mode_attract, mode_attract_play, mode_stage_load, mode_stage, mode_stage_cleared,
        mode_dead, mode_game_over_wait, mode_screen, mode_ending
    };
    static bool running;
    STATE_KEEP_LOCAL(running);
    static uint8_t mode;
    STATE_KEEP_LOCAL(mode);
    WaitRun run;

    if (!running) {
        g.frame_tick++;
        mode = g.game_mode;
        running = true;
    }
    if (mode >= GAME_MODES) {
        /* GameModeHandlers ($510E, game_mode.c FrameModeDispatch) has 11 words, $5124 $514F $515E $51B6 $51DD $5265 $52FE $534E $5432
           $544E $549A; the words after it, $0020 and $A580, are the first bytes of ModeBoot's code, not a mode */
        fprintf(stderr, "rondo: mode_run: game mode %u is past the dispatch table's %u modes\n", (unsigned)mode, (unsigned)GAME_MODES);
        exit(1);
    }
    run = handlers[mode]();
    if (run == WAIT_ON)
        return run;
    running = false;
    return WAIT_DONE;
}
