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
#include "calls_b11.h"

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
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartListChannelKind2(number, at_slot);
    jsr_pop();
}

/* LDA, ASL, TAY: a word index from an object column. */
static void add_vy(uint8_t slot, uint8_t value, bool carry)
{
    uint8_t byte;
    Sum sum;

    byte = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(byte, value, carry);
    WR8(OBJ->vy_lo[slot], sum.value);
    byte = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(byte, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
}

static bool find_free_30(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    return found;
}

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static bool find_free_20(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom20(&found_a, &found);
    jsr_pop();
    return found;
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

static uint8_t side_bit(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
}

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

static AngleExit aim_at_player(uint8_t slot, uint16_t ret)
{
    AngleExit angle;

    jsr_push(ret);
    angle = AngleToPlayer(slot);
    jsr_pop();
    return angle;
}

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
}

static void negate_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)NegateVelocityX(slot);
    jsr_pop();
}

/*
 * @routine 18DB:183 HitInStates5To7_18DB
 * @run 70:B183
 * WHAT IT DOES: In states 5 to 7, once hit: state 8 and $500 points; a carry from the score runs $A6EC (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HitInStates5To7_18DB(uint8_t slot)
{
    uint8_t state, added;

    state = RD8(OBJ->state[slot]);
    if (state < 0x05 || state >= 0x08) {
        return;
    }
    if ((RD8(OBJ->hit_status[slot]) & 0x80) == 0) {
        return;
    }
    WR8(OBJ->state[slot], 0x08);
    WR8(OBJ->substate[slot], 0);
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x05);
    jsr_push(0xB1A8);
    added = AddScoreWord();
    jsr_pop();
    if (added == 0) {
        return;
    }
    cpu.x = slot;
    call_routine(0xB1AD, 0xA6EC);                /* the resident routine on a changed score */
}

void abi_HitInStates5To7_18DB(void)
{
    HitInStates5To7_18DB(cpu.x);
}

/*
 * @routine 101D:3B4 FireWhenFacingPlayer101D
 * @run 71:C3B4
 * WHAT IT DOES: Cleared unless facing the player; else loads, jumps by facing and lasts two counts (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FireWhenFacingPlayer101D(uint8_t slot)
{
    uint8_t side, index, speed;

    if (RD8(OBJ->state[slot]) != 0) {
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;
        }
        ClearObject(slot);
        return;
    }
    side = side_bit(slot, 0xC3BC);
    if (side != RD8(OBJ->facing_left[slot])) {
        ClearObject(slot);
        return;
    }
    load_record(slot, 0xC3C9);
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xC3E0 + index));
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xF6);
    move(slot, 0xC3DA);
    WR8(OBJ->work_d[slot], 0x02);
}

void abi_FireWhenFacingPlayer101D(void)
{
    FireWhenFacingPlayer101D(cpu.x);
}

/*
 * @routine 16CC:46B ListSpiralOut16CC
 * @run 70:BC6B
 * WHAT IT DOES: Moves at angle OBJ_WORK_F with a growing speed (OBJ_WORK_D-E), playing the list at $BC9A (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpiralOut16CC(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    (void)step_list(slot, 0xBC9A, true, 0xBC76);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_f[slot]);
    velocity_from_angle(value, slot, 0xBC86);
    value = RD8(OBJ->work_e[slot]);
    sum = add_bytes(value, 0x08, false);
    WR8(OBJ->work_e[slot], sum.value);
    value = RD8(OBJ->work_d[slot]);
    sum = add_bytes(value, 0x00, sum.carry);
    WR8(OBJ->work_d[slot], sum.value);
    (void)ApplyVelocity(slot);
}

void abi_ListSpiralOut16CC(void)
{
    ListSpiralOut16CC(cpu.x);
}

/*
 * @routine 18DB:6AA ChecksListThenNextState18DB
 * @run 70:B6AA
 * WHAT IT DOES: Runs $B6FE and $B71B and the list at $B6E9; when OBJ_WORK_E counts out, the next state of a cycle (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChecksListThenNextState18DB(uint8_t slot)
{
    uint8_t index, state;

    cpu.x = slot;
    call_routine(0xB6AD, 0xB6FE);                /* the resident checks */
    call_routine(0xB6B0, 0xB71B);
    (void)step_list(slot, 0xB6E9, true, 0xB6BB);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    restart_animation(slot);
    index = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x0F);
    state = rd8((uint16_t)(0xB6D9 + index));
    WR8(OBJ->state[slot], state);
    (void)INC8(OBJ->work_f[slot]);
    WR8(OBJ->substate[slot], 0);
}

