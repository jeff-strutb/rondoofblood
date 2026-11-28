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
#include "calls_b35.h"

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
/*
 * @routine 101B:5E7 PounceChoice101B
 * @run 70:B5E7
 * WHAT IT DOES: Nearer than $40, or after waiting, jumps (state 6); with slot 3 in use and the player at a pad, a bigger jump (state 7).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void PounceChoice101B(uint8_t slot)
{
    near_x(slot, 0xB5EA);
    cmp(cpu.a, 0x40);
    if (cpu.a < 0x40) {
        goto low;
    }
    ldy(RD8(OBJ->kind[3]));
    if (cpu.y != 0) {
        cmp(cpu.a, 0x58);
        if (cpu.a < 0x58) {
            lda(rd8(BiosPadState));
            abi_flag(P_C, (cpu.a & 0x80) != 0);
            lda((uint8_t)(cpu.a << 1));
            if ((cpu.p & P_N) == 0) {
                run_routine(0xB5D0);
                return;
            }
                lda(0x04);
                WR8(OBJ->work_e[slot], cpu.a);
            call_routine(0xB605, 0xB73B);
                lda(0x07);
                WR8(OBJ->state[slot], cpu.a);
                lda(0xFC);
                WR8(OBJ->vy_hi[slot], cpu.a);
            WR8(OBJ->substate[slot], 0);
            restart_animation(slot);
            return;
        }
    }
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_f[slot]));
        if ((cpu.p & P_Z) != 0) {
            run_routine(0xB7D8);
        }
        return;
    }
    call_routine(0xB621, 0xB725);
    if ((cpu.p & P_C) == 0 || (cpu.p & P_Z) == 0) {
        lda(0x50);
        WR8(OBJ->work_f[slot], cpu.a);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    abi_nz(DEC8(OBJ->work_f[slot]));
    if ((cpu.p & P_Z) == 0) {
        return;
    }
low:
    lda(0x02);
    WR8(OBJ->work_e[slot], cpu.a);
    call_routine(0xB632, 0xB73B);
    lda(0x06);
    WR8(OBJ->state[slot], cpu.a);
    lda(0xFA);
    WR8(OBJ->vy_hi[slot], cpu.a);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_PounceChoice101B(void)
{
    PounceChoice101B(cpu.x);
}

/* BB74: a kind $2F object into slot Y when it is empty; the routine also calls it with Y $39. */
static void throw_into_empty_slot(void)
{
    lda(RD8(OBJ->kind[cpu.y]));
    if (cpu.a != 0) {
        return;
    }
    clear_slot_in_y(0xBB7C);
    start_at_place(0x2F, 0xBB81);
}

