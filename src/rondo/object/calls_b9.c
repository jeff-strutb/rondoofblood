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
#include "calls_b9.h"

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

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
    jsr_pop();
}

static void load_record_tail_(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    (void)LoadObjectRecord(slot, &nz, &carry);
}

/* BNE after StepObjectFrames: true when the list ended. */
static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}
static void clear_this(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    ClearObject(slot);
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

static void record_event(uint8_t slot, uint16_t ret)
{
    uint8_t stored, event, byte;

    jsr_push(ret);
    (void)RecordObjectEvent(slot, &stored, &event, &byte);
    jsr_pop();
}

static PlayerDistance near_x(uint8_t slot, uint16_t ret)
{
    PlayerDistance d;

    jsr_push(ret);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    return d;
}

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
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

static RandomResult random_(uint16_t ret)
{
    RandomResult r;

    jsr_push(ret);
    r = NextRandom();
    jsr_pop();
    return r;
}

static void negate_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)NegateVelocityX(slot);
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

static void velocity_from_angle(uint8_t angle, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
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

/*
 * @routine 117F:23E LoadOrAimFromPrevious117F
 * @run 71:D23E
 * WHAT IT DOES: In state 0 loads the record; later keeps the previous slot's place and attribute and shows the frame aiming at the player.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadOrAimFromPrevious117F(uint8_t slot)
{
    AngleExit angle;
    uint8_t attr;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    attr = RD8_IDX((uint16_t)(COL(OBJ->sprite_attr) - 1), slot);
    WR8(OBJ->sprite_attr[slot], attr);
    jsr_push(0xD253);
    (void)CopyObjectPlace((uint8_t)(slot - 1), slot);   /* SXY around it */
    jsr_pop();
    angle = aim_at_player(slot, 0xD257);
    WR8(OBJ->frame[slot], (uint8_t)((uint8_t)((uint8_t)(angle.a + 0x10) >> 5) + 0x75));
}

void abi_LoadOrAimFromPrevious117F(void)
{
    LoadOrAimFromPrevious117F(cpu.x);
}