void abi_ChecksListThenNextState18DB(void)
{
    ChecksListThenNextState18DB(cpu.x);
}

/*
 * @routine 088C:4DB AndVramWithMask088C
 * @run 70:BCDB
 * WHAT IT DOES: ANDs the VRAM word at zBiosCl-Ch with StageMaskBuffer's byte X on both halves (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: A the new high byte, N and Z from it; X and Y kept.
 */
void AndVramWithMask088C(uint8_t mask_index)
{
    uint8_t value;

    jsr_push(0xBCDE);
    SelectVramWriteAddress();
    jsr_pop();
    value = RD8(ZP->bios_c.lo);
    WR8(VDC->data_lo, value);
    value = RD8(ZP->bios_c.hi);
    WR8(VDC->data_hi, value);
    jsr_push(0xBCEB);
    SelectVramReadAddress();
    jsr_pop();
    value = RD8(ZP->bios_c.lo);
    WR8(VDC->data_lo, value);
    value = RD8(ZP->bios_c.hi);
    WR8(VDC->data_hi, value);
    jsr_push(0xBCF8);
    SelectVramData();
    jsr_pop();
    value = RD8(VDC->data_lo);
    WR8(VDC->data_lo, (uint8_t)(value & rd8((uint16_t)(StageMaskBuffer + mask_index))));
    value = RD8(VDC->data_hi);
    WR8(VDC->data_hi, (uint8_t)(value & rd8((uint16_t)(StageMaskBuffer + mask_index))));
}

void abi_AndVramWithMask088C(void)
{
    AndVramWithMask088C(cpu.x);
}

/*
 * @routine 0B4C:243 MoveStopAtWall0B4C
 * @run 70:BA43
 * WHAT IT DOES: Moves along X; at a wall OBJ_WORK_E 96, the animation restarted, substate on (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveStopAtWall0B4C(uint8_t slot, uint8_t y)
{
    AxisMove moved;
    uint8_t index, hit;

    jsr_push(0xBA46);
    moved = ApplyVelocityX(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x06);
    (void)axis_move_flags_shim(moved);           /* the move's C goes into the probe */
    jsr_push(0xBA4F);
    (void)ProbeTerrain(0x22, slot, y, (cpu.p & P_C) != 0);
    jsr_pop();
    index = (uint8_t)(((RD8(OBJ->vx_hi[slot]) >> 7) ^ 0x01) << 1);   /* two ROLs and AND #1: bit 7 */
    hit = rd8((uint16_t)(TileHit + index));
    hit = (uint8_t)(hit | rd8((uint16_t)(TileHit + 1 + index)));
    if ((hit & 0x02) == 0) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x60);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_MoveStopAtWall0B4C(void)
{
    MoveStopAtWall0B4C(cpu.x, cpu.y);
}

/*
 * @routine 0CAC:109 StartAtCountWithSound0CAC
 * @run 70:B909
 * WHAT IT DOES: At the table's counts of OBJ_WORK_E: a sound and a kind $2C object in slot $18 plus its place (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartAtCountWithSound0CAC(uint8_t slot)
{
    uint8_t index = 0, command, to, value;

    while (RD8(OBJ->work_e[slot]) != rd8((uint16_t)(0xB939 + index))) {
        index++;
        if (index >= 0x08) {
            return;
        }
    }
    push8(index);
    command = rd8((uint16_t)(0xB941 + (index & 0x03)));
    sound(command, slot, (uint8_t)(index & 0x03), 0xB923);
    index = pull8();
    WR8(ZP->spread_count, index);
    to = (uint8_t)(index + 0x18);
    clear_slot(to, 0xB92E);
    start_at_place(0x2C, slot, to, 0xB933);
    value = RD8(ZP->spread_count);
    WR8(OBJ->work_d[to], value);
}

void abi_StartAtCountWithSound0CAC(void)
{
    StartAtCountWithSound0CAC(cpu.x);
}

/*
 * @routine 0EBF:610 LoadRiser0EBF
 * @run 71:D610
 * WHAT IT DOES: Loads at a random place rising slowly, facing the player, with random work bytes (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadRiser0EBF(uint8_t slot)
{
    RandomResult r;
    uint8_t index, value;

    load_record(slot, 0xD613);
    WR8(OBJ->sprite_attr[slot], 0x8F);
    cpu.x = slot;
    call_routine(0xD61B, 0xD648);                /* the resident placing */
    r = random_(0xD61E);
    WR8(OBJ->work_j[slot], r.value);
    r = random_(0xD624);
    index = (uint8_t)(r.value & 0x03);
    value = rd8((uint16_t)(0xD640 + index));
    WR8(OBJ->work_g[slot], value);
    value = side_bit(slot, 0xD630);
    WR8(OBJ->facing_left[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0x40);
}

