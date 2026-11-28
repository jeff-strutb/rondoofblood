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
#include "calls_b6.h"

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

/* LDA #script, LDX #slot, JSR StartScriptSlotKind1, between PHX and PLX. */
static void script_kept_x(uint8_t slot, uint8_t number, uint8_t at_slot, uint16_t ret)
{
    push8(slot);
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
    (void)pull8();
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

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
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

static void clear_this(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    ClearObject(slot);
    jsr_pop();
}

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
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

static void dissolve_step(uint8_t slot, uint8_t a_byte, uint8_t b_byte, uint16_t ret, uint16_t run)
{
    wr8(WorkByteA, a_byte);
    wr8(WorkByteB, b_byte);
    cpu.x = slot;
    cpu.a = b_byte;
    abi_nz(b_byte);
    call_routine(ret, run);
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

static uint8_t side_bit(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return (uint8_t)(side.sides & 0x01);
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

/*
 * @routine 13FC:256 LoadTurnAndRise13FC
 * @run 70:BA56
 * WHAT IT DOES: Loads the record, OBJ_WORK_K opposite the next slot's, moves 12 dots left and rises (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadTurnAndRise13FC(uint8_t slot)
{
    uint8_t angle;

    load_record(slot, 0xBA59);
    angle = RD8(OBJ->work_k[(uint8_t)(slot + 1)]);
    WR8(OBJ->work_k[slot], (uint8_t)(angle + 0x80));
    WR8(OBJ->vx_hi[slot], 0xF4);
    move_x(slot, 0xBA6A);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x80);
}

void abi_LoadTurnAndRise13FC(void)
{
    LoadTurnAndRise13FC(cpu.x);
}

/*
 * @routine 13FC:275 ListRiseUntil13FC_275
 * @run 70:BA75
 * WHAT IT DOES: Plays the list at $BA94 while moving along Y; above $20 the animation restarted and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListRiseUntil13FC_275(uint8_t slot)
{
    (void)step_list(slot, 0xBA94, true, 0xBA80);
    move_y(slot, 0xBA83);
    if (RD8(OBJ->y_lo[slot]) >= 0x20) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->state[slot]);
}

void abi_ListRiseUntil13FC_275(void)
{
    ListRiseUntil13FC_275(cpu.x);
}

/*
 * @routine 13FD:15F ListRiseUntil13FD_15F
 * @run 71:C15F
 * WHAT IT DOES: Plays the list at $C17E while moving along Y; above $40 the animation restarted and the state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListRiseUntil13FD_15F(uint8_t slot)
{
    (void)step_list(slot, 0xC17E, true, 0xC16A);
    move_y(slot, 0xC16D);
    if (RD8(OBJ->y_lo[slot]) >= 0x40) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->state[slot]);
}

void abi_ListRiseUntil13FD_15F(void)
{
    ListRiseUntil13FD_15F(cpu.x);
}

/*
 * @routine 18DB:4F1 AccelerateUp18DB
 * @run 70:B4F1
 * WHAT IT DOES: Moves along Y while the speed grows upward; above Y $4C the substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AccelerateUp18DB(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    move_y(slot, 0xB4F4);
    value = RD8(OBJ->vy_lo[slot]);
    sum = sub_bytes(value, 0x0C, true);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if (RD8(OBJ->y_lo[slot]) >= 0x4C) {
        return;
    }
    (void)INC8(OBJ->substate[slot]);
}

void abi_AccelerateUp18DB(void)
{
    AccelerateUp18DB(cpu.x);
}

/*
 * @routine 18DC:1BF SoundAndClearThree18DC
 * @run 70:B9BF
 * WHAT IT DOES: Sound $92, the hit box off, slots $11 to $13 cleared, the animation restarted, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundAndClearThree18DC(uint8_t slot, uint8_t y)
{
    uint8_t object = 0x11;

    WR8(OBJ->work_j[slot], 0);
    sound(0x92, slot, y, 0xB9C7);
    WR8(OBJ->hitbox_on[slot], 0);
    do {
        clear_slot(object, 0xB9CF);
        object++;
    } while (object < 0x14);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SoundAndClearThree18DC(void)
{
    SoundAndClearThree18DC(cpu.x, cpu.y);
}

/*
 * @routine 072C:4B9 FallThenBecome22_072C
 * @run 70:BCB9
 * WHAT IT DOES: Adds A to the Y speed and moves; two screens down the slot becomes kind $22 (secret stage 03's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenBecome22_072C(uint8_t slot, uint8_t value, bool carry)
{
    uint8_t byte;
    Sum sum;

    sum = add_bytes(value, 0x18, carry);
    WR8(OBJ->vy_lo[slot], sum.value);
    byte = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(byte, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    move(slot, 0xBCC9);
    if (RD8(OBJ->y_hi[slot]) < 0x02) {
        return;
    }
    clear_this(slot, 0xBCD3);
    WR8(OBJ->kind[slot], 0x22);
}

void abi_FallThenBecome22_072C(void)
{
    FallThenBecome22_072C(cpu.x, cpu.a, (cpu.p & P_C) != 0);
}

/*
 * @routine 088A:5D8 ToState11WhenHit088A
 * @run 70:ADD8
 * WHAT IT DOES: In states the table allows, a hit of 5 or more: $B784, sound $54, state $11 (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t ToState11WhenHit088A(uint8_t slot)
{
    uint8_t y = RD8(OBJ->state[slot]);

    if (rd8((uint16_t)(0xADF8 + y)) == 0) {
        return y;
    }
    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return y;
    }
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xADEA, 0xB784);                /* the resident timers' clear */
    y = cpu.y;
    sound(0x54, slot, y, 0xADEF);
    WR8(OBJ->state[slot], 0x11);
    WR8(OBJ->substate[slot], 0);
    return y;
}

void abi_ToState11WhenHit088A(void)
{
    cpu.y = ToState11WhenHit088A(cpu.x);       /* the Y its caller carries on */
}

/*
 * @routine 0EBE:026 ListFaceThenNear0EBE
 * @run 71:C826
 * WHAT IT DOES: Plays the list at $C846 facing the player; within $60 dots state 3 (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFaceThenNear0EBE(uint8_t slot)
{
    PlayerDistance d;
    uint8_t side;

    (void)step_list(slot, 0xC846, false, 0xC831);
    side = side_bit(slot, 0xC834);
    WR8(OBJ->facing_left[slot], side);
    jsr_push(0xC83C);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    if (d.distance >= 0x60) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
}

void abi_ListFaceThenNear0EBE(void)
{
    ListFaceThenNear0EBE(cpu.x);
}

/*
 * @routine 101B:09C LoadAndStart24_101B
 * @run 70:B09C
 * WHAT IT DOES: Loads the record facing left, OBJ_WORK_L half the start argument, a kind $24 object in the next slot (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAndStart24_101B(uint8_t slot)
{
    uint8_t arg, next;

    load_record(slot, 0xB09F);
    WR8(OBJ->facing_left[slot], 0x01);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->work_l[slot], (uint8_t)(arg >> 1));
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xB0B1);
    start_at_place(0x24, slot, next, 0xB0B6);
    WR8(OBJ->work_h[slot], 0x30);
}

void abi_LoadAndStart24_101B(void)
{
    LoadAndStart24_101B(cpu.x);
}

/*
 * @routine 12DA:773 RunThenFall12DA
 * @run 70:AF73
 * WHAT IT DOES: The routine at $AA35 for point $10, $26, then a fall of $10 along Y (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunThenFall12DA(uint8_t slot)
{
    WR8(ZP->temp08, 0x10);
    WR8(ZP->temp09, 0x26);
    cpu.x = slot;                               /* the resident contact test takes the registers */
    cpu.a = 0x26;
    abi_nz(cpu.a);
    call_routine(0xAF7E, 0xAA35);
    add_vy(slot, 0x10, false);
    move_y(slot, 0xAF92);
}

void abi_RunThenFall12DA(void)
{
    RunThenFall12DA(cpu.x);
}

/*
 * @routine 12DB:06D CountScriptAndChannel12DB
 * @run 70:B06D
 * WHAT IT DOES: Counts OBJ_WORK_D; at zero script $86 and list channel $A9, the count 96, state 1 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountScriptAndChannel12DB(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    push8(slot);
    jsr_push(0xB07A);
    (void)StartScriptSlotKind1(0x86, 0x05);
    jsr_pop();
    list_channel2(0xA9, 0x01, 0xB081);
    (void)pull8();
    WR8(OBJ->work_d[slot], 0x60);
    WR8(OBJ->state[slot], 0x01);
}

void abi_CountScriptAndChannel12DB(void)
{
    CountScriptAndChannel12DB(cpu.x);
}

/*
 * @routine 12DB:2C6 LoadRiseAndScript12DB
 * @run 70:B2C6
 * WHAT IT DOES: Loads the record 32 dots up, stops, script $8A, OBJ_WORK_E 32 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadRiseAndScript12DB(uint8_t slot)
{
    load_record(slot, 0xB2C9);
    WR8(OBJ->vy_hi[slot], 0xE0);
    move_y(slot, 0xB2D1);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    script_kept_x(slot, 0x8A, 0x05, 0xB2DF);
    WR8(OBJ->work_e[slot], 0x20);
}

void abi_LoadRiseAndScript12DB(void)
{
    LoadRiseAndScript12DB(cpu.x);
}

/*
 * @routine 12DD:66A ListThenShoot12DD
 * @run 71:C66A
 * WHAT IT DOES: Plays the list at $C68A; then a rising kind $8B object in slot $30 and this one cleared (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenShoot12DD(uint8_t slot)
{
    if (step_list(slot, 0xC68A, true, 0xC675) != FRAME_LIST_ENDED) {
        return;
    }
    clear_slot(0x30, 0xC67C);
    start_at_place(0x8B, slot, 0x30, 0xC681);
    WR8(OBJ->vy_hi[0x30], 0xFC);
    clear_this(slot, 0xC689);
}

void abi_ListThenShoot12DD(void)
{
    ListThenShoot12DD(cpu.x);
}

/*
 * @routine 12DE:3F2 SoundAndNextOfCycle12DE
 * @run 71:CBF2
 * WHAT IT DOES: Sound $7C, the animation restarted, OBJ_WORK_G 40, the next substate of a cycle (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundAndNextOfCycle12DE(uint8_t slot, uint8_t y)
{
    uint8_t index, substate;

    sound(0x7C, slot, y, 0xCBF7);
    restart_animation(slot);
    WR8(OBJ->work_g[slot], 0x28);
    index = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x07);
    substate = rd8((uint16_t)(0xCC12 + index));
    WR8(OBJ->substate[slot], substate);
    (void)INC8(OBJ->work_h[slot]);
}

void abi_SoundAndNextOfCycle12DE(void)
{
    SoundAndNextOfCycle12DE(cpu.x, cpu.y);
}

/*
 * @routine 18DC:2EB LoadSpeedByFacingAndSlot18DC
 * @run 70:BAEB
 * WHAT IT DOES: Loads the record, X speed by facing and Y speed by slot from $30, moves, sound $4D (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSpeedByFacingAndSlot18DC(uint8_t slot)
{
    uint8_t index, speed;

    load_record(slot, 0xBAEE);
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xBB0B + index));
    WR8(OBJ->vx_hi[slot], speed);
    index = (uint8_t)(slot - 0x30);
    speed = rd8((uint16_t)(0xBB0D + index));
    WR8(OBJ->vy_hi[slot], speed);
    move(slot, 0xBB05);
    sound(0x4D, slot, index, 0xBB0A);
}

void abi_LoadSpeedByFacingAndSlot18DC(void)
{
    LoadSpeedByFacingAndSlot18DC(cpu.x);
}

/*
 * @routine 05CB:6A0 ClearPairAndStop05CB
 * @run 70:B6A0
 * WHAT IT DOES: Clears slots $11 and $12, stops with no hit box, OBJ_WORK_E 64, substate on (secret stage 02's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ClearPairAndStop05CB(uint8_t slot)
{
    clear_slot(0x11, 0xB6A5);
    clear_slot(0x12, 0xB6A9);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ClearPairAndStop05CB(void)
{
    ClearPairAndStop05CB(cpu.x);
}

/*
 * @routine 0E0B:6F7 Frame44AndChannel0E0B
 * @run 70:B6F7
 * WHAT IT DOES: Frame $44, the water line off, no hit box, list channel $83, substate on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void Frame44AndChannel0E0B(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0x44);
    wr8(RasterWaterWanted + 1, 0);
    wr8(RasterWaterWanted, 0);
    restart_animation(slot);
    WR8(OBJ->hitbox_on[slot], 0);
    push8(slot);
    list_channel2(0x83, 0x05, 0xB713);
    (void)pull8();
    (void)INC8(OBJ->substate[slot]);
}

void abi_Frame44AndChannel0E0B(void)
{
    Frame44AndChannel0E0B(cpu.x);
}

/*
 * @routine 12DB:5C4 ListThenWideBox12DB
 * @run 70:B5C4
 * WHAT IT DOES: Plays the list at $B5E5; then a tall hit box, no Y speed, substate on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWideBox12DB(uint8_t slot)
{
    if (step_list(slot, 0xB5E5, true, 0xB5CF) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->hitbox_half_w[slot], 0x08);
    WR8(OBJ->hitbox_half_h[slot], 0x2C);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenWideBox12DB(void)
{
    ListThenWideBox12DB(cpu.x);
}

/*
 * @routine 12DE:4AC ListThenLeap12DE
 * @run 71:CCAC
 * WHAT IT DOES: Plays the list at $CCCD; then leaps straight up, substate on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenLeap12DE(uint8_t slot)
{
    if (step_list(slot, 0xCCCD, true, 0xCCB7) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0xFB);
    WR8(OBJ->vy_lo[slot], 0x20);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenLeap12DE(void)
{
    ListThenLeap12DE(cpu.x);
}

/*
 * @routine 13FB:3FF LandAtA8_13FB
 * @run 70:B3FF
 * WHAT IT DOES: Falls to Y $A8: sound $72, held there, raster effect off, substate on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandAtA8_13FB(uint8_t slot, uint8_t y)
{
    move_y(slot, 0xB402);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < 0xA8) {
        return;
    }
    sound(0x72, slot, y, 0xB413);
    WR8(OBJ->y_lo[slot], 0xA8);
    WR8(ZP->raster_effect, 0);
    WR8(ZP->raster_arg, 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_LandAtA8_13FB(void)
{
    LandAtA8_13FB(cpu.x, cpu.y);
}

/*
 * @routine 13FB:725 CycleAndSpawn13FB
 * @run 70:B725
 * WHAT IT DOES: The next of a cycle in OBJ_WORK_I; a 3 starts a kind $42 object in slot $13; substate on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CycleAndSpawn13FB(uint8_t slot)
{
    uint8_t index, kind;

    index = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x07);
    kind = rd8((uint16_t)(0xB746 + index));
    WR8(OBJ->work_i[slot], kind);
    if (kind == 0x03) {
        clear_slot(0x13, 0xB73A);
        start_at_place(0x42, slot, 0x13, 0xB73F);
    }
    (void)INC8(OBJ->work_h[slot]);
    (void)INC8(OBJ->substate[slot]);
}

void abi_CycleAndSpawn13FB(void)
{
    CycleAndSpawn13FB(cpu.x);
}

/*
 * @routine 0EBD:577 FallAndDropEmbers0EBD
 * @run 71:C577
 * WHAT IT DOES: Falls, cleared a screen down; every fourth count of OBJ_WORK_E drops a kind $9D object (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallAndDropEmbers0EBD(uint8_t slot)
{
    uint8_t to;

    gravity(slot, 0xC57A);
    move_y(slot, 0xC57D);
    if (RD8(OBJ->y_hi[slot]) == 0x01) {
        ClearObject(slot);
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x03) == 0 && find_free_30(&to, 0xC591)) {
        start_at_place(0x9D, slot, to, 0xC598);
    }
}

void abi_FallAndDropEmbers0EBD(void)
{
    FallAndDropEmbers0EBD(cpu.x);
}

/*
 * @routine 101C:44D SpawnAtStep101C
 * @run 70:BC4D
 * WHAT IT DOES: At animation step zTemp00: sound 6 and a kind $30 object with the facing and start argument zTemp01 (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t SpawnAtStep101C(uint8_t slot, uint8_t y)
{
    uint8_t step, to, value;

    step = RD8(OBJ->anim_step[slot]);
    if (step != RD8(ZP->temp00)) {
        return y;
    }
    sound(0x06, slot, y, 0xBC59);
    if (!find_free_30(&to, 0xBC5C)) {
        return to;
    }
    start_at_place(0x30, slot, to, 0xBC63);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], value);
    value = RD8(ZP->temp01);
    WR8(OBJ->start_arg[to], value);
    return to;
}

void abi_SpawnAtStep101C(void)
{
    cpu.y = SpawnAtStep101C(cpu.x, cpu.y);
}

/*
 * @routine 117F:553 ListSpeedThenCount117F
 * @run 71:D553
 * WHAT IT DOES: Plays the list at $D575, moving on new frames, until OBJ_WORK_D counts out (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpeedThenCount117F(uint8_t slot)
{
    uint8_t index, speed;

    if (step_list(slot, 0xD575, true, 0xD55E) == FRAME_CHANGED) {
        index = RD8(OBJ->facing_left[slot]);
        speed = rd8((uint16_t)(0xD582 + index));
        WR8(OBJ->vx_hi[slot], speed);
        cpu.x = slot;
        cpu.y = index;                           /* the resident probe sees it */
        call_routine(0xD56C, 0xD46F);
    }
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    cpu.x = slot;
    run_routine(0xD65D);
}

