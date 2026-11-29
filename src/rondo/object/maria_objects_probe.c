/*
 * Maria's objects (her overlay, bank $6E): the probes that go to the stage overlay's entries, $8006 (the terrain
 * read at a point, StageTileRead) and $8009.
 *
 * These routines hold the processor: each is entered with the registers and flags as its caller left them in it (a
 * C caller gives its exit so far first), sets in it what its assembly sets, and leaves in it what the stage's code
 * left. Their callers read the answer from it.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum { OBJECT_PLAYER = 0, PROBE_ROW_STEP = 0x40, PROBE_ROW_LO = 0x80, PROBE_ROW_HI = 0x60, PROBE_ROW_POINTS = 6,
       STAGE_STEP_DONE = 1 };

/*
 * @routine 01E2:451 MariaObjectProbe
 * @run 6E:CC51
 * WHAT IT DOES: Reads the terrain at a point offset from an object: zTemp04-05 across, zTemp06-07 down. A point below
 * the bottom of the first screen down reads as nothing.
 * HOW: The point to zTemp00-03 (its Y first; a carry out of the low byte is the bottom), then the tail JMP to the
 * stage overlay's read at $8006 (StageTileRead).
 * WAITS: no.
 * Entry: X the object, zTemp04-07 the offset. Exit: A the answer (0 past the bottom), N as the read left it (past the
 * bottom, from the Y add); X kept. Its callers read A, and MariaObjectProbeBelow N; nothing else.
 */
static ProbeRead probe(uint8_t object)
{
    ProbeRead found;
    uint8_t value, offset;
    Sum s;

    value = RD8(OBJ->y_lo[object]);
    offset = RD8(ZP->temp06);
    s = add_bytes(value, offset, false);
    WR8(ZP->temp02, s.value);
    if (s.carry) {
        found.answer = 0;                                /* CLA, which leaves N from the add */
        found.negative = (s.value & 0x80) != 0;
        return found;
    }
    value = RD8(OBJ->y_hi[object]);
    offset = RD8(ZP->temp07);
    s = add_bytes(value, offset, s.carry);
    WR8(ZP->temp03, s.value);
    value = RD8(OBJ->x_lo[object]);
    offset = RD8(ZP->temp04);
    s = add_bytes(value, offset, false);
    WR8(ZP->temp00, s.value);
    value = RD8(OBJ->x_hi[object]);
    offset = RD8(ZP->temp05);
    s = add_bytes(value, offset, s.carry);
    WR8(ZP->temp01, s.value);
    found = maria_tile_read(object, s);
    return found;
}

uint8_t MariaObjectProbe(uint8_t object)
{
    return probe(object).answer;
}

void abi_MariaObjectProbe(void)
{
    cpu.a = MariaObjectProbe(cpu.x);
    abi_nz(cpu.a);
}

/*
 * @routine 01E2:480 MariaObjectProbeAt
 * @run 6E:CC80
 * WHAT IT DOES: Reads the terrain at a point offset from an object by A across and Y down, each a signed byte.
 * HOW: The offsets to zTemp04 and zTemp06 (read back for their signs, which make zTemp05 and zTemp07), then the tail
 * JMP to MariaObjectProbe.
 * WAITS: no.
 * Entry: A across, Y down, X the object. Exit: A the answer; X kept. Its callers read A only.
 */
uint8_t MariaObjectProbeAt(uint8_t object, uint8_t across, uint8_t down)
{
    WR8(ZP->temp07, 0);
    WR8(ZP->temp05, 0);
    WR8(ZP->temp04, across);
    if (RD8(ZP->temp04) & 0x80) {
        (void)DEC8(ZP->temp05);
    }
    WR8(ZP->temp06, down);
    if (RD8(ZP->temp06) & 0x80) {
        (void)DEC8(ZP->temp07);
    }
    return MariaObjectProbe(object);
}

void abi_MariaObjectProbeAt(void)
{
    cpu.a = MariaObjectProbeAt(cpu.x, cpu.a, cpu.y);
    abi_nz(cpu.a);
}

