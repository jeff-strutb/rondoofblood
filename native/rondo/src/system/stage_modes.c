/*
 * stage_modes.c: the game modes of play and after (src/rondo/system/game_mode.c): the stage's load (mode 4), the stage's
 * frame (5), the stage cleared (6), back to the title. The modes of death, game over, the screens and the ending are
 * in mode_screens.c.
 */
#include "audio/audio.h"
#include "data/data.h"
#include "data/system_tables.h"
#include "system/channels.h"
#include "system/dev_start.h"
#include "system/dev_state.h"
#include "system/fault.h"
#include "system/mode.h"
#include "system/overlay.h"
#include "system/reset.h"
#include "system/save.h"
#include "system/scene.h"
#include "system/stage.h"
#include "system/state.h"

#define OVERLAY_STAGE_LOAD 4            /* the scene overlay's fifth entry: the menu's frame while the stage load waits for it */
#define SCENE_COMMON 5
#define SCENE_MENU_A 4
#define SCENE_MENU_B 6
#define ADPCM_MENU 0x24
#define ADPCM_BOSS 0x22
#define SCENE_BOSS 0x5E
#define SCENE_CLEAR 0x58
#define SCENE_ENDING_A 0x5C
#define SCENE_ENDING_B 0x5D
#define SECOND_CHARACTER_BYTES 5
#define EVENT_BOSS 0x01
#define EVENT_SCREEN 0x02
#define EVENT_CLEAR 0x04
#define EVENT_SCREENS 0x08
#define EVENT_CONTINUE 0x10
#define DONE_NEGATIVE 0x80
#define MUSIC_NONE 0xFF

/* screens_load: declared in mode.h */

/*
 * @routine 0045:325 StageClearBit
 * WHAT IT DOES: Finds the stage's bit in the visited tables: the byte and the bit. Bits 2 to 4 of the stage give the byte,
 * five further on for the second character; bits 0 and 1 the bit; a secret stage takes the high nibble.
 */
static void stage_clear_bit(unsigned *byte, uint8_t *bit)
{
    unsigned base = g.character != 0 ? SECOND_CHARACTER_BYTES : 0;

    /* the file's layout: a byte holds two levels (level / 2), each with two route bits; a secret stage takes the high nibble */
    *byte = (unsigned)(g.stage.level / 2u) + base;
    *bit = (uint8_t)(1u << ((g.stage.level % 2u) * 2u + (g.stage.route_second ? 1u : 0u)));
    if (g.stage.secret)
        *bit = (uint8_t)(*bit << 4);
}

/* The stage marked in a table of bits by character (the visited stages, or the stages reached). */
static void mark_stage(uint8_t *table)
{
    unsigned byte;
    uint8_t bit;

    stage_clear_bit(&byte, &bit);
    /* byte is level / 2 + 5 for the second character: the game's levels are 0 to 8, so byte is at most 4 + 5 = 9, inside the
       10 bytes of the table; a level of 10 or more would write past it: it is a fault, and nothing is marked */
    if (byte >= SAVE_STAGE_BYTES) {
        fault("mark_stage", "byte", byte, SAVE_STAGE_BYTES);
        return;
    }
    table[byte] |= bit;
}

/*
 * @routine 0045:1DD ModeStageLoad
 * @routine 0045:1F0 StageEnterNext
 * @routine 0045:1F9 ModeStageLoadScreens
 * @routine 0045:217 ModeStageLoadContinue
 * WHAT IT DOES: Mode 4: the menu overlay's frame, then what g.mode_events asks for: the screens' scenes, a continue, or the
 * first stage (the common scene, the stage entered, the score reset, the next mode).
 */
