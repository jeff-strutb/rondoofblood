/*
 * demo.c: the attract's demo pad (the record's stage_play.c: StageDemoPadStep, StageDemoPadPlay).
 *
 * A demo plays a stage with a pad it recorded: the record is pairs of a count of frames and a pad, from the place the
 * stage's start put the script pointer at. While the demo runs each frame's pad is the record's, replacing what the
 * player's buttons read; a pair with a count of 0 ends the demo.
 *
 * Not converted: StageDemoPadRecord and StageDemoPadRecordNext (024D:0F8, 024D:12B), which recorded a demo's pad. The
 * record's own header says nothing reaches them: no JSR, JMP or table of the overlay names $80F8, and the branch before
 * it goes past it.
 */
#include "hud/hud.h"
#include "system/pad.h"
#include "system/scene.h"
#include "system/state.h"

#define DEMO_BANK 8                     /* the demo's record lies in this bank above the RAM base and the next */
#define DEMO_WINDOW (40u * 1024u)           /* where the two were mapped */
#define DEMO_BYTES (2u * BANK_BYTES)
#define PAIR_BYTES 2

static const uint8_t *record;           /* the pair the demo is at */
static unsigned left;                   /* the bytes of the record from there on */

/* The demo's record starts at `address` (the original's script pointer, in the window its banks were mapped at). */
void demo_pad_start(uint16_t address)
{
    unsigned at = address - DEMO_WINDOW;

    if (address < DEMO_WINDOW || at >= DEMO_BYTES) {
        record = 0;
        left = 0;
        return;
    }
    record = data_bank(DEMO_BANK) + at;
    left = DEMO_BYTES - at;
}

/*
 * @routine 024D:147 StageDemoPadPlay
 * WHAT IT DOES: Plays a demo's pad record back, one frame: the record is pairs of a count of frames and a pad. The pad
 * goes to the pad the game reads, its buttons not held the frame before to the new presses; when its count runs out the
 * next pair comes. A count of zero ends the demo: g.mode_done is counted on.
 * HOW: g.demo_pad_frames is the count left; at zero the pair's count is read. g.demo_pad_last keeps the pad given.
 */
static void demo_pad_play(void)
{
    uint8_t pad;

    if (record == 0 || left < PAIR_BYTES) {
        g.mode_done++;
        return;
    }
    if (g.demo_pad_frames == 0) {
        if (record[0] == 0) {
            g.mode_done++;
            return;
        }
        g.demo_pad_frames = record[0];
    }
    pad = record[1];
    pad_override(0, pad, (uint8_t)(~g.demo_pad_last & pad));
    g.demo_pad_last = pad;
    if (--g.demo_pad_frames == 0) {
        record += PAIR_BYTES;
        left -= PAIR_BYTES;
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