/*
 * @routine 01E2:476 MariaObjectProbeAtBit1
 * @run 6E:CC76
 * WHAT IT DOES: MariaObjectProbeAt's answer, bit 1 only.
 * HOW: A BSR to MariaObjectProbeAt, then AND #$02.
 * WAITS: no.
 * Entry: as MariaObjectProbeAt. Exit: A the bit, Z from it; X kept. Its callers branch on Z.
 */
uint8_t MariaObjectProbeAtBit1(uint8_t object, uint8_t across, uint8_t down)
{
    uint8_t answer;

    jsr_push(0xCC78);
    answer = MariaObjectProbeAt(object, across, down);
    jsr_pop();
    return (uint8_t)(answer & 0x02);
}

void abi_MariaObjectProbeAtBit1(void)
{
    cpu.a = MariaObjectProbeAtBit1(cpu.x, cpu.a, cpu.y);
    abi_nz(cpu.a);
}

/*
 * @routine 01E2:47B MariaObjectProbeAtSolid
 * @run 6E:CC7B
 * WHAT IT DOES: MariaObjectProbeAt's answer, bits 0 and 4 only.
 * HOW: A BSR to MariaObjectProbeAt, then AND #$11.
 * WAITS: no.
 * Entry: as MariaObjectProbeAt. Exit: A the bits, Z from them; X kept. Its callers read A and Z.
 */
uint8_t MariaObjectProbeAtSolid(uint8_t object, uint8_t across, uint8_t down)
{
    uint8_t answer;

    jsr_push(0xCC7D);
    answer = MariaObjectProbeAt(object, across, down);
    jsr_pop();
    return (uint8_t)(answer & 0x11);
}

void abi_MariaObjectProbeAtSolid(void)
{
    cpu.a = MariaObjectProbeAtSolid(cpu.x, cpu.a, cpu.y);
    abi_nz(cpu.a);
}

/*
 * @routine 01E2:431 MariaObjectProbeBelow
 * @run 6E:CC31
 * WHAT IT DOES: Reads the terrain A rows below an object: bits 0 and 4 of the answer, or nothing for an answer with
 * bit 7 set.
 * HOW: The offset to zTemp06 (zTemp04, zTemp05 and zTemp07 zero), MariaObjectProbe, then AND #$11, or CLA on N set.
 * WAITS: no.
 * Entry: A rows down, X the object. Exit: A the bits, or 0; X kept. Its callers branch on Z from it.
 */
uint8_t MariaObjectProbeBelow(uint8_t object, uint8_t down)
{
    ProbeRead found;

    WR8(ZP->temp06, down);
    WR8(ZP->temp07, 0);
    WR8(ZP->temp04, 0);
    WR8(ZP->temp05, 0);
    jsr_push(0xCC3C);
    found = probe(object);
    jsr_pop();
    if (found.negative) {
        return 0;
    }
    return (uint8_t)(found.answer & 0x11);
}

void abi_MariaObjectProbeBelow(void)
{
    cpu.a = MariaObjectProbeBelow(cpu.x, cpu.a);
    abi_nz(cpu.a);
}

/*
 * @routine 01E2:443 MariaObjectProbeBelowAny
 * @run 6E:CC43
 * WHAT IT DOES: Reads the terrain A rows below an object: bits 0, 4 and 5 of the answer.
 * HOW: The offset to zTemp06 (zTemp04, zTemp05 and zTemp07 zero), MariaObjectProbe, then AND #$31.
 * WAITS: no.
 * Entry: A rows down, X the object. Exit: A the bits, Z from them; X kept. Its callers read A and Z.
 */
uint8_t MariaObjectProbeBelowAny(uint8_t object, uint8_t down)
{
    uint8_t answer;

    WR8(ZP->temp06, down);
    WR8(ZP->temp07, 0);
    WR8(ZP->temp04, 0);
    WR8(ZP->temp05, 0);
    jsr_push(0xCC4E);
    answer = MariaObjectProbe(object);
    jsr_pop();
    return (uint8_t)(answer & 0x31);
}

