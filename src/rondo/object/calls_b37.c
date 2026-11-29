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
#include "calls_b37.h"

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

/* The frame list's address into zTemp11 then zTemp10 (or the other way round), and JSR StepObjectFrames. */
static void step_list(uint8_t slot, uint16_t list, bool low_first, uint16_t ret)
{
    uint8_t y = cpu.y;
    FrameStep step;

    if (low_first) {
        lda((uint8_t)list);
        WR8(ZP->temp10, cpu.a);
        lda((uint8_t)(list >> 8));
        WR8(ZP->temp11, cpu.a);
    } else {
        lda((uint8_t)(list >> 8));
        WR8(ZP->temp11, cpu.a);
        lda((uint8_t)list);
        WR8(ZP->temp10, cpu.a);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    step_frames_exit_shim(step, y);
    jsr_pop();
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

static void pull_x(void)
{
    cpu.x = pull8();
    abi_nz(cpu.x);
}

static void ldy(uint8_t value)
{
    cpu.y = value;
    abi_nz(value);
}

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
    jsr_pop();
}
#include "ops6280.h"
#include "calls_b13.h"
#include "leaf_b4.h"
#include "calls_b4.h"
#include "calls_b14.h"
#include "leaf_b.h"
#include "calls_b28.h"
#include "calls_b10.h"
#include "calls_b22.h"
#include "calls_b15.h"
#include "calls_b6.h"
#include "calls_b9.h"

/* CountDownThenState6 on the registers (object/enemies_l6_misc.c). */
void abi_CountDownThenState6(void);

/* A kernel vector called from the JSR whose return address is ret - 1. */
static void vector_(void (*to)(void), uint16_t ret)
{
    jsr_push(ret);
    to();
    jsr_pop();
}

static void bit_of_index_(uint16_t ret)
{
    uint8_t index = cpu.a;
    uint8_t byte, mask;

    jsr_push(ret);
    mask = BitOfIndex(index, cpu.x, &byte);
    bit_of_index_exit_shim(index, mask, byte);
    jsr_pop();
}

static void state_(uint8_t slot, uint8_t state)
{
    lda(state);
    WR8(OBJ->state[slot], cpu.a);
}

/* The end of the two VRAM address set ups: (5 - OBJ_START_ARG) in bits 2-5 with zTemp08 as the VDC data low byte, 4 as the high. */
static void address_by_arg161E_(uint8_t slot)
{
    lda(0x05);
    add_a((uint8_t)~RD8(OBJ->start_arg[slot]), true);
    lda((uint8_t)(cpu.a & 0x0F));
    abi_flag(P_C, false);
    lda((uint8_t)(cpu.a << 2));
    lda((uint8_t)(cpu.a | RD8(ZP->temp08)));
    wr8(VDC_DATA_LO, cpu.a);
    st2(0x04);
    abi_SelectVramData();
}

/* A tail JMP to LoadObjectRecord's vector. */
static void load_record_tail_(uint8_t slot)
{
    uint8_t nz, last;
    bool carry;

    last = LoadObjectRecord(slot, &nz, &carry);
    load_record_exit_shim(last, nz, carry);
}

/*
 * @routine 0ECB:403 OnToD6BA0ECB
 * @run 74:D403
 * @stop D406
 * WHAT IT DOES: A jump on to the code at $D6BA.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void OnToD6BA0ECB(void)
{
    run_routine(0xD6BA);
}

void abi_OnToD6BA0ECB(void)
{
    OnToD6BA0ECB();
}

/*
 * @routine 12DC:7E3 DissolveThenClear12DC
 * @run 70:BFE3
 * @stop BFEF
 * WHAT IT DOES: A dissolve step; after OBJ_WORK_L of them the object is cleared.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveThenClear12DC(uint8_t slot)
{
    jsr_push(0xBFE6);
    DissolveStepWorkO12DC(slot);
    jsr_pop();
    abi_nz(DEC8(OBJ->work_l[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    jsr_push(0xBFEE);
    ClearObject(slot);
    jsr_pop();
}

void abi_DissolveThenClear12DC(void)
{
    DissolveThenClear12DC(cpu.x);
}

/*
 * @routine 0EBB:533 PushBySpeed0EBB
 * @run 70:B533
 * @stop B540
 * WHAT IT DOES: The player's push from the object's X speed, then bit 0 of its loop flags.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PushBySpeed0EBB(uint8_t slot)
{
    lda(RD8(OBJ->vx_lo[slot]));
    wr8(zPushXLo, cpu.a);
    lda(RD8(OBJ->vx_hi[slot]));
    wr8(zPushXHi, cpu.a);
    LoopFlagBit00EBC_183(slot);
}

void abi_PushBySpeed0EBB(void)
{
    PushBySpeed0EBB(cpu.x);
}

/*
 * @routine 16CC:22F ListThenRiseFaster16CC
 * @run 70:BA2F
 * @stop BA3C
 * WHAT IT DOES: Plays the list at $B901, then goes on into the end of ListRiseFasterThenClear16CC.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenRiseFaster16CC(uint8_t slot)
{
    step_list(slot, 0xB901, true, 0xBA3A);
    move(slot, 0xB9CB);
    lda(RD8(OBJ->vy_lo[slot]));
    add_a((uint8_t)~0x20, true);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ListThenRiseFaster16CC(void)
{
    ListThenRiseFaster16CC(cpu.x);
}

/*
 * @routine 18DD:158 LoadThenClearBuffer18DD
 * @run 71:C158
 * @stop C165
 * WHAT IT DOES: Loads the record and zeroes the 112 bytes at $3F90.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenClearBuffer18DD(uint8_t slot)
{
    load_record(slot, 0xC15B);
    cpu.y = 0x6F;
    cpu.a = 0;
    do {
        wr8((uint16_t)(0x3F90 + cpu.y), cpu.a);
        cpu.y = (uint8_t)(cpu.y - 1);
        abi_nz(cpu.y);
    } while ((cpu.p & P_N) == 0);
}

void abi_LoadThenClearBuffer18DD(void)
{
    LoadThenClearBuffer18DD(cpu.x);
}

/*
 * @routine 0E0C:6D8 SpawnThenClearUnless23_0E0C
 * @run 70:BED8
 * @stop BEE6
 * WHAT IT DOES: Spawns with its sound; cleared unless slot $10 is kind $23.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnThenClearUnless23_0E0C(uint8_t slot)
{
    jsr_push(0xBEDB);
    SpawnWithSoundAtRandom0E0C(slot);
    jsr_pop();
    lda(RD8(OBJ->kind[0x10]));
    cmp(cpu.a, 0x23);
    if (cpu.a == 0x23) {
        return;
    }
    ClearObject(slot);
}

void abi_SpawnThenClearUnless23_0E0C(void)
{
    SpawnThenClearUnless23_0E0C(cpu.x);
}

/*
 * @routine 0EBF:462 AnimateThenBecome9C_0EBF
 * @run 71:D462
 * @stop D472
 * WHAT IT DOES: Faces the player and animates; at the list's end becomes kind $9C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AnimateThenBecome9C_0EBF(uint8_t slot)
{
    ldy(0x08);
    jsr_push(0xD467);
    cpu.x = slot;
    abi_FaceAndAnimate0EBF();
    jsr_pop();
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    lda(0x9C);
    WR8(OBJ->kind[slot], cpu.a);
    WR8(OBJ->state[slot], 0);
}

void abi_AnimateThenBecome9C_0EBF(void)
{
    AnimateThenBecome9C_0EBF(cpu.x);
}

/*
 * @routine 101C:07C ListByRowThenBox101C
 * @run 70:B87C
 * @stop B88F
 * WHAT IT DOES: Plays the frame list at row Y of the table after it and sets the hit box by frame, keeping the list's flags.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListByRowThenBox101C(uint8_t slot)
{
    lda(rd8((uint16_t)(0xB88F + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    lda(rd8((uint16_t)(0xB890 + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y = cpu.y;
        FrameStep step;

        jsr_push(0xB889);
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    op_php();
    jsr_push(0xB88D);
    hit_box_row_exit_shim(HitBoxByFrameRow101B(slot));
    jsr_pop();
    op_plp();
}

void abi_ListByRowThenBox101C(void)
{
    ListByRowThenBox101C(cpu.x);
}

/*
 * @routine 12CF:597 StockUpWithSound12CF
 * @run 6B:9597
 * @stop 95AA
 * WHAT IT DOES: One more of the stock (decimal, held at 99), and sound $52.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void StockUpWithSound12CF(void)
{
    op_sed();
    lda(RD8(ZP->stock));
    abi_flag(P_C, false);
    op_adc(0x01);
    if ((cpu.p & P_C) != 0) {
        lda(0x99);
    }
    WR8(ZP->stock, cpu.a);
    op_cld();
    sound(0x52, 0x95A9);
}

void abi_StockUpWithSound12CF(void)
{
    StockUpWithSound12CF();
}

/*
 * @routine 101C:670 LoadThenTakeBit7_101C
 * @run 70:BE70
 * @stop BE86
 * WHAT IT DOES: Loads; bit 7 of the start argument moves into OBJ_WORK_L; slot $1A faces left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenTakeBit7_101C(uint8_t slot)
{
    jsr_push(0xBE73);
    LoadThenSet101C_307(slot);
    jsr_pop();
    {
        bool out = ASL8(OBJ->start_arg[slot]);

        (void)rol_mem(ADDR_OF8(OBJ->work_l[slot]), out);
        abi_flag(P_C, LSR8(OBJ->start_arg[slot]));
    }
    cmp(cpu.x, 0x1A);
    if (cpu.x != 0x1A) {
        return;
    }
    lda(0x01);
    WR8(OBJ->facing_left[slot], cpu.a);
}

void abi_LoadThenTakeBit7_101C(void)
{
    LoadThenTakeBit7_101C(cpu.x);
}

/*
 * @routine 117B:3AA ScriptByScroll117B
 * @run 70:B3AA
 * @stop B3C0
 * WHAT IT DOES: Once loaded, starts list channel 4 with a list by the scroll's low bits, every frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScriptByScroll117B(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    lda(rd8(ScrollXLo));
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    lda((uint8_t)(cpu.a & 0x07));
    push8(cpu.x);
    cpu.x = 0x04;
    abi_nz(cpu.x);
    jsr_push(0xB3BE);
    list_channel_exit_shim(StartListChannelKind3(cpu.a, cpu.x));
    jsr_pop();
    pull_x();
}

void abi_ScriptByScroll117B(void)
{
    ScriptByScroll117B(cpu.x);
}

/*
 * @routine 161F:203 ScriptByScroll161F
 * @run 71:D203
 * @stop D21E
 * WHAT IT DOES: Once loaded, starts list channel 4 with a list by the scroll's low bits, every frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScriptByScroll161F(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    lda(rd8(ScrollXLo));
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    lda((uint8_t)(cpu.a & 0x0F));
    add_a(0x03, false);
    push8(cpu.x);
    cpu.x = 0x04;
    abi_nz(cpu.x);
    jsr_push(0xD21C);
    list_channel_exit_shim(StartListChannelKind3(cpu.a, cpu.x));
    jsr_pop();
    pull_x();
}

void abi_ScriptByScroll161F(void)
{
    ScriptByScroll161F(cpu.x);
}

/*
 * @routine 0E0B:286 NearStateElseCount0E0B
 * @run 70:B286
 * @stop B29F
 * WHAT IT DOES: Walks; within 88 dots along X state 5, else the count towards state 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NearStateElseCount0E0B(uint8_t slot)
{
    jsr_push(0xB289);
    WalkByStateTurning0E0B(slot);
    jsr_pop();
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_e[slot], cpu.a);
    near_x(slot, 0xB292);
    cmp(cpu.a, 0x58);
    if (cpu.a >= 0x58) {
        abi_CountDownThenState6();
        return;
    }
    state_(slot, 5);
}

void abi_NearStateElseCount0E0B(void)
{
    NearStateElseCount0E0B(cpu.x);
}

/*
 * @routine 0E0B:36F FarStateElseCount0E0B
 * @run 70:B36F
 * @stop B389
 * WHAT IT DOES: Walks; at 120 or more dots along X state 4, else the count towards state 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FarStateElseCount0E0B(uint8_t slot)
{
    jsr_push(0xB372);
    WalkByStateTurning0E0B(slot);
    jsr_pop();
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_e[slot], cpu.a);
    near_x(slot, 0xB37D);
    cmp(cpu.a, 0x78);
    if (cpu.a < 0x78) {
        abi_CountDownThenState6();
        return;
    }
    state_(slot, 4);
}

void abi_FarStateElseCount0E0B(void)
{
    FarStateElseCount0E0B(cpu.x);
}

/*
 * @routine 117E:36D ListCheckThenRush117E
 * @run 71:CB6D
 * @stop CB8B
 * WHAT IT DOES: State 4 from 120 dots; list 1 and the state choice, then goes on into the end of GuardThenRush117E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListCheckThenRush117E(uint8_t slot)
{
    near_x(slot, 0xCB70);
    cmp(cpu.a, 0x78);
    if (cpu.a >= 0x78) {
        state_(slot, 0x04);
    }
    lda(0x01);
    jsr_push(0xCB7E);
    ListByAThenCheck117E(slot, cpu.a);
    jsr_pop();
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_h[slot], cpu.a);
    jsr_push(0xCB89);
    ChooseState117E(slot);
    jsr_pop();
    jsr_push(0xCB5D);
    abi_ended(ended_of_distance(DistanceYToPlayer(slot)));
    jsr_pop();
    cmp(cpu.a, 0x40);
    if (cpu.a < 0x40) {
        return;
    }
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
    state_(slot, 0x03);
}

void abi_ListCheckThenRush117E(void)
{
    ListCheckThenRush117E(cpu.x);
}

/*
 * @routine 101C:4C6 ListSpawnOrFrame101C
 * @run 70:BCC6
 * @stop BCE1
 * WHAT IT DOES: Plays the list at $BCE1: at its end frame $74 and state 1; on a step with carry, SpawnAtStep101C with 3 and 1.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpawnOrFrame101C(uint8_t slot)
{
    step_list(slot, 0xBCE1, true, 0xBCD1);
    if ((cpu.p & P_Z) != 0) {
        lda(0x74);
        WR8(OBJ->frame[slot], cpu.a);
        state_(slot, 0x01);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(0x03);
    WR8(ZP->temp00, cpu.a);
    lda(0x01);
    WR8(ZP->temp01, cpu.a);
    jsr_push(0xBCE0);
    (void)SpawnAtStep101C(slot, cpu.y);
    jsr_pop();
}

void abi_ListSpawnOrFrame101C(void)
{
    ListSpawnOrFrame101C(cpu.x);
}

/*
 * @routine 101C:6A8 SubstateUnlessEvent101C
 * @run 70:BEA8
 * @stop BEC0
 * WHAT IT DOES: Substate on; with start argument $18 only once event $2A is recorded.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SubstateUnlessEvent101C(uint8_t slot)
{
    ldy(RD8(OBJ->start_arg[slot]));
    cmp(cpu.y, 0x18);
    if (cpu.y == 0x18) {
        lda(RD8(OBJ->start_arg[slot]));
        lda(0x2A);
        bit_of_index_(0xBEB7);
        lda((uint8_t)(cpu.a & rd8((uint16_t)(EventFlags + cpu.y))));
        if (cpu.a == 0) {
            return;
        }
    }
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_SubstateUnlessEvent101C(void)
{
    SubstateUnlessEvent101C(cpu.x);
}

/*
 * @routine 12DC:6E5 BobFallThenState2_12DC
 * @run 70:BEE5
 * @stop BEF6
 * WHAT IT DOES: Steers and falls; on the floor state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobFallThenState2_12DC(uint8_t slot)
{
    jsr_push(0xBEE8);
    cpu.x = slot;
    abi_SteerAndBob12DC();
    jsr_pop();
    jsr_push(0xBEEB);
    cpu.x = slot;
    abi_FallToFloorA4_12DC();
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    state_(slot, 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_BobFallThenState2_12DC(void)
{
    BobFallThenState2_12DC(cpu.x);
}

/*
 * @routine 12DC:5C8 BobSpawnWhileList12DC
 * @run 70:BDC8
 * @stop BDE4
 * WHAT IT DOES: Steers and spawns while the list at $BDE4 plays; at its end state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobSpawnWhileList12DC(uint8_t slot)
{
    jsr_push(0xBDCB);
    cpu.x = slot;
    abi_SteerAndBob12DC();
    jsr_pop();
    jsr_push(0xBDCE);
    SpawnThreeAtStep12DC(slot, cpu.y);
    jsr_pop();
    step_list(slot, 0xBDE4, true, 0xBDD9);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    state_(slot, 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_BobSpawnWhileList12DC(void)
{
    BobSpawnWhileList12DC(cpu.x);
}

/*
 * @routine 0EBC:58A PushOffWhenHit0EBC
 * @run 70:BD8A
 * @stop BDA8
 * WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared), else the push zeroed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void PushOffWhenHit0EBC(void)
{
    op_tst(0x01, rd8(zPlayerPush));
    if ((cpu.p & P_Z) != 0) {
        lda(0x20);
        WR8(ZP->temp08, cpu.a);
        lda(0x16);
        WR8(ZP->temp09, cpu.a);
        call_routine(0xBD9A, 0xAA35);
        if ((cpu.p & P_C) != 0) {
            lda(rd8(zPlayerPush));
            lda((uint8_t)(cpu.a & 0xF9));
            wr8(zPlayerPush, cpu.a);
            abi_flag(P_C, true);
            return;
        }
        wr8(zPlayerPush, 0);
    }
    abi_flag(P_C, false);
}

void abi_PushOffWhenHit0EBC(void)
{
    PushOffWhenHit0EBC();
}

/*
 * @routine 0EBC:0DE PushOnWhenHit0EBC
 * @run 70:B8DE
 * @stop B8FE
 * WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared and bit 4 set), else the push zeroed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void PushOnWhenHit0EBC(void)
{
    op_tst(0x01, rd8(zPlayerPush));
    if ((cpu.p & P_Z) != 0) {
        lda(0x20);
        WR8(ZP->temp08, cpu.a);
        lda(0x16);
        WR8(ZP->temp09, cpu.a);
        call_routine(0xB8EE, 0xAA35);
        if ((cpu.p & P_C) != 0) {
            lda(rd8(zPlayerPush));
            lda((uint8_t)(cpu.a | 0x10));
            lda((uint8_t)(cpu.a & 0xF9));
            wr8(zPlayerPush, cpu.a);
            abi_flag(P_C, true);
            return;
        }
        wr8(zPlayerPush, 0);
    }
    abi_flag(P_C, false);
}

void abi_PushOnWhenHit0EBC(void)
{
    PushOnWhenHit0EBC();
}

/*
 * @routine 161E:5A9 VramWriteByArg161E
 * @run 71:CDA9
 * @stop CDAE
 * WHAT IT DOES: The VRAM write address, then the end of VramReadByArg161E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void VramWriteByArg161E(uint8_t slot)
{
    vector_(abi_SelectVramWriteAddress, 0xCDAC);
    address_by_arg161E_(slot);
}

void abi_VramWriteByArg161E(void)
{
    VramWriteByArg161E(cpu.x);
}

/*
 * @routine 161E:5AE VramReadByArg161E
 * @run 71:CDAE
 * @stop CDC5
 * WHAT IT DOES: Sets the VDC read address (low byte by the start argument and zTemp08, high byte 4) and selects the data port.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void VramReadByArg161E(uint8_t slot)
{
    jsr_push(0xCDB1);
    SelectVramReadAddress();
    jsr_pop();
    address_by_arg161E_(slot);
}

void abi_VramReadByArg161E(void)
{
    VramReadByArg161E(cpu.x);
}