/*
 * @routine 0EBC:30A ThrowBarrels0EBC
 * @run 70:BB0A
 * WHAT IT DOES: On screens 1-3 one kind $2F in slot $13; from 5, a kind $AA when slots $13-$1F are empty.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ThrowBarrels0EBC(uint8_t slot)
{
    lda(RD8(OBJ->x_lo[slot]));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    lda(RD8(OBJ->x_hi[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->work_i[slot]));
    cmp(cpu.a, 0x13);
    if (cpu.a == 0x13) {
        return;
    }
    cmp(cpu.a, 0x12);
    if (cpu.a == 0x12) {
        return;
    }
    lda(rd8(ScrollXHiScreen));
    cmp(cpu.a, 0x05);
    if (cpu.a < 0x05) {
        lda(rd8(ScrollXHiScreen));
        if (cpu.a == 0) {
            return;
        }
        cmp(cpu.a, 0x04);
        if (cpu.a == 0x04) {
            return;
        }
        ldy(0x13);
        throw_into_empty_slot();
        return;
    }
    lda(RD8(OBJ->work_j[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a >= 0x02) {
        lda(rd8(ScrollXHiScreen));
        cmp(cpu.a, 0x0C);
        if (cpu.a == 0x0C) {
            ldy(0x39);
            jsr_push(0xBB39);
            throw_into_empty_slot();
            jsr_pop();
            lda(0x01);
            WR8(OBJ->start_arg[cpu.y], cpu.a);
        }
    }
    lda(RD8(OBJ->work_i[slot]));
    cmp(cpu.a, 0x11);
    if (cpu.a >= 0x11) {
        return;
    }
    ldy(0x1F);
    for (;;) {
        lda(RD8(OBJ->kind[cpu.y]));
        if (cpu.a != 0) {
            return;
        }
        cmp(cpu.y, 0x13);
        if (cpu.y == 0x13) {
            break;
        }
        cpu.y = (uint8_t)(cpu.y - 1);
        abi_nz(cpu.y);
    }
    lda(RD8(OBJ->work_l[slot]));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_l[slot]));
    }
    clear_slot_in_y(0xBB5E);
    start_at_place(0xAA, 0xBB63);
    lda(0x80);
    WR8(OBJ->work_d[cpu.y], cpu.a);
}

void abi_ThrowBarrels0EBC(void)
{
    ThrowBarrels0EBC(cpu.x);
}

/*
 * @routine 101C:17E LeapingFish101C
 * @run 70:B97E
 * WHAT IT DOES: Leaps (flickering) until it lands, then lies spitting kind $2E every eighth count.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeapingFish101C(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xB986);
        jsr_push(0xB989);
        side_of_player_exit_shim(SideOfPlayer(slot));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x01));
        if (cpu.a != 0) {
                jsr_push(0xB990);
                negate_exit_shim(NegateVelocityX(slot));
                jsr_pop();
        }
        return;
    }
    lda((uint8_t)(cpu.a - 1));
    if (cpu.a != 0) {
        abi_nz(DEC8(OBJ->work_d[slot]));
        if ((cpu.p & P_Z) != 0) {
            ClearObject(slot);
            return;
        }
        lda(RD8(OBJ->work_d[slot]));
        lda((uint8_t)(cpu.a & 0x07));
        if (cpu.a != 0) {
            return;
        }
        if (!find_from30(0xB9FA)) {
            return;
        }
        start_at_place(0x2E, 0xBA01);
        lda(RD8(OBJ->facing_left[slot]));
        WR8(OBJ->facing_left[cpu.y], cpu.a);
        return;
    }
    abi_nz(DEC8(OBJ->work_d[slot]));
    if ((cpu.p & P_Z) != 0) {
        lda(0x9B);
        WR8(OBJ->kind[slot], cpu.a);
        WR8(OBJ->state[slot], 0);
        return;
    }
    lda(RD8(OBJ->work_d[slot]));
    abi_flag(P_C, (cpu.a & 0x01) != 0);
    lda((uint8_t)(cpu.a >> 1));
    if ((cpu.p & P_C) == 0) {
        return;
    }
    lda(RD8(OBJ->start_arg[slot]));
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xBA08 + cpu.y)));
    WR8(ZP->temp10, cpu.a);
    lda(rd8((uint16_t)(0xBA09 + cpu.y)));
    WR8(ZP->temp11, cpu.a);
    {
        uint8_t y = cpu.y;
        FrameStep step;

        jsr_push(0xB9C5);
        step = StepObjectFrames(slot, &y);
        step_frames_exit_shim(step, y);
        jsr_pop();
    }
    if (list_ended()) {
        ClearObject(slot);
        return;
    }
    lda(RD8(OBJ->frame[slot]));
    cmp(cpu.a, 0x5E);
    if (cpu.a >= 0x5E) {
        lda(0xFF);
        WR8(OBJ->vy_hi[slot], cpu.a);
        WR8(OBJ->vy_lo[slot], 0);
        axis_move_exit_shim(ApplyVelocityY(slot));
        return;
    }
    jsr_push(0xB9D1);
    gravity_exit_shim(ApplyGravityUnlimited(slot));
    jsr_pop();
    lda(0x04);
    jsr_push(0xB9D6);
    mover_exit_shim(StopOnLanding(cpu.a, slot, cpu.y, (cpu.p & P_C) != 0), 0x01);
    jsr_pop();
    if ((cpu.p & P_C) == 0) {
        return;
    }
    INC8(OBJ->state[slot]);
    lda(0x10);
    WR8(OBJ->sprite_attr[slot], cpu.a);
    add_a(RD8(OBJ->y_lo[slot]), false);
    WR8(OBJ->y_lo[slot], cpu.a);
}

void abi_LeapingFish101C(void)
{
    LeapingFish101C(cpu.x);
}

/*
 * @routine 12DE:783 ShieldOnSlot10_12DE
 * @run 71:CF83
 * WHAT IT DOES: A shield on slot $10: struck lightly it carries the player to its edge and bounces them.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShieldOnSlot10_12DE(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xCF8B);
        lda(RD8(OBJ->hitbox_on[slot]));
        lda((uint8_t)(cpu.a | 0x80));
        WR8(OBJ->hitbox_on[slot], cpu.a);
        return;
    }
    lda(rd8(zGameSubMode));
    cmp(cpu.a, 0x04);
    if (cpu.a == 0x04) {
        goto off;
    }
    ldy(0x10);
    jsr_push(0xCF9F);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    call_routine(0xCFA2, 0xD016);
    if ((cpu.p & P_C) == 0) {
        goto off;
    }
    lda(RD8(OBJ->facing_left[0x10]));
    WR8(OBJ->facing_left[slot], cpu.a);
    lda(0x82);
    WR8(OBJ->hitbox_on[slot], cpu.a);
    lda(RD8(OBJ->frame[0x10]));
    add_a((uint8_t)~0x74, true);
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xD010 + cpu.y)));
    WR8(OBJ->hitbox_dx[slot], cpu.a);
    lda(rd8((uint16_t)(0xD011 + cpu.y)));
    WR8(OBJ->hitbox_dy[slot], cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->hit_taken[slot]));
        if (cpu.a == 0) {
            return;
        }
        cmp(cpu.a, 0x05);
        if (cpu.a >= 0x05) {
            return;
        }
        lda(0x01);
        WR8(OBJ->work_d[slot], cpu.a);
        return;
    }
    lda(RD8(OBJ->hitbox_dx[slot]));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(RD8(OBJ->hitbox_dy[slot]));
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(RD8(OBJ->facing_left[slot]));
    if (cpu.a != 0) {
        jsr_push(0xCFF2);
        negate_exit_shim(NegateVelocityX(slot));
        jsr_pop();
    }
    move(slot, 0xCFF5);
    ldy(0x00);
    jsr_push(0xCFFA);
    copy_place_exit_shim(CopyObjectPlace(cpu.x, cpu.y));
    jsr_pop();
    ldy(0x10);
    jsr_push(0xCFFF);
    copy_place_exit_shim(CopyObjectPlaceBack(cpu.y, slot));
    jsr_pop();
    lda(0xFE);
    WR8(OBJ->vy_hi[0], cpu.a);
    WR8(OBJ->vy_lo[0], 0);
    lda(0x02);
    WR8(OBJ->work_e[0], cpu.a);
    WR8(OBJ->work_f[0], 0);
    return;
off:
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->work_d[slot], 0);
}

void abi_ShieldOnSlot10_12DE(void)
{
    ShieldOnSlot10_12DE(cpu.x);
}

/*
 * @routine 161F:409 StartRingByArg161F
 * @run 71:D409
 * WHAT IT DOES: Loads a ring of twelve kind $AA segments (starting its partner on the other side), unless it is one of them.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartRingByArg161F(uint8_t slot)
{
    load_record(slot, 0xD40C);
    lda(RD8(OBJ->work_d[slot]));
    cmp(cpu.a, 0x02);
    if (cpu.a == 0x02) {
        run_routine(0xD403);
        return;
    }
    cmp(cpu.a, 0x03);
    if (cpu.a == 0x03) {
        return;
    }
    lda(0x3A);
    WR8(OBJ->frame[slot], cpu.a);
    lda(0x0B);
    WR8(OBJ->work_o[slot], cpu.a);
    lda(0xF5);
    WR8(OBJ->work_m[slot], cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(0x40);
    WR8(OBJ->work_e[slot], cpu.a);
    ldy(RD8(OBJ->start_arg[slot]));
    lda(RD8(OBJ->kind[cpu.y]));
    cmp(cpu.a, 0xAA);
    if (cpu.a == 0xAA) {
        lda(RD8(OBJ->work_e[cpu.y]));
        lda((uint8_t)(cpu.a ^ 0x80));
        WR8(OBJ->work_e[slot], cpu.a);
    } else {
        ldy(0x18);
        cmp(cpu.x, 0x18);
        if (cpu.x == 0x18) {
            ldy(0x24);
        }
        clear_slot_in_y(0xD44F);
        start_at_place(0xAA, 0xD454);
        lda(cpu.x);
        WR8(OBJ->start_arg[cpu.y], cpu.a);
        cmp(cpu.x, 0x18);
        if (cpu.x == 0x18) {
            lda(RD8(OBJ->x_hi[cpu.y]));
            lda((uint8_t)(cpu.a + 1));
            WR8(OBJ->x_hi[cpu.y], cpu.a);
        } else {
            lda(RD8(OBJ->x_hi[cpu.y]));
            lda((uint8_t)(cpu.a - 1));
            WR8(OBJ->x_hi[cpu.y], cpu.a);
        }
    }
    lda(0x0B);
    WR8(ZP->temp00, cpu.a);
    lda(cpu.x);
    cpu.y = cpu.a;
    cpu.y = (uint8_t)(cpu.y + 1);
    abi_nz(cpu.y);
    do {
        clear_slot_in_y(0xD476);
        start_at_place(0xAA, 0xD47B);
        lda(0x01);
        WR8(OBJ->work_d[cpu.y], cpu.a);
        lda(0x5C);
        WR8(OBJ->work_i[cpu.y], cpu.a);
        lda(cpu.y);
        lda((uint8_t)(cpu.a - 1));
        WR8(OBJ->work_f[cpu.y], cpu.a);
        cpu.y = (uint8_t)(cpu.y + 1);
        abi_nz(cpu.y);
        abi_nz(DEC8(ZP->temp00));
    } while ((cpu.p & P_Z) == 0);
    lda(0x03);
    WR8_IDX((uint16_t)(COL(OBJ->work_d) - 2), cpu.y, cpu.a);
    lda(0x02);
    WR8_IDX((uint16_t)(COL(OBJ->work_d) - 1), cpu.y, cpu.a);
}

void abi_StartRingByArg161F(void)
{
    StartRingByArg161F(cpu.x);
}

/*
 * @routine 088B:2E1 BouncingOrb088B
 * @run 70:B2E1
 * WHAT IT DOES: Bounces about the screen for OBJ_WORK_G counts, then (sound $54) stops and goes to state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BouncingOrb088B(uint8_t slot)
{
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        sound(0x2B, 0xB2EB);
        call_routine(0xB2EE, 0xB76A);
        call_routine(0xB2F1, 0xB0E8);
        random_a(0xB2F4);
        lda((uint8_t)(cpu.a & 0x7F));
        add_a(0x40, false);
        WR8(OBJ->work_g[slot], cpu.a);
        restart_animation(slot);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    ldy(0x06);
    call_routine(0xB30B, 0xAF65);
    lda(RD8(OBJ->work_j[slot]));
    lda((uint8_t)(cpu.a & 0x01));
    if (cpu.a == 0) {
        lda(RD8(OBJ->y_hi[slot]));
        if (cpu.a == 0) {
            lda(RD8(OBJ->y_lo[slot]));
            cmp(cpu.a, 0x90);
            if (cpu.a < 0x90) {
                lda(RD8(OBJ->work_g[slot]));
                if (cpu.a == 0) {
                    call_routine(0xB326, 0xB777);
                    sound(0x54, 0xB32B);
                    WR8(OBJ->vx_hi[slot], 0);
                    WR8(OBJ->vx_lo[slot], 0);
                    WR8(OBJ->vy_hi[slot], 0);
                    WR8(OBJ->vy_lo[slot], 0);
                    lda(0x02);
                    WR8(OBJ->state[slot], cpu.a);
                    return;
                }
                abi_nz(DEC8(OBJ->work_g[slot]));
            }
        }
    }
    move(slot, 0xB343);
    lda(RD8(OBJ->x_lo[slot]));
    cmp(cpu.a, 0x10);
    if (cpu.a < 0x10) {
        lda(0x10);
        WR8(OBJ->x_lo[slot], cpu.a);
        negate_exit_shim(NegateVelocityX(slot));
        return;
    }
    cmp(cpu.a, 0xF0);
    if (cpu.a >= 0xF0) {
        lda(0xEF);
        WR8(OBJ->x_lo[slot], cpu.a);
        negate_exit_shim(NegateVelocityX(slot));
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x10);
    if (cpu.a < 0x10) {
        lda(0x10);
        WR8(OBJ->y_lo[slot], cpu.a);
        negate_exit_shim(NegateVelocityY(slot));
        return;
    }
    cmp(cpu.a, 0xC0);
    if (cpu.a < 0xC0) {
        return;
    }
    lda(0xBE);
    WR8(OBJ->y_lo[slot], cpu.a);
    negate_exit_shim(NegateVelocityY(slot));
}

void abi_BouncingOrb088B(void)
{
    BouncingOrb088B(cpu.x);
}

/*
 * @routine 18DB:735 HopThenFall18DB
 * @run 70:B735
 * WHAT IT DOES: Faces and hops at the end of its list, falling to Y $78; at the next list's end goes back a state.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void HopThenFall18DB(uint8_t slot)
{
    call_routine(0xB738, 0xB6FE);
    call_routine(0xB73B, 0xB71B);
    lda(RD8(OBJ->substate[slot]));
    if (cpu.a == 0) {
        face_by_side(slot, COL(OBJ->facing_left), 0xB743);
        step_list(slot, 0xB7CE, true, 0xB753);
        if (!list_ended()) {
            return;
        }
        lda(RD8(OBJ->facing_left[slot]));
        word_index(cpu.a);
        lda(rd8((uint16_t)(0xB6F6 + cpu.y)));
        WR8(OBJ->vx_lo[slot], cpu.a);
        lda(rd8((uint16_t)(0xB6F7 + cpu.y)));
        WR8(OBJ->vx_hi[slot], cpu.a);
        lda(0xFB);
        WR8(OBJ->vy_hi[slot], cpu.a);
        lda(0x00);
        WR8(OBJ->vy_lo[slot], cpu.a);
        abi_nz(INC8(OBJ->substate[slot]));
        return;
    }
    step_list(slot, 0xB7D5, true, 0xB77F);
    if (list_ended()) {
        WR8(OBJ->vy_hi[slot], 0);
        WR8(OBJ->vy_lo[slot], 0);
        restart_animation(slot);
        lda(0x18);
        WR8(OBJ->work_e[slot], cpu.a);
        DEC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    call_routine(0xB784, 0xB7EE);
    lda(RD8(OBJ->vy_lo[slot]));
    add_a(0x1D, false);
    WR8(OBJ->vy_lo[slot], cpu.a);
    lda(RD8(OBJ->vy_hi[slot]));
    add_a(0x00, (cpu.p & P_C) != 0);
    WR8(OBJ->vy_hi[slot], cpu.a);
    move(slot, 0xB798);
    lda(RD8(OBJ->y_hi[slot]));
    if (cpu.a != 0) {
        return;
    }
    lda(RD8(OBJ->y_lo[slot]));
    cmp(cpu.a, 0x78);
    if (cpu.a < 0x78) {
        return;
    }
    lda(0x78);
    WR8(OBJ->y_lo[slot], cpu.a);
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_HopThenFall18DB(void)
{
    HopThenFall18DB(cpu.x);
}

/*
 * @routine 161E:1AD SwoopingBird161E
 * @run 71:C9AD
 * WHAT IT DOES: Flies in from the side nearer slot 0, bobbing by a cosine, showing the next frame pair while rising.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwoopingBird161E(uint8_t slot)
{
    lda(RD8(OBJ->state[slot]));
    if (cpu.a == 0) {
        load_record(slot, 0xC9B5);
        lda(RD8(OBJ->y_lo[0]));
        add_a(0x0C, false);
        WR8(OBJ->y_lo[slot], cpu.a);
        lda(RD8(OBJ->y_hi[0]));
        add_a(0x00, (cpu.p & P_C) != 0);
        WR8(OBJ->y_hi[slot], cpu.a);
        lda(RD8(OBJ->x_lo[0]));
        if ((cpu.p & P_N) != 0) {
            lda(0x01);
            WR8(OBJ->facing_left[slot], cpu.a);
            lda(0xFF);
            WR8(OBJ->x_hi[slot], cpu.a);
            lda(0xF0);
            WR8(OBJ->x_lo[slot], cpu.a);
            lda(0x01);
            WR8(OBJ->vx_hi[slot], cpu.a);
            lda(0x20);
            WR8(OBJ->vx_lo[slot], cpu.a);
        } else {
            lda(0x01);
            WR8(OBJ->x_hi[slot], cpu.a);
            lda(0x10);
            WR8(OBJ->x_lo[slot], cpu.a);
            lda(0xFE);
            WR8(OBJ->vx_hi[slot], cpu.a);
            lda(0xE0);
            WR8(OBJ->vx_lo[slot], cpu.a);
        }
        jsr_push(0xC9FD);
        distance_sum_exit_shim(PlayerDistanceSum(slot, (cpu.p & P_C) != 0));
        jsr_pop();
        lda((uint8_t)(cpu.a & 0x03));
        return;
    }
    step_list(slot, 0xCA52, false, 0xCA0D);
    if ((cpu.p & P_C) != 0) {
        lda(RD8(OBJ->vy_hi[slot]));
        if ((cpu.p & P_N) != 0) {
            lda(RD8(OBJ->frame[slot]));
            add_a(0x02, false);
            WR8(OBJ->frame[slot], cpu.a);
        }
    }
    move_x(slot, 0xCA20);
    lda(0x40);
    WR8(ZP->temp00, cpu.a);
    lda(0x02);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    jsr_push(0xCA2E);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vy_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vy_lo[slot], cpu.a);
    move_y(slot, 0xCA3B);
    lda(RD8(OBJ->work_f[slot]));
    word_index(cpu.a);
    lda(RD8(OBJ->work_e[slot]));
    add_a(0x80, false);
    WR8(OBJ->work_e[slot], cpu.a);
    lda(RD8(OBJ->work_d[slot]));
    add_a(0x02, (cpu.p & P_C) != 0);
    WR8(OBJ->work_d[slot], cpu.a);
}

void abi_SwoopingBird161E(void)
{
    SwoopingBird161E(cpu.x);
}

/*
 * @routine 0EBC:201 SwingingPlatform0EBC
 * @run 70:BA01
 * WHAT IT DOES: Swings at a cosine speed about its anchor (OBJ_WORK_M-N), snapping back to it at each end of the swing.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingingPlatform0EBC(uint8_t slot)
{
    lda(RD8(OBJ->start_arg[slot]));
    word_index(cpu.a);
    lda(rd8((uint16_t)(0xBAB6 + cpu.y)));
    WR8(ZP->temp00, cpu.a);
    lda(rd8((uint16_t)(0xBAB7 + cpu.y)));
    WR8(ZP->temp01, cpu.a);
    lda(RD8(OBJ->work_k[slot]));
    push8(cpu.y);
    jsr_push(0xBA17);
    scale_exit_shim(ScaleByCosine(cpu.a));
    jsr_pop();
    lda(rd8(zProduct2));
    WR8(OBJ->vx_hi[slot], cpu.a);
    lda(rd8(zProduct1));
    WR8(OBJ->vx_lo[slot], cpu.a);
    cpu.y = pull8();
    abi_nz(cpu.y);
    lda(RD8(OBJ->start_arg[slot]));
    if (cpu.a == 0) {
        lda(RD8(OBJ->work_l[slot]));
        add_a(rd8((uint16_t)(0xBABA + cpu.y)), false);
        WR8(OBJ->work_l[slot], cpu.a);
        lda(RD8(OBJ->work_k[slot]));
        add_a(rd8((uint16_t)(0xBABB + cpu.y)), (cpu.p & P_C) != 0);
        WR8(OBJ->work_k[slot], cpu.a);
        if ((cpu.p & P_C) == 0) {
            return;
        }
        WR8(OBJ->work_l[slot], 0);
        WR8(OBJ->work_k[slot], 0);
        WR8(OBJ->x_frac[slot], 0);
        lda(rd8(ScrollXLo));
        add_a(RD8(OBJ->x_lo[slot]), false);
        add_a((uint8_t)~RD8(OBJ->work_n[slot]), true);
        WR8(ZP->temp00, cpu.a);
        lda(rd8(ScrollXHiScreen));
        add_a(RD8(OBJ->x_hi[slot]), (cpu.p & P_C) != 0);
        add_a((uint8_t)~RD8(OBJ->work_m[slot]), (cpu.p & P_C) != 0);
        WR8(ZP->temp01, cpu.a);
        lda(RD8(ZP->temp00));
        lda((uint8_t)(cpu.a ^ 0xFF));
        lda((uint8_t)(cpu.a + 1));
        WR8(OBJ->vx_hi[slot], cpu.a);
        WR8(OBJ->vx_lo[slot], 0);
        return;
    }
    lda(RD8(OBJ->work_k[slot]));
    WR8(ZP->temp00, cpu.a);
    lda(RD8(OBJ->work_l[slot]));
    add_a(rd8((uint16_t)(0xBABA + cpu.y)), false);
    WR8(OBJ->work_l[slot], cpu.a);
    lda(RD8(OBJ->work_k[slot]));
    add_a(rd8((uint16_t)(0xBABB + cpu.y)), (cpu.p & P_C) != 0);
    WR8(OBJ->work_k[slot], cpu.a);
    if ((cpu.p & P_N) == 0) {
        return;
    }
    lda(RD8(ZP->temp00));
    if ((cpu.p & P_N) != 0) {
        return;
    }
    lda(0x80);
    WR8(OBJ->work_k[slot], cpu.a);
    WR8(OBJ->work_l[slot], 0);
    WR8(OBJ->x_frac[slot], 0);
    lda(rd8(ScrollXLo));
    add_a(RD8(OBJ->x_lo[slot]), false);
    add_a((uint8_t)~RD8(OBJ->work_n[slot]), true);
    WR8(ZP->temp00, cpu.a);
    lda(rd8(ScrollXHiScreen));
    add_a(RD8(OBJ->x_hi[slot]), (cpu.p & P_C) != 0);
    add_a((uint8_t)~RD8(OBJ->work_m[slot]), (cpu.p & P_C) != 0);
    WR8(ZP->temp01, cpu.a);
    lda(RD8(ZP->temp00));
    lda((uint8_t)(cpu.a ^ 0xFF));
    lda((uint8_t)(cpu.a + 1));
    WR8(OBJ->vx_hi[slot], cpu.a);
    WR8(OBJ->vx_lo[slot], 0);
}

void abi_SwingingPlatform0EBC(void)
{
    SwingingPlatform0EBC(cpu.x);
}
