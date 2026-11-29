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
#include "calls_lift_c.h"
#include "calls_b4.h"
#include "calls_b6.h"
#include "calls_b9.h"
#include "calls_b10.h"
#include "calls_b13.h"
#include "calls_b14.h"
#include "calls_b15.h"
#include "calls_b22.h"
#include "calls_b28.h"
#include "calls_b.h"
#include "leaf_b.h"
#include "leaf_b4.h"
#include "stage_enemies_l7.h"

enum {
    STATE5_NEAR = 0x58, STATE4_FAR = 0x78,
    OTHER_KIND = 0x23,
    ON_TARGET = 0xD6BA,
    ROW_LISTS = 0xB88F,
    SPAWN_LIST = 0xBCE1,
    EVENT_ARG = 0x18, EVENT_INDEX = 0x2A,
    SCRIPT_SLOT = 0x04,
    RUSH_NEAR = 0x78, RUSH_HEIGHT = 0x40,
    STOCK_SOUND = 0x52, STOCK_MOST = 0x99,
    BOB_SPAWN_LIST = 0xBDE4,
    ANIMATE_LIST_ROW = 0x08, ANIMATE_KIND = 0x9C,
    RISE_LIST = 0xB901,
    CLEARED_BUFFER = 0x3F90, CLEARED_LAST = 0x6F
};

void push_hit_exit_shim(bool pushed)
{
    abi_flag(P_C, pushed);
}

/* The jump to the overlay's routine at $D6BA. */
static void on_to_target_shim(void)
{
    run_routine(ON_TARGET);
}

/* StepObjectFrames' flags kept over the hit box: pushed as PHP does and pulled back, so the caller reads them. */
static void keep_flags_over_box_shim(uint8_t slot, FrameStep step, uint8_t y)
{
    step_frames_exit_shim(step, y);
    push8((uint8_t)((cpu.p | P_B) & (uint8_t)~P_T));
    jsr_push(0xB88D);
    hit_box_row_exit_shim(HitBoxByFrameRow101B(slot));
    jsr_pop();
    cpu.p = pull8();
}

/* C as SteerAndBob12DC's callers pass it on to the fall: its typed C (calls_b22.c) does not return it. */
static bool carry_after_bob_shim(void)
{
    return (cpu.p & P_C) != 0;
}

/* The zTemp08 and zTemp09 box and the contact test: true when the player stands on the object. */
static bool pushing_contact(uint8_t slot, uint16_t ret)
{
    WR8(ZP->temp08, 0x20);
    WR8(ZP->temp09, 0x16);
    return contact_x_shim(slot, ret);
}

static void list_channel3(uint8_t slot, uint8_t list, uint16_t ret)
{
    push8(slot);
    jsr_push(ret);
    (void)StartListChannelKind3(list, SCRIPT_SLOT);
    jsr_pop();
    (void)pull8();                                           /* X, which nothing reads after */
}

static void vram_address_by_arg(uint8_t slot)
{
    uint8_t row, low;

    row = (uint8_t)((uint8_t)(0x05 - RD8(OBJ->start_arg[slot])) & 0x0F);
    low = (uint8_t)(row << 2);
    low = (uint8_t)(low | RD8(ZP->temp08));
    wr8(VDC_DATA_LO, low);
    st2(0x04);
    SelectVramData();                                        /* a tail jump */
}

