/*
 * hud_internal.h: the stage's HUD state and the blends' pieces, shared by the files of hud/ (not for the rest of the
 * game: hud.h is what it sees).
 *
 * The stage's overlay kept its number state in the last two slots of seven object columns (state.h says so: `objects[86]`
 * and `objects[87]`, from `work_d` on). The names below are what each byte holds; the original's address is in each
 * comment, only for the comparison.
 */
#ifndef RONDO_HUD_INTERNAL_H
#define RONDO_HUD_INTERNAL_H

#include <stdbool.h>

#include "system/state.h"

/* slot 86: the numbers as shown, and the blend's step */
#define SHOWN_SCORE_LOW (g.objects[86].work_d)      /* $350E */
#define SHOWN_SCORE_MID (g.objects[86].work_e)      /* $3566 */
#define SHOWN_SCORE_HIGH (g.objects[86].work_f)     /* $35BE */
#define SHOWN_STOCK (g.objects[86].work_g)          /* $3616 */
#define BLEND_RUNNING (g.objects[86].work_h)        /* $366E nonzero while a blend slides one row into another */
#define BLEND_STEP (g.objects[86].work_i)           /* $36C6 the score blend's step, 0 to 5 */
#define SCORE_COPY_LOW (g.objects[86].work_j)       /* $371E the score when its blend began (kept, never read back here) */
#define SCORE_COPY_MID (g.objects[86].work_k)       /* $3776 */
#define SCORE_COPY_HIGH (g.objects[86].work_l)      /* $37CE */

/* slot 87: the opening sequence and the blends' switches */
#define SEQUENCE_COUNT (g.objects[87].work_d)       /* $350F the opening sequence's count */
#define SCRIPT_SHOWN (g.objects[87].work_e)         /* $3567 the wave script started last */
#define SEQUENCE_FLAG (g.objects[87].work_f)        /* $35BF toggled at the end of the sequence */
#define STOCK_TIMER (g.objects[87].work_g)          /* $3617 frames until the stock's change is shown, counted down */
#define SCORE_BLEND_ON (g.objects[87].work_h)       /* $366F set while the score blend is wanted, clear for the others */

#define FRAME_OBJECT 86                             /* the object whose frame the stage shows ($57 is the next one's) */
#define FRAME_OBJECT_NEXT 87

#define PAUSED_SEQUENCE 0x02                        /* g.paused bit 1: the opening sequence or a blend is running */
#define PAUSED_GAME 0x01

/* stage_tick.c: gives data/hud_tables the stage's overlay and second bank (each of the HUD's entry points does it first). */
void hud_bind(void);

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
