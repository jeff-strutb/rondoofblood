/*
 * Reached code of Stage 09, Stage 10 and the secret stages that no routine held: hit tile pieces, the later states
 * of objects whose first state was filed, and the bytes those branch to.
 */
#include "machine.h"
#include "access.h"
#include "ram.h"
#include "routines.h"
#include "richter.h"
#include "stage_loose_c.h"
#include "stage_loose_s_c.h"
#include "stage_enemies_l7.h"

void abi_SelectVdcControl(void);   /* system/video.c */
void abi_StepPartList(void);       /* object/enemies_stage0c_temp.c */

/* The animation list at `list` stepped (StepObjectFrames), whose return the caller's branch reads in Z. */
static void step_frames(uint8_t slot, uint16_t list, uint16_t ret)
{
    FrameStep step;
    uint8_t y;

    cpu.a = (uint8_t)list;
    WR8(ZP->temp10, cpu.a);
    cpu.a = (uint8_t)(list >> 8);
    WR8(ZP->temp11, cpu.a);
    abi_nz(cpu.a);
    jsr_push(ret);
    y = cpu.y;
    step = StepObjectFrames(slot, &y);
    step_frames_exit_shim(step, y);
    jsr_pop();
}

static void sound(uint8_t command, uint16_t ret)
{
    CommandCall call;

    cpu.a = command;
    jsr_push(ret);
    call = SoundCommand(command, cpu.x, cpu.y);
    sound_command_exit_shim(command, call);
    jsr_pop();
}

/* JSR StartListChannelKind2 with channel 5, X kept on the stack around it. */
static void list_on_channel_5(uint8_t list, uint16_t ret)
{
    push8(cpu.x);
    cpu.x = 0x05;
    cpu.a = list;
    jsr_push(ret);
    list_channel_exit_shim(StartListChannelKind2(cpu.a, cpu.x));
    jsr_pop();
    cpu.x = pull8();
    abi_nz(cpu.x);
}