static void to_state_two(uint8_t slot)
{
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

/*
 * @routine 0ECB:403 OnToD6BA0ECB
 * @run 74:D403
 * @stop D406
 * WHAT IT DOES: A jump on to the code at $D6BA.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: nothing. Exit: as the code jumped to.
 */
void OnToD6BA0ECB(void)
{
    on_to_target_shim();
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void DissolveThenClear12DC(uint8_t slot)
{
    jsr_push(0xBFE6);
    DissolveStepWorkO12DC(slot);
    jsr_pop();
    if (DEC8(OBJ->work_l[slot]) != 0) {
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void PushBySpeed0EBB(uint8_t slot)
{
    uint8_t speed;

    speed = RD8(OBJ->vx_lo[slot]);
    wr8(zPushXLo, speed);
    speed = RD8(OBJ->vx_hi[slot]);
    wr8(zPushXHi, speed);
    LoopFlagBit00EBC_183(slot);                              /* a tail jump */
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListThenRiseFaster16CC(uint8_t slot)
{
    uint8_t y = 0;
    Sum low, high;

    (void)step_list(slot, RISE_LIST, &y, 0xBA3A);
    /* runs on into ListRiseFasterThenClear16CC's move and rise */
    move(slot, 0xB9CB);
    low = sub_bytes(RD8(OBJ->vy_lo[slot]), 0x20, true);
    WR8(OBJ->vy_lo[slot], low.value);
    high = sub_bytes(RD8(OBJ->vy_hi[slot]), 0x00, low.carry);
    WR8(OBJ->vy_hi[slot], high.value);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    if ((RD8(OBJ->y_lo[slot]) & 0x80) != 0) {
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadThenClearBuffer18DD(uint8_t slot)
{
    uint8_t at;

    load_record(slot, 0xC15B);
    for (at = CLEARED_LAST;; at--) {
        wr8((uint16_t)(CLEARED_BUFFER + at), 0);
        if (at == 0) {
            break;
        }
    }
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SpawnThenClearUnless23_0E0C(uint8_t slot)
{
    jsr_push(0xBEDB);
    SpawnWithSoundAtRandom0E0C(slot);
    jsr_pop();
    if (RD8(OBJ->kind[0x10]) == OTHER_KIND) {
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void AnimateThenBecome9C_0EBF(uint8_t slot)
{
    uint8_t y = ANIMATE_LIST_ROW;
    FrameStep step;

    jsr_push(0xD467);
    step = FaceAndAnimate0EBF(slot, &y);
    jsr_pop();
    if (step != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->kind[slot], ANIMATE_KIND);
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
 * Entry: X object, Y the row. Exit: Z and C from the animation step (kept over the box).
 */
FrameStep ListByRowThenBox101C(uint8_t slot, uint8_t row)
{
    uint8_t value, y;
    FrameStep step;

    value = table_byte(ROW_LISTS, row);
    WR8(ZP->temp10, value);
    value = table_byte(ROW_LISTS + 1, row);
    WR8(ZP->temp11, value);
    y = row;
    jsr_push(0xB889);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    keep_flags_over_box_shim(slot, step, y);
    return step;
}

void abi_ListByRowThenBox101C(void)
{
    (void)ListByRowThenBox101C(cpu.x, cpu.y);
}

/*
 * @routine 12CF:597 StockUpWithSound12CF
 * @run 6B:9597
 * @stop 95AA
 * WHAT IT DOES: One more of the stock (decimal, held at 99), and sound $52.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X and Y as the caller holds them (the sound command keeps them). Exit: no caller reads a register after it.
 */
void StockUpWithSound12CF(uint8_t slot, uint8_t y)
{
    Alu sum;

    sum = adc8_bcd(RD8(ZP->stock), 0x01, false);
    WR8(ZP->stock, sum.c ? STOCK_MOST : sum.a);
    sound(STOCK_SOUND, slot, y, 0x95A9);
}

void abi_StockUpWithSound12CF(void)
{
    StockUpWithSound12CF(cpu.x, cpu.y);
}

/*
 * @routine 101C:670 LoadThenTakeBit7_101C
 * @run 70:BE70
 * @stop BE86
 * WHAT IT DOES: Loads; bit 7 of the start argument moves into OBJ_WORK_L; slot $1A faces left.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadThenTakeBit7_101C(uint8_t slot)
{
    bool bit;

    jsr_push(0xBE73);
    LoadThenSet101C_307(slot);
    jsr_pop();
    bit = ASL8(OBJ->start_arg[slot]);
    (void)ROL8(OBJ->work_l[slot], bit);
    (void)LSR8(OBJ->start_arg[slot]);
    if (slot != 0x1A) {
        return;
    }
    WR8(OBJ->facing_left[slot], 0x01);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ScriptByScroll117B(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);           /* a tail jump */
        return;
    }
    list_channel3(slot, (uint8_t)((rd8(ScrollXLo) >> 1) & 0x07), 0xB3BE);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ScriptByScroll161F(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    if (RD8(OBJ->state[slot]) == 0) {
        (void)LoadObjectRecord(slot, &nz, &carry);           /* a tail jump */
        return;
    }
    list_channel3(slot, (uint8_t)(((rd8(ScrollXLo) >> 3) & 0x0F) + 0x03), 0xD21C);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void NearStateElseCount0E0B(uint8_t slot)
{
    uint8_t facing;

    jsr_push(0xB289);
    WalkByStateTurning0E0B(slot);
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_e[slot], facing);
    if (distance_x(slot, 0xB292).distance >= STATE5_NEAR) {
        (void)CountDownThenState6(slot);                     /* a tail jump */
        return;
    }
    WR8(OBJ->state[slot], 0x05);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void FarStateElseCount0E0B(uint8_t slot)
{
    uint8_t facing;

    jsr_push(0xB372);
    WalkByStateTurning0E0B(slot);
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_e[slot], (uint8_t)(facing ^ 0x01));
    if (distance_x(slot, 0xB37D).distance < STATE4_FAR) {
        (void)CountDownThenState6(slot);                     /* a branch to it */
        return;
    }
    WR8(OBJ->state[slot], 0x04);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListCheckThenRush117E(uint8_t slot)
{
    uint8_t facing, height;

    if (distance_x(slot, 0xCB70).distance >= RUSH_NEAR) {
        WR8(OBJ->state[slot], 0x04);
    }
    jsr_push(0xCB7E);
    ListByAThenCheck117E(slot, 0x01);
    jsr_pop();
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->work_h[slot], (uint8_t)(facing ^ 0x01));
    jsr_push(0xCB89);
    ChooseState117E(slot);
    jsr_pop();
    /* on into the end of GuardThenRush117E */
    jsr_push(0xCB5D);
    height = DistanceYToPlayer(slot).distance;
    jsr_pop();
    if (height < RUSH_HEIGHT) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x03);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void ListSpawnOrFrame101C(uint8_t slot)
{
    uint8_t y = 0;
    FrameStep step;

    step = step_list(slot, SPAWN_LIST, &y, 0xBCD1);
    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->frame[slot], 0x74);
        WR8(OBJ->state[slot], 0x01);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    WR8(ZP->temp00, 0x03);
    WR8(ZP->temp01, 0x01);
    jsr_push(0xBCE0);
    (void)SpawnAtStep101C(slot, y);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SubstateUnlessEvent101C(uint8_t slot)
{
    uint8_t mask, byte;

    if (RD8(OBJ->start_arg[slot]) == EVENT_ARG) {
        (void)RD8(OBJ->start_arg[slot]);                     /* read and replaced */
        jsr_push(0xBEB7);
        mask = BitOfIndex(EVENT_INDEX, slot, &byte);
        jsr_pop();
        if ((mask & rd8((uint16_t)(EventFlags + byte))) == 0) {
            return;
        }
    }
    INC8(OBJ->substate[slot]);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BobFallThenState2_12DC(uint8_t slot)
{
    uint8_t y;
    bool carry, landed;

    jsr_push(0xBEE8);
    y = SteerAndBob12DC(slot);
    jsr_pop();
    carry = carry_after_bob_shim();
    jsr_push(0xBEEB);
    landed = FallToFloorA4_12DC(slot, &y, carry);
    jsr_pop();
    if (!landed) {
        return;
    }
    to_state_two(slot);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BobSpawnWhileList12DC(uint8_t slot)
{
    uint8_t y;

    jsr_push(0xBDCB);
    y = SteerAndBob12DC(slot);
    jsr_pop();
    jsr_push(0xBDCE);
    SpawnThreeAtStep12DC(slot, y);
    jsr_pop();
    if (step_list(slot, BOB_SPAWN_LIST, &y, 0xBDD9) != FRAME_LIST_ENDED) {
        return;
    }
    to_state_two(slot);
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
 * Entry: X object. Exit: C when the push applies.
 */
bool PushOffWhenHit0EBC(uint8_t slot)
{
    uint8_t push;

    if ((rd8(zPlayerPush) & 0x01) != 0) {
        return false;
    }
    if (!pushing_contact(slot, 0xBD9A)) {
        wr8(zPlayerPush, 0);
        return false;
    }
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push & 0xF9));
    return true;
}

void abi_PushOffWhenHit0EBC(void)
{
    push_hit_exit_shim(PushOffWhenHit0EBC(cpu.x));
}

/*
 * @routine 0EBC:0DE PushOnWhenHit0EBC
 * @run 70:B8DE
 * @stop B8FE
 * WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared and bit 4 set), else the push zeroed.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: C when the push applies.
 */
bool PushOnWhenHit0EBC(uint8_t slot)
{
    uint8_t push;

    if ((rd8(zPlayerPush) & 0x01) != 0) {
        return false;
    }
    if (!pushing_contact(slot, 0xB8EE)) {
        wr8(zPlayerPush, 0);
        return false;
    }
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)((push | 0x10) & 0xF9));
    return true;
}

void abi_PushOnWhenHit0EBC(void)
{
    push_hit_exit_shim(PushOnWhenHit0EBC(cpu.x));
}

/*
 * @routine 161E:5A9 VramWriteByArg161E
 * @run 71:CDA9
 * @stop CDAE
 * WHAT IT DOES: The VRAM write address, then the end of VramReadByArg161E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void VramWriteByArg161E(uint8_t slot)
{
    jsr_push(0xCDAC);
    SelectVramWriteAddress();
    jsr_pop();
    vram_address_by_arg(slot);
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
 * Entry: X object. Exit: no caller reads a register after it.
 */
void VramReadByArg161E(uint8_t slot)
{
    jsr_push(0xCDB1);
    SelectVramReadAddress();
    jsr_pop();
    vram_address_by_arg(slot);
}

void abi_VramReadByArg161E(void)
{
    VramReadByArg161E(cpu.x);
}
