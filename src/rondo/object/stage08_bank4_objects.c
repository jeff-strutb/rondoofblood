/*
 * Stage 08's carrier, platforms and blocks in its program's bank four above the base, and the callers that map it.
 */
#include "stage_obj_ops.h"
#include "stage08_bank4_objects.h"
#include "calls_b.h"

/* The kernel's BitOfIndex of A. */
static void bit_of_index(void)
{
    uint8_t index = cpu.a;
    uint8_t byte;
    uint8_t mask = BitOfIndex(index, cpu.x, &byte);

    bit_of_index_exit_shim(index, mask, byte);
}

/* A stage 08 caller's bank of A + zRamBaseBank into MPR4: the program whose code is at $8000. */
static void map_at_8000(uint8_t bank)
{
    lda(bank);
    clc();
    adc_a(RD8(ZP->ram_base_bank));
    tam(0x10 /* MPR4 */, cpu.a);
}

/* TXA, PLX around a start in slot zBurstCount. */
static void start_second_piece(uint16_t ret)
{
    lda(0x2E);
    phx();
    ldx(RD8(ZP->burst_count));
    JSR(ret, k_start_at_place());
    txa();
    plx();
    WR8(OBJ->work_d[cpu.y], cpu.a);
    lda(0x80);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
}

/*
 * @routine 0D52:5F0 CarrierByState0D52
 * @run 6C:8DF0
 * WHAT IT DOES: A carrier's frame, by its state (reached from the stage's program through bank 4).
 * HOW: A jump through the table at $8E02 by OBJ_STATE.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierByState0D52(uint8_t slot)
{
    uint8_t lo, hi;

    lda(RD8(OBJ->state[slot]));
    asl_a();
    tay();
    lo = rd8((uint16_t)(0x8E02 + cpu.y));
    lda(lo);
    WR8(ZP->temp00, cpu.a);
    hi = rd8((uint16_t)(0x8E03 + cpu.y));
    lda(hi);
    WR8(ZP->temp01, cpu.a);
    run_routine((uint16_t)(lo | (hi << 8)));
}

void abi_CarrierByState0D52(void)
{
    CarrierByState0D52(cpu.x);
}

/*
 * @routine 0D52:60E CarrierStart0D52
 * @run 6C:8E0E
 * WHAT IT DOES: Loads the carrier's record and sets it moving right at 8.
 * HOW: LoadOwnRecord0D52, a store.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierStart0D52(uint8_t slot)
{
    (void)slot;
    call_routine(0x8E11, 0x8E17);
    lda(0x08);
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
}

void abi_CarrierStart0D52(void)
{
    CarrierStart0D52(cpu.x);
}

/*
 * @routine 0D52:617 LoadOwnRecord0D52
 * @run 6C:8E17
 * WHAT IT DOES: Loads the object's fields from this program's twelve-byte record for its kind and goes on a state.
 * HOW: The record's address from the table at $AD92 by kind, each byte in turn; the fourth gives two nibbles.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void LoadOwnRecord0D52(uint8_t slot)
{
    lda(RD8(OBJ->kind[slot]));
    dec_a();
    asl_a();
    tay();
    lda(rd8((uint16_t)(0xAD92 + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    lda(rd8((uint16_t)(0xAD93 + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    ldy(0);
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->work_c[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->work_b[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->health[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    and_a(0x0F);
    WR8(OBJ->hitbox_on[slot], cpu.a);
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    lsr_a();
    lsr_a();
    lsr_a();
    lsr_a();
    WR8(OBJ->work_a[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->sprite_set[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->frame[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->loop_flags[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->pace[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->hit_status[slot], cpu.a);
    iny();
    lda(RD8_PTR_Y(ZP->temp10, cpu.y));
    WR8(OBJ->hit_reaction[slot], cpu.a);
    WR8(OBJ->hitbox_dx[slot], 0);
    WR8(OBJ->hitbox_dy[slot], 0);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_LoadOwnRecord0D52(void)
{
    LoadOwnRecord0D52(cpu.x);
}

/*
 * @routine 0D52:684 CarrierApproach0D52
 * @run 6C:8E84
 * WHAT IT DOES: Steps the first frame list: at its end the next state; while it carries, moves along X.
 * HOW: CarrierFrames0D52 with Y 0.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierApproach0D52(uint8_t slot)
{
    (void)slot;
    ldy(0);
    call_routine(0x8E88, 0x8F54);
    if (EQ) {
        abi_nz(INC8(OBJ->state[cpu.x]));        /* $8EC7 */
        return;
    }
    if (CC) {
        return;
    }
    k_move_x();
}