/*
 * @routine 05CA:0A8 HitTilePiece05CA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 02's overlay, with its table at $AE63: a hit tile piece's first
 * frame; it runs into BounceThenOpen05CA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece05CA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAE63);
    BounceThenOpen05CA(slot);
}

void abi_HitTilePiece05CA(void)
{
    HitTilePiece05CA(cpu.x);
}

/*
 * @routine 05CA:0BC BounceThenOpen05CA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 02's overlay, with its tables at $AE60: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen05CA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAE60);
}

void abi_BounceThenOpen05CA(void)
{
    BounceThenOpen05CA(cpu.x);
}

/*
 * @routine 072A:0A8 HitTilePiece072A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 03's overlay, with its table at $AE97: a hit tile piece's first
 * frame; it runs into BounceThenOpen072A.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece072A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAE97);
    BounceThenOpen072A(slot);
}

void abi_HitTilePiece072A(void)
{
    HitTilePiece072A(cpu.x);
}

/*
 * @routine 072A:0BC BounceThenOpen072A
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 03's overlay, with its tables at $AE94: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen072A(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAE94);
}

void abi_BounceThenOpen072A(void)
{
    BounceThenOpen072A(cpu.x);
}

/*
 * @routine 088A:0A8 HitTilePiece088A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 04's overlay, with its table at $C224: a hit tile piece's first
 * frame; it runs into BounceThenOpen088A.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece088A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xC224);
    BounceThenOpen088A(slot);
}

void abi_HitTilePiece088A(void)
{
    HitTilePiece088A(cpu.x);
}

/*
 * @routine 088A:0BC BounceThenOpen088A
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 04's overlay, with its tables at $C221: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen088A(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xC221);
}

void abi_BounceThenOpen088A(void)
{
    BounceThenOpen088A(cpu.x);
}

/*
 * @routine 09EA:0A8 HitTilePiece09EA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 05's overlay, with its table at $BCE4: a hit tile piece's first
 * frame; it runs into BounceThenOpen09EA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece09EA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xBCE4);
    BounceThenOpen09EA(slot);
}

void abi_HitTilePiece09EA(void)
{
    HitTilePiece09EA(cpu.x);
}

/*
 * @routine 09EA:0BC BounceThenOpen09EA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 05's overlay, with its tables at $BCE1: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen09EA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xBCE1);
}

void abi_BounceThenOpen09EA(void)
{
    BounceThenOpen09EA(cpu.x);
}

/*
 * @routine 0B4A:0A8 HitTilePiece0B4A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 06's overlay, with its table at $B371: a hit tile piece's first
 * frame; it runs into BounceThenOpen0B4A.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece0B4A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xB371);
    BounceThenOpen0B4A(slot);
}

void abi_HitTilePiece0B4A(void)
{
    HitTilePiece0B4A(cpu.x);
}

/*
 * @routine 0B4A:0BC BounceThenOpen0B4A
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 06's overlay, with its tables at $B36E: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen0B4A(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xB36E);
}

void abi_BounceThenOpen0B4A(void)
{
    BounceThenOpen0B4A(cpu.x);
}

/*
 * @routine 0CAA:0A8 HitTilePiece0CAA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 07's overlay, with its table at $AE9F: a hit tile piece's first
 * frame; it runs into BounceThenOpen0CAA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece0CAA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAE9F);
    BounceThenOpen0CAA(slot);
}

void abi_HitTilePiece0CAA(void)
{
    HitTilePiece0CAA(cpu.x);
}

/*
 * @routine 0CAA:0BC BounceThenOpen0CAA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 07's overlay, with its tables at $AE9C: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen0CAA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAE9C);
}

void abi_BounceThenOpen0CAA(void)
{
    BounceThenOpen0CAA(cpu.x);
}

/*
 * @routine 0E0A:0A8 HitTilePiece0E0A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 08's overlay, with its table at $AEF6: a hit tile piece's first
 * frame; it runs into BounceThenOpen0E0A.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece0E0A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAEF6);
    BounceThenOpen0E0A(slot);
}

void abi_HitTilePiece0E0A(void)
{
    HitTilePiece0E0A(cpu.x);
}

/*
 * @routine 0E0A:0BC BounceThenOpen0E0A
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 08's overlay, with its tables at $AEF3: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen0E0A(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAEF3);
}

void abi_BounceThenOpen0E0A(void)
{
    BounceThenOpen0E0A(cpu.x);
}

/*
 * @routine 0EBA:0A8 HitTilePiece0EBA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in Stage 09's overlay, with its table at $AF1F: a hit tile piece's first frame; it
 * runs into BounceThenOpen0EBA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece0EBA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAF1F);
    BounceThenOpen0EBA(slot);
}

void abi_HitTilePiece0EBA(void)
{
    HitTilePiece0EBA(cpu.x);
}

/*
 * @routine 0EBA:0BC BounceThenOpen0EBA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in Stage 09's overlay, with its tables at $AF1C: a hit piece bounces a few
 * times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen0EBA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAF1C);
}

void abi_BounceThenOpen0EBA(void)
{
    BounceThenOpen0EBA(cpu.x);
}

/*
 * @routine 0F6A:0A8 HitTilePiece0F6A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 09's overlay, with its table at $ADBF: a hit tile piece's first
 * frame; it runs into BounceThenOpen0F6A.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece0F6A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xADBF);
    BounceThenOpen0F6A(slot);
}

void abi_HitTilePiece0F6A(void)
{
    HitTilePiece0F6A(cpu.x);
}

/*
 * @routine 0F6A:0BC BounceThenOpen0F6A
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 09's overlay, with its tables at $ADBC: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen0F6A(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xADBC);
}

void abi_BounceThenOpen0F6A(void)
{
    BounceThenOpen0F6A(cpu.x);
}

/*
 * @routine 13FA:0A8 HitTilePiece13FA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 0C's overlay, with its table at $AEA9: a hit tile piece's first
 * frame; it runs into BounceThenOpen13FA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece13FA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAEA9);
    BounceThenOpen13FA(slot);
}

void abi_HitTilePiece13FA(void)
{
    HitTilePiece13FA(cpu.x);
}

/*
 * @routine 13FA:0BC BounceThenOpen13FA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 0C's overlay, with its tables at $AEA6: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen13FA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAEA6);
}

void abi_BounceThenOpen13FA(void)
{
    BounceThenOpen13FA(cpu.x);
}

/*
 * @routine 16CA:0A8 HitTilePiece16CA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in secret stage 0E's overlay, with its table at $AE7F: a hit tile piece's first
 * frame; it runs into BounceThenOpen16CA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece16CA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAE7F);
    BounceThenOpen16CA(slot);
}

void abi_HitTilePiece16CA(void)
{
    HitTilePiece16CA(cpu.x);
}

/*
 * @routine 16CA:0BC BounceThenOpen16CA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in secret stage 0E's overlay, with its tables at $AE7C: a hit piece bounces a
 * few times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen16CA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAE7C);
}

void abi_BounceThenOpen16CA(void)
{
    BounceThenOpen16CA(cpu.x);
}

/*
 * @routine 18DA:0A8 HitTilePiece18DA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: HitTilePiece101A in Stage 10's overlay, with its table at $AE87: a hit tile piece's first frame; it
 * runs into BounceThenOpen18DA.
 * HOW: HitTilePieceBody.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece18DA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAE87);
    BounceThenOpen18DA(slot);
}

void abi_HitTilePiece18DA(void)
{
    HitTilePiece18DA(cpu.x);
}

/*
 * @routine 18DA:0BC BounceThenOpen18DA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in Stage 10's overlay, with its tables at $AE84: a hit piece bounces a few
 * times, then notes itself broken in zField8F and becomes what it holds.
 * HOW: BounceThenOpenBody.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen18DA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAE84);
}

void abi_BounceThenOpen18DA(void)
{
    BounceThenOpen18DA(cpu.x);
}

/* ShatterStartParts0CAD's and ShatterLaterStates0CAD's common end ($C138): the part list stepped, and at its end the
 * next state. */
