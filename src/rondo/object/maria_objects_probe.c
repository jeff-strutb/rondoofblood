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

/* LDA: A, N and Z from it. */
static void p_lda(uint8_t value)
{
    cpu.a = value;
    abi_nz(value);
}

/* An ADC's result into the processor: A, N and Z, C, V. */
static void p_sum(Sum s)
{
    p_lda(s.value);
    abi_flag(P_C, s.carry);
    abi_flag(P_V, s.overflow);
}

/* What a probe found: the answer in A, and N as the read left it (MariaObjectProbeBelow branches on it). */
typedef struct {
    uint8_t answer;
    bool negative;
} ProbeRead;

/* N as the terrain read leaves it: from the answer, from the compare with $9C past the handled tiles, or as the
 * overlay's own read left it. */
static bool read_negative(TileRead read)
{
    switch (read.kind) {
    case TILE_PAST_HANDLED:
        return ((uint8_t)(read.attribute - 0x9C) & 0x80) != 0;
    case TILE_BY_ORIGINAL:
        return (cpu.p & P_N) != 0;
    default:
        return (tile_answer(read) & 0x80) != 0;
    }
}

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
    TileRead read;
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
    /* A stage overlay whose read has no C is entered with the processor as the JMP leaves it. */
    cpu.x = object;
    cpu.a = s.value;
    abi_nz(s.value);
    abi_flag(P_C, s.carry);
    abi_flag(P_V, s.overflow);
    read = StageTileRead();
    found.answer = tile_answer(read);
    found.negative = read_negative(read);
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
 * Entry: X the count, the rest as the stage's code takes them. Exit: A the point's high byte, C and V from its add, X
 * one less, N and Z from it; Y as the stage's code left it.
 */
void MariaStagePointStep(void)
{
    uint8_t value;
    Sum lo, hi;

    call_routine(0xC476, OverlayEntry3);
    value = RD8(ZP->temp08);
    lo = add_bytes(value, PROBE_ROW_STEP, false);
    WR8(ZP->temp08, lo.value);
    value = RD8(ZP->temp09);
    hi = add_bytes(0, value, lo.carry);
    WR8(ZP->temp09, hi.value);
    p_sum(hi);
    cpu.x = (uint8_t)(cpu.x - 1);
    abi_nz(cpu.x);
}

void abi_MariaStagePointStep(void)
{
    MariaStagePointStep();
}

/*
 * @routine 01E1:456 MariaStagePointRow
 * @run 6E:C456
 * WHAT IT DOES: Gives the stage overlay's entry at $8009 six points $40 apart from $6080, each with her OBJ_WORK_K in
 * A; whatever the stage's code leaves in zTemp0F is her OBJ_WORK_K after; her OBJ_WORK_J counts one down.
 * HOW: MariaStagePointStep six times (X 6 down to 0).
 * WAITS: no.
 * Entry: as the stage's code takes them. Exit: A zTemp0F, N and Z from the new OBJ_WORK_J, X 0; C and V from the
 * last point's add; Y as the stage's code left it.
 */
void MariaStagePointRow(void)
{
    uint8_t value;

    WR8(ZP->temp09, PROBE_ROW_HI);
    WR8(ZP->temp08, PROBE_ROW_LO);
    cpu.x = PROBE_ROW_POINTS;
    do {
        value = RD8(OBJ->work_k[OBJECT_PLAYER]);
        p_lda(value);
        WR8(ZP->temp0f, value);
        jsr_push(0xC468);
        MariaStagePointStep();
        jsr_pop();
    } while (!(cpu.p & P_Z));
    value = RD8(ZP->temp0f);
    cpu.a = value;
    WR8(OBJ->work_k[OBJECT_PLAYER], value);
    abi_nz(DEC8(OBJ->work_j[OBJECT_PLAYER]));
}

void abi_MariaStagePointRow(void)
{
    MariaStagePointRow();
}

/*
 * @routine 01E1:443 MariaStagePointFrame
 * @run 6E:C443
 * WHAT IT DOES: A frame of her stage's point row (step 2 of the state that runs it): the columns under her, the floor
 * and the landing, then MariaStagePointRow; when its count in OBJ_WORK_J runs out, zField89 is set to 1.
 * HOW: MariaReadColumns, MariaFloorCheck, MariaLandOnFloor; a BSR to MariaStagePointRow, whose Z says the count ran
 * out.
 * WAITS: no.
 * Entry: nothing. Exit: as MariaStagePointRow; at the end A 1, N and Z from it.
 */
void MariaStagePointFrame(void)
{
    ColumnsEnd columns;
    FloorResult floor;
    LandingLift landing;

    jsr_push(0xC446);
    columns = MariaReadColumns();
    jsr_pop();
    columns_exit_shim(columns);
    jsr_push(0xC449);
    floor = MariaFloorCheck();
    jsr_pop();
    floor_check_exit_shim(floor);
    jsr_push(0xC44C);
    landing = MariaLandOnFloor();
    jsr_pop();
    landing_exit_shim(landing);
    jsr_push(0xC44E);
    MariaStagePointRow();
    jsr_pop();
    if (!(cpu.p & P_Z)) {
        return;
    }
    p_lda(STAGE_STEP_DONE);
    WR8(ZP->field89, STAGE_STEP_DONE);
}

void abi_MariaStagePointFrame(void)
{
    MariaStagePointFrame();
}