void abi_LoadRiser0EBF(void)
{
    LoadRiser0EBF(cpu.x);
}

/*
 * @routine 101B:0CC WalkAndTurnEvery101B
 * @run 70:B0CC
 * WHAT IT DOES: Walks a step on each new frame, turning after as many steps as the start argument (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkAndTurnEvery101B(uint8_t slot)
{
    uint8_t index, value;

    if (step_list(slot, 0xB0FE, true, 0xB0D7) == FRAME_CHANGED) {
        index = RD8(OBJ->work_e[slot]);
        value = rd8((uint16_t)(0xB0FC + index));
        WR8(OBJ->vx_hi[slot], value);
        move_x(slot, 0xB0E5);
        if (DEC8(OBJ->work_l[slot]) == 0) {
            value = RD8(OBJ->start_arg[slot]);
            WR8(OBJ->work_l[slot], value);
            value = RD8(OBJ->work_e[slot]);
            WR8(OBJ->work_e[slot], (uint8_t)(value ^ 0x01));
        }
    }
    cpu.x = slot;
    call_routine(0xB0FB, 0xB107);                /* the resident follow-up */
}

void abi_WalkAndTurnEvery101B(void)
{
    WalkAndTurnEvery101B(cpu.x);
}

/*
 * @routine 10CC:3CA SoundScriptAndPose10CC
 * @run 70:BBCA
 * WHAT IT DOES: Sound $E8, script $B0, then frame $98 shot upward, substate on (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundScriptAndPose10CC(uint8_t slot, uint8_t y)
{
    sound(0xE8, slot, y, 0xBBCF);
    push8(slot);
    script_at(0xB0, 0x08, 0xBBD7);
    (void)pull8();
    restart_animation(slot);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xF8);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->work_e[slot], 0x20);
    WR8(OBJ->frame[slot], 0x98);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SoundScriptAndPose10CC(void)
{
    SoundScriptAndPose10CC(cpu.x, cpu.y);
}

/*
 * @routine 117E:08E ListFlyThenFall117E
 * @run 71:C88E
 * WHAT IT DOES: Flies playing the list at $C8BE; type 2 falls, others count OBJ_WORK_F to the next state (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFlyThenFall117E(uint8_t slot)
{
    (void)step_list(slot, 0xC8BE, false, 0xC899);
    move(slot, 0xC89C);
    if (RD8(OBJ->work_e[slot]) == 0x02) {
        add_vy(slot, 0x20, false);
        return;
    }
    if (DEC8(OBJ->work_f[slot]) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_ListFlyThenFall117E(void)
{
    ListFlyThenFall117E(cpu.x);
}

/*
 * @routine 12DB:6A1 DripWhenLow12DB
 * @run 70:B6A1
 * WHAT IT DOES: Low on the screen, every fourth count: sound $19 and a kind $2B drop at Y $BE (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripWhenLow12DB(uint8_t slot)
{
    RandomResult r;
    uint8_t to;

    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < 0xA4) {
        return;
    }
    if ((RD8(OBJ->work_f[slot]) & 0x03) != 0) {
        return;
    }
    if (!find_free_30(&to, 0xB6B7)) {
        return;
    }
    sound(0x19, slot, to, 0xB6BE);
    start_at_place(0x2B, slot, to, 0xB6C3);
    WR8(OBJ->y_lo[to], 0xBE);
    r = random_(0xB6CB);
    WR8(OBJ->work_d[to], (uint8_t)(r.value & 0x0F));
}

void abi_DripWhenLow12DB(void)
{
    DripWhenLow12DB(cpu.x);
}

/*
 * @routine 12DD:415 WaitForSlot18ThenList12DD
 * @run 71:C415
 * WHAT IT DOES: Waits for slot $12 to drop past Y $50 (sound $7B), then the list at $C445, hit-tested, state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaitForSlot18ThenList12DD(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->substate[slot]) == 0) {
        if (RD8(OBJ->y_hi[0x12]) != 0) {
            return;
        }
        if (RD8(OBJ->y_lo[0x12]) < 0x50) {
            return;
        }
        sound(0x7B, slot, y, 0xC42B);
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step_list(slot, 0xC445, true, 0xC43A) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
}

void abi_WaitForSlot18ThenList12DD(void)
{
    WaitForSlot18ThenList12DD(cpu.x, cpu.y);
}

/*
 * @routine 12DE:173 HomeOnAngle12DE
 * @run 71:C973
 * WHAT IT DOES: Moves at angle OBJ_WORK_D turning toward OBJ_WORK_H; there, the state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomeOnAngle12DE(uint8_t slot)
{
    TurnAngleResult turned;
    uint8_t value, angle;

    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_d[slot]);
    velocity_from_angle(value, slot, 0xC983);
    move(slot, 0xC986);
    value = RD8(OBJ->work_h[slot]);
    WR8(ZP->temp02, value);
    WR8(ZP->temp00, 0x02);
    value = RD8(OBJ->work_d[slot]);
    WR8(ZP->temp01, value);
    jsr_push(0xC997);
    turned = TurnAngleToward();
    jsr_pop();
    angle = turned.equal ? turned.angle : turned.last.value;
    WR8(OBJ->work_d[slot], angle);
    if (angle != RD8(OBJ->work_h[slot])) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_HomeOnAngle12DE(void)
{
    HomeOnAngle12DE(cpu.x);
}

/*
 * @routine 161D:43A LoadAimThenList161D
 * @run 71:C43A
 * WHAT IT DOES: In state 0 appears 32 dots lower aimed at the player; later flies playing the list at $C46A (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAimThenList161D(uint8_t slot)
{
    AngleExit angle;
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC442);
        WR8(OBJ->vy_hi[slot], 0x20);
        move_y(slot, 0xC44A);
        angle = aim_at_player(slot, 0xC44D);
        push8(angle.a);
        WR8(ZP->temp00, 0x80);
        WR8(ZP->temp01, 0x03);
        value = pull8();
        velocity_from_angle(value, slot, 0xC45A);
        return;
    }
    (void)step_list(slot, 0xC46A, true, 0xC466);
    move(slot, 0xC469);
}

void abi_LoadAimThenList161D(void)
{
    LoadAimThenList161D(cpu.x);
}

/*
 * @routine 18DC:139 ListThenLaunch27_18DC
 * @run 70:B939
 * WHAT IT DOES: Plays the list at $B969; then sound $4C and a kind $27 object in slot $33, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenLaunch27_18DC(uint8_t slot, uint8_t y)
{
    uint8_t facing;

    if (step_list_both(slot, 0xB969, true, &y, 0xB944) != FRAME_LIST_ENDED) {
        return;
    }
    sound(0x4C, slot, y, 0xB94B);
    clear_slot(0x33, 0xB950);
    start_at_place(0x27, slot, 0x33, 0xB955);
    WR8(OBJ->work_j[slot], 0x01);
    WR8(OBJ->start_arg[0x33], 0x02);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x33], facing);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenLaunch27_18DC(void)
{
    ListThenLaunch27_18DC(cpu.x, cpu.y);
}

/*
 * @routine 0F6C:1A8 ThrowOnTurn0F6C
 * @run 70:B9A8
 * WHAT IT DOES: On this object's turn of four, a kind $9B object eight dots down and right (secret stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowOnTurn0F6C(uint8_t slot)
{
    uint8_t turn, to;

    turn = (uint8_t)(RD8(ZP->wave_counter) & 0x03);
    WR8(ZP->temp00, turn);
    turn = (uint8_t)(RD8(OBJ->start_arg[slot]) & 0x03);
    if (turn != RD8(ZP->temp00)) {
        return;
    }
    if (!find_free_20(&to, 0xB9BA)) {
        return;
    }
    start_at_place(0x9B, slot, to, 0xB9C1);
    WR8(OBJ->vx_hi[to], 0x08);                   /* SXY: the new object in X */
    move_x(to, 0xB9CA);
    WR8(OBJ->vy_hi[to], 0x08);
    move_y(to, 0xB9D2);
    WR8(OBJ->sprite_attr[to], 0x10);
}

