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
#include "calls_b13.h"

/* JSR LoadObjectRecord's vector. */
static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

/* LDA #command and JSR SoundCommand's vector. */
static void sound(uint8_t command, uint8_t x, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, x, y);
    jsr_pop();
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void move_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

static void move_y(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityY(slot);
    jsr_pop();
}

/* BNE after StepObjectFrames: true when the list ended. */
static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}
static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static FrameStep step_list_both(uint8_t slot, uint16_t list, bool low_first, uint8_t *y, uint16_t ret)
{
    FrameStep step;

    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, y);
    jsr_pop();
    return step;
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

/*
 * @routine 0EBA:7A9 FallToLineInA0EBA
 * @run 70:AFA9
 * WHAT IT DOES: Falls toward the line given in A, gravity taken off as it goes; at the line it stops there (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallToLineInA0EBA(uint8_t slot, uint8_t line)
{
    uint8_t value;
    Sum sum;

    WR8(ZP->temp00, line);
    move_y(slot, 0xAFAE);
    value = RD8(OBJ->y_lo[slot]);
    if (value > RD8(ZP->temp00)) {
        value = RD8(OBJ->vy_lo[slot]);
        sum = sub_bytes(value, 0x40, true);
        WR8(OBJ->vy_lo[slot], sum.value);
        value = RD8(OBJ->vy_hi[slot]);
        sum = sub_bytes(value, 0x00, sum.carry);
        WR8(OBJ->vy_hi[slot], sum.value);
        return;
    }
    value = RD8(ZP->temp00);
    WR8(OBJ->y_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_FallToLineInA0EBA(void)
{
    FallToLineInA0EBA(cpu.x, cpu.a);
}

/*
 * @routine 16CB:195 ShudderWhenHit16CB
 * @run 70:B195
 * WHAT IT DOES: A hit of 5 or more shakes the object for 16 counts of OBJ_WORK_M (sound $8D); in state 2 it also goes to state 4 (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShudderWhenHit16CB(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->work_m[slot]) != 0) {
        cpu.x = slot;
        call_routine(0xB19D, 0xB1C2);            /* the resident debris */
        (void)DEC8(OBJ->work_m[slot]);
        return;
    }
    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    WR8(OBJ->work_m[slot], 0x10);
    sound(0x8D, slot, y, 0xB1B2);
    if (RD8(OBJ->state[slot]) != 0x02) {
        return;
    }
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_ShudderWhenHit16CB(void)
{
    ShudderWhenHit16CB(cpu.x, cpu.y);
}

/*
 * @routine 0EBF:699 SwayDownThenState0EBF
 * @run 71:D699
 * WHAT IT DOES: Drifts down swaying by the cosine of OBJ_WORK_J; above Y $E0 on the first screen the state counts on (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwayDownThenState0EBF(uint8_t slot)
{
    uint8_t value;

    WR8(ZP->temp00, 0xA0);
    WR8(ZP->temp01, 0x00);
    value = RD8(OBJ->work_j[slot]);
    jsr_push(0xD6A7);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], value);
    move_x(slot, 0xD6B4);
    (void)INC8(OBJ->work_j[slot]);
    move(slot, 0xD6BA);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= 0xE0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_SwayDownThenState0EBF(void)
{
    SwayDownThenState0EBF(cpu.x);
}

/*
 * @routine 117F:20B OrbitPrevious117F
 * @run 71:D20B
 * WHAT IT DOES: Placed on the previous slot (or the one before, 4 down), then out at angle OBJ_WORK_E (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t OrbitPrevious117F(uint8_t slot)
{
    uint8_t value;
    uint8_t source;
    Sum sum;

    if (RD8(OBJ->work_m[slot]) != 0) {
        source = (uint8_t)(slot - 1);
        copy_back(source, slot, 0xD216);
    } else {
        source = (uint8_t)(slot - 2);
        copy_back(source, slot, 0xD21C);
        value = RD8(OBJ->y_lo[slot]);
        sum = add_bytes(value, 0x04, false);
        WR8(OBJ->y_lo[slot], sum.value);
        if (sum.carry) {
            (void)INC8(OBJ->y_hi[slot]);
        }
    }
    value = RD8(OBJ->work_k[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_j[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_e[slot]);
    velocity_from_angle(value, slot, 0xD23A);
    move(slot, 0xD23D);
    return source;
}

void abi_OrbitPrevious117F(void)
{
    cpu.y = OrbitPrevious117F(cpu.x);    /* the Y its caller's sound command keeps */
}

/*
 * @routine 12DC:759 TurnThenSubstate12DC
 * @run 70:BF59
 * WHAT IT DOES: Turns OBJ_WORK_D toward the facing's angle in eighths, clears OBJ_WORK_E-F and goes to the substate's handler (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void TurnThenSubstate12DC(uint8_t slot)
{
    TurnAngleResult turned;
    JumpTableLayout layout = { 0xBF8A };
    Jump jump;
    uint8_t value, angle;

    value = rd8((uint16_t)(0xBCD9 + RD8(OBJ->facing_left[slot])));
    WR8(ZP->temp02, value);
    WR8(ZP->temp00, 0x08);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    jsr_push(0xBF6D);
    turned = TurnAngleToward();
    jsr_pop();
    angle = turned.equal ? turned.angle : turned.last.value;
    WR8(OBJ->work_d[slot], (uint8_t)(angle & 0xF8));
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_f[slot], 0);
    cpu.x = slot;                               /* the jump table's target takes the registers */
    jump = JumpByPhaseTableBody(slot, &layout);
    jump_shim(jump.end, jump.target);
}