static void step_parts_then_on(uint8_t slot)
{
    jsr_push(0xC13B);
    abi_StepPartList();
    jsr_pop();
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    abi_nz(INC8(OBJ->state[slot]));
}

/*
 * @routine 0CAD:11F ShatterStartParts0CAD
 * @run 71:C11F
 * WHAT IT DOES: Where ShatterOnHits goes in state 1 once ScrollXLo is $80 or more (secret stage 07's overlay):
 * restarts the animation, goes to the next state, steps the part list and goes on a state more when it ends.
 * HOW: Two stores, INC, and a branch into ShatterLaterStates0CAD at $C138.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void ShatterStartParts0CAD(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    abi_nz(INC8(OBJ->state[slot]));
    step_parts_then_on(slot);
}

void abi_ShatterStartParts0CAD(void)
{
    ShatterStartParts0CAD(cpu.x);
}

/*
 * @routine 0CAD:135 ShatterLaterStates0CAD
 * @run 71:C135
 * WHAT IT DOES: ShatterOnHits in states past 0 when not hit hard (secret stage 07's overlay): in state 2 steps the
 * part list and goes on when it ends; in later states steps the list at $C191, moves, and once its X low byte
 * equals that of the slot its start argument names, or its X high byte is not 0, records its event and goes.
 * HOW: DEC A, StepPartList or StepObjectFrames and ApplyVelocity, then compares; its end is WatchVramForMark's.
 * WAITS: no.
 * Entry: X the object, A its state less 1. Exit: as the last call, compare or load left them.
 */
void ShatterLaterStates0CAD(uint8_t slot, uint8_t state)
{
    uint8_t a = (uint8_t)(state - 1);
    uint8_t other, mine;

    cpu.a = a;
    abi_nz(a);
    if (a == 0) {
        step_parts_then_on(slot);
        return;
    }
    step_frames(slot, 0xC191, 0xC14C);
    jsr_push(0xC14F);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    cpu.y = RD8(OBJ->start_arg[slot]);
    other = RD8(OBJ->x_lo[cpu.y]);
    cpu.a = other;
    mine = RD8(OBJ->x_lo[slot]);
    abi_flag(P_C, other >= mine);
    abi_nz((uint8_t)(other - mine));
    if (other != mine) {
        cpu.a = RD8(OBJ->x_hi[slot]);
        abi_nz(cpu.a);
        if (cpu.a == 0) {
            return;
        }
    }
    /* WatchVramForMark's end ($C18B) */
    {
        uint8_t stored, event, byte;

        jsr_push(0xC18E);
        if (!RecordObjectEvent(slot, &stored, &event, &byte)) {
            cpu.a = 0;
            abi_nz(0);
        } else {
            record_event_exit_shim(event, stored, byte);
        }
        jsr_pop();
    }
    ClearObject(slot);
}

void abi_ShatterLaterStates0CAD(void)
{
    ShatterLaterStates0CAD(cpu.x, cpu.a);
}

