/*
 * stage.h: entering and running a stage (src/rondo/system/stage_load.c, stage_*.c, game_mode.c's stage modes).
 */
#ifndef RONDO_STAGE_H
#define RONDO_STAGE_H

#include <stdbool.h>
#include <stdint.h>

#include "system/wait.h"

#define STAGE_RESTART_BIT 0x40          /* g.stage_requested: a restart of the stage (no change of stage) */
#define STAGE_SECRET_BIT 0x80           /* g.stage: the secret version of the stage */
#define STAGE_ROUTE_BIT 0x01            /* g.stage (secret): the second route */
#define STAGE_INDEX_MASK 0x7F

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
/* wanted from n-object (the object core): binds its table readers to the banks the stage's scenes filled; called once the load is done. */
void objects_stage_bind(unsigned stage, bool secret);

/* The stage overlay's own bytes (its tables and records), which the stage scene's reads put in the bank the original's frame
   maps as bank 3 above the RAM base: `address` is the original's address in it ( to $9FFF), where its code read them.
   NULL outside that. */
const uint8_t *stage_at(uint16_t address);
/* The stage's list buffer (the original kept it in the backup file's RAM): the stage's lists are expanded into it. */
#define STAGE_BUFFER_BYTES 0x300
uint8_t *stage_buffer(void);

/* @routine 0048:60A SaveVramToRam: 512 words of video memory kept; the words the stage kept (what its code later reads back). */
const uint16_t *stage_kept_vram(void);

/* The stage's overlay: the functions the frame and the modes call while a stage runs (entry 0 is the stage's frame). */
struct Overlay;
const struct Overlay *stage_overlay(void);

/* ---- wanted, from the areas that own them (a stand-in in system/standins.c prints its name once) ---- */
/* wanted from n-front (the player): @routine 024D:0AB StagePlayerFrame and 024D:0B1 StagePlayerObjects: the player's frame
   and the player's objects, once a frame each. */
WaitRun player_frame(void);
WaitRun player_objects(void);
/* wanted from n-data (the object system): @routine 0259:000 RunObjects: the frame's objects; @routine 024E:... StepStageEnding. */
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
WaitRun player_move(void);                      /* the player's move and push */
WaitRun player_camera_frame(void);              /* @routine 0047:608 PlayerAndCameraFrame */
WaitRun objects_hit_tests(void);                /* the object system's hit tests */

/* ---- the stage start's pieces (stage_start.c), which the stage flow runs again ---- */
void stage_lists_start(void);                   /* @routine 024E:0B1 StartStageLists */
void stage_vram_runs_expand(void);              /* @routine 024E:082 ExpandStageVramRuns */
WaitRun stage_init(void);                       /* @routine 024E:0EC InitStage */
void stage_spawn_rows01(void);                  /* @routine 024E:353 */
void stage_spawn_rows_34(void);                  /* @routine 024E:798 */
void stage_objects_set_up(void);                /* @routine 024E:25F SetUpStageObjects */

/* ---- wanted from n-front: the player program's vectors the stage flow calls (the player's own names) ---- */
void player_start(void);                        /* $A003 */
void player_stage_start(void);                  /* @routine 024D:0CB */
void player_leap_clearing_others(void);         /* $A00C: the death's leap */
void player_death_objects(void);                /* $A00F */
void player_animation_sound(void);              /* $A012 */
void player_clear_others_keep_whip(void);       /* $A015: the object slots emptied but the player's */
void player_animation_set(uint8_t animation);   /* $A018 */
bool player_animation_tick(void);                /* $A01B: false when the animation has stopped */
void player_object_apply_velocity(void);        /* $A01E: the object: Y then X */

#endif
