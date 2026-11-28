/*
 * Routines of the stages' programs that the code map does not reach: sweep.py's candidates, read and filed. Several
 * run in many places; those have one body, told its run address. Nothing is known to reach these routines unless a
 * table or a call named in a header does.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "ops6280.h"
#include "routines.h"
#include "common_objects.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "stage_ops_c.h"
#include "stage_unreached_c.h"

/* The tail of HomeAroundSlot16_13FC (calls_b42), which these states call at $BB74: with A the object's angle and zTemp02
 * the angle wanted, within 4 of it adds the step at $2700 to the speed word OBJ_WORK_E:F, holding it at the limit at
 * $26FF; otherwise, while OBJ_WORK_E is not 0, takes the step at $2701 off it. */
static void home_tail_(uint8_t slot)
{
    op_sec();
    op_sbc(RD8(ZP->temp02));
    op_clc();
    op_adc(0x04);
    op_cmp(0x08);
    if (flag_c()) {
        goto at_BBA3;
    }
    op_lda(RD8(OBJ->work_e[slot]));
    op_cmp(RD8(LEVEL->stream_count.hi));
    if (flag_c()) {
        op_lda(RD8(LEVEL->stream_count.hi));
        WR8(OBJ->work_e[slot], cpu.a);
        WR8(OBJ->work_f[slot], 0);
        return;
    }
    op_lda(RD8(OBJ->work_f[slot]));
    op_clc();
    op_adc(RD8(LEVEL->stream_count.lo));
    WR8(OBJ->work_f[slot], cpu.a);
    op_lda(RD8(OBJ->work_e[slot]));
    op_adc(0x00);
    WR8(OBJ->work_e[slot], cpu.a);
at_BBA2:
    return;
at_BBA3:
    op_lda(RD8(OBJ->work_e[slot]));
    if (flag_z()) {
        goto at_BBA2;
    }
    op_lda(RD8(OBJ->work_f[slot]));
    op_sec();
    op_sbc(RD8(LEVEL->stream_step.lo));
    WR8(OBJ->work_f[slot], cpu.a);
    op_lda(RD8(OBJ->work_e[slot]));
    op_sbc(0x00);
    WR8(OBJ->work_e[slot], cpu.a);
}

/*
 * @routine 025A:39C DrawScriptBThenClear025A
 * @run 70:AB9C
 * WHAT IT DOES: Draws tile script 0, item $0B, and clears the object (Stage 00's overlay).
 * HOW: DrawTileScript and ClearObject. The pointer table before it ends here.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void DrawScriptBThenClear025A(void)
{
    op_lda(0x0B);
    op_cly();
    {
        uint8_t item;
        uint8_t group;

        jsr_push(0xABA2);
        item = cpu.a;
        group = cpu.y;
        abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
        jsr_pop();
    }
    jsr_push(0xABA5);
    ClearObject(cpu.x);
    jsr_pop();
}

void abi_DrawScriptBThenClear025A(void)
{
    DrawScriptBThenClear025A();
}

/* StartNextUnlessTakenAt: the body of the places below, at: the place's run address,
 * mask: where its program's BitMaskFromIndex lies. */
enum {
    StartNextUnlessTakenFrames = 0x24,   /* the frame for each OBJ_START_ARG */
};

void StartNextUnlessTakenAt(uint16_t at, uint16_t mask)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push((uint16_t)(at + 0x8));
            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_ldy(RD8(OBJ->start_arg[cpu.x]));
        op_lda(rd8((uint16_t)((uint16_t)(at + StartNextUnlessTakenFrames) + cpu.y)));
        WR8(OBJ->frame[cpu.x], cpu.a);
        call_routine((uint16_t)(at + 0x14), mask);
        WR8(ZP->temp00, cpu.a);
        op_and(RD8(ZP->field91));
        if (flag_z()) {
            op_txa();
            op_tay();
            op_iny();
            jsr_push((uint16_t)(at + 0x20));
            ClearObjectInY(cpu.y);
            jsr_pop();
            jsr_push((uint16_t)(at + 0x23));
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
            jsr_pop();
        }
    }
}

/*
 * @routine 025A:540 StartNextUnlessTaken025A
 * @run 70:AD40
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken025A(void)
{
    StartNextUnlessTakenAt(0xAD40, 0xA855);
}

void abi_StartNextUnlessTaken025A(void)
{
    StartNextUnlessTaken025A();
}

/*
 * @routine 032A:612 StartNextUnlessTaken032A
 * @run 74:AE12
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken032A(void)
{
    StartNextUnlessTakenAt(0xAE12, 0xA959);
}

void abi_StartNextUnlessTaken032A(void)
{
    StartNextUnlessTaken032A();
}

/*
 * @routine 044A:646 StartNextUnlessTaken044A
 * @run 74:AE46
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken044A(void)
{
    StartNextUnlessTakenAt(0xAE46, 0xA959);
}

void abi_StartNextUnlessTaken044A(void)
{
    StartNextUnlessTaken044A();
}

/*
 * @routine 051A:673 StartNextUnlessTaken051A
 * @run 70:AE73
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken051A(void)
{
    StartNextUnlessTakenAt(0xAE73, 0xA855);
}

void abi_StartNextUnlessTaken051A(void)
{
    StartNextUnlessTaken051A();
}

/*
 * @routine 05CA:50E StartNextUnlessTaken05CA
 * @run 70:AD0E
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken05CA(void)
{
    StartNextUnlessTakenAt(0xAD0E, 0xA855);
}

void abi_StartNextUnlessTaken05CA(void)
{
    StartNextUnlessTaken05CA();
}

/*
 * @routine 072A:542 StartNextUnlessTaken072A
 * @run 70:AD42
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken072A(void)
{
    StartNextUnlessTakenAt(0xAD42, 0xA855);
}

void abi_StartNextUnlessTaken072A(void)
{
    StartNextUnlessTaken072A();
}

/*
 * @routine 07DF:579 SetUpSlotChain07DF
 * @run 71:D579
 * WHAT IT DOES: State 1 of ByState07DFD52D. Clears the door-ready byte, steps the state on and starts kind $39
 * objects: nine in the slots above its own, each $10 pixels higher than the one before and a pixel right, each
 * naming the slot before it in OBJ_WORK_G (the ninth takes frame 2); one in slot $2C naming the ninth; then
 * eighteen in slots $2D to $3E, naming the slots a table gives. Then sets OBJ_WORK_E $0A in slots $36 and $2D and
 * clears the object's frame (Stage 04's overlay).
 * HOW: Two loops of ClearObjectInY, StartObjectAtPlace and LoadRecordInSlotY07DF counted in zTemp04, with the
 * height carried in zTemp02-03.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    SetUpSlotChain07DFSlotValues = 0xD68D,   /* OBJ_WORK_G by slot number: the first byte read is at $D6BA, for slot $2D */
};

void SetUpSlotChain07DF(void)
{
    wr8((uint16_t)(HitAttackFlags), 0);
    RMW8(OBJ->state[cpu.x], v, f_inc(v));
    WR8(OBJ->work_e[cpu.x], 0);
    WR8(OBJ->work_i[cpu.x], 0);
    op_lda(0xC0);
    WR8(OBJ->work_f[cpu.x], cpu.a);
    op_lda(0xA0);
    WR8(OBJ->work_h[cpu.x], cpu.a);
    op_txa();
    WR8(OBJ->work_g[cpu.x], cpu.a);
    op_tay();
    op_iny();
    op_lda(0x09);
    WR8(ZP->temp04, cpu.a);
    op_lda(RD8(OBJ->y_lo[cpu.x]));
    WR8(ZP->temp02, cpu.a);
    op_lda(RD8(OBJ->y_hi[cpu.x]));
    WR8(ZP->temp03, cpu.a);
    do {
        jsr_push(0xD5A6);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_lda(0x39);
        jsr_push(0xD5AB);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        jsr_push(0xD5AE);
        LoadRecordInSlotY07DF();
        jsr_pop();
        op_tya();
        cpu.a = f_dec(cpu.a);
        WR8(OBJ->work_g[cpu.y], cpu.a);
        op_lda(0x10);
        WR8(OBJ->work_e[cpu.y], cpu.a);
        op_lda(0xC0);
        WR8(OBJ->work_f[cpu.y], cpu.a);
        op_lda(0xA0);
        WR8(OBJ->work_h[cpu.y], cpu.a);
        op_lda(RD8(OBJ->state[cpu.x]));
        WR8(OBJ->state[cpu.y], cpu.a);
        op_lda(RD8(ZP->temp02));
        op_sec();
        op_sbc(0x10);
        WR8(ZP->temp02, cpu.a);
        WR8(OBJ->y_lo[cpu.y], cpu.a);
        op_lda(RD8(ZP->temp03));
        op_sbc(0x00);
        WR8(ZP->temp03, cpu.a);
        WR8(OBJ->y_hi[cpu.y], cpu.a);
        op_lda(RD8(OBJ->x_lo[cpu.y]));
        cpu.a = f_inc(cpu.a);
        WR8(OBJ->x_lo[cpu.y], cpu.a);
        op_lda(0x01);
        WR8(OBJ->frame[cpu.y], cpu.a);
        op_iny();
        RMW8(ZP->temp04, v, f_dec(v));
    } while (!flag_z());
    op_dey();
    op_lda(0x02);
    WR8(OBJ->frame[cpu.y], cpu.a);
    op_tya();
    WR8(OBJ->work_j[cpu.x], cpu.a);
    op_ldy(0x2C);
    jsr_push(0xD5FB);
    ClearObjectInY(cpu.y);
    jsr_pop();
    op_lda(RD8(OBJ->work_j[cpu.x]));
    WR8(OBJ->work_g[cpu.y], cpu.a);
    op_lda(0x39);
    jsr_push(0xD606);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
    jsr_push(0xD609);
    LoadRecordInSlotY07DF();
    jsr_pop();
    op_lda(0x0A);
    WR8(OBJ->work_e[cpu.y], cpu.a);
    op_lda(0xA0);
    WR8(OBJ->work_h[cpu.y], cpu.a);
    op_lda(RD8(OBJ->state[cpu.x]));
    WR8(OBJ->state[cpu.y], cpu.a);
    op_lda(0x14);
    WR8(OBJ->frame[cpu.y], cpu.a);
    op_lda(0x02);
    WR8(OBJ->work_i[cpu.y], cpu.a);
    op_iny();
    op_lda(0x12);
    WR8(ZP->temp04, cpu.a);
    do {
        jsr_push(0xD62B);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_lda(0x39);
        jsr_push(0xD630);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        jsr_push(0xD633);
        LoadRecordInSlotY07DF();
        jsr_pop();
        op_lda(rd8((uint16_t)(SetUpSlotChain07DFSlotValues + cpu.y)));
        WR8(OBJ->work_g[cpu.y], cpu.a);
        op_lda(0x14);
        WR8(OBJ->work_e[cpu.y], cpu.a);
        op_lda(0x00);
        WR8(OBJ->work_f[cpu.y], cpu.a);
        op_lda(0xA0);
        WR8(OBJ->work_h[cpu.y], cpu.a);
        op_lda(RD8(OBJ->state[cpu.x]));
        WR8(OBJ->state[cpu.y], cpu.a);
        op_lda(0x09);
        op_cpy(0x36);
        if (flag_c()) {
            op_lda(0x05);
        }
        WR8(OBJ->work_k[cpu.y], cpu.a);
        op_lda(0x03);
        WR8(OBJ->work_i[cpu.y], cpu.a);
        op_iny();
        RMW8(ZP->temp04, v, f_dec(v));
    } while (!flag_z());
    op_lda(0x0A);
    WR8(OBJ->work_e[0x36], cpu.a);
    op_lda(0x0A);
    WR8(OBJ->work_e[0x2D], cpu.a);
    WR8(OBJ->frame[cpu.x], 0);
}

