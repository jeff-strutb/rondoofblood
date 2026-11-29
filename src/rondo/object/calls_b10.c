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
#include "calls_b10.h"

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
/* LDA, ASL, TAY: a word index from an object column. */
/* ROL of A through the carry. */
static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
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

static void step_list_y(uint8_t slot, uint16_t list, bool low_first, uint8_t *y, uint16_t ret)
{
    if (low_first) {
        WR8(ZP->temp10, (uint8_t)list);
        WR8(ZP->temp11, (uint8_t)(list >> 8));
    } else {
        WR8(ZP->temp11, (uint8_t)(list >> 8));
        WR8(ZP->temp10, (uint8_t)list);
    }
    jsr_push(ret);
    (void)StepObjectFrames(slot, y);
    jsr_pop();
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

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

static void negate_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)NegateVelocityX(slot);
    jsr_pop();
}

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
}

static uint8_t rol_through(uint8_t value, bool *carry)
{
    bool out = (value & 0x80) != 0;

    value = (uint8_t)((value << 1) | (*carry ? 1 : 0));
    *carry = out;
    return value;
}

/*
 * @routine 10CC:3FA FallCountThenShoot10CC
 * @run 70:BBFA
 * WHAT IT DOES: Falls while OBJ_WORK_E counts; then sound $45 and a drop with the X speed of OBJ_WORK_O (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallCountThenShoot10CC(uint8_t slot, uint8_t y)
{
    uint8_t entry, speed;

    gravity(slot, 0xBBFD);
    move(slot, 0xBC00);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    sound(0x45, slot, y, 0xBC0A);
    entry = (uint8_t)(RD8(OBJ->work_o[slot]) << 1);
    speed = rd8((uint16_t)(0xBC27 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    speed = rd8((uint16_t)(0xBC28 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vy_hi[slot], 0x02);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_FallCountThenShoot10CC(void)
{
    FallCountThenShoot10CC(cpu.x, cpu.y);
}

/*
 * @routine 117F:379 LoadWithArms117F
 * @run 71:D379
 * WHAT IT DOES: Loads with a kind $35 object in the slot before and a $37 in the slot after (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadWithArms117F(uint8_t slot)
{
    RandomResult r;
    uint8_t arm;

    load_record(slot, 0xD37C);
    arm = (uint8_t)(slot - 1);
    clear_slot(arm, 0xD382);
    start_at_place(0x35, slot, arm, 0xD387);
    arm = (uint8_t)(slot + 1);
    clear_slot(arm, 0xD38C);
    start_at_place(0x37, slot, arm, 0xD391);
    WR8(OBJ->work_e[slot], 0x50);
    r = random_(0xD399);
    WR8(OBJ->work_h[slot], r.value);
    if (RD8(OBJ->start_arg[slot]) == 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_LoadWithArms117F(void)
{
    LoadWithArms117F(cpu.x);
}

/*
 * @routine 12DE:569 DripWhileEarly12DE
 * @run 71:CD69
 * WHAT IT DOES: In the first four animation steps, every fifth call a kind $39 object at the next of 16 X places (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DripWhileEarly12DE(uint8_t slot)
{
    uint8_t to, index, place;

    if (RD8(OBJ->anim_step[slot]) >= 0x04) {
        return;
    }
    if (DEC8(OBJ->work_k[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_k[slot], 0x05);
    if (!find_free_30(&to, 0xCD7D)) {
        return;
    }
    start_at_place(0x39, slot, to, 0xCD84);
    push8(slot);
    index = (uint8_t)(RD8(OBJ->work_j[slot]) & 0x0F);
    place = rd8((uint16_t)(0xCD96 + index));
    WR8(OBJ->x_lo[to], place);
    slot = pull8();
    (void)INC8(OBJ->work_j[slot]);
}

void abi_DripWhileEarly12DE(void)
{
    DripWhileEarly12DE(cpu.x);
}

/*
 * @routine 13FB:5AF ListThenLeapByFacing13FB
 * @run 70:B5AF
 * WHAT IT DOES: Plays the list at $B5DC; then leaps by facing with no hit box, substate on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenLeapByFacing13FB(uint8_t slot)
{
    uint8_t entry, speed;

    if (step_list(slot, 0xB5DC, true, 0xB5BA) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0);
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = rd8((uint16_t)(0xB5EC + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xB5EB + entry));
    WR8(OBJ->vx_lo[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xF7);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenLeapByFacing13FB(void)
{
    ListThenLeapByFacing13FB(cpu.x);
}

/*
 * @routine 13FD:289 AfterImage13FD
 * @run 71:C289
 * WHAT IT DOES: An after-image of slot $10: shown every fourth of 24 counts with its facing and frame, then cleared (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AfterImage13FD(uint8_t slot)
{
    uint8_t value;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC291);
        WR8(OBJ->work_d[slot], 0x18);
        return;
    }
    if (DEC8(OBJ->work_d[slot]) == 0) {
        ClearObject(slot);
        return;
    }
    WR8(OBJ->frame[slot], 0);
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    value = RD8(OBJ->facing_left[0x10]);
    WR8(OBJ->facing_left[slot], value);
    value = RD8(OBJ->frame[0x10]);
    WR8(OBJ->frame[slot], value);
}

void abi_AfterImage13FD(void)
{
    AfterImage13FD(cpu.x);
}

/*
 * @routine 16CC:1BD ListRiseFasterThenClear16CC
 * @run 70:B9BD
 * WHAT IT DOES: Rises ever faster playing the list at $B9EA, cleared once well off the screen (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListRiseFasterThenClear16CC(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    (void)step_list(slot, 0xB9EA, true, 0xB9C8);
    move(slot, 0xB9CB);
    value = RD8(OBJ->vy_lo[slot]);
    sum = sub_bytes(value, 0x20, true);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if (RD8(OBJ->y_hi[slot]) == 0) {
        return;
    }
    if ((RD8(OBJ->y_lo[slot]) & 0x80) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ListRiseFasterThenClear16CC(void)
{
    ListRiseFasterThenClear16CC(cpu.x);
}

/*
 * @routine 18DC:21C CountThenOutburst18DC
 * @run 70:BA1C
 * WHAT IT DOES: Counts OBJ_WORK_E; then scripts, a list channel, slot $40's state on, frame $11 at Y $76 (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenOutburst18DC(uint8_t slot)
{
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    push8(slot);
    script_at(0x86, 0x05, 0xBA29);
    script_at(0x88, 0x04, 0xBA30);
    list_channel2(0x8F, 0x04, 0xBA37);
    (void)pull8();
    (void)INC8(OBJ->state[0x40]);
    WR8(OBJ->frame[slot], 0x11);
    WR8(OBJ->y_lo[slot], 0x76);
    (void)INC8(OBJ->substate[slot]);
}

void abi_CountThenOutburst18DC(void)
{
    CountThenOutburst18DC(cpu.x);
}

/*
 * @routine 18DC:30F ListThenWalkByFacing18DC
 * @run 70:BB0F
 * WHAT IT DOES: Plays the list at $BB3C; then walks by facing, hit-tested, state on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWalkByFacing18DC(uint8_t slot)
{
    uint8_t entry, speed;

    if (step_list(slot, 0xBB3C, true, 0xBB1A) != FRAME_LIST_ENDED) {
        return;
    }
    entry = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = rd8((uint16_t)(0xBB6B + entry));
    WR8(OBJ->vx_lo[slot], speed);
    speed = rd8((uint16_t)(0xBB6C + entry));
    WR8(OBJ->vx_hi[slot], speed);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
}

void abi_ListThenWalkByFacing18DC(void)
{
    ListThenWalkByFacing18DC(cpu.x);
}

/*
 * @routine 05CB:706 SinkToB8_05CB
 * @run 70:B706
 * WHAT IT DOES: Every fourth count of OBJ_WORK_D sinks with growing speed to Y $B8 (secret stage 02's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SinkToB8_05CB(uint8_t slot)
{
    if ((RD8(OBJ->work_d[slot]) & 0x03) != 0) {
        return;
    }
    add_vy(slot, 0x0E, false);
    move_y(slot, 0xB721);
    if (RD8(OBJ->y_lo[slot]) < 0xB8) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->y_lo[slot], 0xB8);
}

void abi_SinkToB8_05CB(void)
{
    SinkToB8_05CB(cpu.x);
}

/*
 * @routine 0B4C:584 ListThenJumpWhen0B4C
 * @run 70:BD84
 * WHAT IT DOES: Plays the list at $BDB2 while $BDBB and $B7CC run; when C is left set, jumps by facing (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenJumpWhen0B4C(uint8_t slot, uint8_t y)
{
    uint8_t value, index;

    step_list_y(slot, 0xBDB2, false, &y, 0xBD8F);
    value = RD8(OBJ->work_h[slot]);
    cpu.x = slot;                               /* the resident spawn takes A, X and the Y it keeps */
    cpu.y = y;
    cpu.a = value;
    abi_nz(value);
    call_routine(0xBD95, 0xBDBB);
    call_routine(0xBD98, 0xB7CC);                /* the resident wall probe answers in C */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    index = RD8(OBJ->facing_left[slot]);
    value = rd8((uint16_t)(0xBDB9 + index));
    WR8(OBJ->vx_hi[slot], value);
    WR8(OBJ->vy_hi[slot], 0xFA);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenJumpWhen0B4C(void)
{
    ListThenJumpWhen0B4C(cpu.x, cpu.y);
}