WaitRun mode_stage_load(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0 && dev_start_take()) {
        dev_start_apply();                          /* what the file menu's leave step would have left, for RONDO_START_STAGE */
        at = 6;
    }
    if (at == 6) {
        run = game_reset();                         /* the file menu's own blank */
        if (run == WAIT_ON)
            return run;
        at = 4;
    }
    if (at == 0) {
        run = overlay_entry(OVERLAY_STAGE_LOAD);
        if (run == WAIT_ON)
            return run;
        if (g.mode_done == 0)
            return WAIT_DONE;
        if (g.mode_events & EVENT_SCREENS) {
            g.mode_events &= (uint8_t)~EVENT_SCREENS;      /* ModeStageLoadScreens */
            at = 1;
        } else if (g.mode_events & EVENT_CONTINUE) {
            score_reset();                                  /* ModeStageLoadContinue */
            at = 2;
        } else {
            at = 4;
        }
    }
    if (at == 1) {
        run = screens_load();
        if (run == WAIT_ON)
            return run;
        mode_set(MODE_ENDING);
        at = 0;
        return WAIT_DONE;
    }
    if (at == 2) {
        run = scene_load(SCENE_COMMON);
        if (run == WAIT_ON)
            return run;
        at = 3;
    }
    if (at == 3) {
        run = stage_enter();
        if (run == WAIT_ON)
            return run;
        g.game_running++;
        mode_set(MODE_INTRO);
        at = 0;
        return WAIT_DONE;
    }
    if (at == 4) {
        run = scene_load(SCENE_COMMON);
        if (run == WAIT_ON)
            return run;
        at = 5;
    }
    run = stage_enter();                                    /* StageEnterNext */
    if (run == WAIT_ON)
        return run;
    score_reset();
    (void)mode_next();
    at = 0;
    return WAIT_DONE;
}

/* The mode of the bonus stage's end: marks it, and unless the save slot has seen it, loads the ending's scenes.
   @routine 0045:229 ModeStageDone */
static WaitRun stage_done(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        if (!stage_equal(g.stage, STAGE_BONUS)) {
            (void)mode_next();
            return WAIT_DONE;
        }
        mark_stage(g.stages_visited);
        sound_stop_all();
        if (g.save_slot.chosen) {
            (void)save_progress();
            /* the slot is not "none" here: the original's file has those three slots and no wrap */
            if (g.save_file.slots[fault_index("stage_done", "save slot", g.save_slot.index, SAVE_SLOTS)].bonus_seen != 0) {
                (void)mode_next();
                return WAIT_DONE;
            }
        }
        g.character_loaded = 0xFF;
        /* A departure from the original, approved by Jeff 2026-12-05. Nothing on this path cleared the effect slots or the list
           channels: once $5D's read had put its copy of the effect and list code in bank 4, the next frame's two calls ran any slot
           the stage left through that copy's tables (whose $89C3 holds no list words, and whose low tables have 2 lists), before
           Scene5CBegin's ResetGameState wiped them. Which slots were live was the play's, and those reads were of memory that is no
           table. The port wipes them here, as ResetGameState then did, one frame earlier. */
        for (uint8_t slot = 0; slot < SCRIPT_SLOTS; slot++)
            script_slot_clear(slot);
        list_channels_clear();
        at = 1;
    }
    if (at == 1) {
        run = scene_load(SCENE_ENDING_A);
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    run = scene_load(SCENE_ENDING_B);
    if (run == WAIT_ON)
        return run;
    at = 0;
    mode_set(MODE_SCREEN);
    return WAIT_DONE;
}

/* The screens between stages, by the stage that asks for them: the first of two scenes. */
static uint8_t screen_scenes(StageId stage)
{
    if (stage_equal(stage, STAGE_ID(2, false, false, false)))      /* $04 */
        return 0x02;
    if (stage_equal(stage, STAGE_ID(3, true, false, false)))       /* $07 */
        return 0x0A;
    if (stage_equal(stage, STAGE_ID(4, true, false, false)))       /* $09 */
        return 0x0C;
    return 0x0E;
}

/*
 * @routine 0045:265 ModeStage
 * WHAT IT DOES: Mode 5: a stage's frame. A negative answer goes to the death mode, a positive one to the stage's end. At
 * zero, bits of g.mode_events ask for a boss's ADPCM and scene, a screen's scenes, or the stage's clear with the score saved.
 */