/*
 * @routine 161F:269 RiseWithRoute161F
 * @run 71:D269
 * WHAT IT DOES: Loads; once zField8C is set rises two dots a frame until Y low passes $80 and is cleared (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseWithRoute161F(uint8_t slot)
{
    uint8_t state = RD8(OBJ->state[slot]);

    if (state == 0) {
        load_record(slot, 0xD271);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x44);
        return;
    }
    if (state == 1) {
        if (RD8(ZP->field8c) == 0) {
            return;
        }
        (void)INC8(OBJ->state[slot]);
        return;
    }
    (void)DEC8(OBJ->y_lo[slot]);
    if ((DEC8(OBJ->y_lo[slot]) & 0x80) == 0) {
        return;
    }
    ClearObject(slot);
}

void abi_RiseWithRoute161F(void)
{
    RiseWithRoute161F(cpu.x);
}

/*
 * @routine 0EBD:502 WalkListThenState0EBD
 * @run 71:C502
 * WHAT IT DOES: Walks playing the list at $C52D; OBJ_WORK_G 1 means state 3, bit 7 a random state step (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WalkListThenState0EBD(uint8_t slot)
{
    RandomResult r;

    move_x(slot, 0xC505);
    (void)step_list(slot, 0xC52D, true, 0xC510);
    if (RD8(OBJ->work_g[slot]) == 0x01) {
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if ((RD8(OBJ->work_g[slot]) & 0x80) == 0) {
        return;
    }
    r = random_(0xC51F);
    if ((r.value & 0x7F) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_WalkListThenState0EBD(void)
{
    WalkListThenState0EBD(cpu.x);
}

/*
 * @routine 101C:620 ArenaLimits101C
 * @run 70:BE20
 * WHAT IT DOES: Holds the scroll at screen 6 until slots $18, $1A and $1C are empty, then frees it to screen 8 (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ArenaLimits101C(uint8_t slot)
{
    uint8_t kinds;

    if (RD8(OBJ->state[slot]) == 0) {
        if (rd8(ScrollXHiScreen) != 0x06) {
            return;
        }
        wr8(ScrollXMinHi, 0x06);
        (void)INC8(OBJ->state[slot]);
        return;
    }
    kinds = RD8(OBJ->kind[0x18]);
    kinds = (uint8_t)(kinds | RD8(OBJ->kind[0x1A]));
    kinds = (uint8_t)(kinds | RD8(OBJ->kind[0x1C]));
    if (kinds != 0) {
        return;
    }
    wr8(ScrollXMaxHi, 0x08);
    record_event(slot, 0xBE48);
    ClearObject(slot);
}

void abi_ArenaLimits101C(void)
{
    ArenaLimits101C(cpu.x);
}

/*
 * @routine 101D:2DF ShootAtFrameAB_101D
 * @run 71:C2DF
 * WHAT IT DOES: Plays the list at $C30A; at frame $AB sound $27 and a kind $BA object in the next slot (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ShootAtFrameAB_101D(uint8_t slot, uint8_t y)
{
    uint8_t next, facing;

    if (step_list_both(slot, 0xC30A, true, &y, 0xC2EA) != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0xAB) {
        return;
    }
    sound(0x27, slot, y, 0xC2F8);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xC2FE);
    start_at_place(0xBA, slot, next, 0xC303);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[next], facing);
}

void abi_ShootAtFrameAB_101D(void)
{
    ShootAtFrameAB_101D(cpu.x, cpu.y);
}

/*
 * @routine 101E:0F0 LandThenWake101E
 * @run 71:C8F0
 * WHAT IT DOES: Falls playing the list at $C91B; once hit or the player within $70 dots, hit-tested and the state on (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenWake101E(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xC91B, true, &y, 0xC8FB);
    jsr_push(0xC900);
    (void)StopOnLanding(0x08, slot, y, false);
    jsr_pop();
    if (RD8(OBJ->hit_taken[slot]) == 0) {
        if (near_x(slot, 0xC908).distance >= 0x70) {
            return;
        }
    }
    restart_animation(slot);
    WR8(OBJ->hitbox_on[slot], 0x02);
    (void)INC8(OBJ->state[slot]);
}

void abi_LandThenWake101E(void)
{
    LandThenWake101E(cpu.x, cpu.y);
}

/*
 * @routine 12DC:331 ParryWhenHit12DC
 * @run 70:BB31
 * WHAT IT DOES: In states 2 and 3 a hit of 5 or more: sound $78, turn to the player, state 5 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ParryWhenHit12DC(uint8_t slot, uint8_t y)
{
    uint8_t state, side;

    if (RD8(OBJ->hit_taken[slot]) < 0x05) {
        return;
    }
    state = RD8(OBJ->state[slot]);
    if (state != 0x02 && state != 0x03) {
        return;
    }
    sound(0x78, slot, y, 0xBB48);
    side = side_bit(slot, 0xBB4B);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->state[slot], 0x05);
    restart_animation(slot);
}

void abi_ParryWhenHit12DC(void)
{
    ParryWhenHit12DC(cpu.x, cpu.y);
}

/*
 * @routine 13FC:422 ListThenHitTest13FC
 * @run 70:BC22
 * WHAT IT DOES: Plays the list at $BC4D; then hit-tested with fresh work bytes, substate on (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenHitTest13FC(uint8_t slot)
{
    if (step_list(slot, 0xBC4D, true, 0xBC2D) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->work_c[slot], 0x12);
    WR8(OBJ->work_e[slot], 0);
    WR8(OBJ->work_f[slot], 0);
    WR8(OBJ->work_h[slot], 0x01);
    WR8(OBJ->work_i[slot], 0x00);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenHitTest13FC(void)
{
    ListThenHitTest13FC(cpu.x);
}

/*
 * @routine 16CC:204 ListSpawnWhileCount16CC
 * @run 70:BA04
 * WHAT IT DOES: Plays the list at $B9EA starting a kind $26 object every eighth count of OBJ_WORK_D; then stops, substate on (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpawnWhileCount16CC(uint8_t slot)
{
    uint8_t to;

    (void)step_list(slot, 0xB9EA, true, 0xBA0F);
    if ((RD8(OBJ->work_d[slot]) & 0x07) == 0 && find_free_30(&to, 0xBA19)) {
        start_at_place(0x26, slot, to, 0xBA20);
    }
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListSpawnWhileCount16CC(void)
{
    ListSpawnWhileCount16CC(cpu.x);
}

/*
 * @routine 0CAC:1E1 FallThenBecome2E_0CAC
 * @run 70:B9E1
 * WHAT IT DOES: Falls playing the list at $BA0D; five screens down becomes kind $2E and clears slot $11 (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenBecome2E_0CAC(uint8_t slot)
{
    (void)step_list(slot, 0xBA0D, true, 0xB9EC);
    cpu.x = slot;
    call_routine(0xB9EF, 0xBA1E);                /* the resident spawn with its sound */
    gravity(slot, 0xB9F2);
    move_y(slot, 0xB9F5);
    if (RD8(OBJ->y_hi[slot]) < 0x05) {
        return;
    }
    clear_this(slot, 0xB9FF);
    WR8(OBJ->kind[slot], 0x2E);
    WR8(OBJ->state[slot], 0);
    clear_slot(0x11, 0xBA0C);
}