void abi_ListSpeedThenCount117F(void)
{
    ListSpeedThenCount117F(cpu.x);
}

/*
 * @routine 12DE:04C CountThenSpeed12DE
 * @run 71:C84C
 * WHAT IT DOES: Counts OBJ_WORK_E; then the state on and the X speed of the start argument, reversed when OBJ_WORK_D (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenSpeed12DE(uint8_t slot)
{
    uint8_t entry, speed;

    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
    entry = (uint8_t)(RD8(OBJ->start_arg[slot]) << 1);
    speed = rd8((uint16_t)(0xC86F + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xC86E + entry));
    WR8(OBJ->vx_lo[slot], speed);
    if (RD8(OBJ->work_d[slot]) == 0) {
        return;
    }
    jsr_push(0xC86D);
    (void)NegateVelocityX(slot);
    jsr_pop();
}

void abi_CountThenSpeed12DE(void)
{
    CountThenSpeed12DE(cpu.x);
}

/*
 * @routine 13FD:2EB AimWhenBothReady13FD
 * @run 71:C2EB
 * WHAT IT DOES: Once slots $11 and $12 are in substate 9: aims at the player, state on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimWhenBothReady13FD(uint8_t slot)
{
    AngleExit angle;

    if (RD8(OBJ->substate[0x11]) != 0x09) {
        return;
    }
    if (RD8(OBJ->substate[0x12]) != 0x09) {
        return;
    }
    jsr_push(0xC2FC);
    angle = AngleToPlayer(slot);
    jsr_pop();
    WR8(OBJ->work_j[slot], angle.a);
    WR8(OBJ->work_d[slot], 0x01);
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->state[slot]);
}

void abi_AimWhenBothReady13FD(void)
{
    AimWhenBothReady13FD(cpu.x);
}

/*
 * @routine 117D:070 NextRandomMove117D
 * @run 71:C070
 * WHAT IT DOES: The next count from a cycle, the player's side in OBJ_WORK_E and substate 1 or 2 at random (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextRandomMove117D(uint8_t slot)
{
    RandomResult r;
    uint8_t index, count, side;

    (void)INC8(OBJ->work_f[slot]);
    index = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x03);
    count = rd8((uint16_t)(0xC093 + index));
    WR8(OBJ->work_d[slot], count);
    side = side_bit(slot, 0xC082);
    WR8(OBJ->work_e[slot], side);
    r = random_(0xC08A);
    WR8(OBJ->substate[slot], (uint8_t)((r.value & 0x01) + 0x01));
}

void abi_NextRandomMove117D(void)
{
    NextRandomMove117D(cpu.x);
}

/*
 * @routine 12DE:029 MoveSoundThenWait12DE
 * @run 71:C829
 * WHAT IT DOES: Moves along Y while OBJ_WORK_E counts, sounding $46 at 12; then stops, state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveSoundThenWait12DE(uint8_t slot, uint8_t y)
{
    move_y(slot, 0xC82C);
    if (RD8(OBJ->work_e[slot]) == 0x0C) {
        sound(0x46, slot, y, 0xC838);
    }
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->work_e[slot], 0x20);
    (void)INC8(OBJ->state[slot]);
}

void abi_MoveSoundThenWait12DE(void)
{
    MoveSoundThenWait12DE(cpu.x, cpu.y);
}

/*
 * @routine 12DE:2BC LoadWithCompanions12DE
 * @run 71:CABC
 * WHAT IT DOES: Loads the record, a kind $3B object in slot $11, list channel $84, script $8F, OBJ_WORK_F $B0 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithCompanions12DE(uint8_t slot)
{
    load_record(slot, 0xCABF);
    clear_slot(0x11, 0xCAC4);
    start_at_place(0x3B, slot, 0x11, 0xCAC9);
    push8(slot);
    list_channel2(0x84, 0x05, 0xCAD1);
    jsr_push(0xCAD8);
    (void)StartScriptSlotKind1(0x8F, 0x04);
    jsr_pop();
    (void)pull8();
    WR8(OBJ->work_f[slot], 0xB0);
}

void abi_LoadWithCompanions12DE(void)
{
    LoadWithCompanions12DE(cpu.x);
}

/*
 * @routine 13FC:09F ListThenRaster13FC
 * @run 70:B89F
 * WHAT IT DOES: Plays the list at $B8C2; then raster effect $0B from line $BF, a slow sink, substate on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenRaster13FC(uint8_t slot)
{
    if (step_list(slot, 0xB8C2, true, 0xB8AA) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(ZP->raster_effect, 0x0B);
    WR8(ZP->raster_arg, 0xBF);
    WR8(OBJ->work_e[slot], 0xC0);
    WR8(OBJ->vy_lo[slot], 0x10);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenRaster13FC(void)
{
    ListThenRaster13FC(cpu.x);
}

/*
 * @routine 13FC:0C7 DissolveSinkThenBecome43_13FC
 * @run 70:B8C7
 * WHAT IT DOES: Dissolves patterns 0 to 5 while sinking and OBJ_WORK_E counts; then the slot becomes kind $43 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveSinkThenBecome43_13FC(uint8_t slot)
{
    WR8(OBJ->work_m[slot], 0x01);
    dissolve_step(slot, 0x00, 0x06, 0xB8D9, 0xB8EA);
    move_y(slot, 0xB8DC);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    WR8(OBJ->kind[slot], 0x43);
    WR8(OBJ->state[slot], 0);
}

void abi_DissolveSinkThenBecome43_13FC(void)
{
    DissolveSinkThenBecome43_13FC(cpu.x);
}

/*
 * @routine 13FC:12A FollowSlot16UntilLow13FC
 * @run 70:B92A
 * WHAT IT DOES: In state 0 loads the record with frame $7B; later keeps slot $10's place and is cleared below $A8 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSlot16UntilLow13FC(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xB932);
        WR8(OBJ->frame[slot], 0x7B);
        return;
    }
    jsr_push(0xB93D);
    (void)CopyObjectPlaceBack(0x10, slot);
    jsr_pop();
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < 0xA8) {
        return;
    }
    clear_this(slot, 0xB94C);
}

void abi_FollowSlot16UntilLow13FC(void)
{
    FollowSlot16UntilLow13FC(cpu.x);
}

/*
 * @routine 18DB:7EE SpawnInRow64_18DB
 * @run 70:B7EE
 * WHAT IT DOES: On even counts of OBJ_WORK_D, a kind $2E object in the first empty slot from $40, with the facing (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnInRow64_18DB(uint8_t slot)
{
    uint8_t to = 0x40, facing;

    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        return;
    }
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (to >= 0x50) {
            return;
        }
    }
    clear_slot(to, 0xB805);
    start_at_place(0x2E, slot, to, 0xB80A);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], facing);
}

void abi_SpawnInRow64_18DB(void)
{
    SpawnInRow64_18DB(cpu.x);
}

/*
 * @routine 0B4C:2BD SpawnWithRandom0B4C
 * @run 70:BABD
 * WHAT IT DOES: Every fourth count of OBJ_WORK_H: sound $19 and a kind $9A object with a random OBJ_WORK_E (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnWithRandom0B4C(uint8_t slot, uint8_t y)
{
    RandomResult r;
    uint8_t to;

    if ((RD8(OBJ->work_h[slot]) & 0x03) != 0) {
        return;
    }
    sound(0x19, slot, y, 0xBAC9);
    if (!find_free_20(&to, 0xBACC)) {
        return;
    }
    start_at_place(0x9A, slot, to, 0xBAD3);
    WR8(OBJ->work_d[to], 0x01);
    r = random_(0xBADB);
    WR8(OBJ->work_e[to], (uint8_t)(r.value & 0x07));
}

void abi_SpawnWithRandom0B4C(void)
{
    SpawnWithRandom0B4C(cpu.x, cpu.y);
}

/*
 * @routine 0EBB:728 SpawnScattered0EBB
 * @run 70:B728
 * WHAT IT DOES: A kind $A9 object near this place, its work and X low random (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t SpawnScattered0EBB(uint8_t slot)
{
    RandomResult r;
    uint8_t to, x;

    if (!find_free_20(&to, 0xB72B)) {
        return to;
    }
    start_at_place(0xA9, slot, to, 0xB732);
    r = random_(0xB735);
    WR8(OBJ->work_e[to], (uint8_t)(r.value & 0x07));
    WR8(OBJ->sprite_attr[to], 0x10);
    r = random_(0xB742);
    x = RD8(OBJ->x_lo[to]);
    WR8(OBJ->x_lo[to], (uint8_t)((r.value & 0x0F) + x));
    return to;
}

void abi_SpawnScattered0EBB(void)
{
    cpu.y = SpawnScattered0EBB(cpu.x);         /* the Y its caller carries on */
}