void abi_SetUpSlotChain07DF(void)
{
    SetUpSlotChain07DF();
}

/*
 * @routine 07DF:671 ShakeAnchorOrSag07DF
 * @run 71:D671
 * WHAT IT DOES: State 3 of ByState07DFD52D. With OBJ_WORK_I 3 puts the Y low byte at the Y speed high byte less the
 * byte at $3E23. Otherwise, only in the slot OBJ_WORK_G names and while OBJ_WORK_H is not 0, counts OBJ_WORK_H down
 * and sets $3E23 to a random 0 to 7 (to 1 on the last count), then sets the Y low bytes of slots $51, 0 and $4C by
 * that amount (half of it for $4C) (Stage 04's overlay).
 * HOW: Compares, DEC, NextRandom, subtracts through zTemp00.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void ShakeAnchorOrSag07DF(uint8_t slot)
{
    op_lda(RD8(OBJ->work_i[slot]));
    op_cmp(0x03);
    if (flag_z()) {
        op_lda(RD8(OBJ->vy_hi[slot]));
        op_sec();
        op_sbc(RD8(SCROLL->y_lo[0x03]));
        WR8(OBJ->y_lo[slot], cpu.a);
        return;
    }
    op_txa();
    op_cmp(RD8(OBJ->work_g[slot]));
    if (!flag_z()) {
        /* branches to the RTS at $D670 */
        return;
    }
    op_lda(RD8(OBJ->work_h[slot]));
    if (flag_z()) {
        /* branches to the RTS at $D670 */
        return;
    }
    RMW8(OBJ->work_h[slot], v, f_dec(v));
    if (!flag_z()) {
        jsr_push(0xD696);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x07);
    }
    WR8(SCROLL->y_lo[0x03], cpu.a);
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->vy_hi[0x51]));
    op_sec();
    op_sbc(RD8(ZP->temp00));
    WR8(OBJ->y_lo[0x51], cpu.a);
    op_lda(0xAA);
    op_sec();
    op_sbc(RD8(ZP->temp00));
    WR8(OBJ->y_lo[0x00], cpu.a);
    RMW8(ZP->temp00, v, f_lsr(v));
    op_lda(RD8(OBJ->vy_hi[0x4C]));
    op_sec();
    op_sbc(RD8(ZP->temp00));
    WR8(OBJ->y_lo[0x4C], cpu.a);
}

void abi_ShakeAnchorOrSag07DF(void)
{
    ShakeAnchorOrSag07DF(cpu.x);
}

/*
 * @routine 07DF:6CC LoadRecordInSlotY07DF
 * @run 71:D6CC
 * WHAT IT DOES: Loads the object record of the slot in Y, keeping X and Y (Stage 04's overlay).
 * HOW: PHX, TYA, TAX, PHY around LoadObjectRecord.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void LoadRecordInSlotY07DF(void)
{
    op_phx();
    op_tya();
    op_tax();
    op_phy();
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xD6D3);
        last = LoadObjectRecord(cpu.x, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_ply();
    op_plx();
}

void abi_LoadRecordInSlotY07DF(void)
{
    LoadRecordInSlotY07DF();
}

/*
 * @routine 07DF:6D6 StartAheadOfSlot07DF
 * @run 71:D6D6
 * WHAT IT DOES: With A the object's slot, starts a kind $39 object in the slot before it, sets that one's X low
 * byte $18 less than the object's, takes 1 off its X high byte, sets its Y low byte $30 less than the object's,
 * loads its record, and gives it OBJ_WORK_H 0, the object's state, frame $15 and OBJ_WORK_I 4 (Stage 04's overlay).
 * HOW: DEC A, TAY, ClearObjectInY, StartObjectAtPlace, byte subtracts without borrow into the high bytes,
 * LoadRecordInSlotY07DF.
 * WAITS: no.
 * Entry: X as the caller set it; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as
 * its last instruction or call left them.
 */
void StartAheadOfSlot07DF(void)
{
    cpu.a = f_dec(cpu.a);
    op_tay();
    jsr_push(0xD6DB);
    ClearObjectInY(cpu.y);
    jsr_pop();
    op_lda(0x39);
    jsr_push(0xD6E0);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
    op_lda(RD8(OBJ->x_lo[cpu.x]));
    op_sec();
    op_sbc(0x18);
    WR8(OBJ->x_lo[cpu.y], cpu.a);
    op_lda(RD8(OBJ->x_hi[cpu.y]));
    cpu.a = f_dec(cpu.a);
    WR8(OBJ->x_hi[cpu.y], cpu.a);
    op_lda(RD8(OBJ->y_lo[cpu.x]));
    op_sec();
    op_sbc(0x30);
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    jsr_push(0xD6FB);
    LoadRecordInSlotY07DF();
    jsr_pop();
    op_lda(0x00);
    WR8(OBJ->work_h[cpu.y], cpu.a);
    op_lda(RD8(OBJ->state[cpu.x]));
    WR8(OBJ->state[cpu.y], cpu.a);
    op_lda(0x15);
    WR8(OBJ->frame[cpu.y], cpu.a);
    op_lda(0x04);
    WR8(OBJ->work_i[cpu.y], cpu.a);
}

void abi_StartAheadOfSlot07DF(void)
{
    StartAheadOfSlot07DF();
}

/*
 * @routine 07DF:711 SwingSlotChain07DF
 * @run 71:D711
 * WHAT IT DOES: State 2 of ByState07DFD52D, by OBJ_WORK_I. 1 does nothing. With OBJ_WORK_H not 0, counts it down
 * and at 0, in the slot OBJ_WORK_G names, runs StartAheadOfSlot07DF. Otherwise 4 adds 4 to the angle OBJ_WORK_F and
 * moves $40/256 along it, then moves again with an X speed of $0090 only. Any other swings about the slot
 * OBJ_WORK_G names: with OBJ_WORK_I 2 it first sets the angle $E0; it puts itself at that slot's place and moves by
 * OBJ_WORK_E whole pixels at the angle, stores its Y low byte in the Y speed high byte and counts the angle down;
 * on reaching $7F it steps the state on, and with OBJ_WORK_I 0 clears the frame and, in the slot OBJ_WORK_G names,
 * clears the frames of slots $2C to $30 and $36 to $39, sets OBJ_WORK_H $18, keeps the Y low bytes of slots $4C and
 * $51 and writes two strips of 16 tile map words. With OBJ_WORK_I 3 it moves at half the angle; at the angle $C0 or
 * $40 it steps the state on and, in slot $36, starts the object in slot $50, and at another angle that is a
 * multiple of 16, not 0, raises OBJ_WORK_K; its frame is OBJ_WORK_K on the first screen, else 0 (Stage 04's
 * overlay).
 * HOW: Branches on Y, SetVelocityFromAngle, ApplyVelocity, CopyObjectPlace through PHX/PLY, two VRAM loops of 16
 * bytes from a table with ST2 $73 as the high byte.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    SwingSlotChain07DFTiles = 0xD845,   /* the low tile bytes of the two strips */
};