/*
 * @routine 0EBC:16F RaftFollow0EBC
 * @run 70:B96F
 * WHAT IT DOES: With the player still (X speed 0), sets bit 4 of zPlayerPush, pushes the player by the object's X
 * speed and sets bit 0 of its loop flags; otherwise runs RollOnBeyond0EBB (Stage 09's overlay).
 * HOW: Loads and stores; runs into LoopFlagBit00EBC_183.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void RaftFollow0EBC(uint8_t slot)
{
    uint8_t player;

    player = RD8(OBJ->vx_lo[0]);
    player |= RD8(OBJ->vx_hi[0]);
    cpu.a = player;
    abi_nz(player);
    if (player != 0) {
        RollOnBeyond0EBB(slot);
        return;
    }
    RMW8(ZP->player_push, v, v | 0x10);
    cpu.a = RD8(OBJ->vx_lo[slot]);
    WR8(ZP->push_x.lo, cpu.a);
    cpu.a = RD8(OBJ->vx_hi[slot]);
    WR8(ZP->push_x.hi, cpu.a);
    abi_nz(cpu.a);
    run_routine(0xB983);   /* LoopFlagBit00EBC_183 */
}

void abi_RaftFollow0EBC(void)
{
    RaftFollow0EBC(cpu.x);
}

/*
 * @routine 0EBC:195 RollOnBeyond0EBB
 * @run 70:B995
 * WHAT IT DOES: Clears bit 0 of the loop flags and moves along X (Stage 09's overlay).
 * HOW: BSR, then a tail JMP to ApplyVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void RollOnBeyond0EBB(uint8_t slot)
{
    jsr_push(0xB997);
    routine_at(0xB98C)();   /* LoopFlagBit00EBC_18C */
    jsr_pop();
    axis_move_exit_shim(ApplyVelocityX(slot));
}

void abi_RollOnBeyond0EBB(void)
{
    RollOnBeyond0EBB(cpu.x);
}

/*
 * @routine 0EBC:5A8 ReturnOnly0EBC5A8
 * @run 70:BDA8
 * WHAT IT DOES: Returns (Stage 09's overlay): an RTS the routine beside it branches to.
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: registers and flags kept.
 */
void ReturnOnly0EBC5A8(uint8_t slot)
{
    (void)slot;
}

void abi_ReturnOnly0EBC5A8(void)
{
    ReturnOnly0EBC5A8(cpu.x);
}

/*
 * @routine 0F6C:796 ReturnOnly0F6C796
 * @run 70:BF96
 * WHAT IT DOES: Returns (secret stage 09's overlay): an RTS the routine beside it branches to.
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: registers and flags kept.
 */
void ReturnOnly0F6C796(uint8_t slot)
{
    (void)slot;
}

void abi_ReturnOnly0F6C796(void)
{
    ReturnOnly0F6C796(cpu.x);
}

/*
 * @routine 0F6D:04B ReturnOnly0F6D04B
 * @run 70:C04B
 * WHAT IT DOES: Returns (secret stage 09's overlay): an RTS the routine beside it branches to.
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: registers and flags kept.
 */
void ReturnOnly0F6D04B(uint8_t slot)
{
    (void)slot;
}

void abi_ReturnOnly0F6D04B(void)
{
    ReturnOnly0F6D04B(cpu.x);
}