void abi_CarrierApproach0D52(void)
{
    CarrierApproach0D52(cpu.x);
}

/*
 * @routine 0D52:68F CarrierWaitForRider0D52
 * @run 6C:8E8F
 * WHAT IT DOES: Waits for a platform (kind $C5, state 1) at X $AC high on the first screen; keeps its slot and goes on.
 * HOW: A search of slots $10-$57.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierWaitForRider0D52(uint8_t slot)
{
    ldy(0x10);
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        cmp(cpu.a, 0xC5);
        if (EQ) {
            lda(RD8(OBJ->state[cpu.y]));
            cmp(cpu.a, 0x01);
            if (EQ) {
                lda(RD8(OBJ->y_lo[cpu.y]));
                clc();
                adc_a(rd8(ScrollYLo));
                WR8(ZP->temp00, cpu.a);
                lda(RD8(OBJ->y_hi[cpu.y]));
                adc_a(rd8(ScrollYHiScreen));
                if (EQ) {
                    lda(RD8(OBJ->x_lo[cpu.y]));
                    cmp(cpu.a, 0xAC);
                    if (EQ) {
                        lda(RD8(ZP->temp00));
                        cmp(cpu.a, 0x62);
                        if (CC) {
                            break;
                        }
                    }
                }
            }
        }
        iny();
        cmp(cpu.y, 0x58);
        if (EQ) {
            return;
        }
    }
    tya();
    WR8(OBJ->work_d[slot], cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_CarrierWaitForRider0D52(void)
{
    CarrierWaitForRider0D52(cpu.x);
}

/*
 * @routine 0D52:6CB CarrierPickUp0D52
 * @run 6C:8ECB
 * WHAT IT DOES: Steps the second list: at frame $50 clears the platform it waited for and takes its kind $2E load; at the end turns back at -8.
 * HOW: A search of slots for the load that names the same platform.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierPickUp0D52(uint8_t slot)
{
    ldy(0x02);
    call_routine(0x8ED0, 0x8F54);
    slot = cpu.x;
    if (EQ) {
        lda(0xF8);
        WR8(OBJ->vx_hi[slot], cpu.a);
        abi_nz(INC8(OBJ->state[slot]));
        return;
    }
    if (CC) {
        return;
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x50);
    if (NE) {
        return;
    }
    ldy(RD8(OBJ->work_d[slot]));
    JSR(0x8EE1, k_clear_in_y());
    WR8(OBJ->work_e[slot], 0);
    ldy(0x10);
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        cmp(cpu.a, 0x2E);
        if (EQ) {
            lda(RD8(OBJ->work_d[cpu.y]));
            cmp(cpu.a, RD8(OBJ->work_d[slot]));
            if (EQ) {
                break;
            }
        }
        iny();
        cmp(cpu.y, 0x58);
        if (EQ) {
            return;
        }
    }
    tya();
    WR8(OBJ->work_e[slot], cpu.a);
    lda(0x4B);
    WR8(OBJ->work_d[cpu.y], cpu.a);
}

void abi_CarrierPickUp0D52(void)
{
    CarrierPickUp0D52(cpu.x);
}

/*
 * @routine 0D52:70E CarrierWalkAway0D52
 * @run 6C:8F0E
 * WHAT IT DOES: Forgets a lost load, steps the third list: at its end the next state; while it carries, moves along X.
 * HOW: ForgetLostLoad0D52, CarrierFrames0D52 with Y 4.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierWalkAway0D52(uint8_t slot)
{
    (void)slot;
    call_routine(0x8F11, 0x8F1D);
    ldy(0x04);
    call_routine(0x8F16, 0x8F54);
    if (EQ) {
        abi_nz(INC8(OBJ->state[cpu.x]));        /* $8EC7 */
        return;
    }
    if (CC) {
        return;
    }
    k_move_x();
}

void abi_CarrierWalkAway0D52(void)
{
    CarrierWalkAway0D52(cpu.x);
}

