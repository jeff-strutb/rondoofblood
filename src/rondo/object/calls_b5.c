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
#include "calls_b5.h"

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

static void step_list_tail_(uint8_t slot, uint16_t list)
{
    uint8_t y = 0;                              /* StepObjectFrames only returns through it */

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    (void)StepObjectFrames(slot, &y);
}

static uint8_t INC8_IDX_(uint16_t column, uint8_t slot)
{
    uint8_t value = (uint8_t)(RD8_IDX(column, slot) + 1);

    WR8_IDX(column, slot, value);
    return value;
}

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

static FrameStep step_list_at(uint8_t slot, uint8_t index, uint16_t table, uint8_t *exit_y, uint16_t ret)
{
    uint8_t byte;
    FrameStep step;

    index = (uint8_t)(index << 1);
    byte = rd8((uint16_t)(table + index));
    WR8(ZP->temp10, byte);
    byte = rd8((uint16_t)(table + 1 + index));
    WR8(ZP->temp11, byte);
    *exit_y = index;
    jsr_push(ret);
    step = StepObjectFrames(slot, exit_y);
    jsr_pop();
    return step;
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

static bool find_free_30(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    return found;
}

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
}

/*
 * @routine 10CC:202 LandBelow90OrFall10CC
 * @run 70:BA02
 * WHAT IT DOES: Low on the first screen lands with height 4; else falls and moves, C clear (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool LandBelow90OrFall10CC(uint8_t slot, uint8_t y)
{
    Mover mover;

    if (RD8(OBJ->y_hi[slot]) == 0 && RD8(OBJ->y_lo[slot]) >= 0x90) {
        jsr_push(0xBA13);
        mover = StopOnLanding(0x04, slot, y, false);
        jsr_pop();
        return mover_landed(mover);
    }
    gravity(slot, 0xBA17);
    move(slot, 0xBA1A);
    return false;
}

void abi_LandBelow90OrFall10CC(void)
{
    bool landed = LandBelow90OrFall10CC(cpu.x, cpu.y);

    abi_flag(P_C, landed);                      /* its callers branch on C */
}

