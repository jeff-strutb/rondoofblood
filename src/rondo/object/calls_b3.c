/*
 * Further small calling routines of stages $09 to $10 and the secret stages.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b3.h"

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

/* The frame list's address into zTemp11 then zTemp10 (or the other way round), and JSR StepObjectFrames. */
static FrameStep step_list(uint8_t slot, uint16_t list, bool low_first, uint16_t ret)
{
    uint8_t y = 0;                              /* StepObjectFrames only returns through it */
    FrameStep step;

    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    return step;
}

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

/* LDA #kind and JSR StartObjectAtPlace: the object at X's place, in slot Y. */
static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

static void step_by_index(uint8_t slot, uint8_t index, uint16_t ret)
{
    cpu.x = slot;
    cpu.y = index;
    abi_nz(index);
    call_routine(ret, 0xAF65);
}

/*
 * @routine 161E:3D9 RecordThenClear161E
 * @run 71:CBD9
 * WHAT IT DOES: A first call only counts OBJ_WORK_E; the next records the object's event and clears it (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RecordThenClear161E(uint8_t slot)
{
    uint8_t stored, event, byte;

    if (RD8(OBJ->work_e[slot]) == 0) {
        (void)INC8(OBJ->work_e[slot]);
        return;
    }
    jsr_push(0xCBE5);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
    ClearObject(slot);
}

void abi_RecordThenClear161E(void)
{
    RecordThenClear161E(cpu.x);
}

/*
 * @routine 088B:630 WhenSlot20Ready088B
 * @run 70:B630
 * WHAT IT DOES: When the routine at $AF65 answers Z for slot $14: OBJ_WORK_K 128, substate on (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WhenSlot20Ready088B(uint8_t slot)
{
    step_by_index(slot, 0x14, 0xB635);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->work_k[slot], 0x80);
    (void)INC8(OBJ->substate[slot]);
}

void abi_WhenSlot20Ready088B(void)
{
    WhenSlot20Ready088B(cpu.x);
}

/*
 * @routine 088A:750 PushByAnswer088A
 * @run 70:AF50
 * WHAT IT DOES: When the routine at $AF65 answers C for Y 0, moves along X at the table's speed for OBJ_WORK_H (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PushByAnswer088A(uint8_t slot)
{
    uint8_t index, speed;

    step_by_index(slot, 0, 0xAF54);
    if ((cpu.p & P_C) == 0) {
        return;
    }
    index = RD8(OBJ->work_h[slot]);
    speed = rd8((uint16_t)(0xAF63 + index));
    WR8(OBJ->vx_hi[slot], speed);
    jsr_push(0xAF62);
    (void)ApplyVelocityX(slot);
    jsr_pop();
}

void abi_PushByAnswer088A(void)
{
    PushByAnswer088A(cpu.x);
}

/*
 * @routine 088B:031 ToState5WhenSlot2Ready088B
 * @run 70:B031
 * WHAT IT DOES: When the routine at $AF65 answers Z for slot 2: the animation restarted, state 5 (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ToState5WhenSlot2Ready088B(uint8_t slot)
{
    step_by_index(slot, 0x02, 0xB036);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x05);
}

void abi_ToState5WhenSlot2Ready088B(void)
{
    ToState5WhenSlot2Ready088B(cpu.x);
}

/*
 * @routine 088B:5FC StartWhenSlot18Ready088B
 * @run 70:B5FC
 * WHAT IT DOES: When the routine at $AF65 answers Z for slot $12: OBJ_WORK_L 1, OBJ_WORK_K 0, substate on (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartWhenSlot18Ready088B(uint8_t slot)
{
    step_by_index(slot, 0x12, 0xB601);
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    WR8(OBJ->work_l[slot], 0x01);
    WR8(OBJ->work_k[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_StartWhenSlot18Ready088B(void)
{
    StartWhenSlot18Ready088B(cpu.x);
}

/*
 * @routine 0EBD:0A7 ClearFirstEmptySlot0EBD
 * @run 71:C0A7
 * WHAT IT DOES: Clears the first empty slot from $15 to $1F, leaving it in Y with C set; C clear with none (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
bool ClearFirstEmptySlot0EBD(uint8_t *empty)
{
    uint8_t object = 0x15;

    do {
        if (RD8(OBJ->kind[object]) == 0) {
            clear_slot(object, 0xC0B1);
            *empty = object;
            return true;
        }
        object++;
    } while (object != 0x20);
    *empty = object;
    return false;
}

void abi_ClearFirstEmptySlot0EBD(void)
{
    uint8_t object;
    bool found = ClearFirstEmptySlot0EBD(&object);

    cpu.y = object;                             /* its caller takes C and the slot in Y */
    abi_flag(P_C, found);
}