/*
 * @routine 0EBD:3C9 LoadFromSide0EBDLater
 * @run 71:C3C9
 * WHAT IT DOES: The states of LoadFromSide0EBD after the first (Stage 09's overlay): while OBJ_WORK_H counts down,
 * goes when ScrollXHiScreen is the limit or below 2; after that steps the list at $C417, bobs on a cosine of
 * OBJ_WORK_D (length $0100), moves, and adds 2 to OBJ_WORK_D.
 * HOW: DEC and compares; StepObjectFrames, ScaleByCosine, ApplyVelocity.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void LoadFromSide0EBDLater(uint8_t slot)
{
    uint8_t wait, screen, limit, a;
    ScaleResult scale;

    wait = RD8(OBJ->work_h[slot]);
    cpu.a = wait;
    abi_nz(wait);
    if (wait != 0) {
        abi_nz(DEC8(OBJ->work_h[slot]));
        screen = RD8(SCROLLE->x_hi_screen[0]);
        cpu.a = screen;
        limit = RD8(SCROLLLIM->x_max.hi);
        abi_flag(P_C, screen >= limit);
        abi_nz((uint8_t)(screen - limit));
        if (screen == limit) {
            ClearObject(slot);
            return;
        }
        screen = RD8(SCROLLE->x_hi_screen[0]);
        cpu.a = screen;
        abi_flag(P_C, screen >= 2);
        abi_nz((uint8_t)(screen - 2));
        if (screen >= 2) {
            return;
        }
        ClearObject(slot);
        return;
    }
    step_frames(slot, 0xC417, 0xC3F2);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    cpu.a = RD8(OBJ->work_d[slot]);
    jsr_push(0xC400);
    scale = ScaleByCosine(cpu.a);
    scale_exit_shim(scale);
    jsr_pop();
    cpu.a = RD8(ZP->product.hi);
    WR8(OBJ->vy_hi[slot], cpu.a);
    cpu.a = RD8(ZP->product.mid);
    WR8(OBJ->vy_lo[slot], cpu.a);
    jsr_push(0xC40D);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
    a = RD8(OBJ->work_d[slot]);
    {
        Sum sum = add_bytes(a, 0x02, false);

        WR8(OBJ->work_d[slot], sum.value);
        cpu.a = sum.value;
        abi_flag(P_C, sum.carry);
        abi_flag(P_V, sum.overflow);
        abi_nz(sum.value);
    }
}

void abi_LoadFromSide0EBDLater(void)
{
    LoadFromSide0EBDLater(cpu.x);
}

/*
 * @routine 0F6C:4D3 BackAwayFromPlayer0F6C
 * @run 70:BCD3
 * WHAT IT DOES: Where WalkAndTurnAtEdge goes with the player near: faces by the side of the player, calls $C35F
 * with OBJ_WORK_D $0B, takes state 4 and an X speed of -1.25, turned round when facing left (secret stage 09's
 * overlay).
 * HOW: SideOfPlayer, a call, stores, NegateVelocityX.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void BackAwayFromPlayer0F6C(uint8_t slot)
{
    uint8_t facing;

    jsr_push(0xBCD6);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    cpu.a &= 0x01;
    WR8(OBJ->facing_left[slot], cpu.a);
    cpu.a = 0x0B;
    WR8(OBJ->work_d[slot], cpu.a);
    abi_nz(cpu.a);
    call_routine(0xBCE3, 0xC35F);
    cpu.a = 0x04;
    WR8(OBJ->state[slot], cpu.a);
    cpu.a = 0xC0;
    WR8(OBJ->vx_lo[slot], cpu.a);
    cpu.a = 0xFE;
    WR8(OBJ->vx_hi[slot], cpu.a);
    facing = RD8(OBJ->facing_left[slot]);
    cpu.a = facing;
    abi_nz(facing);
    if (facing == 0) {
        return;
    }
    negate_exit_shim(NegateVelocityX(slot));
}

void abi_BackAwayFromPlayer0F6C(void)
{
    BackAwayFromPlayer0F6C(cpu.x);
}

/*
 * @routine 0ECB:409 RunRipple0ECB
 * @run 74:D409
 * WHAT IT DOES: An object of Stage 09's water (the ripples under the player): in state 0 goes to the next state and
 * clears the two tables of 24 column bytes at $D90F and $D8F7; after that runs the ripple under the player and the
 * column steps with its slot in $D9.
 * HOW: A fill loop; two calls with X kept on the stack.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void RunRipple0ECB(uint8_t slot)
{
    uint8_t state, y;

    state = RD8(OBJ->state[slot]);
    cpu.a = state;
    abi_nz(state);
    if (state == 0) {
        abi_nz(INC8(OBJ->state[slot]));
        cpu.a = 0;
        y = 0x17;
        do {
            wr8((uint16_t)(0xD90F + y), 0);
            wr8((uint16_t)(0xD8F7 + y), 0);
            y--;
        } while ((y & 0x80) == 0);
        cpu.y = y;
        abi_nz(y);
        return;
    }
    push8(slot);
    WR8(ZP->richter_object, slot);
    call_routine(0xD424, 0xD429);
    call_routine(0xD427, 0xD477);
    cpu.x = pull8();
    abi_nz(cpu.x);
}

void abi_RunRipple0ECB(void)
{
    RunRipple0ECB(cpu.x);
}

/*
 * @routine 0ECB:6BA RunRippleB0ECB
 * @run 74:D6BA
 * WHAT IT DOES: An object of Stage 09's water (the ripples under the player): in state 0 loads its record and
 * clears the two tables of 20 column bytes at $D957 and $D93F; after that runs the ripple under the player and the
 * column steps with its slot in $D9.
 * HOW: A fill loop; two calls with X kept on the stack.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void RunRippleB0ECB(uint8_t slot)
{
    uint8_t state, y;

    state = RD8(OBJ->state[slot]);
    cpu.a = state;
    abi_nz(state);
    if (state == 0) {
        {
            uint8_t nz, last;
            bool carry;

            jsr_push(0xD6C2);
            last = LoadObjectRecord(slot, &nz, &carry);
            load_record_exit_shim(last, nz, carry);
            jsr_pop();
        }
        cpu.a = 0;
        y = 0x13;
        do {
            wr8((uint16_t)(0xD957 + y), 0);
            wr8((uint16_t)(0xD93F + y), 0);
            y--;
        } while ((y & 0x80) == 0);
        cpu.y = y;
        abi_nz(y);
        return;
    }
    push8(slot);
    WR8(ZP->richter_object, slot);
    call_routine(0xD6D5, 0xD6DA);
    call_routine(0xD6D8, 0xD728);
    cpu.x = pull8();
    abi_nz(cpu.x);
}

void abi_RunRippleB0ECB(void)
{
    RunRippleB0ECB(cpu.x);
}

/*
 * @routine 0ECB:595 DrawColumnCell0ECB
 * @run 74:D595
 * WHAT IT DOES: Writes VRAM words down a column: with the address increment of $10 words set (control high byte
 * $10), from the address in zTemp05 and zTemp07, the words at (zTemp00) until a low byte of $FF, then sets the
 * increment back (Stage 09's overlay).
 * HOW: SelectVdcControl, SelectVramWriteAddress, SelectVramData and a copy loop.
 * WAITS: no.
 * Entry: zTemp00 the words, zTemp05 and zTemp07 the address. Exit: A 0, Y past the $FF, C set.
 */
