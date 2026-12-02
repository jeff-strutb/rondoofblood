/*
 * hud.h: the stage's tick and its HUD (docs/rondo/native/STAGE1.md, "Stage frame" and "HUD"): the opening sequence or
 * the number blends, the wave's script, the frame the stage's frame object shows, the health bar's step towards the
 * player's health, and the hearts' blend; and the attract's demo pad.
 *
 * The numbers on the stage's screen (the score, the stock, the hearts, the score being added) are drawn as tile
 * numbers written into the background map's words; a number that changes is blended, a row of tiles at a time, from the
 * old digit's row to the new one's (number_blend.c). The state those blends keep is the original's stage columns in the
 * last two object slots (hud_internal.h).
 */
#ifndef RONDO_HUD_H
#define RONDO_HUD_H

#include <stdint.h>

#include "system/wait.h"

/*
 * @routine 024E:36D StepStageFrame
 * @routine 05BE:36D StepStageFrameLong
 * @routine 024E:36C StepStageFrameIdle
 * One tick of a stage: unless the stage's frame object is off, runs the opening sequence or the three number blends,
 * starts the wave's script, picks the frame the character shows, moves the health bar one step towards the health (with
 * a sound each way), and blends the two rows of the hearts when they changed; then, with the stage's flag set, the
 * gauge's frame. The two copies the record holds (the overlay groups') are one function. No wait: WAIT_DONE, or what the
 * gauge's frame returns.
 */
WaitRun stage_tick(void);

/*
 * @routine 024E:422 StageScriptByWave
 * Starts the stage's script in slot 1 that the wave counter names (masked by the item ready), when it is not the one
 * already shown.
 */
void stage_script_by_wave(void);

/*
 * @routine 024F:19F ClearStageStateBytes
 * Clears the score shown and the score blend's step (the stage columns' first four bytes).
 */
void stage_score_state_clear(void);

/*
 * @routine 024E:6ED StepStageSequence
 * Steps the stage's opening sequence one count.
 */
WaitRun stage_sequence_step(void);

/*
 * @routine 024E:46C RunStageGaugeB
 * @routine 024E:474 RunStageGaugeFromFrameB
 * @routine 05BE:46C RunStageGauge
 * @routine 05BE:474 RunStageGaugeFromFrame
 * @routine 024E:4C4 SetGaugeAddressB
 * @routine 05BE:4C4 SetGaugeAddress
 * @routine 024E:4B7 GaugeStepUpB
 * @routine 05BE:4B7 GaugeStepUp
 * @routine 024E:48B GaugeStepB
 * @routine 05BE:48B GaugeStep
 * @routine 024E:483 GaugeTimerCheckB
 * The boss gauge's frame, which the stage tick goes on to when g.stage_flags_8e bit 2 is set: while the gauge's object
 * has no frame its row is spawned again; then the object's X one down, and the gauge one step towards its target or, once
 * the boss is done, the flash. The record's two overlay groups' copies are one function.
 */
WaitRun stage_gauge_frame(void);

/* Gives data/hud_tables the stage's overlay and second bank; every entry point that reads a table does it first. */
void hud_bind(void);

/* ---- the demo's pad (demo.c) ---- */

/* The demo's record starts at `address`, as the stage's start set the original's script pointer ($C20D in the first
   stage's overlay): pairs of a count of frames and a pad, in the demo's two banks. */
void demo_pad_start(uint16_t address);
/*
 * @routine 024D:0E8 StageDemoPadStep
 * @routine 024D:147 StageDemoPadPlay
 * While a demo runs, the pad the record gives for this frame becomes the pad the game reads. The record's end counts
 * g.mode_done on.
 */
void stage_demo_pad_step(void);

/* ---- wanted, from the areas that own them ---- */
/* wanted from the object system (n-data): @routine 024F:... SpawnStageObject: row `row` of the stage's object stream spawned. */
void object_spawn_stage_row(unsigned row);
/* @routine 0045:5D2 ApplyVelocity (menu/object.c): moves an object by its velocity on both axes. */
void object_apply_velocity(unsigned object);

#endif
