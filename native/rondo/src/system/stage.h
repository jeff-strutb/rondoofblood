/*
 * stage.h: entering and running a stage (src/rondo/system/stage_load.c, stage_*.c, game_mode.c's stage modes).
 */
#ifndef RONDO_STAGE_H
#define RONDO_STAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "system/wait.h"

#include "data/stage_id.h"

/* The stages the code names (the number the original wrote beside each: level 2n or 2n + 1 for the second route). */
#define STAGE_FIRST STAGE_ID(0, false, false, false)                /* 0: the title's and the first stage's */
#define STAGE_SECRET_FIRST STAGE_ID(0, false, true, false)          /* $80 */
#define STAGE_BOSS STAGE_ID(8, false, false, false)                 /* $10 */
#define STAGE_KEEPS_MUSIC STAGE_ID(6, false, false, false)          /* $0C */
#define STAGE_BONUS STAGE_ID(5, false, true, false)                 /* $8A */
#define STAGE_SECRET_START STAGE_ID(3, true, true, false)           /* $87 */

/*
 * @routine 0048:4A6 StageEnter
 * Starts the stage asked for in g.stage: the stage's counters cleared, the game reset (two waits), the sound stopped, the
 * request turned into the stage to run (a restart, a main stage's secret stage, a secret's next stage, or one of the
 * stages that end somewhere else), then its load. Stage 2 goes back to the title's load. WAIT_ON until done.
 */
WaitRun stage_enter(void);
/*
 * @routine 0048:57C StageLoad
 * Loads the stage in g.stage: the character's scene if another is loaded, the stage's two scenes, its ADPCM, and its CD
 * track chosen so the stage starts with its music at once. Secret stages and stages $10 and $0C first keep a part of
 * video memory. WAIT_ON until done.
 */
WaitRun stage_load(void);
/* ---- a joined map of more than one stage (world/world.c) ---- */
/* The stage's own art and tables brought in over what is there, without its sounds: `g.stage` is the stage after it. */
void stage_art_load(StageId stage);
/* g.stage_flags as the stage's load sets it. */
uint8_t stage_start_flags(StageId stage);
/* He has walked from stage `from` into g.stage: its voices, its music, and what the original marks and saves between the two. */
void stage_entered_on_foot(StageId from);
/* The music a stage starts with once its load has chosen its track. */
void stage_music_start(void);
/* The music that a stage of $80 or more is entered to, over what is still heard. */
void stage_music_enter(void);
/* The stage marked as visited, or as reached, and the save slot with it (stage_modes.c). */
void stage_mark_passed(StageId from);
/* From the object core: binds its table readers to the banks the stage's scenes filled; called once the load is done. */
void objects_stage_bind(StageId stage);
/* Whether the boss rush's scene ($5E, which only stage $0C's boss rush asks for: object/stage12_more.c) is the last load over the
   stage's banks: it reads the secret stage 12's third scene's sectors over stage $0C's (its object code and tables among them), which
   hold until the next StageLoad. */
bool stage_boss_banks(void);
/* The route whose objects the stage's banks hold: g.stage's, or the secret stage 12's while stage_boss_banks. */
StageId stage_banks(void);
/* The boss rush's scene is loaded: from here the stage's banks, and so its objects, are the secret stage 12's (stage_banks). */
void stage_boss_scene_loaded(void);

/* @routine 0048:60A SaveVramToRam: 512 words of video memory kept; the words the stage kept (what its code later reads back). */
const uint16_t *stage_kept_vram(void);

/* The stage's overlay: the functions the frame and the modes call while a stage runs (entry 0 is the stage's frame). */
struct Overlay;
const struct Overlay *stage_overlay(void);

/* The stage frame's sub-modes 0 to 4 (system/stage_frame.c dispatches by g.game_sub_mode). Each is a routine that can wait. */
WaitRun stage_sub_start(void);          /* @routine 024D:02D StageStart (system/stage_start.c) */
WaitRun stage_sub_play(void);           /* @routine 024D:1BA StageSubStepPlay (system/stage_play.c) */
WaitRun stage_sub_entrance(void);       /* @routine 024D:2E5 StageEntranceStep (system/stage_flow.c) */
WaitRun stage_sub_cleared(void);        /* @routine 024D:400 StageClearedByKind (system/stage_flow.c) */
WaitRun stage_sub_death(void);          /* @routine 024D:7A1 StageDeathByStep (system/stage_flow.c) */