/*
 * @routine 0EBD:5BB LoadAboveRightWithPartner0EBD
 * @run 71:C5BB
 * WHAT IT DOES: Loads above and right of the screen with a kind $B0 partner in the next slot (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAboveRightWithPartner0EBD(uint8_t slot)
{
    uint8_t next, arg;

    load_record(slot, 0xC5BE);
    WR8(OBJ->x_lo[slot], 0x18);
    WR8(OBJ->x_hi[slot], 0x01);
    WR8(OBJ->y_lo[slot], 0xE8);
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->work_p[slot], 0x50);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xC5DD);
    WR8(OBJ->kind[next], 0xB0);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->start_arg[next], arg);
}

void abi_LoadAboveRightWithPartner0EBD(void)
{
    LoadAboveRightWithPartner0EBD(cpu.x);
}

/*
 * @routine 101D:7A3 SegmentBySlot101D
 * @run 71:C7A3
 * WHAT IT DOES: A piece of a row from slot $20: waits eight frames a slot after $10, its frame by slot, then falls (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SegmentBySlot101D(uint8_t slot)
{
    uint8_t segment;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC7AB);
        segment = (uint8_t)(slot - 0x20);
        push8(segment);
        WR8(OBJ->work_d[slot], (uint8_t)((uint8_t)(segment << 3) + 0x10));
        segment = pull8();
        WR8(OBJ->frame[slot], (uint8_t)(segment + 0x29));
        return;
    }
    if (RD8(OBJ->work_d[slot]) != 0) {
        (void)DEC8(OBJ->work_d[slot]);
        return;
    }
    gravity(slot, 0xC7CD);
    move_y(slot, 0xC7D0);
}

void abi_SegmentBySlot101D(void)
{
    SegmentBySlot101D(cpu.x);
}

/*
 * @routine 161C:4DB SoundAtStep9ThenState4_161C
 * @run 70:BCDB
 * WHAT IT DOES: Plays the list at $BD09 sounding $1A at step 9; then OBJ_WORK_D 64 and state 4 (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundAtStep9ThenState4_161C(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->anim_step[slot]) == 0x09) {
        if (RD8(OBJ->anim_timer[slot]) == 0x03) {
            jsr_push(0xBCEE);
            (void)SoundIfOnFirstScreen(0x1A, slot, y);
            jsr_pop();
        }
    }
    if (step_list(slot, 0xBD09, true, 0xBCF9) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_d[slot], 0x40);
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_SoundAtStep9ThenState4_161C(void)
{
    SoundAtStep9ThenState4_161C(cpu.x, cpu.y);
}

/*
 * @routine 16CC:3A9 ListSinkToB8Then16CC
 * @run 70:BBA9
 * WHAT IT DOES: Falls playing the list at $BBD7 to Y $B8; then attribute $10, no hit box, state on (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSinkToB8Then16CC(uint8_t slot)
{
    (void)step_list(slot, 0xBBD7, true, 0xBBB4);
    move(slot, 0xBBB7);
    if (RD8(OBJ->y_lo[slot]) < 0xB8) {
        return;
    }
    WR8(OBJ->y_lo[slot], 0xB8);
    (void)random_(0xBBC6);
    WR8(OBJ->work_d[slot], 0x20);
    WR8(OBJ->sprite_attr[slot], 0x10);
    WR8(OBJ->hitbox_on[slot], 0);
    (void)INC8(OBJ->state[slot]);
}

void abi_ListSinkToB8Then16CC(void)
{
    ListSinkToB8Then16CC(cpu.x);
}

/*
 * @routine 05CB:7EF FallDissolvingThenBecome22_05CB
 * @run 70:B7EF
 * WHAT IT DOES: Falls eroding patterns every fourth count; below a screen the slot becomes kind $22 (secret stage 02's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallDissolvingThenBecome22_05CB(uint8_t slot)
{
    uint8_t angle;

    move_y(slot, 0xB7F2);
    if ((RD8(OBJ->work_d[slot]) & 0x03) == 0) {
        angle = RD8(OBJ->work_i[slot]);
        angle = (uint8_t)((uint8_t)(angle + 0x13) & 0x3F);
        WR8(OBJ->work_i[slot], angle);
        cpu.x = slot;                           /* the resident patterns take the registers */
        cpu.a = angle;
        abi_nz(angle);
        call_routine(0xB807, 0xB81E);
    }
    if (RD8(OBJ->y_hi[slot]) != 0x01) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) < 0x10) {
        return;
    }
    clear_this(slot, 0xB818);
    WR8(OBJ->kind[slot], 0x22);
}