void SwingSlotChain07DF(void)
{
    op_ldy(RD8(OBJ->work_i[cpu.x]));
    op_cpy(0x01);
    if (flag_z()) {
        /* branches to the RTS at $D710 */
        return;
    }
    op_lda(RD8(OBJ->work_h[cpu.x]));
    if (!flag_z()) {
        RMW8(OBJ->work_h[cpu.x], v, f_dec(v));
        if (!flag_z()) {
            /* branches to the RTS at $D710 */
            return;
        }
        op_txa();
        op_cmp(RD8(OBJ->work_g[cpu.x]));
        if (flag_z()) {
            StartAheadOfSlot07DF();
            return;
        }
        return;
    }
    op_cpy(0x04);
    if (flag_z()) {
        op_lda(0x40);
        WR8(ZP->temp00, cpu.a);
        WR8(ZP->temp01, 0);
        op_lda(RD8(OBJ->work_f[cpu.x]));
        op_clc();
        op_adc(0x04);
        WR8(OBJ->work_f[cpu.x], cpu.a);
        jsr_push(0xD73F);
        scale_exit_shim(SetVelocityFromAngle(cpu.a, cpu.x));
        jsr_pop();
        jsr_push(0xD742);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        jsr_pop();
        op_lda(0x90);
        WR8(OBJ->vx_lo[cpu.x], cpu.a);
        WR8(OBJ->vx_hi[cpu.x], 0);
        WR8(OBJ->vy_lo[cpu.x], 0);
        WR8(OBJ->vy_hi[cpu.x], 0);
        axis_move_exit_shim(ApplyVelocity(cpu.x));
        return;
    }
    op_cpy(0x02);
    if (flag_z()) {
        op_lda(0xE0);
        WR8(OBJ->work_f[cpu.x], cpu.a);
    }
    WR8(ZP->temp00, 0);
    op_lda(RD8(OBJ->work_e[cpu.x]));
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_cpy(0x03);
    if (flag_z()) {
        op_cmp(0xC0);
        if (!flag_z()) {
            op_cmp(0x40);
            if (!flag_z()) {
                goto at_D7A4;
            }
        }
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
        op_cpx(0x36);
        if (!flag_z()) {
            goto at_D7AE;
        }
        op_phx();
        op_ldy(0x50);
        jsr_push(0xD77F);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_lda(0x39);
        op_ldx(0x2C);
        jsr_push(0xD786);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        op_ldx(0x50);
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xD78B);
            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_plx();
        op_lda(RD8(OBJ->state[cpu.x]));
        WR8(OBJ->state[0x50], cpu.a);
        op_lda(0x17);
        WR8(OBJ->frame[0x50], cpu.a);
        op_lda(0x03);
        WR8(OBJ->work_i[0x50], cpu.a);
        op_lda(RD8(OBJ->y_lo[0x50]));
        WR8(OBJ->vy_hi[0x50], cpu.a);
        goto at_D7AE;
at_D7A4:
        op_tay();
        if (!flag_z()) {
            op_and(0x0F);
            if (flag_z()) {
                RMW8(OBJ->work_k[cpu.x], v, f_inc(v));
            }
        }
at_D7AE:
        WR8(OBJ->frame[cpu.x], 0);
        op_lda(RD8(OBJ->x_hi[cpu.x]));
        if (flag_z()) {
            op_lda(RD8(OBJ->work_k[cpu.x]));
            WR8(OBJ->frame[cpu.x], cpu.a);
        }
        op_lda(RD8(OBJ->work_f[cpu.x]));
        op_pha();
        cpu.a = f_asl(cpu.a);
        op_pla();
        cpu.a = f_ror(cpu.a);
    }
    jsr_push(0xD7C6);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, cpu.x));
    jsr_pop();
    op_phx();
    op_ply();
    op_lda(RD8(OBJ->work_g[cpu.x]));
    op_tax();
    jsr_push(0xD7CF);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    op_tya();
    op_tax();
    jsr_push(0xD7D4);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->y_lo[cpu.x]));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    RMW8(OBJ->work_f[cpu.x], v, f_dec(v));
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_cmp(0x7F);
    if (flag_z()) {
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
        op_lda(RD8(OBJ->work_i[cpu.x]));
        if (flag_z()) {
            WR8(OBJ->frame[cpu.x], 0);
            op_txa();
            op_cmp(RD8(OBJ->work_g[cpu.x]));
            if (flag_z()) {
                op_cla();
                op_ldy(0x03);
                do {
                    WR8(OBJ->frame[cpu.y + 45], cpu.a);
                    WR8(OBJ->frame[cpu.y + 54], cpu.a);
                    op_dey();
                } while (!flag_n());
                WR8(OBJ->frame[0x2C], 0);
                op_lda(0x18);
                WR8(OBJ->work_h[cpu.x], cpu.a);
                op_lda(RD8(OBJ->y_lo[0x4C]));
                WR8(OBJ->vy_hi[0x4C], cpu.a);
                op_lda(RD8(OBJ->y_lo[0x51]));
                WR8(OBJ->vy_hi[0x51], cpu.a);
                jsr_push(0xD818);
                SelectVramWriteAddress();
                cpu.a = STAGE_C_VDC_MAWR;
                jsr_pop();
                op_st1(0x2C);
                op_st2(0x06);
                jsr_push(0xD81F);
                SelectVramData();
                cpu.a = STAGE_C_VDC_VRAM;
                abi_nz(STAGE_C_VDC_VRAM);
                jsr_pop();
                op_clx();
                do {
                    op_lda(rd8((uint16_t)(SwingSlotChain07DFTiles + cpu.x)));
                    WR8(VDC->data_lo, cpu.a);
                    op_st2(0x73);
                    op_inx();
                    op_cpx(0x10);
                } while (!flag_z());
                jsr_push(0xD830);
                SelectVramWriteAddress();
                cpu.a = STAGE_C_VDC_MAWR;
                jsr_pop();
                op_st1(0x6C);
                op_st2(0x06);
                jsr_push(0xD837);
                SelectVramData();
                cpu.a = STAGE_C_VDC_VRAM;
                abi_nz(STAGE_C_VDC_VRAM);
                jsr_pop();
                do {
                    op_lda(rd8((uint16_t)(SwingSlotChain07DFTiles + cpu.x)));
                    WR8(VDC->data_lo, cpu.a);
                    op_st2(0x73);
                    op_inx();
                    op_cpx(0x20);
                } while (!flag_z());
            }
        }
    }
}

void abi_SwingSlotChain07DF(void)
{
    SwingSlotChain07DF();
}

/*
 * @routine 088C:67C ClearNextUnlessTaken088C
 * @run 70:BE7C
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot. In any other state does nothing. The StartNextUnlessTaken
 * of this program starts nothing.
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex at $A855, an AND with zField91, ClearObjectInY.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    ClearNextUnlessTaken088CFrames = 0xBE9D,   /* the frame for each OBJ_START_ARG */
};

void ClearNextUnlessTaken088C(void)
{
    op_lda(RD8(OBJ->state[cpu.x]));
    if (flag_z()) {
        {
            uint8_t nz;
            bool carry;
            uint8_t last;

            jsr_push(0xBE84);
            last = LoadObjectRecord(cpu.x, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        op_ldy(RD8(OBJ->start_arg[cpu.x]));
        op_lda(rd8((uint16_t)(ClearNextUnlessTaken088CFrames + cpu.y)));
        WR8(OBJ->frame[cpu.x], cpu.a);
        call_routine(0xBE90, 0xA855);
        WR8(ZP->temp00, cpu.a);
        op_and(RD8(ZP->field91));
        if (flag_z()) {
            op_txa();
            op_tay();
            op_iny();
            jsr_push(0xBE9C);
            ClearObjectInY(cpu.y);
            jsr_pop();
        }
    }
}

void abi_ClearNextUnlessTaken088C(void)
{
    ClearNextUnlessTaken088C();
}

/*
 * @routine 0A9C:210 StartListedKind0A9C
 * @run 70:BA10
 * WHAT IT DOES: Starts one of eight kinds a table lists, chosen at random, by StartKindInYGuarded0A9C (Stage 06's
 * overlay).
 * HOW: NextRandom AND 7 indexes the table with Y kept, then a branch.
 * WAITS: no.
 * Entry: Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
enum {
    StartListedKind0A9CKinds = 0xBA4C,   /* the eight kinds */
};

void StartListedKind0A9C(void)
{
    jsr_push(0xBA13);
    random_exit_shim(NextRandom());
    jsr_pop();
    op_and(0x07);
    op_phy();
    op_tay();
    op_lda(rd8((uint16_t)(StartListedKind0A9CKinds + cpu.y)));
    op_ply();
    run_routine(0xB9EC);
}

void abi_StartListedKind0A9C(void)
{
    StartListedKind0A9C();
}

/*
 * @routine 0B4D:123 ReturnOnly0B4D123
 * @run 71:C123
 * WHAT IT DOES: Returns (Secret stage 06's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ReturnOnly0B4D123(void)
{
}

void abi_ReturnOnly0B4D123(void)
{
    ReturnOnly0B4D123();
}

/*
 * @routine 0B4D:124 FallToB4ThenOn0B4D
 * @run 71:C124
 * WHAT IT DOES: Falls without a limit and moves; once the Y low byte is $B4 or more, holds it at $B4, sets
 * OBJ_WORK_D $C0 and steps the state on (Secret stage 06's overlay).
 * HOW: ApplyGravityUnlimited, ApplyVelocity, a compare.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FallToB4ThenOn0B4D(uint8_t slot)
{
    jsr_push(0xC127);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    jsr_push(0xC12A);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->y_lo[slot]));
    op_cmp(0xB4);
    if (flag_c()) {
        op_lda(0xB4);
        WR8(OBJ->y_lo[slot], cpu.a);
        op_lda(0xC0);
        WR8(OBJ->work_d[slot], cpu.a);
        RMW8(OBJ->state[slot], v, f_inc(v));
    }
}

void abi_FallToB4ThenOn0B4D(void)
{
    FallToB4ThenOn0B4D(cpu.x);
}

/*
 * @routine 0BFA:6E4 StartNextUnlessTaken0BFA
 * @run 70:AEE4
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken0BFA(void)
{
    StartNextUnlessTakenAt(0xAEE4, 0xA855);
}

void abi_StartNextUnlessTaken0BFA(void)
{
    StartNextUnlessTaken0BFA();
}

/*
 * @routine 0CAA:54A StartNextUnlessTaken0CAA
 * @run 70:AD4A
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken0CAA(void)
{
    StartNextUnlessTakenAt(0xAD4A, 0xA855);
}

void abi_StartNextUnlessTaken0CAA(void)
{
    StartNextUnlessTaken0CAA();
}

/*
 * @routine 0D5C:646 TurnDownUntilHit0D5C
 * @run 70:BE46
 * WHAT IT DOES: Adds -$180 to the angle word OBJ_WORK_E:L; when hit, goes back a state and runs
 * SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: A 16-bit add and a test of OBJ_HIT_TAKEN. The table before StartAndAnimate0D5C and after it names these
 * states.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void TurnDownUntilHit0D5C(uint8_t slot)
{
    op_lda(0x80);
    op_clc();
    op_adc(RD8(OBJ->work_l[slot]));
    WR8(OBJ->work_l[slot], cpu.a);
    op_lda(0xFE);
    op_adc(RD8(OBJ->work_e[slot]));
    WR8(OBJ->work_e[slot], cpu.a);
    op_lda(RD8(OBJ->hit_taken[slot]));
    if (flag_z()) {
        SwingAtAngle0D5C();
        return;
    }
    RMW8(OBJ->state[slot], v, f_dec(v));
    SetInvulnThenSwing0D5C();
}

void abi_TurnDownUntilHit0D5C(void)
{
    TurnDownUntilHit0D5C(cpu.x);
}

/*
 * @routine 0D5C:661 TurnUpUntilHit0D5C
 * @run 70:BE61
 * WHAT IT DOES: Adds $180 to the angle word OBJ_WORK_E:L; when hit, steps the state on and runs
 * SetInvulnThenSwing0D5C, else SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: A 16-bit add and a test of OBJ_HIT_TAKEN; falls into the piece.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void TurnUpUntilHit0D5C(uint8_t slot)
{
    op_lda(0x80);
    op_clc();
    op_adc(RD8(OBJ->work_l[slot]));
    WR8(OBJ->work_l[slot], cpu.a);
    op_lda(0x01);
    op_adc(RD8(OBJ->work_e[slot]));
    WR8(OBJ->work_e[slot], cpu.a);
    op_lda(RD8(OBJ->hit_taken[slot]));
    if (flag_z()) {
        SwingAtAngle0D5C();
        return;
    }
    RMW8(OBJ->state[slot], v, f_inc(v));
    /* falls into $BE7A */
    SetInvulnThenSwing0D5C();
}

