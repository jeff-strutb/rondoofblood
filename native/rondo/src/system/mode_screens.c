/*
 * mode_screens.c: the modes after play (system/mode_screens.h): the continue screen's mode (7), the wait before the game
 * over's return to the title (8), the screens between stages (9) and the ending (10). Each runs the frame of the overlay of
 * its mode until the overlay says it is done, and then does what follows.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio.h"
#include "data/data.h"
#include "system/dev_state.h"
#include "system/mode.h"
#include "system/mode_screens.h"
#include "system/overlay.h"
#include "system/reset.h"
#include "system/save.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"

#define SCENE_COMMON 5
#define EVENT_CONTINUE 0x10
#define STAGE_TITLE_BACK STAGE_BOSS
#define STAGE_RETRY_FROM STAGE_ID(1, true, false, true)             /* $43 */
#define STAGE_RETRY_TO STAGE_ID(1, false, false, true)              /* $42 */
#define CONTINUES_MOST 999
#define CONTINUE_TO_TITLE 1
#define CHOICE_OTHER_CHARACTER 2
#define SCREEN_FIELD_95 5
#define SCREEN_START 3
#define SCREEN_FLAGS_8E 1
#define OVERLAY_FRAME 0
#define SCREEN_TITLE 3                  /* the paths of ModeScreen, as its resume points */
#define SCREEN_BONUS 4
#define SCREEN_STAGE 5

/* The slot in use. A slot number past SAVE_SLOTS (3, state.h) stops the run: the original's file has those three slots and no wrap. */
static SaveSlot *slot_in_use(void)
{
    if (!g.save_slot.chosen || g.save_slot.index >= SAVE_SLOTS) {
        fprintf(stderr, "rondo: mode_screens: save slot %d is not one of the %u slots\n", g.save_slot.chosen ? (int)g.save_slot.index : -1, (unsigned)SAVE_SLOTS);
        exit(1);
    }
    return &g.save_file.slots[g.save_slot.index];
}

/* The continue screen's frame (menu/continue_screen.c): one call a frame, g.mode_done set when it is done. */
WaitRun continue_screen_frame(void);

/*
 * @routine 0045:34E ModeDead
 * WHAT IT DOES: Mode 7: the continue screen's frame. Then counts a continue used (a number, held at 999), saves, and goes back into
 * the stage, or at the last continue to the title. A stage with bit 7 set restarts from the stage asked for.
 * WAITS: yes, through the continue screen, the game's reset, the way back to the title and the stage's entry.
 */
WaitRun mode_dead(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        run = continue_screen_frame();
        if (run == WAIT_ON)
            return run;
        if (g.mode_done == 0)
            return WAIT_DONE;
        g.continues++;                                   /* the continues used, a number: one more, held at 999 (the original's third digit stopped at 9) */
        if (g.continues > CONTINUES_MOST)
            g.continues = CONTINUES_MOST;
        if (g.save_slot.chosen)
            (void)save_score();
        if (g.continue_choice == CONTINUE_TO_TITLE) {
            at = 1;
        } else {
            StageId stage = g.stage;

            if (g.continue_choice != 0)
                g.character ^= 0x01;
            if (stage.secret) {
                stage = g.stage_requested;              /* the request, less its secret flag (the restart flag stays as it was) */
                stage.secret = false;
            }
            stage.restart = true;
            g.stage = stage;
            score_reset();
            if (stage_equal(g.stage, STAGE_RETRY_FROM))
                g.stage = STAGE_RETRY_TO;
            mode_set(MODE_STAGE_LOAD);
            at = 3;
        }
    }
    if (at == 1) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    if (at == 2) {
        run = mode_back_to_title();
        if (run == WAIT_ON)
            return run;
        at = 0;
        return WAIT_DONE;
    }
    run = stage_enter();                /* StageEnterNext (0045:1F0): StageEnter, ResetScoreCounters, NextGameMode */
    if (run == WAIT_ON)
        return run;
    score_reset();
    (void)mode_next();                  /* mode 4, set above, on to the stage's mode */
    at = 0;
    return WAIT_DONE;
}

