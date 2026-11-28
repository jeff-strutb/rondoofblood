/*
 * Three routines of the overlays of stages 06 and 07 that store into RAM under $6000-$7FFF which no reached code reads:
 * $7E1A-$7E20 and $7E70-$7E77 have no name and stay raw operands (these two routines count for M1 only until code that reads
 * the bytes settles a name); $7D4C is written as SaveBuffer plus $4C, inside the backup file in RAM.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "stage07_calls_c.h"
#include "stage0607_ram_c.h"

enum {
    UNNAMED_7E1A = 0x7E1A, UNNAMED_7E70 = 0x7E70, FILL_VALUE = 3,
    GATE_SPRITE_SET = 6, GATE_OPEN = 3, GATE_SAVE_BYTE = 0x4C, GATE_TILE_ITEM = 0x0C,
    GATE_FRAMES = 0xD44A                                  /* state 2's frame list */
};

/*
 * @routine 0A9C:31D FillSevenWithThreeThenClear0A9C
 * @run 70:BB1D
 * WHAT IT DOES: Stores 3 into the seven bytes from $7E1A and clears the object (Stage 06's overlay). Its RAM
 * operand ($7E1A + Y, or $7E70 + Y) has no name: no reached code reads those bytes, so it stays a raw operand and
 * the routine counts for M1 only until code that reads them settles a name.
 * HOW: A loop of seven stores by Y; a tail JMP to ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FillSevenWithThreeThenClear0A9C(uint8_t slot)
{
    uint8_t i;

    for (i = 0; i < 7; i++) {
        wr8((uint16_t)(UNNAMED_7E1A + i), FILL_VALUE);
    }
    ClearObject(slot);
}

void abi_FillSevenWithThreeThenClear0A9C(void)
{
    FillSevenWithThreeThenClear0A9C(cpu.x);
}

/*
 * @routine 0BFF:1C3 FillEightWithArgThenClear0BFF
 * @run 71:D1C3
 * WHAT IT DOES: Stores the object's OBJ_START_ARG into the eight bytes from $7E70, records its event and clears it
 * (Stage 07's overlay). Its RAM operand ($7E1A + Y, or $7E70 + Y) has no name: no reached code reads those bytes,
 * so it stays a raw operand and the routine counts for M1 only until code that reads them settles a name.
 * HOW: A loop of eight stores by Y down to 0; RecordObjectEvent; a tail JMP to ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
void FillEightWithArgThenClear0BFF(uint8_t slot)
{
    uint8_t arg, stored, event, byte;
    int i;

    arg = RD8(OBJ->start_arg[slot]);
    for (i = 7; i >= 0; i--) {
        wr8((uint16_t)(UNNAMED_7E70 + i), arg);
    }
    jsr_push(0xD1D1);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
    ClearObject(slot);
}

void abi_FillEightWithArgThenClear0BFF(void)
{
    FillEightWithArgThenClear0BFF(cpu.x);
}

/*
 * @routine 0BFF:3DA TileGateBySaveByte0BFF
 * @run 71:D3DA
 * WHAT IT DOES: Waits on CheckTileAndPartner0BFF's carry by state: state 0 loads the record (sprite set 6, frame 1)
 * and, once it reports C, sets frame and state 3; state 1, once it reports C, steps the state on; state 3 and on,
 * once it reports C, does nothing more; each of these then clears SaveBuffer+$4C and draws tile script $0C. State 2
 * plays the frame list at $D44A and steps the state on when it ends (Stage 07's overlay).
 * HOW: A chain of DEC A tests of the state; CheckTileAndPartner0BFF's carry; DrawTileScript as a tail;
 * StepObjectFrames.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
 */
/* The end states 0, 1 and 3 on share: the backup file's byte cleared and the tile script drawn. */
static void open_gate(void)
{
    wr8((uint16_t)(SaveBuffer + GATE_SAVE_BYTE), 0);
    (void)DrawTileScript(GATE_TILE_ITEM, 0);
}

static bool wall_check(uint16_t ret, uint8_t slot)
{
    bool open;

    jsr_push(ret);
    open = CheckTileAndPartner0BFF(slot);
    jsr_pop();
    return open;
}

void TileGateBySaveByte0BFF(uint8_t slot)
{
    uint8_t state, nz, exit_y;
    bool carry;
    FrameStep step;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        jsr_push(0xD3E2);
        (void)LoadObjectRecord(slot, &nz, &carry);
        jsr_pop();
        WR8(OBJ->sprite_set[slot], GATE_SPRITE_SET);
        WR8(OBJ->frame[slot], 1);
        if (wall_check(0xD3EF, slot)) {
            WR8(OBJ->frame[slot], GATE_OPEN);
            WR8(OBJ->state[slot], GATE_OPEN);
            open_gate();
        }
    } else if (state == 1) {
        if (wall_check(0xD401, slot)) {
            INC8(OBJ->state[slot]);
            open_gate();
        }
    } else if (state == 2) {
        WR8(ZP->temp11, GATE_FRAMES >> 8);
        WR8(ZP->temp10, (uint8_t)GATE_FRAMES);
        jsr_push(0xD41D);
        step = StepObjectFrames(slot, &exit_y);
        jsr_pop();
        if (step == FRAME_LIST_ENDED) {
            INC8(OBJ->state[slot]);
        }
    } else if (wall_check(0xD426, slot)) {
        open_gate();
    }
}

void abi_TileGateBySaveByte0BFF(void)
{
    TileGateBySaveByte0BFF(cpu.x);
}