/*
 * @routine 0D52:71D ForgetLostLoad0D52
 * @run 6C:8F1D
 * WHAT IT DOES: Forgets the load's slot when it no longer holds kind $2E.
 * HOW: A compare.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void ForgetLostLoad0D52(uint8_t slot)
{
    ldy(RD8(OBJ->work_e[slot]));
    lda(RD8(OBJ->kind[cpu.y]));
    cmp(cpu.a, 0x2E);
    if (EQ) {
        return;
    }
    WR8(OBJ->work_e[slot], 0);
}

void abi_ForgetLostLoad0D52(void)
{
    ForgetLostLoad0D52(cpu.x);
}

/*
 * @routine 0D52:72B CarrierPutDown0D52
 * @run 6C:8F2B
 * WHAT IT DOES: Steps the fourth list: at frame $4B clears the load and starts a platform high on the left; at the end state 1 moving right.
 * HOW: CarrierFrames0D52 with Y 6, then SpawnPlatformHigh0D53.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierPutDown0D52(uint8_t slot)
{
    call_routine(0x8F2E, 0x8F1D);
    ldy(0x06);
    call_routine(0x8F33, 0x8F54);
    slot = cpu.x;
    if (EQ) {
        lda(0x01);
        WR8(OBJ->state[slot], cpu.a);
        lda(0x08);
        WR8(OBJ->vx_hi[slot], cpu.a);
        return;
    }
    if (CC) {
        return;
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x4B);
    if (NE) {
        return;
    }
    ldy(RD8(OBJ->work_e[slot]));
    if (NE) {
        JSR(0x8F46, k_clear_in_y());
    }
    run_routine(0x9255);
}

void abi_CarrierPutDown0D52(void)
{
    CarrierPutDown0D52(cpu.x);
}

/*
 * @routine 0D52:754 CarrierFrames0D52
 * @run 6C:8F54
 * WHAT IT DOES: Steps the carrier's list Y names and sets its hit box and two work bytes from the frame; the list's flags are kept.
 * HOW: StepObjectFrames between PHP and PLP, three tables by the frame.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void CarrierFrames0D52(uint8_t slot)
{
    lda(rd8((uint16_t)(0x8FAD + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    lda(rd8((uint16_t)(0x8FAE + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    JSR(0x8F61, k_step_frames());
    slot = cpu.x;
    push8((uint8_t)(cpu.p | 0x10));
    lda(RD8(OBJ->frame[slot]));
    sec();
    sbc_a(0x43);
    tay();
    lda(rd8((uint16_t)(0x8F90 + cpu.y)));
    tay();
    lda(rd8((uint16_t)(0x8F9F + cpu.y)));
    WR8(OBJ->hitbox_dx[slot], cpu.a);
    lda(rd8((uint16_t)(0x8FA6 + cpu.y)));
    WR8(OBJ->hitbox_dy[slot], cpu.a);
    cmp(cpu.y, 0x01);
    cpu.a = 0;
    rol_a();
    tay();
    lda(rd8((uint16_t)(0x8F8C + cpu.y)));
    WR8(OBJ->work_c[slot], cpu.a);
    lda(rd8((uint16_t)(0x8F8E + cpu.y)));
    WR8(OBJ->work_b[slot], cpu.a);
    cpu.p = pull8();
}

void abi_CarrierFrames0D52(void)
{
    CarrierFrames0D52(cpu.x);
}

/*
 * @routine 0D52:7D7 SetUpLiftRoom0D52
 * @run 6C:8FD7
 * WHAT IT DOES: State 0 only: loads its record, places sixteen kind $C7 objects in slots $10-$1F and a kind $BF in slot $4B, starts four platform pairs and marks slots $30, $32, $34 and $36.
 * HOW: Four tables by slot; the screen's scroll taken from each Y.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void SetUpLiftRoom0D52(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (NE) {
        return;
    }
    call_routine(0x8FDF, 0x8E17);
    phx();
    ldx(0x10);
    do {
        JSR(0x8FE5, k_clear());
        lda(0xC7);
        WR8(OBJ->kind[cpu.x], cpu.a);
        lda(rd8((uint16_t)(0x9040 + cpu.x)));
        WR8(OBJ->x_lo[cpu.x], cpu.a);
        lda(rd8((uint16_t)(0x9050 + cpu.x)));
        sec();
        sbc_a(rd8(ScrollYLo));
        WR8(OBJ->y_lo[cpu.x], cpu.a);
        lda(rd8((uint16_t)(0x9060 + cpu.x)));
        sbc_a(rd8(ScrollYHiScreen));
        WR8(OBJ->y_hi[cpu.x], cpu.a);
        lda(rd8((uint16_t)(0x9070 + cpu.x)));
        WR8(OBJ->start_arg[cpu.x], cpu.a);
        inx();
        cmp(cpu.x, 0x20);
    } while (NE);
    ldx(0x4B);
    JSR(0x9013, k_clear());
    lda(0xBF);
    WR8(OBJ->kind[cpu.x], cpu.a);
    lda(0x70);
    WR8(OBJ->x_lo[cpu.x], cpu.a);
    lda(0x50);
    sec();
    sbc_a(rd8(ScrollYLo));
    WR8(OBJ->y_lo[cpu.x], cpu.a);
    lda(0x00);
    sbc_a(rd8(ScrollYHiScreen));
    WR8(OBJ->y_hi[cpu.x], cpu.a);
    call_routine(0x9031, 0x9214);
    call_routine(0x9034, 0x9214);
    call_routine(0x9037, 0x9214);
    call_routine(0x903A, 0x9214);
    lda(0x11);
    WR8(OBJ->work_h[0x30], cpu.a);
    lda(0x13);
    WR8(OBJ->work_h[0x32], cpu.a);
    lda(0x15);
    WR8(OBJ->work_h[0x34], cpu.a);
    lda(0x76);
    WR8(OBJ->x_lo[0x36], cpu.a);
    plx();
}

void abi_SetUpLiftRoom0D52(void)
{
    SetUpLiftRoom0D52(cpu.x);
}

/*
 * @routine 0D53:090 PlatformByState0D53
 * @run 6C:9090
 * WHAT IT DOES: A platform's frame, by its state.
 * HOW: A jump through the table at $90A2 by OBJ_STATE.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformByState0D53(uint8_t slot)
{
    uint8_t lo, hi;

    lda(RD8(OBJ->state[slot]));
    asl_a();
    tay();
    lo = rd8((uint16_t)(0x90A2 + cpu.y));
    lda(lo);
    WR8(ZP->temp00, cpu.a);
    hi = rd8((uint16_t)(0x90A3 + cpu.y));
    lda(hi);
    WR8(ZP->temp01, cpu.a);
    run_routine((uint16_t)(lo | (hi << 8)));
}

void abi_PlatformByState0D53(void)
{
    PlatformByState0D53(cpu.x);
}

/*
 * @routine 0D53:0AA PlatformSpeedByState0D53
 * @run 6C:90AA
 * WHAT IT DOES: Sets the platform's speeds for its state.
 * HOW: Three tables.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformSpeedByState0D53(uint8_t slot)
{
    ldy(RD8(OBJ->state[slot]));
    lda(rd8((uint16_t)(0x90BF + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(rd8((uint16_t)(0x90C2 + cpu.y)));
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(rd8((uint16_t)(0x90C5 + cpu.y)));
    WR8(OBJ->vy_hi[slot], cpu.a);
}

void abi_PlatformSpeedByState0D53(void)
{
    PlatformSpeedByState0D53(cpu.x);
}

/*
 * @routine 0D53:0C9 PlatformStart0D53
 * @run 6C:90C9
 * WHAT IT DOES: Loads the record, frame $39, and starts in the state its argument names.
 * HOW: LoadOwnRecord0D52, then PlatformSpeedByState0D53.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformStart0D53(uint8_t slot)
{
    (void)slot;
    call_routine(0x90CC, 0x8E17);
    lda(0x39);
    WR8(OBJ->frame[cpu.x], cpu.a);
    lda(RD8(OBJ->start_arg[cpu.x]));
    WR8(OBJ->state[cpu.x], cpu.a);
    run_routine(0x90AA);
}

void abi_PlatformStart0D53(void)
{
    PlatformStart0D53(cpu.x);
}

/*
 * @routine 0D53:0DA PlatformTravel0D53
 * @run 6C:90DA
 * WHAT IT DOES: Moves, carrying the player. At whole Y on screen 3 line $B1 calls a waiting platform; at screen 0 line $4C goes on to the swing.
 * HOW: The point on the level from the scroll; a search for a platform not in state 1.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformTravel0D53(uint8_t slot)
{
    JSR(0x90DD, k_move());
    call_routine(0x90E0, 0x91C5);
    slot = cpu.x;
    lda(RD8(OBJ->y_frac[slot]));
    if (NE) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    clc();
    adc_a(rd8(ScrollYLo));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    adc_a(rd8(ScrollYHiScreen));
    if (EQ) {
        lda(RD8(ZP->temp00));
        cmp(cpu.a, 0x4C);
        if (NE) {
            return;
        }
        abi_nz(INC8(OBJ->state[slot]));
        lda(0xD8);
        WR8(OBJ->work_d[slot], cpu.a);
        call_routine(0x913D, 0x90AA);
        return;
    }
    cmp(cpu.a, 0x03);
    if (NE) {
        return;
    }
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0xB1);
    if (NE) {
        return;
    }
    ldy(0x10);
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        cmp(cpu.a, 0xC5);
        if (EQ) {
            lda(RD8(OBJ->state[cpu.y]));
            cmp(cpu.a, 0x01);
            if (NE) {
                lda(RD8(OBJ->x_hi[cpu.y]));
                if (EQ) {
                    lda(RD8(OBJ->x_lo[cpu.y]));
                    cmp(cpu.a, 0xA0);
                    if (CS) {
                        break;
                    }
                }
            }
        }
        iny();
        cmp(cpu.y, 0x58);
        if (EQ) {
            return;
        }
    }
    txa();
    WR8(OBJ->work_h[cpu.y], cpu.a);
    lda(0x01);
    WR8(OBJ->state[cpu.y], cpu.a);
}

void abi_PlatformTravel0D53(void)
{
    PlatformTravel0D53(cpu.x);
}

/*
 * @routine 0D53:13E PlatformSwing0D53
 * @run 6C:913E
 * WHAT IT DOES: Swings up and down by a sine while moving; at X $D4 goes on and takes its list.
 * HOW: ScaleBySine of $00C0 by the counted angle.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformSwing0D53(uint8_t slot)
{
    lda(0xC0);
    WR8(ZP->temp00, cpu.a);
    WR8(ZP->temp01, 0);
    abi_nz(INC8(OBJ->work_d[slot]));
    lda(RD8(OBJ->work_d[slot]));
    JSR(0x914D, k_sine());
    lda(RD8(ZP->product.mid));
    WR8(OBJ->vy_lo[cpu.x], cpu.a);
    lda(RD8(ZP->product.hi));
    WR8(OBJ->vy_hi[cpu.x], cpu.a);
    JSR(0x915A, k_move());
    call_routine(0x915D, 0x91C5);
    slot = cpu.x;
    lda(RD8(OBJ->x_lo[slot]));
    cmp(cpu.a, 0xD4);
    if (NE) {
        return;
    }
    WR8(OBJ->y_frac[slot], 0);
    abi_nz(INC8(OBJ->state[slot]));
    abi_nz(INC8(OBJ->work_e[slot]));
    call_routine(0x9170, 0x90AA);
}

void abi_PlatformSwing0D53(void)
{
    PlatformSwing0D53(cpu.x);
}

/*
 * @routine 0D53:171 PlatformReturn0D53
 * @run 6C:9171
 * WHAT IT DOES: Moves, carrying the player and stepping its list. On screen 3, odd slots once start a platform below line $6C; at screen 4 line $38 returns to state 1.
 * HOW: Compares of the point on the level.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformReturn0D53(uint8_t slot)
{
    JSR(0x9174, k_move());
    call_routine(0x9177, 0x91C5);
    call_routine(0x917A, 0x91ED);
    slot = cpu.x;
    lda(RD8(OBJ->y_frac[slot]));
    if (NE) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    clc();
    adc_a(rd8(ScrollYLo));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    adc_a(rd8(ScrollYHiScreen));
    cmp(cpu.a, 0x04);
    if (EQ) {
        lda(RD8(ZP->temp00));
        cmp(cpu.a, 0x38);
        if (NE) {
            return;
        }
        lda(0xAC);
        WR8(OBJ->x_lo[slot], cpu.a);
        lda(0x01);
        WR8(OBJ->state[slot], cpu.a);
        WR8(OBJ->work_e[slot], 0);
        WR8(OBJ->work_f[slot], 0);
        call_routine(0x91C4, 0x90AA);
        return;
    }
    cmp(cpu.a, 0x03);
    if (NE) {
        return;
    }
    lda(RD8(OBJ->work_f[slot]));
    if (NE) {
        return;
    }
    lda(RD8(ZP->temp00));
    cmp(cpu.a, 0x6C);
    if (CC) {
        return;
    }
    txa();
    lsr_a();
    if (CC) {
        return;
    }
    abi_nz(INC8(OBJ->work_f[slot]));
    run_routine(0x9214);
}

void abi_PlatformReturn0D53(void)
{
    PlatformReturn0D53(cpu.x);
}

/*
 * @routine 0D53:1C5 PlatformCarryPlayer0D53
 * @run 6C:91C5
 * WHAT IT DOES: A player standing on the platform ($18 by 8) is pushed by its speeds.
 * HOW: ContactWithPlayer, then zPlayerPush and the push speeds.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformCarryPlayer0D53(uint8_t slot)
{
    lda(0x18);
    WR8(ZP->temp08, cpu.a);
    lda(0x08);
    WR8(ZP->temp09, cpu.a);
    call_routine(0x91D0, 0xAA35);
    slot = cpu.x;
    if (CC) {
        return;
    }
    lda(RD8(ZP->player_push));
    ora_a(0x31);
    WR8(ZP->player_push, cpu.a);
    lda(RD8(OBJ->vx_hi[slot]));
    WR8(ZP->push_x.hi, cpu.a);
    lda(RD8(OBJ->vx_lo[slot]));
    WR8(ZP->push_x.lo, cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    WR8(ZP->push_y.hi, cpu.a);
    lda(RD8(OBJ->vy_lo[slot]));
    WR8(ZP->push_y.lo, cpu.a);
}

void abi_PlatformCarryPlayer0D53(void)
{
    PlatformCarryPlayer0D53(cpu.x);
}

/*
 * @routine 0D53:1ED PlatformStepList0D53
 * @run 6C:91ED
 * WHAT IT DOES: While its flag is set, steps the list at $9203; at the end clears the flag.
 * HOW: StepObjectFrames.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void PlatformStepList0D53(uint8_t slot)
{
    lda(RD8(OBJ->work_e[slot]));
    if (EQ) {
        return;
    }
    list_to_temp10(0x9203);
    JSR(0x91FD, k_step_frames());
    if (NE) {
        return;
    }
    WR8(OBJ->work_e[cpu.x], 0);
}

void abi_PlatformStepList0D53(void)
{
    PlatformStepList0D53(cpu.x);
}

/*
 * @routine 0D53:214 SpawnPlatformLow0D53
 * @run 6C:9214
 * WHAT IT DOES: Starts a platform at screen 3 line $A0, left edge, argument $80, and a kind $2E object that names its slot.
 * HOW: Two FindFreeSlotFrom30 and StartObjectAtPlace.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void SpawnPlatformLow0D53(uint8_t slot)
{
    (void)slot;
    JSR(0x9217, k_free_from30());
    if (CC) {
        return;
    }
    lda(0xC5);
    JSR(0x921E, k_start_at_place());
    lda(0xA0);
    sec();
    sbc_a(rd8(ScrollYLo));
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    lda(0x03);
    sbc_a(rd8(ScrollYHiScreen));
    WR8(OBJ->y_hi[cpu.y], cpu.a);
    cpu.a = 0;
    WR8(OBJ->x_lo[cpu.y], cpu.a);
    WR8(OBJ->x_hi[cpu.y], cpu.a);
    lda(0x80);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
    WR8(ZP->burst_count, cpu.y);
    JSR(0x9240, k_free_from30());
    if (CC) {
        return;
    }
    start_second_piece(0x924A);
}

void abi_SpawnPlatformLow0D53(void)
{
    SpawnPlatformLow0D53(cpu.x);
}

/*
 * @routine 0D53:255 SpawnPlatformHigh0D53
 * @run 6C:9255
 * WHAT IT DOES: Starts a platform at line $40, X $28, argument $81; when the caller's OBJ_PIECE_PLACE is set, a kind $2E object with it.
 * HOW: As SpawnPlatformLow0D53.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void SpawnPlatformHigh0D53(uint8_t slot)
{
    (void)slot;
    JSR(0x9258, k_free_from30());
    if (CC) {
        return;
    }
    lda(0xC5);
    JSR(0x925F, k_start_at_place());
    lda(0x40);
    sec();
    sbc_a(rd8(ScrollYLo));
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    cpu.a = 0;
    sbc_a(rd8(ScrollYHiScreen));
    WR8(OBJ->y_hi[cpu.y], cpu.a);
    lda(0x28);
    WR8(OBJ->x_lo[cpu.y], cpu.a);
    cpu.a = 0;
    WR8(OBJ->x_hi[cpu.y], cpu.a);
    lda(0x81);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
    WR8(ZP->burst_count, cpu.y);
    lda(RD8(OBJ->work_e[cpu.x]));
    if (EQ) {
        return;
    }
    JSR(0x9287, k_free_from30());
    if (CC) {
        return;
    }
    start_second_piece(0x9291);
}

void abi_SpawnPlatformHigh0D53(void)
{
    SpawnPlatformHigh0D53(cpu.x);
}

/*
 * @routine 0D53:29C BlockByState0D53
 * @run 6C:929C
 * WHAT IT DOES: A falling block's frame, by its state.
 * HOW: A jump through the table at $92AE by OBJ_STATE.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void BlockByState0D53(uint8_t slot)
{
    uint8_t lo, hi;

    lda(RD8(OBJ->state[slot]));
    asl_a();
    tay();
    lo = rd8((uint16_t)(0x92AE + cpu.y));
    lda(lo);
    WR8(ZP->temp00, cpu.a);
    hi = rd8((uint16_t)(0x92AF + cpu.y));
    lda(hi);
    WR8(ZP->temp01, cpu.a);
    run_routine((uint16_t)(lo | (hi << 8)));
}

void abi_BlockByState0D53(void)
{
    BlockByState0D53(cpu.x);
}

/*
 * @routine 0D53:2B6 BlockStart0D53
 * @run 6C:92B6
 * WHAT IT DOES: Loop flags 2, sprite set 6, frame $63, next state.
 * HOW: Stores.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void BlockStart0D53(uint8_t slot)
{
    lda(0x02);
    WR8(OBJ->loop_flags[slot], cpu.a);
    lda(0x06);
    WR8(OBJ->sprite_set[slot], cpu.a);
    lda(0x63);
    WR8(OBJ->frame[slot], cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_BlockStart0D53(void)
{
    BlockStart0D53(cpu.x);
}

/*
 * @routine 0D53:2C9 BlockWaitForEvent0D53
 * @run 6C:92C9
 * WHAT IT DOES: Once event $7B is recorded, sets slot 0's two work bytes and goes on.
 * HOW: BitOfIndex and EventFlags.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void BlockWaitForEvent0D53(uint8_t slot)
{
    (void)slot;
    lda(0x7B);
    JSR(0x92CE, bit_of_index());
    and_a(rd8((uint16_t)(EventFlags + cpu.y)));
    if (EQ) {
        return;
    }
    lda(0x10);
    WR8(OBJ->work_f[0], cpu.a);
    lda(0xA0);
    WR8(OBJ->work_e[0], cpu.a);
    abi_nz(INC8(OBJ->state[cpu.x]));
}

void abi_BlockWaitForEvent0D53(void)
{
    BlockWaitForEvent0D53(cpu.x);
}

/*
 * @routine 0D53:2E1 BlockFall0D53
 * @run 6C:92E1
 * WHAT IT DOES: After its wait falls to the line its number names, there thuds, draws its tiles, steps the number down and rises for the next; below 0 records the event and clears.
 * HOW: A table of lines and one of waits by the number.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void BlockFall0D53(uint8_t slot)
{
    lda(RD8(OBJ->work_d[slot]));
    if (NE) {
        abi_nz(DEC8(OBJ->work_d[slot]));
        return;
    }
    JSR(0x92ED, k_move_y());
    JSR(0x92F0, k_gravity());
    slot = cpu.x;
    ldy(RD8(OBJ->start_arg[slot]));
    lda(RD8(OBJ->y_hi[slot]));
    if (NE) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, rd8((uint16_t)(0x9340 + cpu.y)));
    if (CC) {
        return;
    }
    lda(rd8((uint16_t)(0x9340 + cpu.y)));
    WR8(OBJ->y_lo[slot], cpu.a);
    WR8(OBJ->y_frac[slot], 0);
    lda(0x4A);
    JSR(0x930E, k_sound());
    call_routine(0x9311, 0x9358);
    abi_nz(DEC8(OBJ->start_arg[cpu.x]));
    lda(RD8(OBJ->start_arg[cpu.x]));
    if (MI) {
        lda(0x08);
        wr8((uint16_t)(StageVramBuffer + 0x34), cpu.a);
        JSR(0x933D, k_record_event());
        k_clear();
        return;
    }
    ldy(RD8(OBJ->start_arg[cpu.x]));
    lda(rd8((uint16_t)(0x934B + cpu.y)));
    WR8(OBJ->work_d[cpu.x], cpu.a);
    lda(0xF8);
    WR8(OBJ->vx_hi[cpu.x], cpu.a);
    JSR(0x932A, k_move_x());
    lda(0xF0);
    WR8(OBJ->y_lo[cpu.x], cpu.a);
    lda(0xFF);
    WR8(OBJ->y_hi[cpu.x], cpu.a);
}

void abi_BlockFall0D53(void)
{
    BlockFall0D53(cpu.x);
}

/*
 * @routine 0D53:357 BlockDone0D53
 * @run 6C:9357
 * WHAT IT DOES: State 3: nothing.
 * HOW: One RTS.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void BlockDone0D53(uint8_t slot)
{
    (void)slot;
}

void abi_BlockDone0D53(void)
{
    BlockDone0D53(cpu.x);
}

/*
 * @routine 0D53:358 BlockDrawTiles0D53
 * @run 6C:9358
 * WHAT IT DOES: Writes two words, $01CF and $017E, to the tile map at the address the number names.
 * HOW: The address from the table at $938F; VDC set for writing.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void BlockDrawTiles0D53(uint8_t slot)
{
    lda(RD8(OBJ->start_arg[slot]));
    asl_a();
    tay();
    lda(rd8((uint16_t)(0x938F + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    lda(rd8((uint16_t)(0x9390 + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    JSR(0x936A, k_clear_vdc_high());
    JSR(0x936D, k_select_vram_write());
    lda(RD8(ZP->temp10));
    WR8(VDC->data_lo, cpu.a);
    lda(RD8(ZP->temp11));
    WR8(VDC->data_hi, cpu.a);
    JSR(0x937A, k_select_vram_data());
    lda(0xCF);
    WR8(VDC->data_lo, cpu.a);
    lda(0x01);
    WR8(VDC->data_hi, cpu.a);
    lda(0x7E);
    WR8(VDC->data_lo, cpu.a);
    lda(0x01);
    WR8(VDC->data_hi, cpu.a);
}

void abi_BlockDrawTiles0D53(void)
{
    BlockDrawTiles0D53(cpu.x);
}

/*
 * @routine 0D5A:435 ActByState284InBank19_0D5A
 * @run 70:AC35
 * WHAT IT DOES: Runs ActByState0D2D_284 with bank $19 at $C000.
 * HOW: TAM of zRamBaseBank + $19 into MPR6, the call, on to the bank restore ($AC57).
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void ActByState284InBank19_0D5A(uint8_t slot)
{
    (void)slot;
    lda(0x19);
    clc();
    adc_a(RD8(ZP->ram_base_bank));
    tam(0x40 /* MPR6 */, cpu.a);
    call_routine(0xAC3F, 0xC284);
    run_routine(0xAC57);
}