void abi_TurnUpUntilHit0D5C(void)
{
    TurnUpUntilHit0D5C(cpu.x);
}

/*
 * @routine 0D5C:67A SetInvulnThenSwing0D5C
 * @run 70:BE7A
 * WHAT IT DOES: Sets the invulnerability timer $10 and runs SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: A store and a jump.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void SetInvulnThenSwing0D5C(void)
{
    op_lda(0x10);
    WR8(OBJ->invuln_timer[cpu.x], cpu.a);
    SwingAtAngle0D5C();
}

void abi_SetInvulnThenSwing0D5C(void)
{
    SetInvulnThenSwing0D5C();
}

/*
 * @routine 0D5C:682 CountAngleDown0D5C
 * @run 70:BE82
 * WHAT IT DOES: Counts the angle OBJ_WORK_E down, twice in slot $24 and up; at 0 goes back a state; then
 * SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: DEC and CPX.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountAngleDown0D5C(uint8_t slot)
{
    RMW8(OBJ->work_e[slot], v, f_dec(v));
    op_cpx(0x24);
    if (flag_c()) {
        RMW8(OBJ->work_e[slot], v, f_dec(v));
    }
    op_lda(RD8(OBJ->work_e[slot]));
    if (!flag_z()) {
        SwingAtAngle0D5C();
        return;
    }
    RMW8(OBJ->state[slot], v, f_dec(v));
    SwingAtAngle0D5C();
}

void abi_CountAngleDown0D5C(void)
{
    CountAngleDown0D5C(cpu.x);
}

/*
 * @routine 0D5C:696 CountAngleUp0D5C
 * @run 70:BE96
 * WHAT IT DOES: Counts the angle OBJ_WORK_E up. Below slot $24, at 0 steps the state on; from slot $24 counts twice
 * and does not test. Then SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: INC and CPX.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountAngleUp0D5C(uint8_t slot)
{
    RMW8(OBJ->work_e[slot], v, f_inc(v));
    op_cpx(0x24);
    if (flag_c()) {
        RMW8(OBJ->work_e[slot], v, f_inc(v));
        SwingAtAngle0D5C();
        return;
    }
    op_lda(RD8(OBJ->work_e[slot]));
    if (!flag_z()) {
        SwingAtAngle0D5C();
        return;
    }
    RMW8(OBJ->state[slot], v, f_inc(v));
    SwingAtAngle0D5C();
}

void abi_CountAngleUp0D5C(void)
{
    CountAngleUp0D5C(cpu.x);
}

/*
 * @routine 0D5C:6AC CountAngleDownTo72_0D5C
 * @run 70:BEAC
 * WHAT IT DOES: Counts the angle OBJ_WORK_E down; on reaching $71 puts it back to $72 and goes back a state; then
 * SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: DEC, a compare, INC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountAngleDownTo72_0D5C(uint8_t slot)
{
    RMW8(OBJ->work_e[slot], v, f_dec(v));
    op_lda(RD8(OBJ->work_e[slot]));
    op_cmp(0x71);
    if (!flag_z()) {
        SwingAtAngle0D5C();
        return;
    }
    RMW8(OBJ->work_e[slot], v, f_inc(v));
    RMW8(OBJ->state[slot], v, f_dec(v));
    SwingAtAngle0D5C();
    return;
}

void abi_CountAngleDownTo72_0D5C(void)
{
    CountAngleDownTo72_0D5C(cpu.x);
}

/*
 * @routine 0D5C:6BF CountAngleUpTo0E_0D5C
 * @run 70:BEBF
 * WHAT IT DOES: Counts the angle OBJ_WORK_E up; on reaching $0F puts it back to $0E and steps the state on; falls
 * into SwingAtAngle0D5C (Stage 08's overlay).
 * HOW: INC, a compare, DEC.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountAngleUpTo0E_0D5C(uint8_t slot)
{
    RMW8(OBJ->work_e[slot], v, f_inc(v));
    op_lda(RD8(OBJ->work_e[slot]));
    op_cmp(0x0F);
    if (!flag_z()) {
        SwingAtAngle0D5C();
        return;
    }
    RMW8(OBJ->work_e[slot], v, f_dec(v));
    RMW8(OBJ->state[slot], v, f_inc(v));
    /* falls into $BECF */
    SwingAtAngle0D5C();
}

void abi_CountAngleUpTo0E_0D5C(void)
{
    CountAngleUpTo0E_0D5C(cpu.x);
}

/*
 * @routine 0D5C:6CF SwingAtAngle0D5C
 * @run 70:BECF
 * WHAT IT DOES: Does nothing while OBJ_WORK_D is 0. Raises OBJ_WORK_K by one to at most $0F and takes the vector of
 * that length times 256 at the angle OBJ_WORK_E (with OBJ_START_ARG 0 its X part cut to three quarters), moves from
 * the place of slot OBJ_WORK_F by it, and leaves its own movement as its speed; with OBJ_WORK_D 2, when the player
 * touches a box $18 by $1E, marks a push with that X speed (Stage 08's overlay).
 * HOW: SetVelocityFromAngle, shifts, the old place kept in OBJ_WORK_G-J, CopyObjectPlace and SXY, ApplyVelocity,
 * 16-bit subtracts, ContactWithPlayer.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void SwingAtAngle0D5C(void)
{
    op_lda(RD8(OBJ->work_d[cpu.x]));
    if (flag_z()) {
        /* branches to the RTS at $BEBE */
        return;
    }
    op_lda(RD8(OBJ->work_k[cpu.x]));
    op_cmp(0x0F);
    if (!flag_z()) {
        RMW8(OBJ->work_k[cpu.x], v, f_inc(v));
    }
    WR8(ZP->temp01, cpu.a);
    WR8(ZP->temp00, 0);
    op_lda(RD8(OBJ->work_e[cpu.x]));
    jsr_push(0xBEE8);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->start_arg[cpu.x]));
    if (flag_z()) {
        op_lda(RD8(OBJ->vx_hi[cpu.x]));
        cpu.a = f_asl(cpu.a);
        RMW8(OBJ->vx_hi[cpu.x], v, f_ror(v));
        RMW8(OBJ->vx_lo[cpu.x], v, f_ror(v));
        op_lda(RD8(OBJ->vx_hi[cpu.x]));
        WR8(ZP->temp01, cpu.a);
        op_lda(RD8(OBJ->vx_lo[cpu.x]));
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(OBJ->vx_hi[cpu.x]));
        cpu.a = f_asl(cpu.a);
        RMW8(OBJ->vx_hi[cpu.x], v, f_ror(v));
        RMW8(OBJ->vx_lo[cpu.x], v, f_ror(v));
        op_lda(RD8(OBJ->vx_lo[cpu.x]));
        op_clc();
        op_adc(RD8(ZP->temp00));
        WR8(OBJ->vx_lo[cpu.x], cpu.a);
        op_lda(RD8(OBJ->vx_hi[cpu.x]));
        op_adc(RD8(ZP->temp01));
        WR8(OBJ->vx_hi[cpu.x], cpu.a);
    }
    op_lda(RD8(OBJ->y_lo[cpu.x]));
    WR8(OBJ->work_j[cpu.x], cpu.a);
    op_lda(RD8(OBJ->y_frac[cpu.x]));
    WR8(OBJ->work_i[cpu.x], cpu.a);
    op_lda(RD8(OBJ->x_lo[cpu.x]));
    WR8(OBJ->work_h[cpu.x], cpu.a);
    op_lda(RD8(OBJ->x_frac[cpu.x]));
    WR8(OBJ->work_g[cpu.x], cpu.a);
    op_txa();
    op_tay();
    op_lda(RD8(OBJ->work_f[cpu.x]));
    op_tax();
    jsr_push(0xBF3D);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    op_sxy();
    jsr_push(0xBF41);
    axis_move_exit_shim(ApplyVelocity(cpu.x));
    jsr_pop();
    op_lda(RD8(OBJ->x_frac[cpu.x]));
    op_sec();
    op_sbc(RD8(OBJ->work_g[cpu.x]));
    WR8(OBJ->vx_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->x_lo[cpu.x]));
    op_sbc(RD8(OBJ->work_h[cpu.x]));
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    op_lda(RD8(OBJ->y_frac[cpu.x]));
    op_sec();
    op_sbc(RD8(OBJ->work_i[cpu.x]));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->y_lo[cpu.x]));
    op_sbc(RD8(OBJ->work_j[cpu.x]));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    op_lda(RD8(OBJ->work_d[cpu.x]));
    op_cmp(0x02);
    if (flag_z()) {
        op_lda(0x18);
        WR8(ZP->temp08, cpu.a);
        op_lda(0x1E);
        WR8(ZP->temp09, cpu.a);
        call_routine(0xBF79, 0xAA35);
        if (flag_c()) {
            op_lda(RD8(ZP->player_push));
            op_ora(0x10);
            WR8(ZP->player_push, cpu.a);
            op_lda(RD8(OBJ->vx_hi[cpu.x]));
            WR8(ZP->push_x.hi, cpu.a);
            op_lda(RD8(OBJ->vx_lo[cpu.x]));
            WR8(ZP->push_x.lo, cpu.a);
        }
    }
}

