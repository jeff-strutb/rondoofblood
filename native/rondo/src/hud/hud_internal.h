/*
 * hud_internal.h: the stage's HUD state and the blends' pieces, shared by the files of hud/ (not for the rest of the
 * game: hud.h is what it sees).
 *
 * The stage's overlay kept its number state in the last two slots of seven object columns (state.h says so: `objects[86]`
 * and `objects[87]`, from the fourth work byte on). The names below are what each byte holds; the original's address is in each
 * comment, only for the comparison.
 */
#ifndef RONDO_HUD_INTERNAL_H
#define RONDO_HUD_INTERNAL_H

#include <stdbool.h>

#include "object/object_own.h"
#include "system/state.h"

/* Slot 86's own state: the numbers as shown, and the blend's step. Kept in the slot, as the original kept it, so that the
   clears of every slot (the attract, the continue screen, the ending) clear it too. */
typedef OBJECT_OWN_VIEW {
    uint8_t shown_score[3];             /* the score as the tile rows show it: BCD, low byte first, as g.score */
    uint8_t shown_stock;
    uint8_t blend_running;              /* nonzero while a blend slides one row into another */
    uint8_t blend_step;                 /* the score blend's step, 0 to 5 */
    uint8_t score_copy[3];              /* the score when its blend began (kept, never read back here) */
} HudShown;
OBJECT_OWN_FITS(HudShown);
/* Slot 87's own state: the opening sequence and the blends' switches. */
typedef OBJECT_OWN_VIEW {
    uint8_t sequence_count;             /* the opening sequence's count */
    uint8_t script_shown;               /* the wave script started last */
    uint8_t sequence_flag;              /* toggled at the end of the sequence */
    uint8_t stock_timer;                /* frames until the stock's change is shown, counted down */
    uint8_t score_blend_on;             /* set while the score blend is wanted, clear for the others */
} HudSequence;
OBJECT_OWN_FITS(HudSequence);
#define HUD_SHOWN OBJECT_OWN(HudShown, &g.objects[86])
#define HUD_SEQUENCE OBJECT_OWN(HudSequence, &g.objects[87])

#define SHOWN_SCORE_LOW (HUD_SHOWN->shown_score[0])
#define SHOWN_SCORE_MID (HUD_SHOWN->shown_score[1])
#define SHOWN_SCORE_HIGH (HUD_SHOWN->shown_score[2])
#define SHOWN_STOCK (HUD_SHOWN->shown_stock)
#define BLEND_RUNNING (HUD_SHOWN->blend_running)
#define BLEND_STEP (HUD_SHOWN->blend_step)
#define SCORE_COPY_LOW (HUD_SHOWN->score_copy[0])
#define SCORE_COPY_MID (HUD_SHOWN->score_copy[1])
#define SCORE_COPY_HIGH (HUD_SHOWN->score_copy[2])
#define SEQUENCE_COUNT (HUD_SEQUENCE->sequence_count)
#define SCRIPT_SHOWN (HUD_SEQUENCE->script_shown)
#define SEQUENCE_FLAG (HUD_SEQUENCE->sequence_flag)
#define STOCK_TIMER (HUD_SEQUENCE->stock_timer)
#define SCORE_BLEND_ON (HUD_SEQUENCE->score_blend_on)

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