void abi_TurnThenSubstate12DC(void)
{
    TurnThenSubstate12DC(cpu.x);
}

/*
 * @routine 0EBC:382 ClearOffScreenElseState0EBC
 * @run 70:BB82
 * WHAT IT DOES: An object below the first screen, or off its right edge, is cleared; else its state's handler runs
 * (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ClearOffScreenElseState0EBC(uint8_t slot)
{
    JumpTableLayout layout = { 0xBBB3 };
    Jump jump;
    uint8_t high;

    if (RD8(OBJ->y_hi[slot]) != 0x01) {
        if (RD8(OBJ->y_lo[slot]) < 0xE0) {
            high = RD8(OBJ->x_hi[slot]);
            if (high != 0 && (high & 0x80) == 0) {
                if (RD8(OBJ->x_lo[slot]) >= 0x18) {
                    ClearObject(slot);
                    return;
                }
            }
            cpu.x = slot;                       /* the jump table's target takes the registers */
            jump = JumpByStateTableBody(slot, &layout);
            jump_shim(jump.end, jump.target);
            return;
        }
    }
    ClearObject(slot);
}

void abi_ClearOffScreenElseState0EBC(void)
{
    ClearOffScreenElseState0EBC(cpu.x);
}

/*
 * @routine 12DC:3A8 LoadWithEightStreamers12DC
 * @run 70:BBA8
 * WHAT IT DOES: Loads, fills the 240 bytes at $BA41 with $C0, and starts eight numbered kind $2D objects in the next slots (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithEightStreamers12DC(uint8_t slot)
{
    uint8_t index = 0, to, count;

    load_record(slot, 0xBBAB);
    WR8(OBJ->work_k[slot], 0x80);
    WR8(OBJ->work_d[slot], 0xC0);
    do {
        wr8((uint16_t)(0xBA41 + index), 0xC0);
        index++;
    } while (index < 0xF0);
    to = (uint8_t)(slot + 1);
    WR8(ZP->temp00, 0x08);
    WR8(ZP->temp01, 0);
    do {
        clear_slot(to, 0xBBCA);
        start_at_place(0x2D, slot, to, 0xBBCF);
        count = RD8(ZP->temp01);
        WR8(OBJ->work_d[to], count);
        to++;
        (void)INC8(ZP->temp01);
    } while (DEC8(ZP->temp00) != 0);
}

void abi_LoadWithEightStreamers12DC(void)
{
    LoadWithEightStreamers12DC(cpu.x);
}

/*
 * @routine 13FB:420 ListThenWakeWithMusic13FB
 * @run 70:B420
 * WHAT IT DOES: Runs $B48C and $B4A7 and the list at $B455; then the sound stopped, CD track 3 repeating, the object hit-tested, state on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWakeWithMusic13FB(uint8_t slot, uint8_t y)
{
    uint8_t old;

    cpu.x = slot;
    cpu.y = y;
    call_routine(0xB423, 0xB48C);                /* the resident shots, which keep or take Y */
    call_routine(0xB426, 0xB4A7);
    y = cpu.y;
    if (step_list_both(slot, 0xB455, true, &y, 0xB431) != FRAME_LIST_ENDED) {
        return;
    }
    RMW8(ZP->field8e, old, old | 0x10);
    sound(0xFE, slot, y, 0xB43A);
    RMW8(ZP->field8e, old, old & 0xF7);
    RMW8(ZP->field8e, old, old & 0xEF);
    jsr_push(0xB443);
    (void)CdPlayRepeat(0x03, slot, y);
    jsr_pop();
    old = RD8(ZP->field8e);
    WR8(ZP->field8e, (uint8_t)(old | 0x04));
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenWakeWithMusic13FB(void)
{
    ListThenWakeWithMusic13FB(cpu.x, cpu.y);
}

/*
 * @routine 12DC:7EF DissolveStepWorkO12DC
 * @run 70:BFEF
 * WHAT IT DOES: Every other count of OBJ_WORK_H one step of a dissolve over 13 patterns, its phase OBJ_WORK_O (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveStepWorkO12DC(uint8_t slot)
{
    uint8_t value;

    if ((RD8(OBJ->work_h[slot]) & 0x01) != 0) {
        return;
    }
    value = RD8(OBJ->work_o[slot]);
    value = (uint8_t)((uint8_t)(value + 0x13) & 0x3F);
    WR8(OBJ->work_o[slot], value);
    push8(slot);
    cpu.x = slot;                               /* the resident mask and word patterns take the registers */
    cpu.a = value;
    abi_nz(value);
    call_routine(0xC005, 0xAB3A);
    cpu.x = 0;
    do {
        cpu.y = (uint8_t)(cpu.x << 1);
        value = rd8((uint16_t)(0xC01D + cpu.y));
        WR8(ZP->bios_c.lo, value);
        value = rd8((uint16_t)(0xC01E + cpu.y));
        WR8(ZP->bios_c.hi, value);
        cpu.a = value;
        abi_flag(P_C, false);
        abi_nz(value);
        call_routine(0xC016, 0xAB65);
        cpu.x = (uint8_t)(cpu.x + 1);
    } while (cpu.x < 0x0D);
    cpu.x = pull8();
}

void abi_DissolveStepWorkO12DC(void)
{
    DissolveStepWorkO12DC(cpu.x);
}