void abi_SwingAtAngle0D5C(void)
{
    SwingAtAngle0D5C();
}

/*
 * @routine 0EBE:60E ApplyVelocityOnly0EBE
 * @run 71:CE0E
 * WHAT IT DOES: Moves the object. It follows a jump to the same place (Stage 09's overlay).
 * HOW: JMP ApplyVelocity.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ApplyVelocityOnly0EBE(void)
{
    axis_move_exit_shim(ApplyVelocity(cpu.x));
}

void abi_ApplyVelocityOnly0EBE(void)
{
    ApplyVelocityOnly0EBE();
}

/*
 * @routine 0F6A:46A StartNextUnlessTaken0F6A
 * @run 70:AC6A
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken0F6A(void)
{
    StartNextUnlessTakenAt(0xAC6A, 0xA855);
}

void abi_StartNextUnlessTaken0F6A(void)
{
    StartNextUnlessTaken0F6A();
}

/*
 * @routine 101A:6C4 StartNextUnlessTaken101A
 * @run 70:AEC4
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken101A(void)
{
    StartNextUnlessTakenAt(0xAEC4, 0xA855);
}

void abi_StartNextUnlessTaken101A(void)
{
    StartNextUnlessTaken101A();
}

/*
 * @routine 101E:6D0 CircleNearPlayer101E
 * @run 71:CED0
 * WHAT IT DOES: Faces by the side of the player and animates; every $30 to $6F frames picks one of eight points
 * about the player (OBJ_WORK_I), moves at angle OBJ_WORK_F with speed OBJ_WORK_G-H, turns the angle two steps
 * toward the point, and speeds up by $18/256 to $1C0 while within 4 of the point's angle, else slows by $10/256 to
 * $E0 (Stage 0A's overlay).
 * HOW: StepObjectFrames with the list at $CFC8, NextRandom, SetVelocityFromAngle, ApplyVelocity, AngleToPoint,
 * TurnAngleToward, 16-bit adds and subtracts.
 * WAITS: no.
 * Entry: X the object; A as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
 * instruction or call left them.
 */
enum {
    CircleNearPlayer101EPoints = 0xCFA8,   /* eight points about the player: an X word and a Y word each */
};