void DrawColumnCell0ECB(uint8_t slot)
{
    uint8_t y = 0, value;

    (void)slot;
    jsr_push(0xD598);
    abi_SelectVdcControl();
    jsr_pop();
    cpu.a = 0x10;
    WR8(VDC->data_hi, cpu.a);
    jsr_push(0xD5A0);
    abi_SelectVramWriteAddress();
    jsr_pop();
    cpu.a = RD8(ZP->temp05);
    WR8(VDC->data_lo, cpu.a);
    cpu.a = RD8(ZP->temp07);
    WR8(VDC->data_hi, cpu.a);
    jsr_push(0xD5AD);
    abi_SelectVramData();
    jsr_pop();
    for (;;) {
        value = RD8_PTR_Y(ZP->temp00, y);
        y++;
        if (value == 0xFF) {
            break;
        }
        WR8(VDC->data_lo, value);
        value = RD8_PTR_Y(ZP->temp00, y);
        y++;
        WR8(VDC->data_hi, value);
    }
    cpu.y = y;
    abi_flag(P_C, true);
    jsr_push(0xD5C3);
    abi_SelectVdcControl();
    jsr_pop();
    cpu.a = 0;
    WR8(VDC->data_hi, 0);
}

void abi_DrawColumnCell0ECB(void)
{
    DrawColumnCell0ECB(cpu.x);
}