/*
 * @routine 0045:432 ModeGameOverWait
 * WHAT IT DOES: Mode 8: waits out the wait timer, stops the sound, and goes back to the title; with the continue event, to the
 * stage's load from the start.
 * WAITS: yes, through the way back to the title.
 */
WaitRun mode_game_over_wait(void)
{
    static bool going;
    STATE_KEEP_LOCAL(going);
    static bool restart;
    STATE_KEEP_LOCAL(restart);
    WaitRun run;

    if (!going) {
        if (--g.wait_timer[0] != 0)
            return WAIT_DONE;
        sound_stop_all();
        restart = (g.mode_events & EVENT_CONTINUE) != 0;
        g.mode_events &= (uint8_t)~EVENT_CONTINUE;
        going = true;
    }
    run = mode_back_to_title();
    if (run == WAIT_ON)
        return run;
    going = false;
    if (restart) {
        g.character = 0;
        g.mode_step = 0;
        mode_set(MODE_STAGE_LOAD);
    }
    return WAIT_DONE;
}

/*
 * @routine 0045:44E ModeScreen
 * WHAT IT DOES: Mode 9: a screen's frame between stages, then what follows it: back to the title from stage $10; from the
 * bonus stage the save's flag and the next stage; otherwise the stage's load again with the player's stock restored.
 * WAITS: yes, through the game's reset and the loads.
 */
WaitRun mode_screen(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        run = overlay_entry(OVERLAY_FRAME);
        if (run == WAIT_ON)
            return run;
        if (g.mode_done == 0)
            return WAIT_DONE;
        at = 1;
    }
    if (at == 1) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    if (at == 2) {
        run = scene_load(SCENE_COMMON);
        if (run == WAIT_ON)
            return run;
        if (stage_equal(g.stage, STAGE_TITLE_BACK)) {
            at = SCREEN_TITLE;
        } else if (stage_equal(g.stage, STAGE_BONUS)) {
            if (g.save_slot.chosen) {
                (void)save_read();
                slot_in_use()->bonus_seen = 1;
                (void)save_write();
            }
            at = SCREEN_BONUS;
        } else {
            at = SCREEN_STAGE;
        }
    }
    if (at == SCREEN_TITLE) {
        run = mode_back_to_title();
        if (run == WAIT_ON)
            return run;
        at = 0;
        return WAIT_DONE;
    }
    if (at == SCREEN_BONUS) {
        /* StageClearedNext: the stage entered and marked reached, the stage's mode (or the title's when there is none). */
        run = mode_stage_cleared();
        if (run == WAIT_ON)
            return run;
        at = 0;
        return WAIT_DONE;
    }
    run = stage_load();
    if (run == WAIT_ON)
        return run;
    g.health_shown = 0;
    g.hearts_shown = SCREEN_FIELD_95;
    g.stage_start = SCREEN_START;
    g.stage_flags = SCREEN_FLAGS_8E;
    g.section_entry = g.entry_after_screen;
    mode_set(MODE_STAGE);
    at = 0;
    return WAIT_DONE;
}

/*
 * @routine 0045:49A ModeEnding
 * WHAT IT DOES: Mode 10: the ending's frame, then the stage in g.stage: the game's reset, the common scene, the stage
 * entered, the score reset, the stage mode.
 * WAITS: yes, through the game's reset and the loads.
 */
WaitRun mode_ending(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        run = overlay_entry(OVERLAY_FRAME);
        if (run == WAIT_ON)
            return run;
        if (g.mode_done == 0)
            return WAIT_DONE;
        g.game_running = 0;
        at = 1;
    }
    if (at == 1) {
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    if (at == 2) {
        run = scene_load(SCENE_COMMON);
        if (run == WAIT_ON)
            return run;
        at = 3;
    }
    run = stage_enter();
    if (run == WAIT_ON)
        return run;
    score_reset();
    mode_set(MODE_STAGE);
    at = 0;
    return WAIT_DONE;
}