void CircleNearPlayer101E(uint8_t slot)
{
    jsr_push(0xCED3);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    op_and(0x01);
    WR8(OBJ->facing_left[slot], cpu.a);
    op_lda(0xC8);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xCF);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xCEE3);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_lda(RD8(OBJ->work_j[slot]));
    if (flag_z()) {
        jsr_push(0xCEEB);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x3F);
        op_clc();
        op_adc(0x30);
        WR8(OBJ->work_j[slot], cpu.a);
        jsr_push(0xCEF6);
        random_exit_shim(NextRandom());
        jsr_pop();
        op_and(0x07);
        WR8(OBJ->work_i[slot], cpu.a);
    }
    RMW8(OBJ->work_j[slot], v, f_dec(v));
    op_lda(RD8(OBJ->work_h[slot]));
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    jsr_push(0xCF0E);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push(0xCF11);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(RD8(OBJ->work_i[slot]));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(RD8(OBJ->x_lo[0x00]));
    op_clc();
    op_adc(rd8((uint16_t)(CircleNearPlayer101EPoints + cpu.y)));
    WR8(ZP->temp08, cpu.a);
    op_lda(RD8(OBJ->x_hi[0x00]));
    op_adc(rd8((uint16_t)(CircleNearPlayer101EPoints + 1 + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    op_lda(RD8(OBJ->y_lo[0x00]));
    op_clc();
    op_adc(rd8((uint16_t)(CircleNearPlayer101EPoints + 2 + cpu.y)));
    WR8(ZP->temp0a, cpu.a);
    op_lda(RD8(OBJ->y_hi[0x00]));
    op_adc(rd8((uint16_t)(CircleNearPlayer101EPoints + 3 + cpu.y)));
    WR8(ZP->temp0b, cpu.a);
    jsr_push(0xCF3C);
    angle_exit_shim(AngleToPoint(slot));
    jsr_pop();
    WR8(ZP->temp02, cpu.a);
    op_lda(0x02);
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    jsr_push(0xCF4A);
    turn_angle_exit_shim(TurnAngleToward());
    jsr_pop();
    op_and(0xFE);
    WR8(OBJ->work_f[slot], cpu.a);
    op_sec();
    op_sbc(RD8(ZP->temp02));
    op_clc();
    op_adc(0x04);
    op_cmp(0x08);
    if (!flag_c()) {
        op_lda(RD8(OBJ->work_g[slot]));
        op_cmp(0x01);
        if (flag_c()) {
            op_lda(RD8(OBJ->work_h[slot]));
            op_cmp(0xC0);
            if (flag_c()) {
                op_lda(0x01);
                WR8(OBJ->work_g[slot], cpu.a);
                op_lda(0xC0);
                WR8(OBJ->work_h[slot], cpu.a);
                return;
            }
        }
        op_lda(RD8(OBJ->work_h[slot]));
        op_clc();
        op_adc(0x18);
        WR8(OBJ->work_h[slot], cpu.a);
        op_lda(RD8(OBJ->work_g[slot]));
        op_adc(0x00);
        WR8(OBJ->work_g[slot], cpu.a);
        return;
    }
    op_lda(RD8(OBJ->work_g[slot]));
    if (flag_z()) {
        op_lda(RD8(OBJ->work_h[slot]));
        op_cmp(0xE0);
        if (!flag_c()) {
            op_lda(0xE0);
            WR8(OBJ->work_h[slot], cpu.a);
            return;
        }
    }
    op_lda(RD8(OBJ->work_h[slot]));
    op_sec();
    op_sbc(0x10);
    WR8(OBJ->work_h[slot], cpu.a);
    op_lda(RD8(OBJ->work_g[slot]));
    op_sbc(0x00);
    WR8(OBJ->work_g[slot], cpu.a);
}

void abi_CircleNearPlayer101E(void)
{
    CircleNearPlayer101E(cpu.x);
}

/*
 * @routine 101E:7D3 FallDroppingKind9D101E
 * @run 71:CFD3
 * WHAT IT DOES: Falls; clears itself once a screen below (Y high byte 1), else, while OBJ_WORK_E is a multiple of
 * 8, starts a kind $9D object at its place in a free slot from $30 (Stage 0A's overlay).
 * HOW: ApplyGravity, ApplyVelocityY, FindFreeSlotFrom30, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void FallDroppingKind9D101E(uint8_t slot)
{
    jsr_push(0xCFD6);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    jsr_push(0xCFD9);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    op_lda(RD8(OBJ->y_hi[slot]));
    op_cmp(0x01);
    if (flag_z()) {
        ClearObject(slot);
        return;
    }
    op_lda(RD8(OBJ->work_e[slot]));
    op_and(0x07);
    if (flag_z()) {
        {
            uint8_t a;
            bool found;
            uint8_t found_slot;

            jsr_push(0xCFED);
            found_slot = FindFreeSlotFrom30(&a, &found);
            find_slot_exit_shim(found_slot, a, found);
            jsr_pop();
        }
        if (flag_c()) {
            op_lda(0x9D);
            jsr_push(0xCFF4);
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, slot, cpu.y));
            jsr_pop();
        }
    }
}

void abi_FallDroppingKind9D101E(void)
{
    FallDroppingKind9D101E(cpu.x);
}

/*
 * @routine 10CA:5A1 StartNextUnlessTaken10CA
 * @run 70:ADA1
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken10CA(void)
{
    StartNextUnlessTakenAt(0xADA1, 0xA855);
}

void abi_StartNextUnlessTaken10CA(void)
{
    StartNextUnlessTaken10CA();
}

/*
 * @routine 117A:720 StartNextUnlessTaken117A
 * @run 70:AF20
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken117A(void)
{
    StartNextUnlessTakenAt(0xAF20, 0xA855);
}

void abi_StartNextUnlessTaken117A(void)
{
    StartNextUnlessTaken117A();
}

/*
 * @routine 117F:75F ReturnOnly117F75F
 * @run 71:D75F
 * WHAT IT DOES: Returns (Stage 0B's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ReturnOnly117F75F(void)
{
}

void abi_ReturnOnly117F75F(void)
{
    ReturnOnly117F75F();
}

/*
 * @routine 117F:760 ClearObjectOnly117F760
 * @run 71:D760
 * WHAT IT DOES: Clears the object (Stage 0B's overlay).
 * HOW: JMP ClearObject.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ClearObjectOnly117F760(void)
{
    ClearObject(cpu.x);
}

void abi_ClearObjectOnly117F760(void)
{
    ClearObjectOnly117F760();
}

/*
 * @routine 117F:763 ReturnOnly117F763
 * @run 71:D763
 * WHAT IT DOES: Returns (Stage 0B's overlay).
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing in the registers. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void ReturnOnly117F763(void)
{
}

void abi_ReturnOnly117F763(void)
{
    ReturnOnly117F763();
}

/*
 * @routine 123B:044 StartNextUnlessTaken123B
 * @run 74:B044
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken123B(void)
{
    StartNextUnlessTakenAt(0xB044, 0xA959);
}

void abi_StartNextUnlessTaken123B(void)
{
    StartNextUnlessTaken123B();
}

/*
 * @routine 12EA:507 StartNextUnlessTaken12EA
 * @run 74:AD07
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken12EA(void)
{
    StartNextUnlessTakenAt(0xAD07, 0xA959);
}

void abi_StartNextUnlessTaken12EA(void)
{
    StartNextUnlessTaken12EA();
}

/*
 * @routine 13FB:155 DrawScript5At13FB155
 * @run 70:B155
 * WHAT IT DOES: Loads the record and draws tile script 0, item 5: state 0 of JumpByStateTable13FB13D (Secret stage
 * 0C's overlay).
 * HOW: LoadObjectRecord, DrawTileScript.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void DrawScript5At13FB155(void)
{
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xB158);
        last = LoadObjectRecord(cpu.x, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(0x05);
    op_cly();
    {
        uint8_t item;
        uint8_t group;

        jsr_push(0xB15E);
        item = cpu.a;
        group = cpu.y;
        abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
        jsr_pop();
    }
}

void abi_DrawScript5At13FB155(void)
{
    DrawScript5At13FB155();
}

/*
 * @routine 13FB:15F StartWhenThreeThenDraw13FB
 * @run 70:B15F
 * WHAT IT DOES: State 1 of JumpByStateTable13FB13D. Once the scroll is on screen 3 or later (ScrollXHiScreen), sets
 * slot 0's OBJ_WORK_E 3, PlayerStartPose 2 and slot 0's OBJ_WORK_F 0, and tests the player against a box $10 by
 * $26; once the state of slot $50 is 3 or more, draws tile script 0, item 6, records the object's event and steps
 * the state on (Secret stage 0C's overlay).
 * HOW: Compares, ContactWithPlayer at $AA35, DrawTileScript, RecordObjectEvent.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartWhenThreeThenDraw13FB(void)
{
    op_lda(RD8(SCROLLE->x_hi_screen[0x00]));
    op_cmp(0x03);
    if (flag_c()) {
        op_lda(0x03);
        WR8(OBJ->work_e[0x00], cpu.a);
        op_lda(0x02);
        WR8(PVARS2->start_pose, cpu.a);
        WR8(OBJ->work_f[0x00], 0);
        op_lda(0x10);
        WR8(ZP->temp08, cpu.a);
        op_lda(0x26);
        WR8(ZP->temp09, cpu.a);
        call_routine(0xB17E, 0xAA35);
        op_lda(RD8(OBJ->state[0x50]));
        op_cmp(0x03);
        if (flag_c()) {
            op_lda(0x06);
            op_cly();
            {
                uint8_t item;
                uint8_t group;

                jsr_push(0xB18B);
                item = cpu.a;
                group = cpu.y;
                abi_exit_tile_run(DrawTileScript(item, group), (uint8_t)((uint8_t)(item << 1) + 1));
                jsr_pop();
            }
            {
                uint8_t stored;
                uint8_t event;
                uint8_t byte;

                jsr_push(0xB18E);
                if (!RecordObjectEvent(cpu.x, &stored, &event, &byte)) {
                    cpu.a = 0;
                    abi_nz(0);
                } else {
                    record_event_exit_shim(event, stored, byte);
                }
                jsr_pop();
            }
            RMW8(OBJ->state[cpu.x], v, f_inc(v));
        }
    }
}

void abi_StartWhenThreeThenDraw13FB(void)
{
    StartWhenThreeThenDraw13FB();
}

/*
 * @routine 13FB:192 PushThenFall13FB
 * @run 70:B192
 * WHAT IT DOES: State 2 of JumpByStateTable13FB13D: tests the player against a box $10 by $26, adds $10/256 to the
 * Y speed and moves down by it (Secret stage 0C's overlay).
 * HOW: ContactWithPlayer at $AA35, a 16-bit add, ApplyVelocityY.
 * WAITS: no.
 * Entry: X as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or
 * call left them.
 */
void PushThenFall13FB(void)
{
    op_lda(0x10);
    WR8(ZP->temp08, cpu.a);
    op_lda(0x26);
    WR8(ZP->temp09, cpu.a);
    call_routine(0xB19D, 0xAA35);
    op_lda(RD8(OBJ->vy_lo[cpu.x]));
    op_clc();
    op_adc(0x10);
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    op_lda(RD8(OBJ->vy_hi[cpu.x]));
    op_adc(0x00);
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    jsr_push(0xB1B1);
    axis_move_exit_shim(ApplyVelocityY(cpu.x));
    jsr_pop();
}

void abi_PushThenFall13FB(void)
{
    PushThenFall13FB();
}

/*
 * @routine 13FB:1B2 ByState13FB1B2
 * @run 70:B1B2
 * WHAT IT DOES: Runs the routine the table after it gives for the state: StartWithTimerA0_13FB,
 * CountThenScript87_13FB, CountThenScript88_13FB, FillSaveBytesThenWait13FB, CountThenScript86_13FB (Secret stage
 * 0C's overlay).
 * HOW: A jump table through zTemp00-01.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    ByState13FB1B2States = 0xB1C4,   /* the routine for each state 0 to 4, a word each */
};

void ByState13FB1B2(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(ByState13FB1B2States + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    op_lda(rd8((uint16_t)(ByState13FB1B2States + 1 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    run_routine(RD16_LH2(ZP->temp00, ZP->temp01));
}

void abi_ByState13FB1B2(void)
{
    ByState13FB1B2(cpu.x);
}

/*
 * @routine 13FB:1CE StartWithTimerA0_13FB
 * @run 70:B1CE
 * WHAT IT DOES: Loads the record and sets OBJ_WORK_D $A0 (Secret stage 0C's overlay).
 * HOW: LoadObjectRecord.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartWithTimerA0_13FB(uint8_t slot)
{
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xB1D1);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(0xA0);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_StartWithTimerA0_13FB(void)
{
    StartWithTimerA0_13FB(cpu.x);
}

/*
 * @routine 13FB:1D7 CountThenScript87_13FB
 * @run 70:B1D7
 * WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $87 in slot 5, sets OBJ_WORK_D $B4 and steps the state
 * on (Secret stage 0C's overlay).
 * HOW: DEC, StartScriptSlotKind1 with X kept.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountThenScript87_13FB(void)
{
    RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
    if (flag_z()) {
        op_phx();
        op_lda(0x87);
        op_ldx(0x05);
        jsr_push(0xB1E4);
        script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
        jsr_pop();
        op_plx();
        op_lda(0xB4);
        WR8(OBJ->work_d[cpu.x], cpu.a);
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
    }
}

void abi_CountThenScript87_13FB(void)
{
    CountThenScript87_13FB();
}

/*
 * @routine 13FB:1EE CountThenScript88_13FB
 * @run 70:B1EE
 * WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $88 in slot 5 and the sole script 0 in slot 3, clears
 * slot $10 and starts there the kind a table gives for zField92, and steps the state on (Secret stage 0C's
 * overlay).
 * HOW: DEC, StartScriptSlotKind1, StartSoleScriptSlot, ClearObjectInY, a table read, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    CountThenScript88_13FBKinds = 0xB215,   /* the kind for each zField92 */
};

void CountThenScript88_13FB(void)
{
    RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
    if (flag_z()) {
        op_phx();
        op_lda(0x88);
        op_ldx(0x05);
        jsr_push(0xB1FB);
        script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
        jsr_pop();
        op_cla();
        op_ldx(0x03);
        jsr_push(0xB201);
        sole_slot_exit_shim(StartSoleScriptSlot(cpu.a, cpu.x));
        jsr_pop();
        op_plx();
        op_ldy(0x10);
        jsr_push(0xB207);
        ClearObjectInY(cpu.y);
        jsr_pop();
        op_phx();
        op_ldx(RD8(ZP->field92));
        op_lda(rd8((uint16_t)(CountThenScript88_13FBKinds + cpu.x)));
        op_plx();
        jsr_push(0xB211);
        copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
        jsr_pop();
        RMW8(OBJ->state[cpu.x], v, f_inc(v));
    }
}

void abi_CountThenScript88_13FB(void)
{
    CountThenScript88_13FB();
}

/*
 * @routine 13FB:21B FillSaveBytesThenWait13FB
 * @run 70:B21B
 * WHAT IT DOES: Writes 1 to SaveBuffer+$2C to +$33 (bytes of the backup file in RAM with no names of their own);
 * once slot $10 is empty sets OBJ_WORK_D $50 and steps the state on (Secret stage 0C's overlay).
 * HOW: A loop, a test of the kind.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FillSaveBytesThenWait13FB(uint8_t slot)
{
    op_ldy(0x2C);
    op_lda(0x01);
    do {
        wr8((uint16_t)(SaveBuffer + cpu.y), cpu.a);
        op_iny();
        op_cpy(0x34);
    } while (!flag_c());
    op_lda(RD8(OBJ->kind[0x10]));
    if (flag_z()) {
        op_lda(0x50);
        WR8(OBJ->work_d[slot], cpu.a);
        RMW8(OBJ->state[slot], v, f_inc(v));
    }
}

void abi_FillSaveBytesThenWait13FB(void)
{
    FillSaveBytesThenWait13FB(cpu.x);
}

/*
 * @routine 13FB:235 CountThenScript86_13FB
 * @run 70:B235
 * WHAT IT DOES: Counts OBJ_WORK_D down; at 0 starts script $86 in slot 5, sets OBJ_WORK_D $60 and state 1 (Secret
 * stage 0C's overlay).
 * HOW: DEC, StartScriptSlotKind1 with X kept.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountThenScript86_13FB(void)
{
    RMW8(OBJ->work_d[cpu.x], v, f_dec(v));
    if (flag_z()) {
        op_phx();
        op_lda(0x86);
        op_ldx(0x05);
        jsr_push(0xB242);
        script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
        jsr_pop();
        op_plx();
        op_lda(0x60);
        WR8(OBJ->work_d[cpu.x], cpu.a);
        op_lda(0x01);
        WR8(OBJ->state[cpu.x], cpu.a);
    }
}

void abi_CountThenScript86_13FB(void)
{
    CountThenScript86_13FB();
}

/*
 * @routine 13FB:24E StartThrownByArg13FB
 * @run 70:B24E
 * @stop B27A
 * WHAT IT DOES: In state 0 loads the record, takes frame $17 and the speeds a table gives for OBJ_WORK_D; later
 * runs FallOrClearBelow13FB (Secret stage 0C's overlay).
 * HOW: LoadObjectRecord, a four-byte table read, a branch past the table.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
enum {
    StartThrownByArg13FBSpeeds = 0xB27A,   /* an X speed word and a Y speed word for each OBJ_WORK_D */
};

void StartThrownByArg13FB(uint8_t slot)
{
    op_lda(RD8(OBJ->state[slot]));
    if (!flag_z()) {
        FallOrClearBelow13FB(slot);
        return;
    }
    {
        uint8_t nz;
        bool carry;
        uint8_t last;

        jsr_push(0xB256);
        last = LoadObjectRecord(slot, &nz, &carry);
        load_record_exit_shim(last, nz, carry);
        jsr_pop();
    }
    op_lda(0x17);
    WR8(OBJ->frame[slot], cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    cpu.a = f_asl(cpu.a);
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(StartThrownByArg13FBSpeeds + 1 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(StartThrownByArg13FBSpeeds + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    op_lda(rd8((uint16_t)(StartThrownByArg13FBSpeeds + 3 + cpu.y)));
    WR8(OBJ->vy_hi[slot], cpu.a);
    op_lda(rd8((uint16_t)(StartThrownByArg13FBSpeeds + 2 + cpu.y)));
    WR8(OBJ->vy_lo[slot], cpu.a);
}

void abi_StartThrownByArg13FB(void)
{
    StartThrownByArg13FB(cpu.x);
}

/*
 * @routine 13FB:2BA FallOrClearBelow13FB
 * @run 70:B2BA
 * WHAT IT DOES: Clears the object once its Y high byte is positive and not 0; otherwise falls without a limit and
 * moves (Secret stage 0C's overlay).
 * HOW: BEQ and BMI, ApplyGravityUnlimited, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void FallOrClearBelow13FB(uint8_t slot)
{
    op_lda(RD8(OBJ->y_hi[slot]));
    if (!flag_z()) {
        if (!flag_n()) {
            ClearObject(slot);
            return;
        }
    }
    jsr_push(0xB2C7);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    axis_move_exit_shim(ApplyVelocity(slot));
}

void abi_FallOrClearBelow13FB(void)
{
    FallOrClearBelow13FB(cpu.x);
}

/* ChaseSlot13At: the body of the places below, at: the place's run address. */
void ChaseSlot13At(uint16_t at, uint8_t slot)
{
    op_lda(0xF7);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xBA);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push((uint16_t)(at + 0xB));
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    jsr_push((uint16_t)(at + 0x1B));
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
    jsr_push((uint16_t)(at + 0x1E));
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    op_lda(0x02);
    WR8(LEVEL->stream_count.hi, cpu.a);
    op_lda(0x08);
    WR8(LEVEL->stream_count.lo, cpu.a);
    op_lda(0x08);
    WR8(LEVEL->stream_step.lo, cpu.a);
    op_lda(RD8(OBJ->x_lo[0x13]));
    WR8(ZP->temp08, cpu.a);
    op_lda(RD8(OBJ->x_hi[0x13]));
    WR8(ZP->temp09, cpu.a);
    op_lda(RD8(OBJ->y_lo[0x13]));
    WR8(ZP->temp0a, cpu.a);
    op_lda(RD8(OBJ->y_hi[0x13]));
    WR8(ZP->temp0b, cpu.a);
    jsr_push((uint16_t)(at + 0x44));
    angle_exit_shim(AngleToPoint(slot));
    jsr_pop();
    WR8(ZP->temp02, cpu.a);
    op_lda(0x08);
    WR8(ZP->temp00, cpu.a);
    op_lda(RD8(OBJ->work_d[slot]));
    WR8(ZP->temp01, cpu.a);
    jsr_push((uint16_t)(at + 0x52));
    turn_angle_exit_shim(TurnAngleToward());
    jsr_pop();
    op_and(0xF8);
    WR8(OBJ->work_d[slot], cpu.a);
    jsr_push((uint16_t)(at + 0x5A));
    home_tail_(slot);
    jsr_pop();
    RMW8(OBJ->work_i[slot], v, f_dec(v));
    if (!flag_z()) {
        op_lda(RD8(OBJ->x_lo[slot]));
        op_sec();
        op_sbc(RD8(OBJ->x_lo[0x13]));
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(OBJ->x_hi[slot]));
        op_sbc(RD8(OBJ->x_hi[0x13]));
        WR8(ZP->temp01, cpu.a);
        op_lda(RD8(ZP->temp00));
        op_clc();
        op_adc(0x03);
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(ZP->temp01));
        op_adc(0x00);
        if (!flag_z()) {
            goto at_plus_0B5;
        }
        op_lda(RD8(ZP->temp00));
        op_cmp(0x07);
        if (flag_c()) {
            goto at_plus_0B5;
        }
        op_lda(RD8(OBJ->y_lo[slot]));
        op_sec();
        op_sbc(RD8(OBJ->y_lo[0x13]));
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(OBJ->y_hi[slot]));
        op_sbc(RD8(OBJ->y_hi[0x13]));
        WR8(ZP->temp01, cpu.a);
        op_lda(RD8(ZP->temp00));
        op_clc();
        op_adc(0x03);
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(ZP->temp01));
        op_adc(0x00);
        if (!flag_z()) {
            goto at_plus_0B5;
        }
        op_lda(RD8(ZP->temp00));
        op_cmp(0x07);
        if (flag_c()) {
            goto at_plus_0B5;
        }
    }
    op_lda(0x02);
    WR8(OBJ->hitbox_on[slot], cpu.a);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    RMW8(OBJ->substate[slot], v, f_inc(v));
at_plus_0B5:
    ;
}

/*
 * @routine 13FC:66C ChaseSlot13_13FC
 * @run 70:BE6C
 * WHAT IT DOES: Animates, moves at angle OBJ_WORK_D with speed OBJ_WORK_E-F, turns toward slot $13 by up to 8 steps
 * and speeds up (SpeedUpOnTarget13FC, limit 2, steps 8). Counts OBJ_WORK_I down; when that reaches 0, or when the
 * object is within 3 pixels of slot $13 both ways, turns its hit box on at 2, restarts the animation and steps the
 * substate on (Secret stage 0C's overlay). It runs in two places.
 * HOW: StepObjectFrames with the list at $BAF7, SetVelocityFromAngle, ApplyVelocity, AngleToPoint, TurnAngleToward,
 * a call, 16-bit window tests. A phase table names both copies.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void ChaseSlot13_13FC(uint8_t slot)
{
    ChaseSlot13At(0xBE6C, slot);
}

void abi_ChaseSlot13_13FC(void)
{
    ChaseSlot13_13FC(cpu.x);
}

/*
 * @routine 13FC:722 OrbitSlot13_13FC
 * @run 70:BF22
 * WHAT IT DOES: Animates; while slot $13 holds an object, puts itself at that slot's place and moves out from it by
 * that slot's speed OBJ_WORK_H-G (X halved) at its OBJ_WORK_F angle turned by a table's offset for OBJ_START_ARG;
 * once the slot is empty turns its hit box off, restarts the animation and goes to state 2, substate 0 (Secret
 * stage 0C's overlay).
 * HOW: StepObjectFrames with the list at $BF70, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    OrbitSlot13_13FCOffsets = 0xBF6E,   /* the angle offset for each OBJ_START_ARG */
};