void abi_ActByState284InBank19_0D5A(void)
{
    ActByState284InBank19_0D5A(cpu.x);
}

/*
 * @routine 0D5A:441 RunBlockInBank4_0D5A
 * @run 70:AC41
 * WHAT IT DOES: Runs BlockByState0D53 with the bank four above the base at $8000.
 * HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void RunBlockInBank4_0D5A(uint8_t slot)
{
    (void)slot;
    map_at_8000(0x04);
    call_routine(0xAC4B, 0x929C);
    run_routine(0xAC82);
}

void abi_RunBlockInBank4_0D5A(void)
{
    RunBlockInBank4_0D5A(cpu.x);
}

/*
 * @routine 0D5A:478 RunCarrierInBank4_0D5A
 * @run 70:AC78
 * WHAT IT DOES: Runs CarrierByState0D52 with the bank four above the base at $8000.
 * HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void RunCarrierInBank4_0D5A(uint8_t slot)
{
    (void)slot;
    map_at_8000(0x04);
    call_routine(0xAC82, 0x8DF0);
    run_routine(0xAC82);
}

void abi_RunCarrierInBank4_0D5A(void)
{
    RunCarrierInBank4_0D5A(cpu.x);
}

/*
 * @routine 0D5A:482 RestoreBank3At8000_0D5A
 * @run 70:AC82
 * WHAT IT DOES: Puts the bank three above the base back at $8000.
 * HOW: TAM into MPR4.
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void RestoreBank3At8000_0D5A(uint8_t slot)
{
    (void)slot;
    map_at_8000(0x03);
}

void abi_RestoreBank3At8000_0D5A(void)
{
    RestoreBank3At8000_0D5A(cpu.x);
}

/*
 * @routine 0D5A:48A RunPlatformInBank4_0D5A
 * @run 70:AC8A
 * WHAT IT DOES: Runs PlatformByState0D53 with the bank four above the base at $8000.
 * HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void RunPlatformInBank4_0D5A(uint8_t slot)
{
    (void)slot;
    map_at_8000(0x04);
    call_routine(0xAC94, 0x9090);
    run_routine(0xAC82);
}

void abi_RunPlatformInBank4_0D5A(void)
{
    RunPlatformInBank4_0D5A(cpu.x);
}

/*
 * @routine 0D5A:496 RunLiftRoomInBank4_0D5A
 * @run 70:AC96
 * WHAT IT DOES: Runs SetUpLiftRoom0D52 with the bank four above the base at $8000.
 * HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
 * WAITS: no.
 * Entry: X object. Exit: as the last instruction, call or jump left them.
 */
void RunLiftRoomInBank4_0D5A(uint8_t slot)
{
    (void)slot;
    map_at_8000(0x04);
    call_routine(0xACA0, 0x8FD7);
    run_routine(0xAC82);
}

void abi_RunLiftRoomInBank4_0D5A(void)
{
    RunLiftRoomInBank4_0D5A(cpu.x);
}