void abi_FallDissolvingThenBecome22_05CB(void)
{
    FallDissolvingThenBecome22_05CB(cpu.x);
}

/*
 * @routine 0CAC:7D6 LoadOnCircle0CAC
 * @run 70:BFD6
 * WHAT IT DOES: Loads on a circle of radius $50 around the screen's centre at the angle of OBJ_WORK_D (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadOnCircle0CAC(uint8_t slot)
{
    uint8_t index, value;

    load_record(slot, 0xBFD9);
    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->x_lo[slot], 0x80);
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->y_lo[slot], 0x70);
    index = RD8(OBJ->work_d[slot]);
    value = rd8((uint16_t)(0xC005 + index));
    WR8(OBJ->work_e[slot], value);
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x50);
    WR8(OBJ->work_g[slot], 0x50);
    value = RD8(OBJ->work_e[slot]);
    velocity_from_angle(value, slot, 0xC001);
    move(slot, 0xC004);
}

void abi_LoadOnCircle0CAC(void)
{
    LoadOnCircle0CAC(cpu.x);
}

/*
 * @routine 0E0C:143 ListFallCountThen0E0C
 * @run 70:B943
 * WHAT IT DOES: Falls playing the list at $B972 while OBJ_WORK_E counts; then the state on, or with a start argument sound $CF and state 5 (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListFallCountThen0E0C(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xB972, true, &y, 0xB94E);
    move_y(slot, 0xB951);
    gravity(slot, 0xB954);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->state[slot]);
    if (RD8(OBJ->start_arg[slot]) == 0) {
        return;
    }
    sound(0xCF, slot, y, 0xB96C);
    WR8(OBJ->state[slot], 0x05);
}

void abi_ListFallCountThen0E0C(void)
{
    ListFallCountThen0E0C(cpu.x, cpu.y);
}

/*
 * @routine 101C:39B PickNextSubstate101C
 * @run 70:BB9B
 * WHAT IT DOES: Off screen goes on at $BC87; else the next substate and count of a cycle once frame $74 shows (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PickNextSubstate101C(uint8_t slot)
{
    uint8_t index, value;

    restart_animation(slot);
    if (RD8(OBJ->x_hi[slot]) != 0) {
        cpu.x = slot;
        run_routine(0xBC87);
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x74) {
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    index = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x07);
    value = rd8((uint16_t)(0xBBCA + index));
    WR8(OBJ->substate[slot], value);
    value = rd8((uint16_t)(0xBBD2 + index));
    WR8(OBJ->work_f[slot], value);
    (void)INC8(OBJ->work_h[slot]);
}

void abi_PickNextSubstate101C(void)
{
    PickNextSubstate101C(cpu.x);
}

/*
 * @routine 101C:545 LoadShotByArg101C
 * @run 70:BD45
 * WHAT IT DOES: Loads, steps once by facing and start argument, then takes its X speed (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadShotByArg101C(uint8_t slot)
{
    uint8_t index, speed;

    load_record(slot, 0xBD48);
    WR8(OBJ->hitbox_dx[slot], 0xF4);
    index = RD8(OBJ->facing_left[slot]);
    speed = rd8((uint16_t)(0xBD74 + index));
    WR8(OBJ->vx_hi[slot], speed);
    index = RD8(OBJ->start_arg[slot]);
    speed = rd8((uint16_t)(0xBD76 + index));
    WR8(OBJ->vy_hi[slot], speed);
    move(slot, 0xBD62);
    index = (uint8_t)(RD8(OBJ->facing_left[slot]) << 1);
    speed = rd8((uint16_t)(0xBD79 + index));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xBD78 + index));
    WR8(OBJ->vx_lo[slot], speed);
}

void abi_LoadShotByArg101C(void)
{
    LoadShotByArg101C(cpu.x);
}

/*
 * @routine 161F:1D4 LoadItemByArg161F
 * @run 71:D1D4
 * WHAT IT DOES: Loads, unpacks the start argument into OBJ_WORK_D to F and becomes kind $A5 (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadItemByArg161F(uint8_t slot)
{
    uint8_t arg, bits;
    Sum sum;
    bool carry;

    load_record(slot, 0xD1D7);
    sum = add_bytes(0x80, RD8(OBJ->hitbox_on[slot]), false);
    WR8(OBJ->hitbox_on[slot], sum.value);
    carry = sum.carry;
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->work_e[slot], (uint8_t)((arg & 0x0F) | 0x10));
    bits = rol_through(arg, &carry);
    bits = rol_through(bits, &carry);
    bits = rol_through(bits, &carry);
    WR8(OBJ->work_f[slot], (uint8_t)(bits & 0x03));
    bits = rol_through(bits, &carry);
    bits = rol_through(bits, &carry);
    WR8(OBJ->work_d[slot], (uint8_t)(bits & 0x03));
    WR8(OBJ->kind[slot], 0xA5);
}

void abi_LoadItemByArg161F(void)
{
    LoadItemByArg161F(cpu.x);
}

/*
 * @routine 117E:27C ListByAThenCheck117E
 * @run 71:CA7C
 * WHAT IT DOES: The list and X speed of A's row; on new frames $CACF and $CAE7, the speed reversed when OBJ_WORK_H (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListByAThenCheck117E(uint8_t slot, uint8_t pick)
{
    uint8_t row, value, y;
    FrameStep step;

    row = (uint8_t)(pick << 2);
    value = rd8((uint16_t)(0xCAA9 + row));
    WR8(ZP->temp10, value);
    value = rd8((uint16_t)(0xCAAA + row));
    WR8(ZP->temp11, value);
    value = rd8((uint16_t)(0xCAAB + row));
    WR8(OBJ->vx_lo[slot], value);
    value = rd8((uint16_t)(0xCAAC + row));
    WR8(OBJ->vx_hi[slot], value);
    y = row;
    jsr_push(0xCA98);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    if (step != FRAME_CHANGED) {
        return;
    }
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xCA9D, 0xCACF);                /* the resident turn check */
    if (RD8(OBJ->work_h[slot]) != 0) {
        negate_x(slot, 0xCAA5);
    }
    call_routine(0xCAA8, 0xCAE7);                /* the resident probe */
}

void abi_ListByAThenCheck117E(void)
{
    ListByAThenCheck117E(cpu.x, cpu.a);
}

/*
 * @routine 088C:043 BobThenClear088C
 * @run 70:B843
 * WHAT IT DOES: A Y speed of the cosine of OBJ_WORK_E scaled by $2000, the angle stepped; cleared when OBJ_WORK_F counts out (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BobThenClear088C(uint8_t slot)
{
    uint8_t value;

    WR8(ZP->temp01, 0x20);
    WR8(ZP->temp00, 0x00);
    value = RD8(OBJ->work_e[slot]);
    jsr_push(0xB851);
    (void)ScaleByCosine(value);
    jsr_pop();
    value = rd8(zProduct2);
    WR8(OBJ->vy_hi[slot], value);
    value = rd8(zProduct1);
    WR8(OBJ->vy_lo[slot], value);
    move_y(slot, 0xB85E);
    value = RD8(OBJ->work_e[slot]);
    WR8(OBJ->work_e[slot], (uint8_t)(value + 0x20));
    if (DEC8(OBJ->work_f[slot]) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_BobThenClear088C(void)
{
    BobThenClear088C(cpu.x);
}