void OrbitSlot13_13FC(uint8_t slot)
{
    op_lda(0x70);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xBF);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xBF2D);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_ldy(0x13);
    op_lda(RD8(OBJ->kind[cpu.y]));
    if (!flag_z()) {
        jsr_push(0xBF37);
        copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
        jsr_pop();
        op_lda(RD8(OBJ->work_h[0x13]));
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(OBJ->work_g[0x13]));
        WR8(ZP->temp01, cpu.a);
        op_lda(RD8(OBJ->work_f[0x13]));
        op_ldy(RD8(OBJ->start_arg[slot]));
        op_clc();
        op_adc(rd8((uint16_t)(OrbitSlot13_13FCOffsets + cpu.y)));
        jsr_push(0xBF4E);
        scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
        jsr_pop();
        op_lda(RD8(OBJ->vx_hi[slot]));
        cpu.a = f_asl(cpu.a);
        RMW8(OBJ->vx_hi[slot], v, f_ror(v));
        RMW8(OBJ->vx_lo[slot], v, f_ror(v));
        jsr_push(0xBF5B);
        axis_move_exit_shim(ApplyVelocity(slot));
        jsr_pop();
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(0x02);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_OrbitSlot13_13FC(void)
{
    OrbitSlot13_13FC(cpu.x);
}

