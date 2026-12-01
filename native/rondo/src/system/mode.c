/*
 * mode.c: the game's modes (src/rondo/system/game_mode.c). The modes on the way to the title are converted here: the
 * boot (the opening scene's frame), the logo, the title and its demo loop. The modes of play and after (stage load,
 * stage, cleared, dead, game over, screen, ending) are stage 6's and 7's: each prints its name once and does nothing.
 */
#include <stdbool.h>
#include <stdio.h>

#include "audio/audio.h"
#include "data/system_tables.h"
#include "system/mode.h"
#include "system/overlay.h"
#include "system/pad.h"
#include "system/reset.h"
#include "system/scene.h"
#include "system/state.h"
#include "video/video.h"

#define SCENE_COMMON 5
#define SCENE_SCREENS_A 7
#define SCENE_SCREENS_B 8
#define SCENE_SCREENS_C 9
#define BOOT_DISPLAY_DELAY 4
#define BOOT_SUB_MODE 3
#define CHARACTER_NONE 0xFF
#define GAME_OVER_WAIT 0x40
#define STOCK_AT_START 3
#define CD_FADE_OUT 0x0C
#define STAGES_ATTRACT 5
#define DONE_NEGATIVE 0x80

/* wanted from stage 6 (system/stage_load.c StageEnter, :75): a stand-in in system/standins.c prints its name once. */
WaitRun stage_enter(void);

void mode_set(uint8_t mode)
{
    g.game_mode = mode;
    g.mode_done = 0;
    g.game_sub_mode = 0;
    g.sub_step = 0;
}

uint8_t mode_next(void)
{
    uint8_t mode = (uint8_t)(g.game_mode + 1);

    mode_set(mode);
    return mode;
}

uint8_t sub_mode_next(void)
{
    g.game_sub_mode++;
    g.sub_step = 0;
    return g.game_sub_mode;
}

void score_reset(void)
{
    g.score_add[0] = 0;
    g.score_add[1] = 0;
    g.score[0] = 0;
    g.score[1] = 0;
    g.score[2] = 0;
    g.stock = STOCK_AT_START;
    g.stage_field_93 = 0;
}

/*
 * @routine 0045:124 ModeBoot
 * WHAT IT DOES: Mode 0: the boot overlay's frame, then the display off, the screen size set and on to the title; a
 * negative zModeDone goes on to the title's sub-mode 3.
 * WAITS: yes, for the blank (display off): the frame after the overlay's says done is the wait's.
 */
static WaitRun mode_boot(void)
{
    static uint8_t at;
    static uint8_t answer;

    if (at == 0) {
        WaitRun run = overlay_frame(0);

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
    g.display_delay = BOOT_DISPLAY_DELAY;           /* and ex_scrsiz(5): the 64 x 64 map, which video.h's map is */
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
    WaitRun run = overlay_frame(1);

    if (run == WAIT_ON)
        return run;
    if (g.mode_done != 0) {
        g.stage_field_80 = 0;
        mode_set(MODE_STAGE_LOAD);
    }
    return WAIT_DONE;
}

/* The title's three scenes and the fixed ADPCM, as two paths load them (load_screens, game_mode.c:196). */
static WaitRun load_screens(void)
{
    static uint8_t at;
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
    static uint8_t path;                /* 0 the frame, 1 the other entry, 2 the title's scenes, 3 the demo */
    WaitRun run;

    switch (at) {
    case 0:
        run = overlay_frame(2);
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
        run = overlay_frame(3);
        if (run == WAIT_ON)
            return run;
        at = 0;
        return WAIT_DONE;
    }
    if (path == 2) {
        run = load_screens();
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
    WaitRun run;

    if (at == 0) {
        if ((pad_pressed(0) & PAD_RUN) == 0) {
            run = overlay_frame(0);
            if (run == WAIT_ON)
                return run;
            if (g.mode_done == 0)
                return WAIT_DONE;
        }
        g.game_running = 0;
        sound_fade_music();
        music_fade(CD_FADE_OUT);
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

/* A mode of play or after: not converted yet (stages 6 and 7). */
static WaitRun mode_play(const char *name)
{
    static uint32_t seen;
    unsigned mode = g.game_mode % 32;

    if (!(seen >> mode & 1u)) {
        seen |= 1u << mode;
        fprintf(stderr, "rondo: %s is not converted yet (stage 6 or 7): the mode does nothing\n", name);
    }
    return WAIT_DONE;
}

static WaitRun mode_stage_load(void) { return mode_play("ModeStageLoad"); }
static WaitRun mode_stage(void) { return mode_play("ModeStage"); }
static WaitRun mode_stage_cleared(void) { return mode_play("ModeStageCleared"); }
static WaitRun mode_dead(void) { return mode_play("ModeDead"); }
static WaitRun mode_game_over_wait(void) { return mode_play("ModeGameOverWait"); }
static WaitRun mode_screen(void) { return mode_play("ModeScreen"); }
static WaitRun mode_ending(void) { return mode_play("ModeEnding"); }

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
    static uint8_t mode;
    WaitRun run;

    if (!running) {
        g.frame_tick++;
        mode = g.game_mode;
        running = true;
    }
    if (mode >= GAME_MODES) {
        static bool said;

        if (!said)
            fprintf(stderr, "rondo: game mode %u is past the dispatch table\n", (unsigned)mode);
        said = true;
        running = false;
        return WAIT_DONE;
    }
    run = handlers[mode]();
    if (run == WAIT_ON)
        return run;
    running = false;
    return WAIT_DONE;
}
