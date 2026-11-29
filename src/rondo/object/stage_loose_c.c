/*
 * Reached code of Stages 0A, 0B, 0C and 0E that no routine held: a hit tile piece's first frame, its bounce in the
 * two overlays whose copy was not filed, and the later states of Stage 0A's gate.
 */
#include "machine.h"
#include "access.h"
#include "ram.h"
#include "routines.h"
#include "richter.h"
#include "stage_loose_c.h"
#include "calls_b23.h"

/* A hit piece's first frame: not hit-tested for 24 frames, and the tile script that its piece's item, from the table at
 * `items` by OBJ_WORK_E, plus OBJ_WORK_D plus 1 gives. */
void HitTilePieceBody(uint8_t slot, uint16_t items)
{
    uint8_t piece, item, count;
    Sum sum;

    WR8(OBJ->invuln_timer[slot], 0x18);
    piece = RD8(OBJ->work_e[slot]);
    item = rd8((uint16_t)(items + piece));
    count = RD8(OBJ->work_d[slot]);
    sum = add_bytes(item, count, false);
    cpu.p = (uint8_t)((cpu.p & ~(P_C | P_V)) | (sum.carry ? P_C : 0) | (sum.overflow ? P_V : 0));
    item = (uint8_t)(sum.value + 1);
    jsr_push(0xA8BC);
    abi_exit_tile_run(DrawTileScript(item, 0), (uint8_t)((uint8_t)(item << 1) + 1));
    jsr_pop();
}

/* BounceThenOpen with its tables at `tables`: the bounces of each piece, five bytes on what it becomes, six on the
 * speeds. */
void BounceThenOpenBody(uint8_t slot, uint16_t tables)
{
    enum { HOLDS = 5, SPEEDS = 6 };
    uint8_t piece, bounces, count, a, y;
    CommandCall call;

    cpu.a = 0x19;
    jsr_push(0xA8C1);
    call = SoundCommand(0x19, slot, cpu.y);
    sound_command_exit_shim(0x19, call);
    jsr_pop();
    cpu.a = 0x01;
    abi_nz(cpu.a);
    call_routine(0xA8C6, 0xA90B);   /* the debris burst loaded there */
    piece = RD8(OBJ->work_e[slot]);
    INC8(OBJ->work_d[slot]);
    count = RD8(OBJ->work_d[slot]);
    bounces = rd8((uint16_t)(tables + piece));
    if (count < bounces) {
        a = RD8(OBJ->work_d[slot]);
        a = (uint8_t)((uint8_t)(a - 1) << 1);
        y = (uint8_t)(a + RD8(OBJ->work_e[slot]));
        a = rd8((uint16_t)(tables + SPEEDS + y));
        WR8(OBJ->vx_hi[slot], a);
        a = rd8((uint16_t)(tables + SPEEDS + 1 + y));
        WR8(OBJ->vy_hi[slot], a);
        cpu.y = y;
        jsr_push(0xA8ED);
        axis_move_exit_shim(ApplyVelocity(slot));
        jsr_pop();
        return;
    }
    cpu.y = RD8(OBJ->start_arg[slot]);
    abi_nz(cpu.y);
    call_routine(0xA8F4, 0xA855);   /* BitMaskFromIndex */
    a = (uint8_t)(cpu.a | RD8(ZP->field8f));
    WR8(ZP->field8f, a);
    y = RD8(OBJ->work_e[slot]);
    a = rd8((uint16_t)(tables + HOLDS + y));
    WR8(OBJ->kind[slot], a);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    cpu.a = a;
    cpu.y = y;
    abi_nz(a);
}