/*
 * @routine 13FC:7A5 ChaseSlot13Again13FC
 * @run 70:BFA5
 * WHAT IT DOES: The second copy of ChaseSlot13_13FC, the same bytes; it crosses into sector $13FD (Secret stage
 * 0C's overlay).
 * HOW: As ChaseSlot13_13FC.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
void ChaseSlot13Again13FC(uint8_t slot)
{
    ChaseSlot13At(0xBFA5, slot);
}

void abi_ChaseSlot13Again13FC(void)
{
    ChaseSlot13Again13FC(cpu.x);
}

/*
 * @routine 13FD:05B OrbitSlot13X13FD
 * @run 71:C05B
 * WHAT IT DOES: Animates the list OBJ_START_ARG picks; while slot $13 holds an object, puts itself at its place and
 * moves out across by that slot's speed at its angle turned by a table's offset; once the slot is empty turns its
 * hit box off, sets Y low $BC, restarts the animation, sets bit 4 of the sprite attribute and OBJ_WORK_I $60 and
 * steps the substate on (Secret stage 0C's overlay).
 * HOW: A word table of lists, StepObjectFrames, CopyObjectPlaceBack, SetVelocityFromAngle, ApplyVelocityX, the
 * offset table of OrbitSlot13_13FC.
 * WAITS: no.
 * Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
 * them.
 */
enum {
    OrbitSlot13X13FDOffsets = 0xBF6E,   /* the angle offset for each OBJ_START_ARG */
    OrbitSlot13X13FDLists = 0xC0B1,   /* the frame list for each OBJ_START_ARG, a word each */
};

void OrbitSlot13X13FD(uint8_t slot)
{
    op_lda(RD8(OBJ->start_arg[slot]));
    cpu.a = f_asl(cpu.a);
    op_tay();
    op_lda(rd8((uint16_t)(OrbitSlot13X13FDLists + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    op_lda(rd8((uint16_t)(OrbitSlot13X13FDLists + 1 + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC06D);
        y = cpu.y;
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_ldy(0x13);
    op_lda(RD8(OBJ->kind[cpu.y]));
    if (!flag_z()) {
        jsr_push(0xC077);
        copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
        jsr_pop();
        op_lda(RD8(OBJ->work_h[0x13]));
        WR8(ZP->temp00, cpu.a);
        op_lda(RD8(OBJ->work_g[0x13]));
        WR8(ZP->temp01, cpu.a);
        op_lda(RD8(OBJ->work_f[0x13]));
        op_ldy(RD8(OBJ->start_arg[slot]));
        op_clc();
        op_adc(rd8((uint16_t)(OrbitSlot13X13FDOffsets + cpu.y)));
        jsr_push(0xC08E);
        scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
        jsr_pop();
        jsr_push(0xC091);
        axis_move_exit_shim(ApplyVelocityX(slot));
        jsr_pop();
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    op_lda(0xBC);
    WR8(OBJ->y_lo[slot], cpu.a);
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    op_lda(RD8(OBJ->sprite_attr[slot]));
    op_ora(0x10);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    op_lda(0x60);
    WR8(OBJ->work_i[slot], cpu.a);
    RMW8(OBJ->substate[slot], v, f_inc(v));
}

void abi_OrbitSlot13X13FD(void)
{
    OrbitSlot13X13FD(cpu.x);
}

/*
 * @routine 13FD:0E9 PuffsThenClear13FD
 * @run 71:C0E9
 * WHAT IT DOES: Animates, runs MaybeStartKind9C13FD, counts OBJ_WORK_I down and clears the object at 0 (Secret
 * stage 0C's overlay).
 * HOW: StepObjectFrames with the list at $BAF7, a call, DEC.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void PuffsThenClear13FD(void)
{
    op_lda(0xF7);
    WR8(ZP->temp10, cpu.a);
    op_lda(0xBA);
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y;
        FrameStep step;

        jsr_push(0xC0F4);
        y = cpu.y;
        step = StepObjectFrames(cpu.x, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    jsr_push(0xC0F7);
    MaybeStartKind9C13FD();
    jsr_pop();
    RMW8(OBJ->work_i[cpu.x], v, f_dec(v));
    if (flag_z()) {
        ClearObject(cpu.x);
        return;
    }
}

void abi_PuffsThenClear13FD(void)
{
    PuffsThenClear13FD();
}

/*
 * @routine 13FD:100 MaybeStartKind9C13FD
 * @run 71:C100
 * WHAT IT DOES: One time in eight, with a free slot from $20, plays sound $13 and starts a kind $9C object there at
 * the object's place with Y low $B0 (Secret stage 0C's overlay).
 * HOW: NextRandom, FindFreeSlotFrom20, SoundCommand, StartObjectAtPlace.
 * WAITS: no.
 * Entry: X as the caller set it; Y as the caller set it; A as the caller set it. Exit: A, X, Y and the flags as its
 * last instruction or call left them.
 */
void MaybeStartKind9C13FD(void)
{
    jsr_push(0xC103);
    random_exit_shim(NextRandom());
    jsr_pop();
    op_and(0x07);
    if (flag_z()) {
        {
            uint8_t a;
            bool found;
            uint8_t found_slot;

            jsr_push(0xC10A);
            found_slot = FindFreeSlotFrom20(&a, &found);
            find_slot_exit_shim(found_slot, a, found);
            jsr_pop();
        }
        if (flag_c()) {
            op_lda(0x13);
            {
                uint8_t command;

                jsr_push(0xC111);
                command = cpu.a;
                sound_command_exit_shim(command, SoundCommand(command, cpu.x, cpu.y));
                jsr_pop();
            }
            op_lda(0x9C);
            jsr_push(0xC116);
            copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
            jsr_pop();
            op_lda(0xB0);
            WR8(OBJ->y_lo[cpu.y], cpu.a);
        }
    }
}

void abi_MaybeStartKind9C13FD(void)
{
    MaybeStartKind9C13FD();
}

/*
 * @routine 143A:537 StartNextUnlessTaken143A
 * @run 74:AD37
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken143A(void)
{
    StartNextUnlessTakenAt(0xAD37, 0xA959);
}

void abi_StartNextUnlessTaken143A(void)
{
    StartNextUnlessTaken143A();
}

/*
 * @routine 161A:750 StartNextUnlessTaken161A
 * @run 70:AF50
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken161A(void)
{
    StartNextUnlessTakenAt(0xAF50, 0xA855);
}

void abi_StartNextUnlessTaken161A(void)
{
    StartNextUnlessTaken161A();
}

/*
 * @routine 161B:738 CountWorkHThenClear161B
 * @run 70:B738
 * WHAT IT DOES: Counts OBJ_WORK_H down and clears the object at 0 (Stage 0E's overlay).
 * HOW: DEC, a jump.
 * WAITS: no.
 * Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void CountWorkHThenClear161B(uint8_t slot)
{
    RMW8(OBJ->work_h[slot], v, f_dec(v));
    if (flag_z()) {
        ClearObject(slot);
        return;
    }
}

void abi_CountWorkHThenClear161B(void)
{
    CountWorkHThenClear161B(cpu.x);
}

/*
 * @routine 16CA:52A StartNextUnlessTaken16CA
 * @run 70:AD2A
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken16CA(void)
{
    StartNextUnlessTakenAt(0xAD2A, 0xA855);
}

void abi_StartNextUnlessTaken16CA(void)
{
    StartNextUnlessTaken16CA();
}

/*
 * @routine 18DA:532 StartNextUnlessTaken18DA
 * @run 70:AD32
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken18DA(void)
{
    StartNextUnlessTakenAt(0xAD32, 0xA855);
}

void abi_StartNextUnlessTaken18DA(void)
{
    StartNextUnlessTaken18DA();
}

/*
 * @routine 1A3B:72C StartNextUnlessTaken1A3B
 * @run 74:B72C
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken1A3B(void)
{
    StartNextUnlessTakenAt(0xB72C, 0xA959);
}

void abi_StartNextUnlessTaken1A3B(void)
{
    StartNextUnlessTaken1A3B();
}

/*
 * @routine 1CFA:7FC StartNextUnlessTaken1CFA
 * @run 74:AFFC
 * WHAT IT DOES: In state 0 loads the record, takes the frame a table gives for OBJ_START_ARG and, unless bit
 * OBJ_START_ARG of zField91 is set, clears the next slot and starts an object there with the A the mask test left,
 * 0. In any other state does nothing. It lies before the hidden object (RunRevealObject).
 * HOW: LoadObjectRecord, a table read, BitMaskFromIndex (the program's copy, at $A855 or $A959), an AND with
 * zField91, ClearObjectInY and StartObjectAtPlace. The $A959 programs are ones nothing loads.
 * WAITS: no.
 * Entry: X as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left them.
 */
void StartNextUnlessTaken1CFA(void)
{
    StartNextUnlessTakenAt(0xAFFC, 0xA959);
}

void abi_StartNextUnlessTaken1CFA(void)
{
    StartNextUnlessTaken1CFA();
}