void abi_ThrowOnTurn0F6C(void)
{
    ThrowOnTurn0F6C(cpu.x);
}

/*
 * @routine 101E:42B FollowPreviousWithSlot16_101E
 * @run 71:CC2B
 * WHAT IT DOES: Keeps the previous slot's place; piece 0 offsets it by slot $10's frame and facing (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowPreviousWithSlot16_101E(uint8_t slot)
{
    uint8_t value, entry;

    value = RD8(OBJ->hitbox_on[0x10]);
    WR8(OBJ->hitbox_on[slot], value);
    copy_back((uint8_t)(slot - 1), slot, 0xCC37);
    if (RD8(OBJ->work_d[slot]) != 0) {
        return;
    }
    entry = (uint8_t)((uint8_t)(RD8(OBJ->frame[0x10]) - 0x01) << 1);
    value = rd8((uint16_t)(0xCC5C + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xCC5D + entry));
    WR8(OBJ->vy_hi[slot], value);
    if (RD8(OBJ->facing_left[0x10]) != 0) {
        negate_x(slot, 0xCC58);
    }
    move(slot, 0xCC5B);
}

void abi_FollowPreviousWithSlot16_101E(void)
{
    FollowPreviousWithSlot16_101E(cpu.x);
}

/*
 * @routine 117F:72F RaiseSlot67_117F
 * @run 71:D72F
 * WHAT IT DOES: Once the slot three on is empty, raises slot $43 two dots a call; at Y $9F cleared (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RaiseSlot67_117F(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    if (RD8_IDX((uint16_t)(COL(OBJ->kind) + 3), slot) != 0) {
        return;
    }
    WR8(OBJ->sprite_flip[0x43], 0x80);
    WR8(OBJ->hit_taken[0x43], 0);
    value = RD8(OBJ->y_lo[0x43]);
    sum = sub_bytes(value, 0x02, true);
    WR8(OBJ->y_lo[0x43], sum.value);
    value = RD8(OBJ->y_hi[0x43]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->y_hi[0x43], sum.value);
    if (sum.value != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[0x43]) >= 0x9F) {
        return;
    }
    WR8(OBJ->y_lo[0x43], 0x9F);
    ClearObject(slot);
}

void abi_RaiseSlot67_117F(void)
{
    RaiseSlot67_117F(cpu.x);
}

/*
 * @routine 10CB:17B PieceChannelByFrame10CB
 * @run 70:B17B
 * WHAT IT DOES: Counts OBJ_WORK_D, runs $B256 and $B26D; a kind $A5 piece shows the list channel its frame names (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PieceChannelByFrame10CB(uint8_t slot)
{
    uint8_t frame, command;

    (void)INC8(OBJ->work_d[slot]);
    cpu.x = slot;
    call_routine(0xB181, 0xB256);                /* the resident checks */
    call_routine(0xB184, 0xB26D);
    push8(slot);
    if (RD8(OBJ->kind[slot]) == 0xA5) {
        if (RD8(OBJ->work_l[slot]) == 0) {
            frame = RD8(OBJ->frame[slot]);
            if (frame != 0) {
                command = rd8((uint16_t)(0xB1A9 + (uint8_t)(frame - 0x01)));
                if (command != 0) {
                    list_channel2((uint8_t)(command + 0x81), 0x05, 0xB1A7);
                }
            }
        }
    }
    (void)pull8();
}

void abi_PieceChannelByFrame10CB(void)
{
    PieceChannelByFrame10CB(cpu.x);
}
