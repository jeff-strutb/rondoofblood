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
#include "calls_b33.h"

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

static void near_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    abi_ended(ended_of_distance(DistanceXToPlayer(slot)));
    jsr_pop();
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
 * @routine 0F6C:622 BrakeSlide0F6C
 * @run 70:BE22
 * WHAT IT DOES: Slides, braking by the facing's step until it would turn back (or the list ends, or an edge): then hit-tested and $BD30.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BrakeSlide0F6C(uint8_t slot)
{
    move_x(slot, 0xBE25);
    call_routine(0xBE28, 0xC365);
    if (!list_ended()) {
        call_routine(0xBE2D, 0xC324);
        if ((cpu.p & P_C) == 0) {
            lda(RD8(OBJ->vx_hi[slot]));
            WR8(ZP->temp00, cpu.a);
            lda(RD8(OBJ->facing_left[slot]));
            word_index(cpu.a);
            lda(rd8((uint16_t)(0xBE61 + cpu.y)));
            add_a(RD8(OBJ->vx_lo[slot]), false);
            WR8(OBJ->vx_lo[slot], cpu.a);
            lda(rd8((uint16_t)(0xBE62 + cpu.y)));
            add_a(RD8(OBJ->vx_hi[slot]), (cpu.p & P_C) != 0);
            WR8(OBJ->vx_hi[slot], cpu.a);
            lda((uint8_t)(cpu.a ^ RD8(ZP->temp00)));
            lda((uint8_t)(cpu.a & 0x80));
            if (cpu.a == 0) {
                return;
            }
        }
    }
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vx_hi[slot], 0);
    lda(0x02);
    WR8(OBJ->hitbox_on[slot], cpu.a);
    run_routine(0xBD30);
}

void abi_BrakeSlide0F6C(void)
{
    BrakeSlide0F6C(cpu.x);
}