/*
 * @routine 117B:34A ListByWorkEThenState1_117B
 * @run 70:B34A
 * WHAT IT DOES: Plays the list the table gives for OBJ_WORK_E; when it ends, state 1 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListByWorkEThenState1_117B(uint8_t slot)
{
    uint8_t y;

    if (step_list_at(slot, RD8(OBJ->work_e[slot]), 0xB364, &y, 0xB35C) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x01);
}

void abi_ListByWorkEThenState1_117B(void)
{
    ListByWorkEThenState1_117B(cpu.x);
}

/*
 * @routine 161B:71E BreakIntoFive161B
 * @run 70:B71E
 * WHAT IT DOES: Starts up to five kind $34 objects numbered 5 down at this place, then clears itself (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BreakIntoFive161B(uint8_t slot)
{
    uint8_t to, left;

    WR8(ZP->temp00, 0x05);
    do {
        if (!find_free_30(&to, 0xB725)) {
            break;
        }
        start_at_place(0x34, slot, to, 0xB72C);
        left = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], left);
    } while (DEC8(ZP->temp00) != 0);
    ClearObject(slot);
}

void abi_BreakIntoFive161B(void)
{
    BreakIntoFive161B(cpu.x);
}

/*
 * @routine 0E0C:4C5 LoadAndPop0E0C
 * @run 70:BCC5
 * WHAT IT DOES: Loads the record, moves up 40 dots at once, then rises at -6 with OBJ_WORK_E 40 (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAndPop0E0C(uint8_t slot)
{
    load_record(slot, 0xBCC8);
    WR8(OBJ->vy_hi[slot], 0xD8);
    move_y(slot, 0xBCD0);
    WR8(OBJ->work_e[slot], 0x28);
    WR8(OBJ->vy_hi[slot], 0xFA);
    WR8(OBJ->vy_lo[slot], 0x00);
}

void abi_LoadAndPop0E0C(void)
{
    LoadAndPop0E0C(cpu.x);
}

/*
 * @routine 13FB:48C SpawnAtStep18_13FB
 * @run 70:B48C
 * WHAT IT DOES: At animation step $12 runs on into SpawnOddFramesAnswer13FB, else leaves C clear (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool SpawnAtStep18_13FB(uint8_t slot, uint8_t *y)
{
    if (RD8(OBJ->anim_step[slot]) != 0x12) {
        return false;
    }
    return SpawnOddFramesAnswer13FB(slot, y);
}

void abi_SpawnAtStep18_13FB(void)
{
    uint8_t y = cpu.y;
    bool spawned = SpawnAtStep18_13FB(cpu.x, &y);

    cpu.y = y;
    abi_flag(P_C, spawned);
}

/*
 * @routine 13FC:4FA KnockAwayWhenHit13FC
 * @run 70:BCFA
 * WHAT IT DOES: A hit of 5 or more: OBJ_WORK_D the angle away from the player, OBJ_WORK_E 2, OBJ_WORK_F $80 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void KnockAwayWhenHit13FC(uint8_t slot)
{
    AngleExit angle;

    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    jsr_push(0xBD04);
    angle = AngleToPlayer(slot);
    jsr_pop();
    WR8(OBJ->work_d[slot], (uint8_t)(angle.a + 0x80));
    WR8(OBJ->work_e[slot], 0x02);
    WR8(OBJ->work_f[slot], 0x80);
}

void abi_KnockAwayWhenHit13FC(void)
{
    KnockAwayWhenHit13FC(cpu.x);
}

/*
 * @routine 13FD:144 LoadAndToss13FD
 * @run 71:C144
 * WHAT IT DOES: Loads the record, jumps 12 dots right and rises at -1.5 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAndToss13FD(uint8_t slot)
{
    load_record(slot, 0xC147);
    WR8(OBJ->start_arg[slot], 0x01);
    WR8(OBJ->vx_hi[slot], 0x0C);
    move_x(slot, 0xC154);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vy_lo[slot], 0x80);
}

void abi_LoadAndToss13FD(void)
{
    LoadAndToss13FD(cpu.x);
}

/*
 * @routine 18DB:4AF MoveThenStartFour18DB
 * @run 70:B4AF
 * WHAT IT DOES: Moves while OBJ_WORK_E counts; then starts kind $2F objects in slots $11 to $14 (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveThenStartFour18DB(uint8_t slot)
{
    uint8_t object = 0x11;

    move_x(slot, 0xB4B2);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    do {
        clear_slot(object, 0xB4BC);
        start_at_place(0x2F, slot, object, 0xB4C1);
        object++;
    } while (object < 0x15);
    (void)INC8(OBJ->substate[slot]);
}

void abi_MoveThenStartFour18DB(void)
{
    MoveThenStartFour18DB(cpu.x);
}

/*
 * @routine 09EB:3D6 SoundAtCount09EB
 * @run 70:B3D6
 * WHAT IT DOES: Sound $A3 each time OBJ_WORK_I reaches OBJ_WORK_L, which then moves on by $40 (secret stage 05's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundAtCount09EB(uint8_t slot, uint8_t y)
{
    uint8_t count;

    if (RD8(OBJ->work_l[slot]) == 0) {
        return;
    }
    count = RD8(OBJ->work_i[slot]);
    if (count < RD8(OBJ->work_l[slot])) {
        return;
    }
    sound(0xA3, slot, y, 0xB3E8);
    count = RD8(OBJ->work_l[slot]);
    WR8(OBJ->work_l[slot], (uint8_t)(count + 0x40));
}

void abi_SoundAtCount09EB(void)
{
    SoundAtCount09EB(cpu.x, cpu.y);
}

/*
 * @routine 09EB:449 SoundA0AndSink09EB
 * @run 70:B449
 * WHAT IT DOES: Sound $A0, the hit box off, sinking half a dot, raster effect $0B from line $C0, substate on (secret stage 05's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundA0AndSink09EB(uint8_t slot, uint8_t y)
{
    sound(0xA0, slot, y, 0xB44E);
    WR8(OBJ->hitbox_on[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(ZP->raster_effect, 0x0B);
    WR8(ZP->raster_arg, 0xC0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SoundA0AndSink09EB(void)
{
    SoundA0AndSink09EB(cpu.x, cpu.y);
}

/*
 * @routine 0B4C:2E1 ListThenState5When0B4C
 * @run 70:BAE1
 * WHAT IT DOES: Plays the list at $BAFD; when $B77C leaves C set, the animation restarted and state 5 (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenState5When0B4C(uint8_t slot, uint8_t y)
{
    FrameStep step;

    WR8(ZP->temp11, 0xBA);
    WR8(ZP->temp10, 0xFD);
    jsr_push(0xBAEC);
    step = StepObjectFrames(slot, &y);
    jsr_pop();
    abi_flag(P_C, step == FRAME_CHANGED);        /* the step's C goes into the fall's terrain probe */
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xBAEF, 0xB77C);                /* the resident test answers in C */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    restart_animation(slot);
    WR8(OBJ->state[slot], 0x05);
}