void abi_FallThenBecome2E_0CAC(void)
{
    FallThenBecome2E_0CAC(cpu.x);
}

/*
 * @routine 0CAD:03A CircleFromCentre0CAD
 * @run 71:C03A
 * WHAT IT DOES: Spirals in from the screen's centre: a place at angle OBJ_WORK_E, radius OBJ_WORK_G, until the radius is gone.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CircleFromCentre0CAD(uint8_t slot)
{
    uint8_t value;

    WR8(OBJ->x_hi[slot], 0);
    WR8(OBJ->x_lo[slot], 0x80);
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->y_lo[slot], 0x70);
    WR8(ZP->temp00, 0);
    value = RD8(OBJ->work_g[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_e[slot]);
    velocity_from_angle(value, slot, 0xC057);
    move(slot, 0xC05A);
    (void)INC8(OBJ->work_e[slot]);
    if (DEC8(OBJ->work_g[slot]) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_CircleFromCentre0CAD(void)
{
    CircleFromCentre0CAD(cpu.x);
}

/*
 * @routine 0EBF:25D SpeedRowByWorkI0EBF
 * @run 71:D25D
 * WHAT IT DOES: The speeds of row OBJ_WORK_I, OBJ_WORK_E counted, X reversed toward the player (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpeedRowByWorkI0EBF(uint8_t slot)
{
    uint8_t entry, speed;

    entry = (uint8_t)(RD8(OBJ->work_i[slot]) << 2);
    speed = rd8((uint16_t)(0xD28A + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xD289 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    speed = rd8((uint16_t)(0xD28C + entry));
    WR8(OBJ->vy_hi[slot], speed);
    speed = rd8((uint16_t)(0xD28B + entry));
    WR8(OBJ->vy_lo[slot], speed);
    (void)INC8(OBJ->work_e[slot]);
    if (side_bit(slot, 0xD281) == 0) {
        return;
    }
    (void)NegateVelocityX(slot);
}

void abi_SpeedRowByWorkI0EBF(void)
{
    SpeedRowByWorkI0EBF(cpu.x);
}

/*
 * @routine 10CD:09A SpiralThenSound10CD
 * @run 71:C09A
 * WHAT IT DOES: Moves at angle OBJ_WORK_D while OBJ_WORK_G counts; then sound $1D on screen, else cleared (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpiralThenSound10CD(uint8_t slot, uint8_t y)
{
    uint8_t value;

    value = RD8(OBJ->work_f[slot]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->work_e[slot]);
    WR8(ZP->temp01, value);
    value = RD8(OBJ->work_d[slot]);
    velocity_from_angle(value, slot, 0xC0AA);
    move(slot, 0xC0AD);
    if (DEC8(OBJ->work_g[slot]) != 0) {
        return;
    }
    value = RD8(OBJ->x_hi[slot]);
    if ((uint8_t)(value | RD8(OBJ->y_hi[slot])) != 0) {
        ClearObject(slot);
        return;
    }
    sound(0x1D, slot, y, 0xC0C2);
    (void)INC8(OBJ->state[slot]);
}

void abi_SpiralThenSound10CD(void)
{
    SpiralThenSound10CD(cpu.x, cpu.y);
}

/*
 * @routine 117B:1D4 RiseToLine117B
 * @run 70:B1D4
 * WHAT IT DOES: While below the line OBJ_WORK_E, rises with growing speed; at the line it stops there (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RiseToLine117B(uint8_t slot)
{
    uint8_t line, value;
    Sum sum;

    line = RD8(OBJ->y_lo[slot]);
    if (line > RD8(OBJ->work_e[slot])) {
        move_y(slot, 0xB1E1);
        value = RD8(OBJ->vy_lo[slot]);
        sum = sub_bytes(value, 0x30, true);
        WR8(OBJ->vy_lo[slot], sum.value);
        value = RD8(OBJ->vy_hi[slot]);
        sum = sub_bytes(value, 0x00, sum.carry);
        WR8(OBJ->vy_hi[slot], sum.value);
        return;
    }
    value = RD8(OBJ->work_e[slot]);
    WR8(OBJ->y_lo[slot], value);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
}

void abi_RiseToLine117B(void)
{
    RiseToLine117B(cpu.x);
}

/*
 * @routine 117D:102 LeapByDistance117D
 * @run 71:C102
 * WHAT IT DOES: A leap whose X speed is by the player's distance, reversed when OBJ_WORK_E (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LeapByDistance117D(uint8_t slot)
{
    uint8_t entry, speed;

    (void)INC8(OBJ->substate[slot]);
    entry = (uint8_t)((near_x(slot, 0xC108).distance >> 5) << 1);
    speed = rd8((uint16_t)(0xC12F + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xC12E + entry));
    WR8(OBJ->vx_lo[slot], speed);
    WR8(OBJ->vy_hi[slot], 0xFB);
    WR8(OBJ->vy_lo[slot], 0x80);
    if (RD8(OBJ->work_e[slot]) == 0) {
        return;
    }
    negate_x(slot, 0xC12D);
}

void abi_LeapByDistance117D(void)
{
    LeapByDistance117D(cpu.x);
}

/*
 * @routine 12DB:13C WaitForScreen3_12DB
 * @run 70:B13C
 * WHAT IT DOES: Holds the player's pad bytes while playing the list at $B168 until screen 3; then records the event, state on (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaitForScreen3_12DB(uint8_t slot)
{
    WR8(OBJ->work_e[0], 0x03);
    wr8(PlayerStartPose, 0x02);
    WR8(OBJ->work_f[0], 0);
    (void)step_list(slot, 0xB168, true, 0xB154);
    if (rd8(ScrollXHiScreen) < 0x03) {
        return;
    }
    record_event(slot, 0xB15E);
    restart_animation(slot);
    (void)INC8(OBJ->state[slot]);
}

void abi_WaitForScreen3_12DB(void)
{
    WaitForScreen3_12DB(cpu.x);
}

/*
 * @routine 12DC:603 SpawnThreeAtStep12DC
 * @run 70:BE03
 * WHAT IT DOES: At animation step 10: sound $25 and three numbered kind $30 objects with the facing (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnThreeAtStep12DC(uint8_t slot, uint8_t y)
{
    uint8_t to, value;

    if (RD8(OBJ->anim_step[slot]) != 0x0A) {
        return;
    }
    sound(0x25, slot, y, 0xBE0F);
    WR8(ZP->temp00, 0);
    do {
        if (!find_free_30(&to, 0xBE14)) {
            return;
        }
        start_at_place(0x30, slot, to, 0xBE1B);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        (void)INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x03);
}

void abi_SpawnThreeAtStep12DC(void)
{
    SpawnThreeAtStep12DC(cpu.x, cpu.y);
}

/*
 * @routine 12DD:0B3 FollowSlot16Piece12DD_0B3
 * @run 71:C0B3
 * WHAT IT DOES: Follows the previous slot at an offset from a table by OBJ_WORK_D and slot $10's facing, with its attribute and hit-test.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSlot16Piece12DD_0B3(uint8_t slot)
{
    uint8_t value, entry;

    value = RD8(OBJ->sprite_attr[0x10]);
    WR8(OBJ->sprite_attr[slot], value);
    value = RD8(OBJ->hitbox_on[0x10]);
    WR8(OBJ->hitbox_on[slot], value);
    copy_back((uint8_t)(slot - 1), slot, 0xC0C5);
    entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
    entry = (uint8_t)(entry + RD8(OBJ->facing_left[0x10]));
    value = rd8((uint16_t)(0xC0DF + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xC0DF + 2 + entry));
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xC0DE);
}

void abi_FollowSlot16Piece12DD_0B3(void)
{
    FollowSlot16Piece12DD_0B3(cpu.x);
}

/*
 * @routine 12DD:14D FollowSlot16Piece12DD_14D
 * @run 71:C14D
 * WHAT IT DOES: Follows the previous slot at an offset from a table by OBJ_WORK_D and slot $10's facing, with its attribute and hit-test.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSlot16Piece12DD_14D(uint8_t slot)
{
    uint8_t value, entry;

    value = RD8(OBJ->sprite_attr[0x10]);
    WR8(OBJ->sprite_attr[slot], value);
    value = RD8(OBJ->hitbox_on[0x10]);
    WR8(OBJ->hitbox_on[slot], value);
    copy_back((uint8_t)(slot - 1), slot, 0xC15F);
    entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 2);
    entry = (uint8_t)(entry + RD8(OBJ->facing_left[0x10]));
    value = rd8((uint16_t)(0xC179 + entry));
    WR8(OBJ->vx_hi[slot], value);
    value = rd8((uint16_t)(0xC179 + 2 + entry));
    WR8(OBJ->vy_hi[slot], value);
    move(slot, 0xC178);
}

void abi_FollowSlot16Piece12DD_14D(void)
{
    FollowSlot16Piece12DD_14D(cpu.x);
}

/*
 * @routine 18DB:510 DiveThenSound18DB
 * @run 70:B510
 * WHAT IT DOES: Rises slowing under gravity $18; at the top sound $93, slot $40 to state 2, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DiveThenSound18DB(uint8_t slot, uint8_t y)
{
    uint8_t value;
    Sum sum;

    move_y(slot, 0xB513);
    value = RD8(OBJ->vy_lo[slot]);
    sum = add_bytes(value, 0x18, false);
    WR8(OBJ->vy_lo[slot], sum.value);
    value = RD8(OBJ->vy_hi[slot]);
    sum = add_bytes(value, 0x00, sum.carry);
    WR8(OBJ->vy_hi[slot], sum.value);
    if ((sum.value & 0x80) != 0) {
        return;
    }
    sound(0x93, slot, y, 0xB52B);
    WR8(OBJ->state[0x40], 0x02);
    WR8(OBJ->work_e[slot], 0x80);
    WR8(OBJ->work_g[slot], 0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_DiveThenSound18DB(void)
{
    DiveThenSound18DB(cpu.x, cpu.y);
}

/*
 * @routine 09EB:280 CountThenErupt09EB
 * @run 70:B280
 * WHAT IT DOES: Counts OBJ_WORK_D; then a kind $2E object in slot $11, sound $A2, rising unseen with the raster effect (secret stage 05's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenErupt09EB(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    clear_slot(0x11, 0xB28A);
    start_at_place(0x2E, slot, 0x11, 0xB28F);
    sound(0xA2, slot, 0x11, 0xB294);
    WR8(OBJ->vy_hi[slot], 0xFF);
    WR8(OBJ->vy_lo[slot], 0x80);
    WR8(OBJ->frame[slot], 0);
    WR8(ZP->raster_effect, 0x0B);
    WR8(ZP->raster_arg, 0xC0);
    (void)INC8(OBJ->state[slot]);
}

void abi_CountThenErupt09EB(void)
{
    CountThenErupt09EB(cpu.x);
}

/*
 * @routine 101B:17B ScatterEightThenClearPair101B
 * @run 70:B17B
 * WHAT IT DOES: Starts eight numbered kind $25 objects, then clears this slot and the next (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScatterEightThenClearPair101B(uint8_t slot)
{
    uint8_t to, value;

    WR8(ZP->temp00, 0);
    do {
        if (!find_free_30(&to, 0xB180)) {
            break;
        }
        start_at_place(0x25, slot, to, 0xB187);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        WR8(OBJ->work_e[to], 0x17);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        (void)INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x08);
    clear_this(slot, 0xB1A2);
    clear_this((uint8_t)(slot + 1), 0xB1A6);
}

void abi_ScatterEightThenClearPair101B(void)
{
    ScatterEightThenClearPair101B(cpu.x);
}

/*
 * @routine 101C:6C0 FlyOffWhenSourceGone101C
 * @run 70:BEC0
 * WHAT IT DOES: Once the slot the start argument names is empty, flies off up and back with frame $81 (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FlyOffWhenSourceGone101C(uint8_t slot)
{
    uint8_t source = RD8(OBJ->start_arg[slot]);

    if (RD8(OBJ->kind[source]) != 0) {
        return;
    }
    WR8(OBJ->vy_lo[slot], 0x00);
    WR8(OBJ->vy_hi[slot], 0xFE);
    WR8(OBJ->vx_lo[slot], 0x00);
    WR8(OBJ->vx_hi[slot], 0xFF);
    if (RD8(OBJ->facing_left[slot]) != 0) {
        negate_x(slot, 0xBEE4);
    }
    WR8(OBJ->frame[slot], 0x81);
    (void)INC8(OBJ->substate[slot]);
}

void abi_FlyOffWhenSourceGone101C(void)
{
    FlyOffWhenSourceGone101C(cpu.x);
}

/*
 * @routine 0F6C:797 SpeedByDistance0F6C
 * @run 70:BF97
 * WHAT IT DOES: An X speed by how far the player is (four bands), reversed when facing left (secret stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpeedByDistance0F6C(uint8_t slot)
{
    PlayerDistance d = near_x(slot, 0xBF9A);
    uint8_t entry = 0, speed;

    if (d.distance >= 0x48) {
        entry = 2;
        if (d.distance >= 0x58) {
            entry = 4;
            if (d.distance >= 0x68) {
                entry = 6;
            }
        }
    }
    speed = rd8((uint16_t)(0xBFC2 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    speed = rd8((uint16_t)(0xBFC3 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    if (RD8(OBJ->facing_left[slot]) == 0) {
        return;
    }
    (void)NegateVelocityX(slot);
}

void abi_SpeedByDistance0F6C(void)
{
    SpeedByDistance0F6C(cpu.x);
}

/*
 * @routine 0EBB:490 DebrisBelow0EBB
 * @run 70:B490
 * WHAT IT DOES: Sound $23 and the debris at $A90B eight dots below, then stops at Y $9A (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DebrisBelow0EBB(uint8_t slot, uint8_t y)
{
    uint8_t height;

    WR8(OBJ->y_lo[slot], 0x9A);
    height = RD8(OBJ->y_lo[slot]);
    push8(height);
    WR8(OBJ->y_lo[slot], (uint8_t)(height + 0x08));
    sound(0x23, slot, y, 0xB4A4);
    cpu.a = 0;                                  /* StartDebrisBurst takes A, X and the Y it keeps */
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xB4A8, 0xA90B);
    height = pull8();
    WR8(OBJ->y_lo[slot], height);
    WR8(OBJ->vy_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->substate[slot], 0);
    WR8(OBJ->work_k[slot], 0);
}

void abi_DebrisBelow0EBB(void)
{
    DebrisBelow0EBB(cpu.x, cpu.y);
}