/*
 * @routine 101E:5F4 SpawnInTurn101E
 * @run 71:CDF4
 * WHAT IT DOES: On this slot's frame of eight (slot less $11): sound $18 and a kind $9D object with the flip bits (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnInTurn101E(uint8_t slot)
{
    uint8_t turn, to, flip;

    turn = (uint8_t)(RD8(ZP->wave_counter) & 0x07);
    WR8(ZP->temp00, turn);
    if ((uint8_t)(slot - 0x11) != RD8(ZP->temp00)) {
        return;
    }
    if (!find_free_30(&to, 0xCE05)) {
        return;
    }
    sound(0x18, slot, to, 0xCE0C);
    start_at_place(0x9D, slot, to, 0xCE11);
    flip = RD8(OBJ->sprite_flip[slot]);
    WR8(OBJ->sprite_flip[to], flip);
}

void abi_SpawnInTurn101E(void)
{
    SpawnInTurn101E(cpu.x);
}

/*
 * @routine 0EBF:648 PlaceAtRandom0EBF
 * @run 71:D648
 * WHAT IT DOES: Puts the object at a random place on the first screen from two tables (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlaceAtRandom0EBF(uint8_t slot)
{
    RandomResult r;
    uint8_t index, place;

    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->y_hi[slot], 0);
    r = random_(0xD651);
    index = (uint8_t)(r.value & 0x07);
    place = rd8((uint16_t)(0xD66A + index));
    WR8(OBJ->x_lo[slot], place);
    cpu.x = slot;                               /* the resident drift takes the registers */
    cpu.y = index;
    cpu.a = place;
    abi_nz(place);
    call_routine(0xD65D, 0xD676);
    r = random_(0xD660);
    index = (uint8_t)(r.value & 0x03);
    place = rd8((uint16_t)(0xD672 + index));
    WR8(OBJ->y_lo[slot], place);
}

void abi_PlaceAtRandom0EBF(void)
{
    PlaceAtRandom0EBF(cpu.x);
}

/*
 * @routine 10CC:66C LoadOrFallList10CC
 * @run 70:BE6C
 * WHAT IT DOES: In state 0 loads the record rising; later plays the list at $BE8C while falling (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadOrFallList10CC(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBE74);
        WR8(OBJ->vy_hi[slot], 0xF6);
        return;
    }
    (void)step_list(slot, 0xBE8C, true, 0xBE85);
    gravity(slot, 0xBE88);
    move_y(slot, 0xBE8B);
}

void abi_LoadOrFallList10CC(void)
{
    LoadOrFallList10CC(cpu.x);
}