void abi_ListThenState5When0B4C(void)
{
    ListThenState5When0B4C(cpu.x, cpu.y);
}

/*
 * @routine 0E0C:2E0 ListThenHover0E0C
 * @run 70:BAE0
 * WHAT IT DOES: Plays the list at $BAFC; when it ends, OBJ_WORK_E 23, no Y speed, state on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenHover0E0C(uint8_t slot)
{
    if (step_list(slot, 0xBAFC, true, 0xBAEB) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x17);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->state[slot]);
}

void abi_ListThenHover0E0C(void)
{
    ListThenHover0E0C(cpu.x);
}

/*
 * @routine 0EBD:619 ListCountThenNext0EBD
 * @run 71:C619
 * WHAT IT DOES: Plays the list at $C56E while OBJ_WORK_D counts; at zero this state, and with a start argument the next slot's, count on (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListCountThenNext0EBD(uint8_t slot)
{
    (void)step_list(slot, 0xC56E, true, 0xC624);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
    if (RD8(OBJ->start_arg[slot]) == 0) {
        return;
    }
    (void)INC8_IDX_(COL(OBJ->state) + 1, slot);
}

void abi_ListCountThenNext0EBD(void)
{
    ListCountThenNext0EBD(cpu.x);
}

/*
 * @routine 101B:4D4 LoadAndWait101B
 * @run 70:B4D4
 * WHAT IT DOES: Loads the record, facing left, no hit box, bit 6 of OBJ_LOOP_FLAGS off, state 4 (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAndWait101B(uint8_t slot)
{
    uint8_t flags;

    load_record(slot, 0xB4D7);
    WR8(OBJ->facing_left[slot], 0x01);
    WR8(OBJ->hitbox_on[slot], 0);
    flags = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(flags & 0xBF));
    WR8(OBJ->state[slot], 0x04);
    WR8(OBJ->substate[slot], 0);
}

void abi_LoadAndWait101B(void)
{
    LoadAndWait101B(cpu.x);
}

/*
 * @routine 101E:6B4 LoadAtRandomTop101E
 * @run 71:CEB4
 * WHAT IT DOES: Loads the record and puts the object above the screen at a random X (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAtRandomTop101E(uint8_t slot)
{
    RandomResult r;

    load_record(slot, 0xCEB7);
    WR8(OBJ->x_hi[slot], 0);
    r = random_(0xCEBD);
    WR8(OBJ->x_lo[slot], (uint8_t)((r.value & 0x7F) + 0xC0));
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->y_lo[slot], 0xF0);
}

void abi_LoadAtRandomTop101E(void)
{
    LoadAtRandomTop101E(cpu.x);
}

/*
 * @routine 1020:047 StartCopyOfWorks1020_047
 * @run 71:D847
 * WHAT IT DOES: Starts a kind $B3 object in a free slot with this object's work_f and work_e; zTemp00 counted.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartCopyOfWorks1020_047(uint8_t slot)
{
    uint8_t to, value;

    if (!find_free_30(&to, 0xD84A)) {
        return;
    }
    clear_slot(to, 0xD84F);
    start_at_place(0xB3, slot, to, 0xD854);
    value = RD8(OBJ->work_f[slot]);
    WR8(OBJ->work_g[to], value);
    value = RD8(OBJ->work_e[slot]);
    WR8(OBJ->work_h[to], value);
    (void)INC8(ZP->temp00);
}

void abi_StartCopyOfWorks1020_047(void)
{
    StartCopyOfWorks1020_047(cpu.x);
}

/*
 * @routine 10CD:3D9 StartCopyOfWorks10CD_3D9
 * @run 71:C3D9
 * WHAT IT DOES: Starts a kind $A4 object in a free slot with this object's work_f and start_arg; zTemp00 counted.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartCopyOfWorks10CD_3D9(uint8_t slot)
{
    uint8_t to, value;

    if (!find_free_30(&to, 0xC3DC)) {
        return;
    }
    clear_slot(to, 0xC3E1);
    start_at_place(0xA4, slot, to, 0xC3E6);
    value = RD8(OBJ->work_f[slot]);
    WR8(OBJ->work_g[to], value);
    value = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->facing_left[to], value);
    (void)INC8(ZP->temp00);
}

void abi_StartCopyOfWorks10CD_3D9(void)
{
    StartCopyOfWorks10CD_3D9(cpu.x);
}

/*
 * @routine 117E:06C SpeedByWorkEAndMove117E
 * @run 71:C86C
 * WHAT IT DOES: The speeds the table gives for OBJ_WORK_E, X reversed when facing left, then a move (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpeedByWorkEAndMove117E(uint8_t slot)
{
    uint8_t entry, speed;

    entry = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
    speed = rd8((uint16_t)(0xC888 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xC889 + entry));
    WR8(OBJ->vy_hi[slot], speed);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        jsr_push(0xC885);
        (void)NegateVelocityX(slot);
        jsr_pop();
    }
    (void)ApplyVelocity(slot);
}

void abi_SpeedByWorkEAndMove117E(void)
{
    SpeedByWorkEAndMove117E(cpu.x);
}

/*
 * @routine 12DA:7BC SoundScriptEvery180_12DA
 * @run 70:AFBC
 * WHAT IT DOES: Counts OBJ_WORK_D; at zero sound $47, script $87, the count 180 and the state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundScriptEvery180_12DA(uint8_t slot, uint8_t y)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    sound(0x47, slot, y, 0xAFC6);
    script_kept_x(slot, 0x87, 0x05, 0xAFCE);
    WR8(OBJ->work_d[slot], 0xB4);
    (void)INC8(OBJ->state[slot]);
}

void abi_SoundScriptEvery180_12DA(void)
{
    SoundScriptEvery180_12DA(cpu.x, cpu.y);
}

/*
 * @routine 13FB:384 LoadAboveAndScript13FB
 * @run 70:B384
 * WHAT IT DOES: Loads the record above the screen, OBJ_WORK_G $80, script $90 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadAboveAndScript13FB(uint8_t slot)
{
    load_record(slot, 0xB387);
    WR8(OBJ->y_hi[slot], 0xFF);
    WR8(OBJ->y_lo[slot], 0xC0);
    WR8(OBJ->work_g[slot], 0x80);
    script_kept_x(slot, 0x90, 0x04, 0xB39E);
}

void abi_LoadAboveAndScript13FB(void)
{
    LoadAboveAndScript13FB(cpu.x);
}

/*
 * @routine 09EC:25F FallThenClearOffScreen09EC
 * @run 70:BA5F
 * WHAT IT DOES: Gravity of $18, a move, cleared once off the first screen along Y (secret stage 05's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenClearOffScreen09EC(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    value = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(value, 0x18, false);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    move(slot, 0xBA73);
    if (RD8(OBJ->y_hi[slot]) != 0) {
        ClearObject(slot);
    }
}

void abi_FallThenClearOffScreen09EC(void)
{
    FallThenClearOffScreen09EC(cpu.x);
}

/*
 * @routine 0CAD:00D ListByWorkDThenSlot16_0CAD
 * @run 71:C00D
 * WHAT IT DOES: Plays the list for OBJ_WORK_D; once slot $10 is in substate 4 the state counts on (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListByWorkDThenSlot16_0CAD(uint8_t slot)
{
    uint8_t y;

    (void)step_list_at(slot, RD8(OBJ->work_d[slot]), 0xC02A, &y, 0xC01F);
    if (RD8(OBJ->substate[0x10]) != 0x04) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_ListByWorkDThenSlot16_0CAD(void)
{
    ListByWorkDThenSlot16_0CAD(cpu.x);
}

/*
 * @routine 0E0B:718 ListChannelThenSlot80_0E0B
 * @run 70:B718
 * WHAT IT DOES: List channel $84; substate 3 while slot $50 is taken, else sound $CF and substate on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListChannelThenSlot80_0E0B(uint8_t slot, uint8_t y)
{
    push8(slot);
    jsr_push(0xB720);
    (void)StartListChannelKind2(0x84, 0x05);
    jsr_pop();
    (void)pull8();
    if (RD8(OBJ->kind[0x50]) != 0) {
        WR8(OBJ->substate[slot], 0x03);
        return;
    }
    sound(0xCF, slot, y, 0xB731);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListChannelThenSlot80_0E0B(void)
{
    ListChannelThenSlot80_0E0B(cpu.x, cpu.y);
}

/*
 * @routine 0EBD:191 LoadSetBoxAndList0EBD
 * @run 71:C191
 * WHAT IT DOES: Loads the record, sprite set 4, a narrow hit box, and plays the list at $C223 (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSetBoxAndList0EBD(uint8_t slot)
{
    load_record(slot, 0xC194);
    WR8(OBJ->sprite_set[slot], 0x04);
    WR8(OBJ->hitbox_half_w[slot], 0x04);
    WR8(OBJ->hitbox_half_h[slot], 0x0F);
    step_list_tail_(slot, 0xC223);
}

void abi_LoadSetBoxAndList0EBD(void)
{
    LoadSetBoxAndList0EBD(cpu.x);
}

/*
 * @routine 101D:6D6 BurstThenClearPair101D
 * @run 71:C6D6
 * WHAT IT DOES: Counts OBJ_WORK_G; then kind $BF objects in slots $20 to $31 and this object and the next cleared (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void BurstThenClearPair101D(uint8_t slot)
{
    uint8_t object = 0x20;

    if (DEC8(OBJ->work_g[slot]) != 0) {
        return;
    }
    do {
        clear_slot(object, 0xC6E0);
        start_at_place(0xBF, slot, object, 0xC6E5);
        object++;
    } while (object < 0x32);
    jsr_push(0xC6ED);
    ClearObject(slot);
    jsr_pop();
    jsr_push(0xC6F1);
    ClearObject((uint8_t)(slot + 1));
    jsr_pop();
}

void abi_BurstThenClearPair101D(void)
{
    BurstThenClearPair101D(cpu.x);
}

/*
 * @routine 101F:721 StartInNextThree101F
 * @run 71:D721
 * WHAT IT DOES: Starts a kind $B7 object in the first empty of the next three slots; zTemp00 counted (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartInNextThree101F(uint8_t slot)
{
    uint8_t to = (uint8_t)(slot + 1);

    WR8(ZP->temp01, 0x03);
    while (RD8(OBJ->kind[to]) != 0) {
        to++;
        if (DEC8(ZP->temp01) == 0) {
            return;
        }
    }
    clear_slot(to, 0xD736);
    start_at_place(0xB7, slot, to, 0xD73B);
    (void)INC8(ZP->temp00);
}

void abi_StartInNextThree101F(void)
{
    StartInNextThree101F(cpu.x);
}

/*
 * @routine 12DB:746 ListThenBox12DB
 * @run 70:B746
 * WHAT IT DOES: Plays the list at $B763; when it ends, a wide low hit box and state 2 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenBox12DB(uint8_t slot)
{
    if (step_list(slot, 0xB763, true, 0xB751) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->hitbox_half_w[slot], 0x1C);
    WR8(OBJ->hitbox_half_h[slot], 0x10);
    WR8(OBJ->state[slot], 0x02);
}

void abi_ListThenBox12DB(void)
{
    ListThenBox12DB(cpu.x);
}

/*
 * @routine 13FD:3D5 SwingAndCountWord13FD
 * @run 71:C3D5
 * WHAT IT DOES: Swings (the routine at $C3F2) and counts the word OBJ_WORK_D-E down; at zero the state on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingAndCountWord13FD(uint8_t slot)
{
    uint8_t value;
    Sum sum;

    cpu.x = slot;
    call_routine(0xC3D8, 0xC3F2);                /* the resident swing */
    value = RD8(OBJ->work_e[slot]);
    sum = sub_bytes(value, 0x01, true);
    WR8(OBJ->work_e[slot], sum.value);
    value = RD8(OBJ->work_d[slot]);
    sum = sub_bytes(value, 0x00, sum.carry);
    WR8(OBJ->work_d[slot], sum.value);
    if ((uint8_t)(sum.value | RD8(OBJ->work_e[slot])) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_SwingAndCountWord13FD(void)
{
    SwingAndCountWord13FD(cpu.x);
}

/*
 * @routine 0EBE:15E FrameByRiseThenLand0EBE
 * @run 71:C95E
 * WHAT IT DOES: A rising or falling frame; on landing state 3 (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FrameByRiseThenLand0EBE(uint8_t slot)
{
    uint8_t index, frame;
    Mover mover;

    index = (uint8_t)(RD8(OBJ->vy_hi[slot]) >> 7);   /* two ROLs and AND #1: bit 7 */
    frame = rd8((uint16_t)(0xC97C + index));
    WR8(OBJ->frame[slot], frame);
    jsr_push(0xC971);
    mover = StopOnLanding(0x06, slot, index, false);
    jsr_pop();
    if (!mover_landed(mover)) {
        return;
    }
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_FrameByRiseThenLand0EBE(void)
{
    FrameByRiseThenLand0EBE(cpu.x);
}

/*
 * @routine 117F:459 ListThenProbe117F
 * @run 71:D459
 * WHAT IT DOES: Plays the list at $D479; on a new frame, the X speed by OBJ_WORK_F, running on into ProbeHeightCall117F_46F (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenProbe117F(uint8_t slot)
{
    uint8_t index, speed;

    if (step_list(slot, 0xD479, true, 0xD464) != FRAME_CHANGED) {
        return;
    }
    index = RD8(OBJ->work_f[slot]);
    speed = rd8((uint16_t)(0xD477 + index));
    WR8(OBJ->vx_hi[slot], speed);
    cpu.y = index;                               /* the resident probe sees it */
    ProbeHeightCall117F_46F(slot);
}

