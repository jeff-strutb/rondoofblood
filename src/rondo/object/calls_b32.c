/*
 * More calling routines of stages $09 to $10 and the secret stages.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b.h"
#include "calls_b3.h"
#include "calls_b32.h"

static void lda(uint8_t value) { cpu.a = value; abi_nz(value); }

static void cmp(uint8_t reg, uint8_t value)
{
    abi_flag(P_C, reg >= value);
    abi_nz((uint8_t)(reg - value));
}

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz, last;
    bool carry;

    jsr_push(ret);
    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
    jsr_pop();
}

/* LDA #command and JSR SoundCommand's vector. */
static void sound(uint8_t command, uint16_t ret)
{
    CommandCall call;

    lda(command);
    jsr_push(ret);
    call = SoundCommand(command, cpu.x, cpu.y);
    sound_command_exit_shim(command, call);
    jsr_pop();
}

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint16_t ret)
{
    lda(kind);
    jsr_push(ret);
    copy_place_exit_shim(StartObjectAtPlace(cpu.a, cpu.x, cpu.y));
    jsr_pop();
}

static void move_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocityX(slot));
    jsr_pop();
}

static void move_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocityY(slot));
    jsr_pop();
}

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    gravity_exit_shim(ApplyGravity(slot));
    jsr_pop();
}

/* JSR FindFreeSlotFrom30's vector: true when a slot was found, in Y. */
static bool find_from30(uint16_t ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(ret);
    to = FindFreeSlotFrom30(&found_a, &found);
    find_slot_exit_shim(to, found_a, found);
    jsr_pop();
    return found;
}

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    axis_move_exit_shim(ApplyVelocity(slot));
    jsr_pop();
}
static void add_a(uint8_t value, bool carry_in)
{
    Sum sum = add_bytes(cpu.a, value, carry_in);

    lda(sum.value);
    abi_flag(P_C, sum.carry);
    abi_flag(P_V, sum.overflow);
}

static void random_a(uint16_t ret)
{
    jsr_push(ret);
    random_exit_shim(NextRandom());
    jsr_pop();
}

static void ldy(uint8_t value)
{
    cpu.y = value;
    abi_nz(value);
}

/* LDA, ASL, TAY: a word index from an object column. */
static void word_index(uint8_t value)
{
    abi_flag(P_C, (value & 0x80) != 0);
    lda((uint8_t)(value << 1));
    cpu.y = cpu.a;
}