/*
 * @routine 1020:0AA StepListByWorkF1020
 * @run 71:D8AA
 * WHAT IT DOES: Plays the frame list the table at $DA62 gives for OBJ_WORK_F (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
FrameStep StepListByWorkF1020(uint8_t slot, uint8_t *exit_y)
{
    uint8_t index = (uint8_t)(RD8(OBJ->work_f[slot]) << 1);
    uint8_t byte;
    FrameStep step;

    byte = rd8((uint16_t)(0xDA62 + index));
    WR8(ZP->temp10, byte);
    byte = rd8((uint16_t)(0xDA63 + index));
    WR8(ZP->temp11, byte);
    *exit_y = index;
    jsr_push(0xD8BC);
    step = StepObjectFrames(slot, exit_y);
    jsr_pop();
    return step;
}

void abi_StepListByWorkF1020(void)
{
    uint8_t y;
    FrameStep step = StepListByWorkF1020(cpu.x, &y);

    step_frames_exit_shim(step, y);
}

/*
 * @routine 10CC:468 ListThenSubstate1_10CC
 * @run 70:BC68
 * WHAT IT DOES: Plays the frame list at $BC7C; when it ends, substate 1 (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenSubstate1_10CC(uint8_t slot)
{
    if (step_list(slot, 0xBC7C, true, 0xBC73) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->substate[slot], 0x01);
}

void abi_ListThenSubstate1_10CC(void)
{
    ListThenSubstate1_10CC(cpu.x);
}

/*
 * @routine 13FB:493 SpawnOddFramesAnswer13FB
 * @run 70:B493
 * WHAT IT DOES: Every other frame, starts a kind $3E object at this place in a free slot; C says whether (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool SpawnOddFramesAnswer13FB(uint8_t slot, uint8_t *y)
{
    uint8_t found_a;
    bool found;

    if ((RD8(ZP->wave_counter) & 0x01) != 0) {
        return false;
    }
    jsr_push(0xB49C);
    *y = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    if (!found) {
        return false;
    }
    start_at_place(0x3E, slot, *y, 0xB4A3);
    return true;
}

void abi_SpawnOddFramesAnswer13FB(void)
{
    uint8_t y = cpu.y;
    bool spawned = SpawnOddFramesAnswer13FB(cpu.x, &y);

    cpu.y = y;                                  /* its callers take C and the new slot in Y */
    abi_flag(P_C, spawned);
}

/*
 * @routine 161D:630 LoadAndStartNext161D
 * @run 71:C630
 * WHAT IT DOES: Loads the record, OBJ_WORK_H $C0, and starts a kind $4E object at this place in the next slot (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAndStartNext161D(uint8_t slot)
{
    uint8_t next;

    load_record(slot, 0xC633);
    WR8(OBJ->work_h[slot], 0xC0);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xC63E);
    start_at_place(0x4E, slot, next, 0xC643);
}

void abi_LoadAndStartNext161D(void)
{
    LoadAndStartNext161D(cpu.x);
}

/*
 * @routine 16CC:3E0 ListThenClearOnCount16CC
 * @run 70:BBE0
 * WHAT IT DOES: Plays the frame list at $BBD7 and counts OBJ_WORK_D; at zero the object is cleared (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenClearOnCount16CC(uint8_t slot)
{
    (void)step_list(slot, 0xBBD7, true, 0xBBEB);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ListThenClearOnCount16CC(void)
{
    ListThenClearOnCount16CC(cpu.x);
}

/*
 * @routine 12DC:02E StartKind2AIn32To43_12DC
 * @run 70:B82E
 * WHAT IT DOES: Starts kind $2A objects at this place in slots $20 to $2B (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartKind2AIn32To43_12DC(uint8_t slot)
{
    uint8_t object = 0x20;

    do {
        clear_slot(object, 0xB833);
        start_at_place(0x2A, slot, object, 0xB838);
        object++;
    } while (object < 0x2C);
}

void abi_StartKind2AIn32To43_12DC(void)
{
    StartKind2AIn32To43_12DC(cpu.x);
}

/*
 * @routine 0B4C:7FF LoadFrame4OrFall0B4C
 * @run 70:BFFF
 * WHAT IT DOES: In state 0 loads the record with frame 4; later falls (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadFrame4OrFall0B4C(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC007);
        WR8(OBJ->frame[slot], 0x04);
        return;
    }
    jsr_push(0xC010);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocityY(slot);
}

void abi_LoadFrame4OrFall0B4C(void)
{
    LoadFrame4OrFall0B4C(cpu.x);
}

/*
 * @routine 0B4D:0E5 ListFallMove0B4D
 * @run 71:C0E5
 * WHAT IT DOES: Plays the frame list at $C0F6, falls and moves (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFallMove0B4D(uint8_t slot)
{
    (void)step_list(slot, 0xC0F6, false, 0xC0F0);
    jsr_push(0xC0F3);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);
}

void abi_ListFallMove0B4D(void)
{
    ListFallMove0B4D(cpu.x);
}

/*
 * @routine 117C:3D8 LandOnRowThenDebris117C
 * @run 70:BBD8
 * WHAT IT DOES: When the object reaches the row at $Dx: sound $23, then on to the routine at $A90B with A 0 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool LandOnRowThenDebris117C(uint8_t slot, uint8_t y)
{
    uint8_t row = (uint8_t)(RD8(OBJ->y_lo[slot]) & 0xF0);

    if (row != 0xD0) {
        return row > 0xD0;                       /* C as the compare with $D0 leaves it */
    }
    sound(0x23, slot, y, 0xBBE6);
    cpu.a = 0;                                  /* StartDebrisBurst takes A, X and the Y it keeps */
    cpu.x = slot;
    cpu.y = y;
    run_routine(0xA90B);
    return (cpu.p & P_C) != 0;                   /* the debris burst's */
}

void abi_LandOnRowThenDebris117C(void)
{
    abi_flag(P_C, LandOnRowThenDebris117C(cpu.x, cpu.y));    /* the front-column landing after it takes C */
}