WaitRun mode_stage(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    static uint8_t first;
    STATE_KEEP_LOCAL(first);
    WaitRun run;

    if (at == 0) {
        run = overlay_entry(0);
        if (run == WAIT_ON)
            return run;
        if (g.mode_done & DONE_NEGATIVE) {
            mode_set(MODE_DEAD);
            return WAIT_DONE;
        }
        if (g.mode_done != 0) {
            at = 1;
        } else if (g.mode_events & EVENT_BOSS) {
            g.mode_events &= (uint8_t)~EVENT_BOSS;
            adpcm_load((uint8_t)(ADPCM_BOSS + g.character));
            at = 2;
        } else if (g.mode_events & EVENT_SCREEN) {
            g.mode_events &= (uint8_t)~EVENT_SCREEN;
            at = 3;
        } else if (g.mode_events & EVENT_CLEAR) {
            g.mode_events &= (uint8_t)~EVENT_CLEAR;
            mark_stage(g.stages_visited);
            if (g.save_slot.chosen)
                (void)save_score();
            at = 6;
        } else {
            return WAIT_DONE;
        }
    }
    if (at == 1) {
        run = stage_done();
        if (run == WAIT_ON)
            return run;
        at = 0;
        return WAIT_DONE;
    }
    if (at == 2) {                                          /* the boss's scene: no frame follows it */
        run = scene_load(SCENE_BOSS);
        if (run == WAIT_ON)
            return run;
        /* Scene $5E reads the sectors of the secret stage 12's third scene (its object code and tables, banks 7 to 9 among them) over
           stage $0C's: from here the objects are that stage's, where kind $BC is the boss (object/stage12s_boss.c). */
        stage_boss_scene_loaded();
        at = 0;
        return WAIT_DONE;
    }
    if (at == 3) {                                          /* a screen between stages */
        run = game_reset();
        if (run == WAIT_ON)
            return run;
        g.music_wanted = MUSIC_NONE;
        g.character_loaded = 0xFF;
        first = screen_scenes(g.stage);
        at = 4;
    }
    if (at == 4) {
        run = scene_load(first);
        if (run == WAIT_ON)
            return run;
        at = 5;
    }
    if (at == 5) {
        run = scene_load((uint8_t)(first + 1));
        if (run == WAIT_ON)
            return run;
        mode_set(MODE_SCREEN);
        at = 0;
        return WAIT_DONE;
    }
    if (at == 6) {                                          /* the stage's clear: its two scenes by the character */
        run = scene_load((uint8_t)(SCENE_CLEAR + g.character * 2));
        if (run == WAIT_ON)
            return run;
        at = 7;
    }
    run = scene_load((uint8_t)(SCENE_CLEAR + 1 + g.character * 2));
    if (run == WAIT_ON)
        return run;
    mode_set(MODE_SCREEN);
    at = 0;
    return WAIT_DONE;
}

/* What the original does between two stages, for one entered on foot (world/world.c): a way back marks nothing. */
void stage_mark_passed(StageId from)
{
    StageId entered = g.stage;

    if (!entered.secret)
        return;
    g.stage = from;
    mark_stage(g.stages_visited);
    g.stage = entered;
    mark_stage(g.stages_reached);
    if (g.save_slot.chosen)
        (void)save_progress();
}

/*
 * @routine 0045:2FE ModeStageCleared
 * @routine 0045:306 StageClearedNext
 * WHAT IT DOES: Mode 6: marks the stage visited, enters the next stage, marks it reached and saves, and goes to the stage
 * mode; if there is no next stage, back to the title's mode 0.
 */
WaitRun mode_stage_cleared(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        mark_stage(g.stages_visited);
        at = 1;
    }
    run = stage_enter();
    if (run == WAIT_ON)
        return run;
    at = 0;
    if (stage_equal(g.stage, STAGE_FIRST)) {
        mode_set(MODE_BOOT);
        return WAIT_DONE;
    }
    mark_stage(g.stages_reached);
    if (g.save_slot.chosen)
        (void)save_progress();
    mode_set(MODE_STAGE);
    return WAIT_DONE;
}

/*
 * @routine 0045:3B7 ModeBackToTitle
 * WHAT IT DOES: Goes back to the title: forgets what is loaded, loads the menu's scenes and ADPCM, and sets mode 0.
 */
WaitRun mode_back_to_title(void)
{
    static uint8_t at;
    STATE_KEEP_LOCAL(at);
    WaitRun run;

    if (at == 0) {
        g.music_wanted = MUSIC_NONE;
        g.character_loaded = 0xFF;
        g.stage = STAGE_FIRST;
        at = 1;
    }
    if (at == 1) {
        run = scene_load(SCENE_MENU_A);
        if (run == WAIT_ON)
            return run;
        at = 2;
    }
    run = scene_load(SCENE_MENU_B);
    if (run == WAIT_ON)
        return run;
    adpcm_load(ADPCM_MENU);
    mode_set(MODE_BOOT);
    at = 0;
    return WAIT_DONE;
}