/*
 * @routine 101A:0A8 HitTilePiece101A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece101A goes on: it is not
 * hit-tested for 24 frames, draws the tile script of its item (the table at $B019 by OBJ_WORK_E) plus OBJ_WORK_D
 * plus 1, and runs into BounceThenOpen101A (Stage 0A's overlay).
 * HOW: Two table reads, an add and DrawTileScript.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece101A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xB019);
    BounceThenOpen101A(slot);
}

void abi_HitTilePiece101A(void)
{
    HitTilePiece101A(cpu.x);
}

/*
 * @routine 101A:0BC BounceThenOpen101A
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in Stage 0A's overlay, with its tables at $B016: a hit piece bounces a few times
 * (sound $19 and a debris burst), then notes itself broken in zField8F and becomes what it holds.
 * HOW: The same instructions as BounceThenOpen117A but for the table addresses.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen101A(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xB016);
}

void abi_BounceThenOpen101A(void)
{
    BounceThenOpen101A(cpu.x);
}

/*
 * @routine 117A:0A8 HitTilePiece117A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece117A goes on: it is not
 * hit-tested for 24 frames, draws the tile script of its item (the table at $B075 by OBJ_WORK_E) plus OBJ_WORK_D
 * plus 1, and runs into BounceThenOpen117A (Stage 0B's overlay).
 * HOW: Two table reads, an add and DrawTileScript.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece117A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xB075);
    BounceThenOpen117A(slot, cpu.y);
}

void abi_HitTilePiece117A(void)
{
    HitTilePiece117A(cpu.x);
}

/*
 * @routine 12DA:0A8 HitTilePiece12DA
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece12DA goes on: it is not
 * hit-tested for 24 frames, draws the tile script of its item (the table at $AEE1 by OBJ_WORK_E) plus OBJ_WORK_D
 * plus 1, and runs into BounceThenOpen12DA (Stage 0C's overlay).
 * HOW: Two table reads, an add and DrawTileScript.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece12DA(uint8_t slot)
{
    HitTilePieceBody(slot, 0xAEE1);
    BounceThenOpen12DA(slot);
}

void abi_HitTilePiece12DA(void)
{
    HitTilePiece12DA(cpu.x);
}

/*
 * @routine 12DA:0BC BounceThenOpen12DA
 * @run 70:A8BC
 * WHAT IT DOES: BounceThenOpen117A in Stage 0C's overlay, with its tables at $AEDE: a hit piece bounces a few times
 * (sound $19 and a debris burst), then notes itself broken in zField8F and becomes what it holds.
 * HOW: The same instructions as BounceThenOpen117A but for the table addresses.
 * WAITS: no.
 * Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece,
 * N and Z from the kind.
 */
void BounceThenOpen12DA(uint8_t slot)
{
    BounceThenOpenBody(slot, 0xAEDE);
}

void abi_BounceThenOpen12DA(void)
{
    BounceThenOpen12DA(cpu.x);
}

/*
 * @routine 161A:0A8 HitTilePiece161A
 * @run 70:A8A8
 * @stop A8BC
 * WHAT IT DOES: The first frame of a tile piece that has been hit, where DrawTilePiece161A goes on: it is not
 * hit-tested for 24 frames, draws the tile script of its item (the table at $B0A5 by OBJ_WORK_E) plus OBJ_WORK_D
 * plus 1, and runs into BounceThenOpen161A (Stage 0E's overlay).
 * HOW: Two table reads, an add and DrawTileScript.
 * WAITS: no.
 * Entry: X the object. Exit: as BounceThenOpen leaves it.
 */
void HitTilePiece161A(uint8_t slot)
{
    HitTilePieceBody(slot, 0xB0A5);
    BounceThenOpen161A(slot, cpu.y);
}

void abi_HitTilePiece161A(void)
{
    HitTilePiece161A(cpu.x);
}

/*
 * @routine 101F:027 GateLaterStates101F
 * @run 71:D027
 * WHAT IT DOES: The states of Stage 0A's gate after the first (GateStates101E): in state 1, once OBJ_WORK_E is 3,
 * goes on to state 2; in state 2 falls by gravity until its Y high byte is 2 or more, then goes on a state; in any
 * other state does nothing.
 * HOW: DEC A on the state, compares, ApplyGravity and ApplyVelocityY.
 * WAITS: no.
 * Entry: X the object, A its state (not 0). Exit: A, N and Z from the last count or load; after state 2's move C
 * from the compare of the Y high byte.
 */
void GateLaterStates101F(uint8_t slot, uint8_t state)
{
    uint8_t a = (uint8_t)(state - 1);

    if (a == 0) {
        a = RD8(OBJ->work_e[slot]);
        cpu.a = a;
        abi_flag(P_C, a >= 3);
        abi_nz((uint8_t)(a - 3));
        if (a != 3) {
            return;
        }
        abi_nz(INC8(OBJ->state[slot]));
        return;
    }
    a = (uint8_t)(a - 1);
    cpu.a = a;
    abi_nz(a);
    if (a != 0) {
        return;
    }
    jsr_push(0xD03B);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
    jsr_push(0xD03E);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
    a = RD8(OBJ->y_hi[slot]);
    cpu.a = a;
    abi_flag(P_C, a >= 2);
    abi_nz((uint8_t)(a - 2));
    if (a < 2) {
        return;
    }
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_GateLaterStates101F(void)
{
    GateLaterStates101F(cpu.x, cpu.a);
}
