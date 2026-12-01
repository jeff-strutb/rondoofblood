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
void stage_sequence_step(void);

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
void demo_pad_step(void);

/* ---- wanted, from the areas that own them (hud/hud_wanted.c has a stand-in that prints its name once) ---- */
/* wanted from core: @routine 024E:474 RunStageGaugeFromFrameB: the stage's gauge frame, which StepStageFrame goes on to
   when g.stage_flags_8e bit 2 is set. */
WaitRun stage_gauge_frame(void);
/* wanted from core (system/pad.c): the first pad's buttons held and newly pressed as the demo's record gives them,
   replacing what ex_joysns read this frame (BiosPadState and BiosJoyTrigger). */
void pad_override(unsigned pad, uint8_t held, uint8_t pressed);

#endif