void abi_ListThenProbe117F(void)
{
    ListThenProbe117F(cpu.x);
}

/*
 * @routine 117F:4DA NextOfCycle117F_4DA
 * @run 71:D4DA
 * WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_H), the animation restarted.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextOfCycle117F_4DA(uint8_t slot)
{
    RandomResult r;
    uint8_t index, substate;

    restart_animation(slot);
    r = random_(0xD4E3);
    WR8(OBJ->work_k[slot], (uint8_t)(r.value & 0x03));
    index = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x07);
    substate = rd8((uint16_t)(0xD4F8 + index));
    WR8(OBJ->substate[slot], substate);
    (void)INC8(OBJ->work_h[slot]);
}

void abi_NextOfCycle117F_4DA(void)
{
    NextOfCycle117F_4DA(cpu.x);
}

/*
 * @routine 12DD:552 NextOfCycle12DD_552
 * @run 71:C552
 * WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_H), the animation restarted.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextOfCycle12DD_552(uint8_t slot)
{
    SideResult side;
    uint8_t index, substate;

    jsr_push(0xC555);
    side = SideOfPlayer(slot);
    jsr_pop();
    WR8(OBJ->facing_left[slot], (uint8_t)(side.sides & 0x01));
    restart_animation(slot);
    index = (uint8_t)(RD8(OBJ->work_h[slot]) & 0x07);
    substate = rd8((uint16_t)(0xC570 + index));
    WR8(OBJ->substate[slot], substate);
    (void)INC8(OBJ->work_h[slot]);
}

void abi_NextOfCycle12DD_552(void)
{
    NextOfCycle12DD_552(cpu.x);
}

/*
 * @routine 12DE:62A DissolveThenWait12DE
 * @run 71:CE2A
 * WHAT IT DOES: Dissolves patterns 0 to 3 while OBJ_WORK_G counts; then the count 128, substate on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveThenWait12DE(uint8_t slot)
{
    dissolve_step(slot, 0x00, 0x04, 0xCE37, 0xCE5E);
    if (DEC8(OBJ->work_g[slot]) != 0) {
        return;
    }
    WR8(OBJ->work_g[slot], 0x80);
    WR8(OBJ->work_l[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_DissolveThenWait12DE(void)
{
    DissolveThenWait12DE(cpu.x);
}

/*
 * @routine 16CB:686 DissolveThenBecome29_16CB
 * @run 70:B686
 * WHAT IT DOES: Dissolves patterns 0 to 9 while OBJ_WORK_D counts; then the slot becomes kind $29 (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveThenBecome29_16CB(uint8_t slot)
{
    dissolve_step(slot, 0x00, 0x0A, 0xB693, 0xB6A4);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    jsr_push(0xB69B);
    ClearObject(slot);
    jsr_pop();
    WR8(OBJ->kind[slot], 0x29);
    WR8(OBJ->state[slot], 0);
}

void abi_DissolveThenBecome29_16CB(void)
{
    DissolveThenBecome29_16CB(cpu.x);
}

/*
 * @routine 18DC:172 StartKind2DAt48_18DC
 * @run 70:B972
 * WHAT IT DOES: Once slot $33 is empty, a kind $2D object in slot $30, OBJ_WORK_E 56, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartKind2DAt48_18DC(uint8_t slot)
{
    uint8_t facing;

    if (RD8(OBJ->kind[0x33]) != 0) {
        return;
    }
    clear_slot(0x30, 0xB97C);
    start_at_place(0x2D, slot, 0x30, 0xB981);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x30], facing);
    WR8(OBJ->work_e[slot], 0x38);
    (void)INC8(OBJ->substate[slot]);
}

void abi_StartKind2DAt48_18DC(void)
{
    StartKind2DAt48_18DC(cpu.x);
}

/*
 * @routine 0EC0:386 ListThenBurstOnRow0EC0
 * @run 71:DB86
 * WHAT IT DOES: Plays the list at $DB5D, runs $D7B5 on the $Dx row, falls and moves (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenBurstOnRow0EC0(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xDB5D, false, &y, 0xDB91);
    if ((RD8(OBJ->y_lo[slot]) & 0xF0) == 0xD0) {
        cpu.x = slot;
        cpu.y = y;                               /* the debris keeps it */
        call_routine(0xDB9D, 0xD7B5);
    }
    jsr_push(0xDBA0);
    (void)ApplyGravityUnlimited(slot);
    jsr_pop();
    (void)ApplyVelocity(slot);
}

void abi_ListThenBurstOnRow0EC0(void)
{
    ListThenBurstOnRow0EC0(cpu.x, cpu.y);
}