/*
 * @routine 13FA:636 SpewAndSettle13FA
 * @run 70:AE36
 * WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpewAndSettle13FA(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xAE3E);
        return;
    }
    for (;;) {
        lda(RD8(OBJ->work_d[slot]));
        lda((uint8_t)(cpu.a & 0x07));
        word_index(cpu.a);
        lda(rd8((uint16_t)(0xAE96 + cpu.y)));
        WR8(OBJ->vx_hi[slot], cpu.a);
        lda(rd8((uint16_t)(0xAE97 + cpu.y)));
        WR8(OBJ->vy_hi[slot], cpu.a);
        move(slot, 0xAE55);
        INC8(OBJ->work_d[slot]);
        if (!find_from30(0xAE5B)) {
            break;
        }
        start_at_place(0x9A, 0xAE62);
        lda(0x01);
        WR8(OBJ->work_d[cpu.y], cpu.a);
        random_a(0xAE6A);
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

void abi_SpewAndSettle13FA(void)
{
    SpewAndSettle13FA(cpu.x);
}

/*
 * @routine 117E:60E ShieldPartByLeader117E
 * @run 71:CE0E
 * WHAT IT DOES: Rides the kind $2F object before it with the box for its frame (sound $12 when hit); gone without it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShieldPartByLeader117E(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record_tail_(slot);
        return;
    }
    lda(RD8(OBJ->hit_taken[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a >= 0x02) {
        sound(0x12, 0xCE22);
        lda(0x05);
        WR8(OBJ->invuln_timer[slot], cpu.a);
    }
    lda(cpu.x);
    cpu.y = cpu.a;
    cpu.y = (uint8_t)(cpu.y - 1);
    abi_nz(cpu.y);
    jsr_push(0xCE2D);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    lda(RD8_IDX((uint16_t)(COL(OBJ->frame) - 1), slot));
    add_a((uint8_t)~0x01, true);
    cmp(cpu.a, 0x2D);
    if (cpu.a >= 0x2D) {
        WR8(OBJ->hitbox_half_w[slot], 0);
        WR8(OBJ->hitbox_half_h[slot], 0);
        return;
    }
    word_index((uint8_t)(cpu.a << 1));
    lda(rd8((uint16_t)(0xCE70 + cpu.y)));
    WR8(OBJ->hitbox_dx[slot], cpu.a);
    lda(rd8((uint16_t)(0xCE71 + cpu.y)));
    WR8(OBJ->hitbox_dy[slot], cpu.a);
    lda(rd8((uint16_t)(0xCE72 + cpu.y)));
    WR8(OBJ->hitbox_half_w[slot], cpu.a);
    lda(rd8((uint16_t)(0xCE73 + cpu.y)));
    WR8(OBJ->hitbox_half_h[slot], cpu.a);
    lda(RD8_IDX((uint16_t)(COL(OBJ->facing_left) - 1), slot));
    WR8(OBJ->facing_left[slot], cpu.a);
    lda(RD8_IDX((uint16_t)(COL(OBJ->hitbox_on) - 1), slot));
    WR8(OBJ->hitbox_on[slot], cpu.a);
    lda(RD8_IDX((uint16_t)(COL(OBJ->kind) - 1), slot));
    cmp(cpu.a, 0x2F);
    if (cpu.a == 0x2F) {
        return;
    }
    ClearObject(slot);
}

void abi_ShieldPartByLeader117E(void)
{
    ShieldPartByLeader117E(cpu.x);
}

/*
 * @routine 0EBB:098 DoorWithSecret0EBB
 * @run 70:B098
 * WHAT IT DOES: A route door (on zField82 3 first needing the kind 7 catch); the argument's high digit picks a list channel, else arguments 2-5 fade the music.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DoorWithSecret0EBB(uint8_t slot)
{
    lda(rd8(zField82));
    cmp(cpu.a, 0x03);
    if (cpu.a == 0x03) {
        lda(RD8(OBJ->work_f[slot]));
        if (cpu.a == 0) {
            lda(RD8(OBJ->kind[5]));
            cmp(cpu.a, 0x07);
            if (cpu.a != 0x07) {
                return;
            }
            lda(0x01);
            wr8(PlayerKind7Caught, cpu.a);
            abi_nz(INC8(OBJ->work_f[slot]));
            return;
        }
    }
    lda(rd8(StageDoorHeld));
    lda((uint8_t)(cpu.a ^ 0x01));
    lda((uint8_t)(cpu.a & rd8(PlayerDoorReady)));
    if (cpu.a == 0) {
        return;
    }
    lda(RD8(OBJ->hit_taken[slot]));
    if (cpu.a == 0) {
        return;
    }
    cmp(cpu.a, 0x03);
    if (cpu.a >= 0x03) {
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0x0F));
    lda((uint8_t)(cpu.a + 1));
    wr8(zField8C, cpu.a);
    lda(0x03);
    wr8(zSubStep, cpu.a);
    INC8(OBJ->state[slot]);
    lda(0x40);
    WR8(OBJ->work_d[slot], cpu.a);
    lda(RD8(OBJ->start_arg[slot]));
    lda((uint8_t)(cpu.a & 0xF0));
    if (cpu.a != 0) {
        cmp(cpu.a, 0xF0);
        if (cpu.a == 0xF0) {
            return;
        }
        for (int i = 0; i < 4; i++) {
            abi_flag(P_C, (cpu.a & 0x01) != 0);
            lda((uint8_t)(cpu.a >> 1));
        }
        lda((uint8_t)(cpu.a | 0x80));
        push8(cpu.x);
        list_channel2(cpu.a, 0x06, 0xB0F1);
        pull_x();
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a < 0x02) {
        return;
    }
    cmp(cpu.a, 0x06);
    if (cpu.a >= 0x06) {
        return;
    }
    lda(0x0C);
    (void)vec_cd_fade(0x0C);
    cd_fade_exit_shim(0x0C);
}

void abi_DoorWithSecret0EBB(void)
{
    DoorWithSecret0EBB(cpu.x);
}

/*
 * @routine 161E:700 ConveyorByCharacter161E
 * @run 71:CF00
 * WHAT IT DOES: At the player's height (exactly $1E) pushes them along, by direction, within a reach that depends on the character.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ConveyorByCharacter161E(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xCF08);
        goto reset;
    }
    jsr_push(0xCF0F);
    abi_ended(ended_of_distance(DistanceYToPlayer(slot)));
    jsr_pop();
    cmp(cpu.a, 0x1E);
    if (cpu.a != 0x1E) {
        goto reset;
    }
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a == 0) {
        jsr_push(0xCF1B);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x01));
        lda((uint8_t)(cpu.a + 1));
        abi_flag(P_C, (cpu.a & 0x80) != 0);
        lda((uint8_t)(cpu.a << 1));
        WR8(OBJ->work_d[slot], cpu.a);
    }
    lda(RD8(OBJ->start_arg[slot]));
    wr8(zBiosAl, cpu.a);
    jsr_push(0xCF2A);
    side_of_player_exit_shim(SideOfPlayer(slot));
    jsr_pop();
    push8(cpu.a);
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    if ((cpu.p & P_C) == 0) {
        uint8_t old = rd8(zBiosAl);

        wr8(zBiosAl, (uint8_t)(old >> 1));
        abi_flag(P_C, (old & 1) != 0);
        abi_nz((uint8_t)(old >> 1));
    }
    lda(rd8(zBiosAl));
    lda((uint8_t)(cpu.a & 0x01));
    cpu.y = cpu.a;
    abi_nz(cpu.y);
    lda(pull8());
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    if ((cpu.p & P_C) == 0) {
        cpu.y = (uint8_t)(cpu.y + 1);
        cpu.y = (uint8_t)(cpu.y + 1);
        abi_nz(cpu.y);
    }
    near_x(slot, 0xCF3E);
    add_a(rd8(zCharacter), false);
    add_a(rd8(zCharacter), false);
    cmp(cpu.a, rd8((uint16_t)(0xCF6B + cpu.y)));
    if (cpu.a == rd8((uint16_t)(0xCF6B + cpu.y))) {
        jsr_push(0xCF62);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x01));
        lda((uint8_t)(cpu.a + 1));
        abi_flag(P_C, (cpu.a & 0x80) != 0);
        lda((uint8_t)(cpu.a << 1));
        WR8(OBJ->work_d[slot], cpu.a);
    } else if (cpu.a >= rd8((uint16_t)(0xCF6B + cpu.y))) {
        goto reset;
    }
    ldy(RD8(OBJ->work_d[slot]));
    lda(rd8(zPlayerPush));
    lda((uint8_t)(cpu.a | 0x10));
    wr8(zPlayerPush, cpu.a);
    lda(rd8((uint16_t)(0xCF6D + cpu.y)));
    wr8(zPushXLo, cpu.a);
    lda(rd8((uint16_t)(0xCF6E + cpu.y)));
    wr8(zPushXHi, cpu.a);
    return;
reset:
    WR8(OBJ->work_d[slot], 0);
}

void abi_ConveyorByCharacter161E(void)
{
    ConveyorByCharacter161E(cpu.x);
}
