/*
 * demo.c: the attract's demo pad (the record's stage_play.c: StageDemoPadStep, StageDemoPadPlay).
 *
 * A demo plays a stage with a pad it recorded: the record is typed pairs of a count of frames and a pad (player_hurt_tables.h),
 * the stage program's, which the generator took from the disc up to the pair with a count of 0 that ends it. While the demo runs
 * each frame's pad is the record's, replacing what the player's buttons read; the end of the pairs ends the demo.
 *
 * Not converted: StageDemoPadRecord and StageDemoPadRecordNext (024D:0F8, 024D:12B), which recorded a demo's pad. The
 * record's own header says nothing reaches them: no call, jump or table of the overlay names $80F8, and the branch before
 * it goes past it.
 */
#include "data/player_hurt_tables.h"
#include "hud/hud.h"
#include "system/dev_state.h"
#include "system/pad.h"
#include "system/state.h"

static const DemoPadPair *record;       /* the pair the demo is at */
STATE_KEEP_POINTER(record);
static unsigned left;                   /* the pairs of the record from there on */
STATE_KEEP(left);

/* The demo's record starts at the one the stage program `program` points the demo reader at. */
void demo_pad_start(unsigned program)
{
    DemoPadRecord demo = player_stage_demo_pad(program);

    record = demo.pairs;
    left = demo.count;
}

/*
 * @routine 024D:147 StageDemoPadPlay
 * WHAT IT DOES: Plays a demo's pad record back, one frame: the record is pairs of a count of frames and a pad. The pad
 * goes to the pad the game reads, its buttons not held the frame before to the new presses; when its count runs out the
 * next pair comes. The end of the pairs (the original's pair of a count of zero) ends the demo: g.mode_done is counted on.
 * HOW: g.demo_pad_frames is the count left; at zero the pair's count is read. g.demo_pad_last keeps the pad given.
 */
static void demo_pad_play(void)
{
    uint8_t pad;

    if (record == 0 || left == 0) {
        g.mode_done++;
        return;
    }
    if (g.demo_pad_frames == 0)
        g.demo_pad_frames = record[0].frames;
    pad = record[0].pad;
    pad_override(0, pad, (uint8_t)(~g.demo_pad_last & pad));
    g.demo_pad_last = pad;
    if (--g.demo_pad_frames == 0) {
        record++;
        left--;
    }
}

/*
 * @routine 024D:0E8 StageDemoPadStep
 * WHAT IT DOES: While a demo runs (g.game_running not zero), plays its frame's pad back from its record.
 */
void stage_demo_pad_step(void)
{
    if (g.game_running != 0)
        demo_pad_play();
}
