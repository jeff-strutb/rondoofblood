/*
 * hud_internal.h: the stage's HUD state and the blends' pieces, shared by the files of hud/ (not for the rest of the
 * game: hud.h is what it sees).
 *
 * The stage's number state (HudState in state.h) is what the original kept in the own columns of object slots 86 and 87.
 */
#ifndef RONDO_HUD_INTERNAL_H
#define RONDO_HUD_INTERNAL_H

#include <stdbool.h>

#include "system/state.h"

/* The HUD's state is g.hud (state.h HudState), its own typed fields. The original kept these bytes in the own columns of the last two
   object slots (86 and 87), which no object kind uses (stage_spawn.c: the spawn rows set no kind), so that every clear of those slots
   cleared them: object_clear does the same for g.hud, as reset.c does for its wipe of the objects. */
#define SHOWN_SCORE (g.hud.shown_score)
#define SHOWN_STOCK (g.hud.shown_stock)
#define BLEND_RUNNING (g.hud.blend_running)
#define BLEND_STEP (g.hud.blend_step)
#define SEQUENCE_COUNT (g.hud.sequence_count)
#define SCRIPT_SHOWN (g.hud.script_shown)
#define SEQUENCE_FLAG (g.hud.sequence_flag)
#define STOCK_TIMER (g.hud.stock_timer)
#define SCORE_BLEND_ON (g.hud.score_blend_on)

#define FRAME_OBJECT 86                             /* the object whose frame the stage shows ($57 is the next one's) */
#define FRAME_OBJECT_NEXT 87

#define PAUSED_SEQUENCE 0x02                        /* g.paused bit 1: the opening sequence or a blend is running */
#define PAUSED_GAME 0x01

/* number_blend.c */
/*
 * @routine 024E:584 BlendStageTileRows
 * Writes five tile values into the background map's words of the tile step `step`: from tile-value row `row_a`, or
 * while a blend runs (BLEND_RUNNING) from the window of `row_b` followed by `row_a` that BLEND_STEP slides along.
 */
void tile_rows_blend(unsigned step, unsigned row_a, unsigned row_b);
void stock_blend(void);                             /* @routine 024F:151 BlendStageStockRows (and 05BF:151 BlendStockRows) */
void score_add_blend(void);                         /* @routine 024F:181 BlendStageScoreAddRows (and 05BF:181) */
void score_blend(void);                             /* @routine 024F:1AC BlendStageScoreRows (and 05BF:1AC) */

#endif