void abi_MariaObjectProbeBelowAny(void)
{
    cpu.a = MariaObjectProbeBelowAny(cpu.x, cpu.a);
    abi_nz(cpu.a);
}

/*
 * @routine 01E1:473 MariaStagePointStep
 * @run 6E:C473
 * WHAT IT DOES: Gives the stage overlay's entry at $8009 the point in zTemp08-09, then moves the point $40 on and
 * counts X down.
 * HOW: The JSR to $8009 (the C of the routine resident there), a 16-bit add of $0040, DEX.
 * WAITS: no.
 * Entry: X the count, A OBJ_WORK_K's value: the registers the stage's routine is entered with. Exit: X (*count) one
 * less than the stage's routine left it, Z (the result) from it; its one caller loops on Z.
 */
bool MariaStagePointStep(uint8_t *count, uint8_t value)
{
    Sum lo;

    cpu.a = value;                                        /* the stage's routine is entered with these */
    cpu.x = *count;
    call_routine(0xC476, OverlayEntry3);
    value = RD8(ZP->temp08);
    lo = add_bytes(value, PROBE_ROW_STEP, false);
    WR8(ZP->temp08, lo.value);
    value = RD8(ZP->temp09);
    WR8(ZP->temp09, add_bytes(0, value, lo.carry).value);
    *count = (uint8_t)(cpu.x - 1);                        /* X as the stage's routine left it */
    return *count == 0;
}

void abi_MariaStagePointStep(void)
{
    uint8_t count = cpu.x;
    bool zero = MariaStagePointStep(&count, cpu.a);

    cpu.x = count;
    abi_nz(zero ? 0 : 1);
}

/*
 * @routine 01E1:456 MariaStagePointRow
 * @run 6E:C456
 * WHAT IT DOES: Gives the stage overlay's entry at $8009 six points $40 apart from $6080, each with her OBJ_WORK_K in
 * A; whatever the stage's code leaves in zTemp0F is her OBJ_WORK_K after; her OBJ_WORK_J counts one down.
 * HOW: MariaStagePointStep six times (X 6 down to 0).
 * WAITS: no.
 * Entry: nothing. Exit: Z (the result) from the new OBJ_WORK_J; its one caller branches on it.
 */
bool MariaStagePointRow(void)
{
    uint8_t value, count = PROBE_ROW_POINTS;
    bool zero;

    WR8(ZP->temp09, PROBE_ROW_HI);
    WR8(ZP->temp08, PROBE_ROW_LO);
    do {
        value = RD8(OBJ->work_k[OBJECT_PLAYER]);
        WR8(ZP->temp0f, value);
        JSR_AT(0xC468, zero = MariaStagePointStep(&count, value));
    } while (!zero);
    value = RD8(ZP->temp0f);
    WR8(OBJ->work_k[OBJECT_PLAYER], value);
    return DEC8(OBJ->work_j[OBJECT_PLAYER]) == 0;
}

void abi_MariaStagePointRow(void)
{
    abi_nz(MariaStagePointRow() ? 0 : 1);
}

/*
 * @routine 01E1:443 MariaStagePointFrame
 * @run 6E:C443
 * WHAT IT DOES: A frame of her stage's point row (step 2 of the state that runs it): the columns under her, the floor
 * and the landing, then MariaStagePointRow; when its count in OBJ_WORK_J runs out, zField89 is set to 1.
 * HOW: MariaReadColumns, MariaFloorCheck, MariaLandOnFloor; a BSR to MariaStagePointRow, whose Z says the count ran
 * out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads (MariaDeathFrame reaches it by a tail JMP).
 */
void MariaStagePointFrame(void)
{
    bool done;

    JSR_AT(0xC446, (void)MariaReadColumns());
    JSR_AT(0xC449, (void)MariaFloorCheck());
    JSR_AT(0xC44C, (void)MariaLandOnFloor());
    JSR_AT(0xC44E, done = MariaStagePointRow());
    if (!done) {
        return;
    }
    WR8(ZP->field89, STAGE_STEP_DONE);
}

void abi_MariaStagePointFrame(void)
{
    MariaStagePointFrame();
}
