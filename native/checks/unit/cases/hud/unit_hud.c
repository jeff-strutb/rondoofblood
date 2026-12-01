/*
 * unit_hud.c: the unit of the demo's pad (native/rondo/src/hud/demo.c) against the record's src/rondo/system/stage_play.c
 * (StageDemoPadStep, which runs StageDemoPadPlay). Record side only: the native adapter is in unit_hud_native.c (the two
 * state headers cannot be included together).
 *
 * The record's demo is pairs of a count of frames and a pad at the script pointer, which the stage's start sets to $C20D
 * (the first stage's overlay) in the bank above the RAM base's ninth; the unit stages two pairs there and a third that
 * is zero (the record's end). The pad the record gives (BiosPadState) and its new presses (BiosJoyTrigger) are compared
 * with what the native demo hands pad_override; the frames left, the pad kept and the demo's end (zModeDone) are
 * compared through g.
 *
 * To wire in (the harness's, not this session's): `hud_units` and `hud_unit_count` into harness.h and run.c next to
 * system_units (HAVE_HUD), and this file and unit_hud_native.c and native/rondo/src/hud/demo.c into build.py's lists.
 * cases/hud/hud.cases says what each case must give.
 */
#include "access.h"
#include "harness.h"

void native_demo_pad_step(const uint32_t *in, uint32_t *out);
void abi_StageDemoPadStep(void);

#define RAM_BASE 0x68                   /* the first Super System Card RAM bank */
#define DEMO_RECORD 0xC20D              /* where the first stage's start points the script pointer */
#define SECOND_BANK 0x71                /* RAM_BASE + 9: the bank the pointer's window is mapped to */

/* in: running, frames left, the pad kept, mode done, count 0, pad 0, count 1, pad 1 */
static void stage_demo(const uint32_t *in)
{
    wr8(zRamBaseBank, RAM_BASE);
    wr8(zGameRunning, (uint8_t)in[0]);
    wr8(zDemoPadFrames, (uint8_t)in[1]);
    wr8(zDemoPadLast, (uint8_t)in[2]);
    wr8(zModeDone, (uint8_t)in[3]);
    wr8(zScriptPtr, (uint8_t)DEMO_RECORD);
    wr8(zScriptPtrHi, (uint8_t)(DEMO_RECORD >> 8));
    machine_poke(SECOND_BANK, (uint16_t)(DEMO_RECORD & 0x1FFF), (uint8_t)in[4]);
    machine_poke(SECOND_BANK, (uint16_t)((DEMO_RECORD & 0x1FFF) + 1), (uint8_t)in[5]);
    machine_poke(SECOND_BANK, (uint16_t)((DEMO_RECORD & 0x1FFF) + 2), (uint8_t)in[6]);
    machine_poke(SECOND_BANK, (uint16_t)((DEMO_RECORD & 0x1FFF) + 3), (uint8_t)in[7]);
}

static void read_demo(uint32_t *out)
{
    out[0] = rd8(BiosPadState);
    out[1] = rd8(BiosJoyTrigger);
}

static const Unit demo_unit = {
    "StageDemoPadStep", "StageDemoPadStep (024D:0E8)", "stage_demo_pad_step", 8,
    { { "running", 0xFF }, { "frames", 0xFF }, { "last", 0xFF }, { "done", 0xFF },
      { "count0", 0xFF }, { "pad0", 0xFF }, { "count1", 0xFF }, { "pad1", 0xFF } },
    2, { "pad_now", "pad_trigger" }, 1, 0, stage_demo, abi_StageDemoPadStep, read_demo, native_demo_pad_step
};

const Unit *const hud_units[] = { &demo_unit };
const unsigned hud_unit_count = sizeof hud_units / sizeof hud_units[0];