/*
 * @routine 0ECC:187 ShowMessage0ECC
 * @run 74:D987
 * WHAT IT DOES: Types a message, a two-byte character every eighth frame (Stage 09's overlay): in state 0 starts
 * script $8D, clears the banner area and takes the message the table at $DA19 names by the start argument; in state
 * 1 draws the next character, with sound $3B unless it is the full-width space ($81 $40), until a 0 byte; in state
 * 2 counts $40 frames and goes.
 * HOW: StartScriptSlotKind1, the banner clear, SoundCommand, DrawGlyph0ECC and a 16-bit add.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void ShowMessage0ECC(uint8_t slot)
{
    uint8_t state, a, y, next;

    state = RD8(OBJ->state[slot]);
    cpu.a = state;
    abi_nz(state);
    if (state == 0) {
        WR8(OBJ->sprite_set[slot], 0x05);
        WR8(OBJ->frame[slot], 0x19);
        WR8(OBJ->loop_flags[slot], 0x03);
        WR8(OBJ->pace[slot], 0x04);
        abi_nz(INC8(OBJ->state[slot]));
        push8(slot);
        cpu.a = 0x8D;
        cpu.x = 0x04;
        jsr_push(0xD9AB);
        script_slot_exit_shim(StartScriptSlotKind1(cpu.a, cpu.x));
        jsr_pop();
        cpu.x = pull8();
        call_routine(0xD9AF, 0xDAA5);   /* clears the banner area */
        WR8(OBJ->x_lo[slot], 0xD0);
        WR8(OBJ->y_lo[slot], 0x16);
        a = RD8(OBJ->start_arg[slot]);
        abi_flag(P_C, (a & 0x80) != 0);
        y = (uint8_t)(a << 1);
        cpu.y = y;
        a = rd8((uint16_t)(0xDA19 + y));
        WR8(OBJ->work_e[slot], a);
        a = rd8((uint16_t)(0xDA1A + y));
        WR8(OBJ->work_f[slot], a);
        cpu.a = a;
        abi_nz(a);
        return;
    }
    a = (uint8_t)(state - 1);
    cpu.a = a;
    abi_nz(a);
    if (a != 0) {
        abi_nz(DEC8(OBJ->work_g[slot]));
        if ((cpu.p & P_Z) != 0) {
            ClearObject(slot);
        }
        return;
    }
    cpu.a = (uint8_t)(RD8(ZP->wave_counter) & 0x07);
    abi_nz(cpu.a);
    if (cpu.a != 0) {
        return;
    }
    cpu.a = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp00, cpu.a);
    cpu.a = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, cpu.a);
    next = RD8_PTR(ZP->temp00);
    cpu.a = next;
    abi_nz(next);
    if (next == 0) {
        cpu.a = 0x40;
        WR8(OBJ->work_g[slot], cpu.a);
        abi_nz(INC8(OBJ->state[slot]));
        return;
    }
    abi_flag(P_C, next >= 0x81);
    y = 0;
    if (next == 0x81) {
        cpu.y = 0x01;
        a = RD8_PTR_Y(ZP->temp00, 0x01);
        cpu.a = a;
        abi_flag(P_C, a >= 0x40);
        y = a == 0x40;
    }
    if (!y) {
        sound(0x3B, 0xD9F3);
    }
    call_routine(0xD9F6, 0xDAC6);   /* DrawGlyph0ECC */
    abi_nz(INC8(OBJ->work_d[slot]));
    {
        Sum sum = add_bytes(RD8(OBJ->work_e[slot]), 0x02, false);

        WR8(OBJ->work_e[slot], sum.value);
        cpu.a = sum.value;
        abi_flag(P_C, sum.carry);
        abi_flag(P_V, sum.overflow);
        abi_nz(sum.value);
        if (sum.carry) {
            abi_nz(INC8(OBJ->work_f[slot]));
        }
    }
}

void abi_ShowMessage0ECC(void)
{
    ShowMessage0ECC(cpu.x);
}

/*
 * @routine 18DC:407 FlightBeyond18DC
 * @run 70:BC07
 * @stop BC38
 * WHAT IT DOES: Stage 10's overlay, the later states of LoadScatterByArg18DC: with a start argument, runs
 * FlightSecondBeyond18DC; else steps the list at $BC38 (gone at its end), moves along X and speeds up by the word
 * the table at $BB6F gives by facing.
 * HOW: StepObjectFrames, ApplyVelocityX and a 16-bit add.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void FlightBeyond18DC(uint8_t slot)
{
    uint8_t arg = RD8(OBJ->start_arg[slot]);

    cpu.a = arg;
    abi_nz(arg);
    if (arg != 0) {
        FlightSecondBeyond18DC(slot);
        return;
    }
    step_frames(slot, 0xBC38, 0xBC17);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xBC1F);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    {
        uint8_t facing = RD8(OBJ->facing_left[slot]);
        uint8_t y, a;
        Sum sum;

        abi_flag(P_C, (facing & 0x80) != 0);
        y = (uint8_t)(facing << 1);
        cpu.y = y;
        a = RD8(OBJ->vx_lo[slot]);
        sum = add_bytes(a, rd8((uint16_t)(0xBB6F + y)), false);
        WR8(OBJ->vx_lo[slot], sum.value);
        a = RD8(OBJ->vx_hi[slot]);
        sum = add_bytes(a, rd8((uint16_t)(0xBB70 + y)), sum.carry);
        WR8(OBJ->vx_hi[slot], sum.value);
        cpu.a = sum.value;
        abi_flag(P_C, sum.carry);
        abi_flag(P_V, sum.overflow);
        abi_nz(sum.value);
    }
}

void abi_FlightBeyond18DC(void)
{
    FlightBeyond18DC(cpu.x);
}

/*
 * @routine 18DC:44D FlightSecondBeyond18DC
 * @run 70:BC4D
 * @stop BC79
 * WHAT IT DOES: Stage 10's overlay: steps the list at $BC79 (gone at its end), moves along X and speeds up by the
 * word the table at $BF3F gives by facing.
 * HOW: StepObjectFrames, ApplyVelocityX and a 16-bit add.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void FlightSecondBeyond18DC(uint8_t slot)
{
    step_frames(slot, 0xBC79, 0xBC58);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xBC60);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
    {
        uint8_t facing = RD8(OBJ->facing_left[slot]);
        uint8_t y, a;
        Sum sum;

        abi_flag(P_C, (facing & 0x80) != 0);
        y = (uint8_t)(facing << 1);
        cpu.y = y;
        a = RD8(OBJ->vx_lo[slot]);
        sum = add_bytes(a, rd8((uint16_t)(0xBF3F + y)), false);
        WR8(OBJ->vx_lo[slot], sum.value);
        a = RD8(OBJ->vx_hi[slot]);
        sum = add_bytes(a, rd8((uint16_t)(0xBF40 + y)), sum.carry);
        WR8(OBJ->vx_hi[slot], sum.value);
        cpu.a = sum.value;
        abi_flag(P_C, sum.carry);
        abi_flag(P_V, sum.overflow);
        abi_nz(sum.value);
    }
}

void abi_FlightSecondBeyond18DC(void)
{
    FlightSecondBeyond18DC(cpu.x);
}

/*
 * @routine 18DC:576 ListBeyond18DC
 * @run 70:BD76
 * @stop BD98
 * WHAT IT DOES: Where LoadThenList18DC_54D goes with a start argument (Stage 10's overlay): for argument 1 sets the
 * sprite attribute $10, steps the list at $BD98 (gone at its end) and starts list $87 on channel 5; for any other
 * runs ListSecondBeyond18DC.
 * HOW: DEC A, StepObjectFrames, StartListChannelKind2.
 * WAITS: no.
 * Entry: X the object, A its start argument. Exit: as the last call or load left them.
 */
