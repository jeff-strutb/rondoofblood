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
#include "calls_b17.h"
#include "calls_b34.h"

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

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
}

static void clear_slot_in_y(uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(cpu.y);
    jsr_pop();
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

/* BNE after StepObjectFrames: true when the list ended. */
static bool list_ended(void)
{
    return (cpu.p & P_Z) != 0;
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
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    lda(number);
    cpu.x = at_slot;
    abi_nz(at_slot);
    jsr_push(ret);
    list_channel_exit_shim(StartListChannelKind2(cpu.a, cpu.x));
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

static void face_by_side(uint8_t slot, uint16_t column, uint16_t ret)
{
    jsr_push(ret);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x01));
    WR8_IDX(column, slot, cpu.a);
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

/* LDA, ASL, TAY: a word index from an object column. */
static void word_index(uint8_t value)
{
    abi_flag(P_C, (value & 0x80) != 0);
    lda((uint8_t)(value << 1));
    cpu.y = cpu.a;
}

static void aim_at_player(uint16_t ret)
{
    AngleExit angle;

    jsr_push(ret);
    angle = AngleToPlayer(cpu.x);
    angle_exit_shim(angle);
    jsr_pop();
}

static void velocity_from_a(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    scale_exit_shim(SetVelocityFromAngle(cpu.a, slot));
    jsr_pop();
}

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
    jsr_pop();
}
/*
 * @routine 101E:124 StalkNear101E
 * @run 71:C924
 * WHAT IT DOES: Walks (WalkByTable101E), then goes on as StalkNearOrbit101E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StalkNear101E(uint8_t slot)
{
    call_routine(0xC927, 0xC951);
    StalkNearOrbit101E(slot);
}

void abi_StalkNear101E(void)
{
    StalkNear101E(cpu.x);
}

/*
 * @routine 101E:127 StalkNearOrbit101E
 * @run 71:C927
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StalkNearOrbit101E(uint8_t slot)
{
    call_routine(0xC92A, 0xC9A2);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a == 0) {
        face_by_side(slot, COL(OBJ->facing_left), 0xC93A);
    }
    call_routine(0xC942, 0xC9EB);
    if ((cpu.p & P_C) != 0) {
        return;
    }
    near_x(slot, 0xC947);
    cmp(cpu.a, 0x50);
    if (cpu.a >= 0x50) {
        return;
    }
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
}

void abi_StalkNearOrbit101E(void)
{
    StalkNearOrbit101E(cpu.x);
}

/*
 * @routine 101E:207 RetreatFar101E
 * @run 71:CA07
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $60 across: state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RetreatFar101E(uint8_t slot)
{
    call_routine(0xCA0A, 0xC951);
    call_routine(0xCA0D, 0xC9A2);
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a == 0) {
        face_by_side(slot, COL(OBJ->facing_left), 0xCA1F);
    }
    call_routine(0xCA27, 0xC9EB);
    if ((cpu.p & P_C) != 0) {
        return;
    }
    near_x(slot, 0xCA2C);
    cmp(cpu.a, 0x60);
    if (cpu.a < 0x60) {
        return;
    }
    lda(0x02);
    WR8(OBJ->state[slot], cpu.a);
}

void abi_RetreatFar101E(void)
{
    RetreatFar101E(cpu.x);
}

/*
 * @routine 12DC:413 StalkNear12DC
 * @run 70:BC13
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player nearer than $50 across: state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StalkNear12DC(uint8_t slot)
{
    call_routine(0xBC16, 0xBC40);
    call_routine(0xBC19, 0xBC91);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a == 0) {
        face_by_side(slot, COL(OBJ->facing_left), 0xBC29);
    }
    call_routine(0xBC31, 0xBCDB);
    if ((cpu.p & P_C) != 0) {
        return;
    }
    near_x(slot, 0xBC36);
    cmp(cpu.a, 0x50);
    if (cpu.a >= 0x50) {
        return;
    }
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
}

void abi_StalkNear12DC(void)
{
    StalkNear12DC(cpu.x);
}

/*
 * @routine 12DC:4F7 RetreatFar12DC
 * @run 70:BCF7
 * WHAT IT DOES: Keeps the way to go in OBJ_WORK_I (facing the player every fourth count); the player at least $70 across: state 2; from its facing test on it is FaceIfThenAttack12DC's code.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RetreatFar12DC(uint8_t slot)
{
    call_routine(0xBCFA, 0xBC40);
    call_routine(0xBCFD, 0xBC91);
    lda(RD8(OBJ->facing_left[slot]));
    lda((uint8_t)(cpu.a ^ 0x01));
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    FaceIfThenAttack12DC(slot, (cpu.p & P_Z) != 0);
}

void abi_RetreatFar12DC(void)
{
    RetreatFar12DC(cpu.x);
}

/*
 * @routine 0EC0:5F6 PlatformUnlessCaught0EC0
 * @run 71:DDF6
 * WHAT IT DOES: A platform (carrying unless OBJ_WORK_E counts); any column hit by Richter sends it to state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PlatformUnlessCaught0EC0(uint8_t slot)
{
    lda(0xBC);
    call_routine(0xDDFB, 0xDC93);
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_e[slot]));
    } else {
        call_routine(0xDE08, 0xDC4A);
    }
    lda(RD8(OBJ->loop_flags[slot]));
    lda((uint8_t)(cpu.a & 0xFE));
    WR8(OBJ->loop_flags[slot], cpu.a);
    lda(rd8(RichterColumnHit));
    lda((uint8_t)(cpu.a | rd8(RichterColumnHit + 1)));
    lda((uint8_t)(cpu.a | rd8(RichterColumnHit + 2)));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        return;
    }
    lda(0x04);
    WR8(OBJ->state[slot], cpu.a);
}

void abi_PlatformUnlessCaught0EC0(void)
{
    PlatformUnlessCaught0EC0(cpu.x);
}

/*
 * @routine 117E:340 GuardThenRush117E
 * @run 71:CB40
 * WHAT IT DOES: Nearer than $64 state 5; walks; at a height difference of $40 state 3.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void GuardThenRush117E(uint8_t slot)
{
    near_x(slot, 0xCB43);
    cmp(cpu.a, 0x64);
    if (cpu.a < 0x64) {
        lda(0x05);
        WR8(OBJ->state[slot], cpu.a);
    }
    lda(0x01);
    call_routine(0xCB51, 0xCA7C);
    lda(RD8(OBJ->facing_left[slot]));
    WR8(OBJ->work_h[slot], cpu.a);
    call_routine(0xCB5A, 0xCB8B);
    jsr_push(0xCB5D);
    abi_ended(ended_of_distance(DistanceYToPlayer(slot)));
    jsr_pop();
    cmp(cpu.a, 0x40);
    if (cpu.a < 0x40) {
        return;
    }
    restart_animation(slot);
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
}

void abi_GuardThenRush117E(void)
{
    GuardThenRush117E(cpu.x);
}

/*
 * @routine 161E:3A6 CountDownThenSpreadStates161E
 * @run 71:CBA6
 * WHAT IT DOES: Every eighth count runs $CA89; at the end sets the states of the four slots around.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountDownThenSpreadStates161E(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_e[slot]));
    if ((cpu.p & P_N) == 0) {
        lda(RD8(OBJ->work_e[slot]));
        lda((uint8_t)(cpu.a & 0x07));
        if (cpu.a != 0) {
            return;
        }
        run_routine(0xCA89);
        return;
    }
    lda(0x03);
    WR8(OBJ->state[slot], cpu.a);
    WR8_IDX((uint16_t)(COL(OBJ->state) - 2), slot, cpu.a);
    WR8(OBJ->work_e[slot], 0);
    WR8_IDX((uint16_t)(COL(OBJ->work_e) - 2), slot, 0);
    lda((uint8_t)(cpu.a + 1));
    WR8_IDX((uint16_t)(COL(OBJ->state) - 1), slot, cpu.a);
    WR8_IDX((uint16_t)(COL(OBJ->work_e) - 1), slot, 0);
    lda((uint8_t)(cpu.a + 1));
    WR8_IDX((uint16_t)(COL(OBJ->state) + 1), slot, cpu.a);
    lda(0x40);
    WR8_IDX((uint16_t)(COL(OBJ->work_e) + 1), slot, cpu.a);
}

void abi_CountDownThenSpreadStates161E(void)
{
    CountDownThenSpreadStates161E(cpu.x);
}

/*
 * @routine 0EBD:5E9 FlyThenDive0EBD
 * @run 71:C5E9
 * WHAT IT DOES: Flies until near (or, with a start argument, inside the right edge), then goes on with a timer.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyThenDive0EBD(uint8_t slot)
{
    call_routine(0xC5EC, 0xC635);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        lda(RD8(OBJ->x_hi[slot]));
        if (cpu.a != 0) {
            return;
        }
        lda(RD8(OBJ->x_lo[slot]));
        cmp(cpu.a, 0xC8);
        if (cpu.a >= 0xC8) {
            return;
        }
    } else {
        near_x(slot, 0xC602);
        cmp(cpu.a, 0x30);
        if (cpu.a >= 0x30) {
            return;
        }
    }
    INC8(OBJ->state[slot]);
    lda(0xE0);
    WR8(OBJ->work_d[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a == 0) {
        return;
    }
    lda(0x80);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_FlyThenDive0EBD(void)
{
    FlyThenDive0EBD(cpu.x);
}

/*
 * @routine 12DE:41A ChaseTillNear12DE
 * @run 71:CC1A
 * WHAT IT DOES: Walks toward the player until nearer than $30 or OBJ_WORK_G runs out; substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChaseTillNear12DE(uint8_t slot)
{
    abi_nz(DEC8(OBJ->work_g[slot]));
    if ((cpu.p & P_Z) == 0) {
        step_list(slot, 0xCC4B, true, 0xCC2A);
        if ((cpu.p & P_C) == 0) {
            return;
        }
        call_routine(0xCC2F, 0xCB48);
        face_by_side(slot, COL(OBJ->facing_left), 0xCC32);
        WR8(OBJ->work_e[slot], cpu.a);
        near_x(slot, 0xCC3D);
        cmp(cpu.a, 0x30);
        if (cpu.a >= 0x30) {
            return;
        }
    }
    restart_animation(slot);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_ChaseTillNear12DE(void)
{
    ChaseTillNear12DE(cpu.x);
}

/*
 * @routine 12DD:110 OrbitTurn12DD
 * @run 71:C110
 * WHAT IT DOES: Turns toward slot $10's angle and flies round; after OBJ_WORK_H counts the state goes back.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitTurn12DD(uint8_t slot)
{
    call_routine(0xC113, 0xC14D);
    lda(RD8(OBJ->work_d[0x10]));
    WR8(ZP->temp02, cpu.a);
    lda(0x08);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    WR8(ZP->temp01, cpu.a);
    jsr_push(0xC124);
    {
        TurnAngleResult turned = TurnAngleToward();

        turn_angle_exit_shim(turned);
    }
    jsr_pop();
    lda((uint8_t)(cpu.a & 0xF8));
    WR8(OBJ->work_e[slot], cpu.a);
    WR8(ZP->temp00, 0);
    lda(RD8(OBJ->work_i[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    velocity_from_a(slot, 0xC136);
    move(slot, 0xC139);
    lda(0x0E);
    WR8(ZP->temp00, cpu.a);
    lda(0x02);
    WR8(ZP->temp01, cpu.a);
    call_routine(0xC144, 0xC0FF);
    abi_nz(DEC8(OBJ->work_h[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
    abi_nz(DEC8(OBJ->state[slot]));
}

void abi_OrbitTurn12DD(void)
{
    OrbitTurn12DD(cpu.x);
}

/*
 * @routine 12DD:1B1 LaunchAtListEnd12DD
 * @run 71:C1B1
 * WHAT IT DOES: At the list's end steps out by the facing and flies, hit-tested.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LaunchAtListEnd12DD(uint8_t slot)
{
    step_list(slot, 0xC1EE, true, 0xC1BC);
    if (!list_ended()) {
        return;
    }
    ldy(RD8(OBJ->facing_left[slot]));
    lda(rd8((uint16_t)(0xC1F5 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(0xF0);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xC1CF);
    lda(RD8(OBJ->facing_left[slot]));
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xC1F8 + cpu.y)));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8((uint16_t)(0xC1F7 + cpu.y)));
    WR8(OBJ->vx_lo[slot], cpu.a);
    lda(0x02);
    WR8(OBJ->hitbox_on[slot], cpu.a);
    lda(0x36);
    WR8(OBJ->frame[slot], cpu.a);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_LaunchAtListEnd12DD(void)
{
    LaunchAtListEnd12DD(cpu.x);
}

/*
 * @routine 13FC:00E DropMarkerAtPlayer13FC
 * @run 70:B80E
 * WHAT IT DOES: Starts a kind $42 marker above slot 0 and holds still; substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DropMarkerAtPlayer13FC(uint8_t slot)
{
    ldy(0x13);
    clear_slot_in_y(0xB813);
    start_at_place(0x42, 0xB818);
    lda(RD8(OBJ->x_hi[0]));
    WR8(OBJ->x_hi[cpu.y], cpu.a);
    lda(RD8(OBJ->x_lo[0]));
    WR8(OBJ->x_lo[cpu.y], cpu.a);
    cpu.a = 0;
    WR8(OBJ->y_hi[cpu.y], cpu.a);
    lda(0x30);
    WR8(OBJ->y_lo[cpu.y], cpu.a);
    lda(0x01);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    restart_animation(slot);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_DropMarkerAtPlayer13FC(void)
{
    DropMarkerAtPlayer13FC(cpu.x);
}

/*
 * @routine 18DB:34E ListSpitThenStart18DB
 * @run 70:B34E
 * WHAT IT DOES: Runs the list and its steps; at its end starts a kind $26 object in slot $18.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpitThenStart18DB(uint8_t slot)
{
    step_list(slot, 0xB377, true, 0xB359);
    if (!list_ended()) {
        if ((cpu.p & P_C) == 0) {
            return;
        }
        call_routine(0xB360, 0xB394);
        call_routine(0xB363, 0xB3B1);
        return;
    }
    ldy(0x18);
    clear_slot_in_y(0xB369);
    start_at_place(0x26, 0xB36E);
    lda(0x01);
    WR8(OBJ->start_arg[cpu.y], cpu.a);
    abi_nz(INC8(OBJ->substate[slot]));
}

void abi_ListSpitThenStart18DB(void)
{
    ListSpitThenStart18DB(cpu.x);
}

/*
 * @routine 13FB:2CA ChannelByFrameBoss13FB
 * @run 70:B2CA
 * WHAT IT DOES: Counts, runs its checks; while kind $BC and not held, starts the list channel for the frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ChannelByFrameBoss13FB(uint8_t slot)
{
    INC8(OBJ->work_d[slot]);
    call_routine(0xB2D0, 0xB2F5);
    call_routine(0xB2D3, 0xB30F);
    call_routine(0xB2D6, 0xB366);
    push8(cpu.x);
    lda(RD8(OBJ->kind[slot]));
    cmp(cpu.a, 0xBC);
    if (cpu.a == 0xBC) {
        lda(RD8(OBJ->work_m[slot]));
        if (cpu.a == 0) {
            lda(RD8(OBJ->frame[slot]));
            if (cpu.a != 0) {
                add_a((uint8_t)~0x01, true);
                add_a(0x86, false);
                list_channel2(cpu.a, 0x05, 0xB2F3);
            }
        }
    }
    pull_x();
}

void abi_ChannelByFrameBoss13FB(void)
{
    ChannelByFrameBoss13FB(cpu.x);
}

/*
 * @routine 161C:7A7 HitCheckByState161C
 * @run 70:BFA7
 * WHAT IT DOES: In the states a table allows, on screen: when $BFDA says so, state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HitCheckByState161C(uint8_t slot)
{
    ldy(RD8(OBJ->state[slot]));
    lda(rd8((uint16_t)(0xBFD2 + cpu.y)));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->x_hi[slot]));
    lda((uint8_t)(cpu.a | RD8(OBJ->y_hi[slot])));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->hit_taken[slot]));
    cmp(cpu.a, 0x05);
    call_routine(0xBFC1, 0xBFDA);
    if ((cpu.p & P_C) == 0) {
        return;
    }
    restart_animation(slot);
    lda(0x04);
    WR8(OBJ->state[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
}

void abi_HitCheckByState161C(void)
{
    HitCheckByState161C(cpu.x);
}

/*
 * @routine 0EC0:1B4 HopFall0EC0
 * @run 71:D9B4
 * WHAT IT DOES: Hops, with debris on the row at Y $D0, and goes on to $D78E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HopFall0EC0(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        lda(0xFC);
        WR8(OBJ->vy_hi[slot], cpu.a);
        lda(0x00);
        WR8(OBJ->vy_lo[slot], cpu.a);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    lda((uint8_t)(cpu.a & 0xF0));
    cmp(cpu.a, 0xD0);
    if (cpu.a == 0xD0) {
        call_routine(0xD9D3, 0xD7B5);
    }
    jsr_push(0xD9D6);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    move(slot, 0xD9D9);
    run_routine(0xD78E);
}

void abi_HopFall0EC0(void)
{
    HopFall0EC0(cpu.x);
}

/*
 * @routine 117C:513 ListSpitState4_117C
 * @run 70:BD13
 * WHAT IT DOES: At the list's end spits kind $27 and goes to state 4; then $BC50.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpitState4_117C(uint8_t slot)
{
    step_list(slot, 0xBD3B, true, 0xBD1E);
    if (list_ended()) {
        if (find_from30(0xBD23)) {
            start_at_place(0x27, 0xBD2A);
            lda(RD8(OBJ->facing_left[slot]));
            WR8(OBJ->facing_left[cpu.y], cpu.a);
        }
        lda(0x04);
        WR8(OBJ->state[slot], cpu.a);
        WR8(OBJ->substate[slot], 0);
    }
    run_routine(0xBC50);
}

void abi_ListSpitState4_117C(void)
{
    ListSpitState4_117C(cpu.x);
}

/*
 * @routine 117C:2F6 WeaveThenDive117C
 * @run 70:BAF6
 * WHAT IT DOES: Weaves for OBJ_WORK_G counts; unless the player is near then, leaps (sound $E3) and goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WeaveThenDive117C(uint8_t slot)
{
    step_list(slot, 0xBB83, true, 0xBB01);
    lda(0x80);
    WR8(ZP->temp00, cpu.a);
    lda(0x00);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_i[slot]));
    jsr_push(0xBB0F);
    scale_exit_shim(ScaleBySine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vy_lo[slot], cpu.a);
    move_y(slot, 0xBB1C);
    lda(0xA0);
    WR8(ZP->temp00, cpu.a);
    lda(0x00);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_j[slot]));
    jsr_push(0xBB2A);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vx_lo[slot], cpu.a);
    move_x(slot, 0xBB37);
    INC8(OBJ->work_i[slot]);
    INC8(OBJ->work_j[slot]);
    abi_nz(DEC8(OBJ->work_g[slot]));
    if ((cpu.p & P_Z) != 0) {
        return;
    }
    near_x(slot, 0xBB45);
    cmp(cpu.a, 0x38);
    if (cpu.a < 0x38) {
        return;
    }
    lda(0xF6);
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(0x80);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(0x40);
    WR8(OBJ->work_h[slot], cpu.a);
    random_a(0xBB5B);
    lda((uint8_t)(cpu.a & 0x0E));
    cpu.y = cpu.a;
    abi_nz(cpu.y);
    lda(rd8((uint16_t)(0xBB74 + cpu.y)));
    WR8(OBJ->work_f[slot], cpu.a);
    lda(rd8((uint16_t)(0xBB73 + cpu.y)));
    WR8(OBJ->work_g[slot], cpu.a);
    sound(0xE3, 0xBB6F);
    abi_nz(INC8(OBJ->state[slot]));
}

void abi_WeaveThenDive117C(void)
{
    WeaveThenDive117C(cpu.x);
}

/*
 * @routine 10CB:5CF SwoopOrbWhenWounded10CB
 * @run 70:B5CF
 * WHAT IT DOES: Swoops away from the player at a slowing speed, shedding kind $28; too wounded it stops hitting and the state goes on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwoopOrbWhenWounded10CB(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->health[slot]));
        cmp(cpu.a, 0x28);
        if (cpu.a < 0x28) {
            WR8(OBJ->hitbox_on[slot], 0);
            INC8(OBJ->state[slot]);
            WR8(OBJ->substate[slot], 0);
            return;
        }
        sound(0xE9, 0xB5E0);
        aim_at_player(0xB5E3);
        add_a(0x80, false);
        WR8(OBJ->work_g[slot], cpu.a);
        lda(0x04);
        WR8(OBJ->work_h[slot], cpu.a);
        WR8(OBJ->work_i[slot], 0);
        restart_animation(slot);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    step_list(slot, 0xB64F, true, 0xB606);
    if (list_ended()) {
        DEC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    lda(RD8(OBJ->work_d[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    if (cpu.a == 0) {
        if (find_from30(0xB612)) {
            start_at_place(0x28, 0xB619);
        }
    }
    lda(RD8(OBJ->work_i[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    velocity_from_a(slot, 0xB629);
    move(slot, 0xB62C);
    lda(RD8(OBJ->work_i[slot]));
    add_a((uint8_t)~0x10, true);
    WR8(OBJ->work_i[slot], cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_h[slot], cpu.a);
}

void abi_SwoopOrbWhenWounded10CB(void)
{
    SwoopOrbWhenWounded10CB(cpu.x);
}

/*
 * @routine 161B:68D HomingHead161B
 * @run 70:B68D
 * WHAT IT DOES: Homes on the player every other count, speeding to $A0; cleared off the top or bottom.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomingHead161B(uint8_t slot)
{
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        if ((cpu.p & P_N) == 0) {
            lda(RD8(OBJ->y_lo[slot]));
            cmp(cpu.a, 0x20);
            if (cpu.a >= 0x20) {
                ClearObject(slot);
                return;
            }
        } else {
            lda(RD8(OBJ->y_lo[slot]));
            cmp(cpu.a, 0xE0);
            if (cpu.a < 0xE0) {
                ClearObject(slot);
                return;
            }
        }
    }
    step_list(slot, 0xB70D, true, 0xB6B5);
    face_by_side(slot, COL(OBJ->facing_left), 0xB6B8);
    lda(RD8(OBJ->work_i[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        aim_at_player(0xB6C7);
        push8(cpu.a);
        lda(0x01);
        WR8(ZP->temp00, cpu.a);
        lda(RD8(OBJ->work_e[slot]));
        WR8(ZP->temp01, cpu.a);
        lda(pull8());
        WR8(ZP->temp02, cpu.a);
        jsr_push(0xB6D7);
        {
            TurnAngleResult turned = TurnAngleToward();

            turn_angle_exit_shim(turned);
        }
        jsr_pop();
        WR8(OBJ->work_e[slot], cpu.a);
    }
    lda(RD8(OBJ->work_f[slot]));
    cmp(cpu.a, 0x00);
    lda(RD8(OBJ->work_g[slot]));
    cmp(cpu.a, 0xA0);
    if (cpu.a < 0xA0) {
        lda(RD8(OBJ->work_g[slot]));
        add_a(0x02, false);
        WR8(OBJ->work_g[slot], cpu.a);
        lda(RD8(OBJ->work_f[slot]));
        add_a(0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->work_f[slot], cpu.a);
    }
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    velocity_from_a(slot, 0xB709);
    move(slot, 0xB70C);
}

void abi_HomingHead161B(void)
{
    HomingHead161B(cpu.x);
}

/*
 * @routine 12DC:03E HomingBit12DC
 * @run 70:B83E
 * WHAT IT DOES: A homing bit of slot $10's, turning while slow; becomes kind $9C when its owner is gone or in state 4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HomingBit12DC(uint8_t slot)
{
    bool alive;

    INC8(OBJ->work_e[slot]);
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB849);
        aim_at_player(0xB84C);
        WR8(OBJ->work_d[slot], cpu.a);
        lda(0x04);
        WR8(OBJ->work_f[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->kind[0x10]));
    cmp(cpu.a, 0x28);
    alive = cpu.a == 0x28;
    if (alive) {
        lda(RD8(OBJ->state[0x10]));
        cmp(cpu.a, 0x04);
        alive = cpu.a != 0x04;
    }
    if (!alive) {
        lda(0x9C);
        WR8(OBJ->kind[slot], cpu.a);
        WR8(OBJ->state[slot], 0);
        return;
    }
    step_list(slot, 0xB8BF, true, 0xB877);
    lda(RD8(OBJ->work_f[slot]));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    velocity_from_a(slot, 0xB887);
    move(slot, 0xB88A);
    lda(RD8(OBJ->work_f[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a < 0x02) {
        lda(RD8(OBJ->work_g[slot]));
        cmp(cpu.a, 0x80);
        if (cpu.a < 0x80) {
            aim_at_player(0xB89B);
            WR8(ZP->temp02, cpu.a);
            lda(0x01);
            WR8(ZP->temp00, cpu.a);
            lda(RD8(OBJ->work_d[slot]));
            WR8(ZP->temp01, cpu.a);
                jsr_push(0xB8A9);
                {
                    TurnAngleResult turned = TurnAngleToward();

                    turn_angle_exit_shim(turned);
                }
                jsr_pop();
            WR8(OBJ->work_d[slot], cpu.a);
            return;
        }
    }
    lda(RD8(OBJ->work_g[slot]));
    add_a((uint8_t)~0x20, true);
    WR8(OBJ->work_g[slot], cpu.a);
    lda(RD8(OBJ->work_f[slot]));
    add_a((uint8_t)~0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->work_f[slot], cpu.a);
}

void abi_HomingBit12DC(void)
{
    HomingBit12DC(cpu.x);
}

/*
 * @routine 10CC:6AD ArmOfSlot10_10CC
 * @run 70:BEAD
 * WHAT IT DOES: An arm of slot $10: its place and facing, and the box and damage for its frame.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ArmOfSlot10_10CC(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xBEB5);
        lda(0x82);
        WR8(OBJ->hitbox_on[slot], cpu.a);
        lda(RD8(OBJ->start_arg[slot]));
        if (cpu.a == 0) {
            return;
        }
        lda(0x01);
        WR8(OBJ->hitbox_on[slot], cpu.a);
        WR8(OBJ->work_c[slot], 0);
        WR8(OBJ->work_b[slot], 0);
        lda(0x30);
        WR8(OBJ->hitbox_half_w[slot], cpu.a);
        lda(0x18);
        WR8(OBJ->hitbox_half_h[slot], cpu.a);
        return;
    }
    ldy(0x10);
    jsr_push(0xBEDA);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    lda(RD8(OBJ->facing_left[0x10]));
    WR8(OBJ->facing_left[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->frame[0x10]));
    add_a((uint8_t)~0xA6, true);
    cmp(cpu.a, 0x08);
    if (cpu.a >= 0x08) {
        WR8(OBJ->hitbox_dx[slot], 0);
        lda(0xCC);
        WR8(OBJ->hitbox_dy[slot], cpu.a);
        lda(0x10);
        WR8(OBJ->hitbox_half_w[slot], cpu.a);
        lda(0x0A);
        WR8(OBJ->hitbox_half_h[slot], cpu.a);
        return;
    }
    word_index((uint8_t)(cpu.a << 1));
    lda(rd8((uint16_t)(0xBF2F + cpu.y)));
    WR8(OBJ->hitbox_dx[slot], cpu.a);
    lda(rd8((uint16_t)(0xBF30 + cpu.y)));
    WR8(OBJ->hitbox_dy[slot], cpu.a);
    lda(rd8((uint16_t)(0xBF31 + cpu.y)));
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    lda(rd8((uint16_t)(0xBF32 + cpu.y)));
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
    lda(0x02);
    WR8(OBJ->work_c[slot], cpu.a);
    lda(RD8(OBJ->frame[0x10]));
    cmp(cpu.a, 0xA7);
    if (cpu.a != 0xA7) {
        return;
    }
    lda(0x03);
    WR8(OBJ->work_c[slot], cpu.a);
}

void abi_ArmOfSlot10_10CC(void)
{
    ArmOfSlot10_10CC(cpu.x);
}

/*
 * @routine 117F:180 OrbitingSkull117F
 * @run 71:D180
 * WHAT IT DOES: An orbiting piece at its leader's attribute, speeding up and weaving; goes (sound $10) after OBJ_WORK_N.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void OrbitingSkull117F(uint8_t slot)
{
    ldy(RD8(OBJ->work_l[slot]));
    lda(RD8(OBJ->sprite_attr[cpu.y]));
    WR8(OBJ->sprite_attr[slot], cpu.a);
    call_routine(0xD18C, 0xD20B);
    lda(RD8(OBJ->work_n[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_n[slot]));
        if ((cpu.p & P_Z) != 0) {
            sound(0x10, 0xD19B);
                lda(0x9B);
                WR8(OBJ->kind[slot], cpu.a);
            WR8(OBJ->state[slot], 0);
            return;
        }
    }
    lda(RD8(OBJ->work_j[slot]));
    cmp(cpu.a, 0x06);
    if (cpu.a < 0x06) {
        lda(RD8(OBJ->work_k[slot]));
        add_a(0x08, false);
        WR8(OBJ->work_k[slot], cpu.a);
        lda(RD8(OBJ->work_j[slot]));
        add_a(0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->work_j[slot], cpu.a);
    }
    lda(0x04);
    WR8(ZP->temp01, cpu.a);
    lda(0x00);
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    jsr_push(0xD1CA);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(RD8(OBJ->work_f[slot]));
    add_a(rd8(zProduct1), false);
    WR8(OBJ->work_f[slot], cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a(rd8(zProduct2), (cpu.p & P_C) != 0);
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->work_i[slot]));
    lda((uint8_t)(cpu.a & 0x03));
    word_index(cpu.a);
    lda(RD8(OBJ->work_h[slot]));
    add_a(rd8((uint16_t)(0xD203 + cpu.y)), false);
    WR8(OBJ->work_h[slot], cpu.a);
    lda(RD8(OBJ->work_g[slot]));
    add_a(rd8((uint16_t)(0xD204 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->work_g[slot], cpu.a);
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(0x40);
    WR8(OBJ->work_e[slot], cpu.a);
    WR8(OBJ->work_f[slot], 0);
    abi_nz(INC8(OBJ->work_i[slot]));
}

void abi_OrbitingSkull117F(void)
{
    OrbitingSkull117F(cpu.x);
}

/*
 * @routine 161F:06A ConveyorLift161F
 * @run 71:D06A
 * WHAT IT DOES: A moving walkway on a slope: carries the player along and down its height table.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ConveyorLift161F(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xD072);
        lda(0x06);
        WR8(OBJ->sprite_set[slot], cpu.a);
        lda(0x0D);
        WR8(OBJ->frame[slot], cpu.a);
        return;
    }
    jsr_push(0xD080);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    lda((uint8_t)(cpu.a & 0x02));
    if (cpu.a != 0) {
        goto off;
    }
    near_x(slot, 0xD087);
    cmp(cpu.a, 0x3B);
    if (cpu.a >= 0x3B) {
        goto off;
    }
    wr8(zBiosAl, cpu.a);
    cpu.y = cpu.a;
    abi_nz(cpu.y);
    lda(rd8((uint16_t)(0xD17D + cpu.y)));
    WR8(ZP->temp09, cpu.a);
    lda(0x40);
    WR8(ZP->temp08, cpu.a);
    call_routine(0xD09A, 0xAA35);
    if ((cpu.p & P_C) == 0) {
        goto off;
    }
    lda(RD8(OBJ->start_arg[slot]));
    word_index(cpu.a);
    lda(rd8(zBiosAl));
    cmp(cpu.a, 0x28);
    if (cpu.a >= 0x28) {
        for (int i = 0; i < 4; i++) {
            cpu.y = (uint8_t)(cpu.y + 1);
            abi_nz(cpu.y);
        }
    }
    lda(rd8((uint16_t)(0xD0EF + cpu.y)));
    wr8(zPushXLo, cpu.a);
    lda(rd8((uint16_t)(0xD0F0 + cpu.y)));
    wr8(zPushXHi, cpu.a);
    lda(rd8(zPlayerPush));
    lda((uint8_t)(cpu.a | 0x10));
    wr8(zPlayerPush, cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    if (cpu.a != 0) {
        lda(rd8(zPlayerPush));
        lda((uint8_t)(cpu.a | 0x20));
        wr8(zPlayerPush, cpu.a);
        lda(RD8(OBJ->work_d[slot]));
        add_a((uint8_t)~RD8(ZP->temp09), true);
        wr8(zPushYHi, cpu.a);
    }
    lda(RD8(ZP->temp09));
    WR8(OBJ->work_d[slot], cpu.a);
    lda(0x01);
    WR8(OBJ->work_e[slot], cpu.a);
    goto list;
off:
    WR8(OBJ->work_e[slot], 0);
list:
    lda(RD8(OBJ->start_arg[slot]));
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xD0F7 + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    lda(rd8((uint16_t)(0xD0F8 + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y = cpu.y;
        FrameStep step = StepObjectFrames(slot, &y);

        step_frames_exit_shim(step, y);
    }
}

void abi_ConveyorLift161F(void)
{
    ConveyorLift161F(cpu.x);
}

/*
 * @routine 09EB:32B CircleOnWater09EB
 * @run 70:B32B
 * WHAT IT DOES: Sweeps across the water by one of four swings, splashing; at each swing's end sound $A3 and the next from the right.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CircleOnWater09EB(uint8_t slot)
{
    step_list(slot, 0xB31C, true, 0xB336);
    lda(0xA4);
    WR8(OBJ->y_lo[slot], cpu.a);
    lda(0x20);
    WR8(ZP->temp08, cpu.a);
    lda(0x2C);
    WR8(ZP->temp09, cpu.a);
    call_routine(0xB346, 0xAA35);
    lda(rd8(zPlayerPush));
    lda((uint8_t)(cpu.a & 0xF9));
    wr8(zPlayerPush, cpu.a);
    call_routine(0xB34F, 0xB3C4);
    lda(RD8(OBJ->work_k[slot]));
    word_index((uint8_t)(cpu.a << 1));
    push8(cpu.y);
    lda(rd8((uint16_t)(0xB3B4 + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(0xB3B5 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_i[slot]));
    jsr_push(0xB366);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vx_lo[slot], cpu.a);
    move_x(slot, 0xB373);
    cpu.y = pull8();
    abi_nz(cpu.y);
    lda(RD8(OBJ->work_j[slot]));
    add_a(rd8((uint16_t)(0xB3B6 + cpu.y)), false);
    WR8(OBJ->work_j[slot], cpu.a);
    lda(RD8(OBJ->work_i[slot]));
    add_a(rd8((uint16_t)(0xB3B7 + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->work_i[slot], cpu.a);
    push8((uint8_t)((cpu.p | P_B) & (uint8_t)~P_T));
    call_routine(0xB38B, 0xB3D6);
    cpu.p = pull8();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(0x40);
    WR8(OBJ->work_l[slot], cpu.a);
    sound(0xA3, 0xB398);
    WR8(OBJ->work_i[slot], 0);
    WR8(OBJ->work_j[slot], 0);
    WR8(OBJ->x_hi[slot], 0);
    lda(0xC0);
    add_a((uint8_t)~rd8(ScrollXLo), true);
    WR8(OBJ->x_lo[slot], cpu.a);
    lda(RD8(OBJ->work_k[slot]));
    lda((uint8_t)(cpu.a + 1));
    lda((uint8_t)(cpu.a & 0x03));
    WR8(OBJ->work_k[slot], cpu.a);
}

void abi_CircleOnWater09EB(void)
{
    CircleOnWater09EB(cpu.x);
}