/*
 * @routine 0EBB:1EB LiftWhenRoute0EBB
 * @run 70:B1EB
 * WHAT IT DOES: Waits for the route to be set, then (sound $C8) sinks $20 counts and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LiftWhenRoute0EBB(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB1F3);
        lda(0x14);
        wr8((uint16_t)(StageVramBuffer + 2), cpu.a);
        lda(0x20);
        WR8(OBJ->work_d[slot], cpu.a);
        lda(0x06);
        WR8(OBJ->sprite_set[slot], cpu.a);
        lda(0x05);
        WR8(OBJ->frame[slot], cpu.a);
        lda(0x88);
        WR8(OBJ->sprite_attr[slot], cpu.a);
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        lda(rd8(zField8C));
        if (cpu.a == 0) {
            return;
        }
        sound(0xC8, 0xB219);
        abi_nz(INC8(OBJ->state[slot]));
        return;
    }
    INC8(OBJ->y_lo[slot]);
    INC8(OBJ->y_lo[slot]);
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_N) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_LiftWhenRoute0EBB(void)
{
    LiftWhenRoute0EBB(cpu.x);
}

/*
 * @routine 088C:3FB RiderOfSlot0_088C
 * @run 70:BBFB
 * WHAT IT DOES: Frame by the start argument; for 4 it rides slot 0, lit near the middle, until struck or the screen ends.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiderOfSlot0_088C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xBC03);
        lda(RD8(OBJ->start_arg[slot]));
        WR8(OBJ->frame[slot], cpu.a);
    }
    lda(RD8(OBJ->start_arg[slot]));
    cmp(cpu.a, 0x04);
    if (cpu.a == 0x04) {
        lda(rd8(HitAttackFlags));
        lda((uint8_t)(cpu.a - 1));
        if (cpu.a == 0) {
            ClearObject(slot);
            return;
        }
        lda(RD8(OBJ->y_lo[0]));
        WR8(OBJ->y_lo[slot], cpu.a);
        lda(RD8(OBJ->x_lo[0]));
        WR8(OBJ->x_lo[slot], cpu.a);
        cmp(cpu.a, 0x90);
        if (cpu.a < 0x90) {
            cmp(cpu.a, 0x70);
        }
        if (cpu.a < 0x90 && cpu.a >= 0x70) {
                lda(0x04);
                WR8(OBJ->frame[slot], cpu.a);
        } else {
            WR8(OBJ->frame[slot], 0);
        }
    }
    lda(rd8(zField83));
    if (cpu.a == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_RiderOfSlot0_088C(void)
{
    RiderOfSlot0_088C(cpu.x);
}

/*
 * @routine 0F6D:4B6 ShardUpThenRest0F6D
 * @run 71:C4B6
 * WHAT IT DOES: A shard thrown up at one of four speeds; falling fast, becomes kind $83.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShardUpThenRest0F6D(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xC4BE);
        lda(0xF0);
        WR8(OBJ->vy_hi[slot], cpu.a);
        move_y(slot, 0xC4C6);
        random_a(0xC4C9);
        lda((uint8_t)(cpu.a & 0x03));
        word_index(cpu.a);
        lda(rd8((uint16_t)(0xC513 + cpu.y)));
        WR8(OBJ->vy_lo[slot], cpu.a);
        lda(rd8((uint16_t)(0xC514 + cpu.y)));
        WR8(OBJ->vy_hi[slot], cpu.a);
        lda(rd8((uint16_t)(0xC51B + cpu.y)));
        WR8(OBJ->vx_lo[slot], cpu.a);
        lda(rd8((uint16_t)(0xC51C + cpu.y)));
        WR8(OBJ->vx_hi[slot], cpu.a);
        lda(0x04);
        WR8(OBJ->frame[slot], cpu.a);
        return;
    }
    move_x(slot, 0xC4EE);
    move_y(slot, 0xC4F1);
    gravity(slot, 0xC4F4);
    lda(RD8(OBJ->vy_hi[slot]));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    if (cpu.a == 0) {
        return;
    }
    lda(0x83);
    WR8(OBJ->kind[slot], cpu.a);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
}

void abi_ShardUpThenRest0F6D(void)
{
    ShardUpThenRest0F6D(cpu.x);
}

/*
 * @routine 161B:5A7 DripSpawner161B
 * @run 70:B5A7
 * WHAT IT DOES: On screen, drips kind $32 objects into slots $1C-$1F at random intervals.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripSpawner161B(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB5AF);
        random_a(0xB5B2);
        lda((uint8_t)(cpu.a & 0x3F));
        add_a(0x40, false);
        WR8(OBJ->work_e[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a | RD8(OBJ->work_e[slot])));
    if (cpu.a != 0) {
        lda(RD8(OBJ->work_e[slot]));
        add_a((uint8_t)~0x01, true);
        WR8(OBJ->work_e[slot], cpu.a);
        lda(RD8(OBJ->work_d[slot]));
        add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->work_d[slot], cpu.a);
        return;
    }
    ldy(0x1C);
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        if (cpu.a == 0) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y + 1);
        cmp(cpu.y, 0x20);
        if (cpu.y >= 0x20) {
            random_a(0xB5E9);
            lda((uint8_t)(cpu.a & 0x3F));
            add_a(0x40, false);
            WR8(OBJ->work_e[slot], cpu.a);
            return;
        }
    }
    start_at_place(0x32, 0xB5F7);
    random_a(0xB5FA);
    lda((uint8_t)(cpu.a & 0x3F));
    WR8(OBJ->work_e[slot], cpu.a);
    lda(0x01);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_DripSpawner161B(void)
{
    DripSpawner161B(cpu.x);
}

/*
 * @routine 101C:580 FlyUntilHit101C
 * @run 70:BD80
 * WHAT IT DOES: Flies; hit by the player, speeds off by the offset from slot 0 (state on) or, struck, falls back (state 3).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyUntilHit101C(uint8_t slot)
{
    move_x(slot, 0xBD83);
    lda(RD8(OBJ->hit_status[slot]));
    lda((uint8_t)(cpu.a & 0x80));
    if (cpu.a != 0) {
        lda(RD8(OBJ->facing_left[slot]));
        word_index(cpu.a);
        lda(rd8((uint16_t)(0xBD7D + cpu.y)));
        WR8(OBJ->vx_hi[slot], cpu.a);
        lda(rd8((uint16_t)(0xBD7C + cpu.y)));
        WR8(OBJ->vx_lo[slot], cpu.a);
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        lda(RD8(OBJ->sprite_attr[slot]));
        lda((uint8_t)(cpu.a | 0x10));
        WR8(OBJ->sprite_attr[slot], cpu.a);
        lda(0x03);
        WR8(OBJ->state[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->hit_taken[slot]));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    add_a((uint8_t)~RD8(OBJ->x_lo[0]), true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(RD8(OBJ->y_lo[slot]));
    add_a((uint8_t)~RD8(OBJ->y_lo[0]), true);
    WR8(OBJ->vy_hi[slot], cpu.a);
    WR8(OBJ->hitbox_on[slot], 0);
    lda(0x20);
    WR8(OBJ->work_d[slot], cpu.a);
    lda(RD8(OBJ->sprite_attr[slot]));
    lda((uint8_t)(cpu.a | 0x10));
    WR8(OBJ->sprite_attr[slot], cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_FlyUntilHit101C(void)
{
    FlyUntilHit101C(cpu.x);
}

/*
 * @routine 072B:081 ThrownPiece072B
 * @run 70:B081
 * WHAT IT DOES: Placed at the slot OBJ_WORK_D names, thrown at random, then given a random course.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrownPiece072B(uint8_t slot)
{
    ldy(RD8(OBJ->work_d[slot]));
    jsr_push(0xB087);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    random_a(0xB08A);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x10, true);
    WR8(OBJ->vx_hi[slot], cpu.a);
    random_a(0xB095);
    lda((uint8_t)(cpu.a & 0x1F));
    add_a((uint8_t)~0x18, true);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xB0A0);
    random_a(0xB0A3);
    lda((uint8_t)(cpu.a & 0x03));
    lda((uint8_t)(cpu.a + 1));
    WR8(OBJ->work_e[slot], cpu.a);
    random_a(0xB0AC);
    lda((uint8_t)(cpu.a & 0x03));
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xB0E2 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8((uint16_t)(0xB0E1 + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    random_a(0xB0BF);
    lda((uint8_t)(cpu.a & 0x03));
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xB0EA + cpu.y)));
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(rd8((uint16_t)(0xB0E9 + cpu.y)));
    WR8(OBJ->vy_lo[slot], cpu.a);
    restart_animation(slot);
    lda(RD8(OBJ->loop_flags[slot]));
    lda((uint8_t)(cpu.a | 0x02));
    WR8(OBJ->loop_flags[slot], cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_ThrownPiece072B(void)
{
    ThrownPiece072B(cpu.x);
}

/*
 * @routine 12DA:66E SpewAndSettle12DA
 * @run 70:AE6E
 * WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpewAndSettle12DA(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xAE76);
        return;
    }
    for (;;) {
        lda(RD8(OBJ->work_d[slot]));
        lda((uint8_t)(cpu.a & 0x07));
        word_index(cpu.a);
        lda(rd8((uint16_t)(0xAECE + cpu.y)));
        WR8(OBJ->vx_hi[slot], cpu.a);
        lda(rd8((uint16_t)(0xAECF + cpu.y)));
        WR8(OBJ->vy_hi[slot], cpu.a);
        move(slot, 0xAE8D);
        INC8(OBJ->work_d[slot]);
        if (!find_from30(0xAE93)) {
            break;
        }
        start_at_place(0x9A, 0xAE9A);
        lda(0x01);
        WR8(OBJ->work_d[cpu.y], cpu.a);
        random_a(0xAEA2);
        lda((uint8_t)(cpu.a & 0x07));
        WR8(OBJ->work_e[cpu.y], cpu.a);
    }
    lda(0x88);
    WR8(OBJ->kind[slot], cpu.a);
    WR8(OBJ->state[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    lda(0x0C);
    add_a((uint8_t)~rd8(ScrollXLo), true);
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(0x02);
    add_a((uint8_t)~rd8(ScrollXHiScreen), (cpu.p & P_C) != 0);
    WR8(OBJ->x_hi[slot], cpu.a);
    lda(0xA8);
    WR8(OBJ->y_lo[slot], cpu.a);
}

void abi_SpewAndSettle12DA(void)
{
    SpewAndSettle12DA(cpu.x);
}

/*
 * @routine 0EBC:5A9 NoteBellPositions0EBC
 * @run 70:BDA9
 * WHAT IT DOES: Notes (OBJ_WORK_K of slots $11 and $13) when it passes under the places they stand for.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NoteBellPositions0EBC(uint8_t slot)
{
    call_routine(0xBDAC, 0xB22B);
    lda(rd8(zGameSubMode));
    cmp(cpu.a, 0x04);
    if (cpu.a == 0x04) {
        return;
    }
    lda(RD8(OBJ->y_lo[0]));
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->y_hi[0]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->work_k[0x11]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->x_hi[slot]));
        lda((uint8_t)(cpu.a | RD8(OBJ->y_hi[slot])));
        if (cpu.a == 0) {
            lda(RD8(OBJ->x_lo[slot]));
            cmp(cpu.a, 0x68);
            if (cpu.a >= 0x68) {
                cmp(cpu.a, 0x70);
                if (cpu.a < 0x70) {
                    INC8(OBJ->work_k[0x11]);
                }
            }
        }
    }
    lda(RD8(OBJ->kind[0x13]));
    lda(RD8(OBJ->work_k[0x13]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->x_hi[slot]));
    lda((uint8_t)(cpu.a | RD8(OBJ->y_hi[slot])));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->x_hi[0x13]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->x_lo[slot]));
    add_a((uint8_t)~RD8(OBJ->x_lo[0x13]), true);
    add_a(0x08, false);
    cmp(cpu.a, 0x10);
    if (cpu.a >= 0x10) {
        return;
    }
    abi_nz(INC8(OBJ->work_k[0x13]));
}

void abi_NoteBellPositions0EBC(void)
{
    NoteBellPositions0EBC(cpu.x);
}