void ListBeyond18DC(uint8_t slot, uint8_t arg)
{
    uint8_t a = (uint8_t)(arg - 1);

    cpu.a = a;
    abi_nz(a);
    if (a != 0) {
        ListSecondBeyond18DC(slot);
        return;
    }
    WR8(OBJ->sprite_attr[slot], 0x10);
    step_frames(slot, 0xBD98, 0xBD89);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    list_on_channel_5(0x87, 0xBD96);
}

void abi_ListBeyond18DC(void)
{
    ListBeyond18DC(cpu.x, cpu.a);
}

/*
 * @routine 18DC:5AF ListSecondBeyond18DC
 * @run 70:BDAF
 * WHAT IT DOES: Stage 10's overlay: steps the list at $BE2C (gone at its end), starts on channel 5 the list the
 * table at $BE1C gives by the frame less $73, turns the hit box off, and for frames $7F to $83 sets it from the
 * four bytes at $BE08 for that frame, with OBJ_WORK_C 2 and OBJ_WORK_B $14.
 * HOW: StepObjectFrames, StartListChannelKind2 and table reads.
 * WAITS: no.
 * Entry: X the object. Exit: as the last call, compare or load left them.
 */
void ListSecondBeyond18DC(uint8_t slot)
{
    uint8_t frame, y, a;

    step_frames(slot, 0xBE2C, 0xBDBA);
    if ((cpu.p & P_Z) != 0) {
        ClearObject(slot);
        return;
    }
    frame = RD8(OBJ->frame[slot]);
    y = (uint8_t)(frame - 0x73);
    cpu.y = y;
    a = rd8((uint16_t)(0xBE1C + y));
    list_on_channel_5(a, 0xBDCF);
    WR8(OBJ->hitbox_on[slot], 0);
    frame = RD8(OBJ->frame[slot]);
    a = (uint8_t)(frame - 0x7F);
    cpu.a = a;
    abi_flag(P_C, a >= 0x05);
    abi_nz((uint8_t)(a - 0x05));
    if (a >= 0x05) {
        return;
    }
    y = (uint8_t)(a << 2);
    cpu.y = y;
    abi_flag(P_C, false);
    a = rd8((uint16_t)(0xBE08 + y));
    WR8(OBJ->hitbox_dx[slot], a);
    a = rd8((uint16_t)(0xBE09 + y));
    WR8(OBJ->hitbox_dy[slot], a);
    a = rd8((uint16_t)(0xBE0A + y));
    WR8(OBJ->hitbox_half_w[slot], a);
    a = rd8((uint16_t)(0xBE0B + y));
    WR8(OBJ->hitbox_half_h[slot], a);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->work_c[slot], 0x02);
    cpu.a = 0x14;
    WR8(OBJ->work_b[slot], cpu.a);
    abi_nz(cpu.a);
}

void abi_ListSecondBeyond18DC(void)
{
    ListSecondBeyond18DC(cpu.x);
}