/* ---- from the areas that own them ---- */
/* From the object system: @routine 0259:000 RunObjects: the frame's objects; @routine 024E:... StepStageEnding. */
WaitRun objects_run(void);
WaitRun stage_ending_step(void);
/* The player program by character (system/player_dispatch.c): Richter's player_* or Maria's maria_*, chosen by g.character at the
   places the record calls the vectors at $A000 and on. The stage code calls these, never player_* or maria_* itself. */
WaitRun stage_player_frame(void);                       /* $A000 */
void stage_player_start_character(void);                /* $A003 */
WaitRun stage_player_objects(void);                     /* $A009 */
void stage_player_death_leap(void);                     /* $A00C */
void stage_player_death_objects(void);                  /* $A00F */
void stage_player_animation_sound(void);                /* $A012 */
void stage_player_clear_others(void);                   /* $A015 */
void stage_player_animation_set(uint8_t animation);     /* $A018 */
bool stage_player_animation_tick(void);                 /* $A01B */
void stage_player_apply_velocity(void);                 /* $A01E */
WaitRun stage_player_move(void);                        /* $A027 */
WaitRun stage_cleared_walk(void);               /* @routine 024D:458 StageClearedWalkByStep (clear kind 1; n-sound, system/stage_substeps.c) */
WaitRun stage_cleared_door(void);               /* @routine 024D:675 StageClearedDoorByStep (clear kind 3; n-sound) */
/* The stage flow's pieces the cleared stage's walk and door (n-sound, system/stage_substeps.c) use: */
void stage_scroll_speeds_off(void);             /* @routine 0255:067 ClearScrollSpeeds: every layer's scroll stopped */
void stage_show_start_frame(void);              /* @routine 024D:448 StageShowStartFrame: the player's frame at a start */
void stage_section_next(void);                  /* @routine 024D:66A StageSectionNext */
void stage_state_enter(void);                   /* @routine 024E:02B EnterStageState (the death's step 4) */
void stage_sub_step_death(void);                /* @routine 024D:23D StageSubStepDeath: sub-mode 2, the entrance at g.section_entry */
void stage_entry_reload(void);                  /* the next room's set-up: scroll state cleared, entry loaded, the camera's set-ups */
void stage_fade_timer(void);                    /* @routine 024D:178 StageFadeTimer: the fade's countdown, two a frame */
WaitRun stage_effects_frame(void);             /* @routine 0251:29F RunScriptSlotsByPause: the stage overlay's palette effects, per frame */
WaitRun stage_channels_frame(void);            /* @routine 0251:009 RunListChannels0251: the stage overlay's list channels, per frame */
/* The screen-flash object's four state steps (system/stage_flash.c; the object's kind code calls the one its state table names). */
void flash_wait_field85_two(unsigned slot);              /* @routine 0720:567 */
void flash_step_timer(unsigned slot);                    /* @routine 0720:571 */
void flash_next_state_by_kind_bits(unsigned slot);       /* @routine 0720:5AF */
void flash_step_timer_down(unsigned slot);               /* @routine 0720:5D6 */


/* The stage frame's pieces, from core (stage_play.c, stage_frame.c), n-sound (the tick), n-object (hit tests) and n-front (the player). */
WaitRun stage_tick(void);                       /* @routine 024E:36D StepStageFrame */
WaitRun stage_scroll_step(void);                /* @routine 024E:236 StageScrollStep */
WaitRun stage_camera_step(void);                /* @routine 024D:0BF StageCameraStep */
WaitRun objects_hit_tests(void);                /* the object system's hit tests */

/* ---- the stage start's pieces (stage_start.c), which the stage flow runs again ---- */
void stage_lists_start(void);                   /* @routine 024E:0B1 StartStageLists */
void stage_vram_runs_expand(void);              /* @routine 024E:082 ExpandStageVramRuns */
WaitRun stage_init(void);                       /* @routine 024E:0EC InitStage */
void stage_spawn_rows01(void);                  /* @routine 024E:353 */
void stage_spawn_rows_34(void);                  /* @routine 024E:798 */
void stage_objects_set_up(void);                /* @routine 024E:25F SetUpStageObjects */

/* @routine 024E:6EA StagePausedStep: the paused game's frame (system/stage_play.c). */
WaitRun stage_paused_step(void);
/* Sub-mode 6 of a long-build stage overlay: the tally after the boss (system/stage_tally.c). */
WaitRun stage_sub_tally(void);

/* The section's scroll, camera and map set up at g.section_entry with nothing waited for: a room of a joined map (world/). */
void stage_room_scroll_set_up(void);

#endif
