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
#include "calls_b26.h"
#include "calls_b2.h"
#include "leaf_b.h"

enum {
    CONTACT = 0xAA35,                       /* ContactWithPlayer's copy loaded with the overlay */
    BURST_FRAME = 0x41, BURST_POPS = 0xCB53, BURST_PIECES = 0xCD74, BURST_COUNT = 6, BURST_PIECE_KIND = 0x3A,
    SPIT_LIST = 0xB3AE, SPIT_KIND = 0x2F, SPIT_SOUND = 0x07, SPIT_REST_SOUND = 0x89, SPIT_WAIT = 0x40,
    PARTNER_SIDES = 0xC4F2, PARTNER_HEIGHTS = 0xC4FA, PARTNER_KIND = 0x2D,
    WATER_LIST = 0xB31C, WATER_SURFACE = 0xA4, WATER_SOUND = 0xA3,
    SWAY_END_Y = 0xC4, SWAY_WAIT = 0x10,
    ORB_SOUND = 0x46
};

static uint8_t table_byte(uint16_t table, uint8_t index)
{
    return rd8((uint16_t)(table + index));
}

/* JSR to the contact test loaded with the overlay: true when the player stands on the object. y: Y at the call,
 * left as the test leaves it. */
static bool contact_shim(uint8_t slot, uint8_t *y, uint16_t ret)
{
    cpu.x = slot;
    cpu.y = *y;
    call_routine(ret, CONTACT);
    *y = cpu.y;
    return (cpu.p & P_C) != 0;
}

static void sound(uint8_t command, uint8_t slot, uint8_t y, uint16_t ret)
{
    jsr_push(ret);
    (void)SoundCommand(command, slot, y);
    jsr_pop();
}

/* The frame list's address into zTemp10 and zTemp11, and the step; y: Y at the call, left as the step leaves it. */
static void step_list(uint8_t slot, uint16_t list, uint8_t *y, uint16_t ret)
{
    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
    jsr_push(ret);
    (void)StepObjectFrames(slot, y);
    jsr_pop();
}

/* JSR FindFreeSlotFrom30: true when a slot was found; *to is the slot it ends on, found or not. */
static bool find_from30(uint8_t *to, uint16_t ret)
{
    uint8_t last_type;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom30(&last_type, &found);
    jsr_pop();
    return found;
}

static void start_at_place(uint8_t kind, uint8_t from, uint8_t to, uint16_t ret)
{
    jsr_push(ret);
    (void)StartObjectAtPlace(kind, from, to);
    jsr_pop();
}

static void load_record(uint8_t slot, uint16_t ret)
{
    uint8_t nz;
    bool carry;

    jsr_push(ret);
    (void)LoadObjectRecord(slot, &nz, &carry);
    jsr_pop();
}

static uint8_t side_of_player(uint8_t slot, uint16_t ret)
{
    SideResult side;

    jsr_push(ret);
    side = SideOfPlayer(slot);
    jsr_pop();
    return side.sides;
}

static uint8_t random_byte(uint16_t ret)
{
    RandomResult random;

    jsr_push(ret);
    random = NextRandom();
    jsr_pop();
    return random.value;
}

static void restart_animation(uint8_t slot)
{
    WR8(OBJ->anim_step[slot], 0);
    WR8(OBJ->anim_timer[slot], 0);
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

static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
    jsr_pop();
}

/* The player pushed by the object's X speed. */
static void push_by_speed(uint8_t slot)
{
    uint8_t speed;

    speed = RD8(OBJ->vx_lo[slot]);
    wr8(zPushXLo, speed);
    speed = RD8(OBJ->vx_hi[slot]);
    wr8(zPushXHi, speed);
}

/*
 * @routine 0EBE:508 BurstIntoSix0EBE
 * @run 71:CD08
 * WHAT IT DOES: From frame $41 pops off by the facing; then breaks into six kind $3A pieces and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void BurstIntoSix0EBE(uint8_t slot)
{
    uint8_t frame, value, i, to, row;

    frame = RD8(OBJ->frame[slot]);
    if (frame >= BURST_FRAME) {
        value = table_byte(BURST_POPS, (uint8_t)(frame - BURST_FRAME));
        WR8(OBJ->vx_hi[slot], value);
        WR8(OBJ->vy_hi[slot], 0x20);
        if (RD8(OBJ->facing_left[slot]) != 0) {
            jsr_push(0xCD26);
            (void)NegateVelocityX(slot);
            jsr_pop();
        }
        move(slot, 0xCD29);
    }
    i = 0;
    do {
        wr8(zHitSlot, i);
        if (!find_from30(&to, 0xCD2F)) {
            break;
        }
        start_at_place(BURST_PIECE_KIND, slot, to, 0xCD36);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        wr8(zSpreadSource, slot);
        row = (uint8_t)(rd8(zHitSlot) << 3);          /* X indexes the table meanwhile */
        value = table_byte(BURST_PIECES, row);
        WR8(OBJ->work_d[to], value);
        value = table_byte(BURST_PIECES + 1, row);
        WR8(OBJ->work_e[to], value);
        value = table_byte(BURST_PIECES + 2, row);
        WR8(OBJ->vx_hi[to], value);
        value = table_byte(BURST_PIECES + 3, row);
        WR8(OBJ->vx_lo[to], value);
        value = table_byte(BURST_PIECES + 4, row);
        WR8(OBJ->vy_hi[to], value);
        value = table_byte(BURST_PIECES + 5, row);
        WR8(OBJ->vy_lo[to], value);
        slot = rd8(zSpreadSource);
        i = (uint8_t)(rd8(zHitSlot) + 1);
    } while (i < BURST_COUNT);
    ClearObject(slot);
}

void abi_BurstIntoSix0EBE(void)
{
    BurstIntoSix0EBE(cpu.x);
}

/*
 * @routine 161B:4BE SpitThenRest161B
 * @run 70:B4BE
 * WHAT IT DOES: Faces and waits for OBJ_WORK_D counts, then spits kind $2F objects (sound 7) every eighth count of OBJ_WORK_E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void SpitThenRest161B(uint8_t slot, uint8_t y)
{
    uint8_t to, facing;

    if (RD8(OBJ->substate[slot]) == 0) {
        if ((RD8(OBJ->work_e[slot]) & 0x1F) == 0) {
            facing = (uint8_t)(side_of_player(slot, 0xB4CD) & 0x01);
            WR8(OBJ->facing_left[slot], facing);
        }
        step_list(slot, SPIT_LIST, &y, 0xB4DD);
        if (DEC8(OBJ->work_d[slot]) != 0) {
            return;
        }
        sound(SPIT_REST_SOUND, slot, y, 0xB4E7);
        restart_animation(slot);
        WR8(OBJ->work_d[slot], SPIT_WAIT);
        INC8(OBJ->substate[slot]);
        return;
    }
    step_list(slot, SPIT_LIST, &y, 0xB501);
    if (DEC8(OBJ->work_d[slot]) == 0) {
        DEC8(OBJ->state[slot]);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if ((RD8(OBJ->work_e[slot]) & 0x07) != 0) {
        return;
    }
    if (!find_from30(&to, 0xB517)) {
        return;
    }
    sound(SPIT_SOUND, slot, to, 0xB51E);
    start_at_place(SPIT_KIND, slot, to, 0xB523);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], facing);
}

void abi_SpitThenRest161B(void)
{
    SpitThenRest161B(cpu.x, cpu.y);
}

/*
 * @routine 12DD:769 PlatformCarry12DD
 * @run 71:C769
 * WHAT IT DOES: Stood on carries the player (clearing eight bytes of $7D00); struck, pushes by its speed against the player's.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void PlatformCarry12DD(uint8_t slot, uint8_t y)
{
    uint8_t push, speed, other, i;
    Sum difference;
    Probe probe;

    WR8(ZP->temp08, 0x17);
    WR8(ZP->temp09, 0x24);
    if (!contact_shim(slot, &y, 0xC774)) {
        if (RD8(OBJ->work_f[slot]) != 0) {
            DEC8(OBJ->work_f[slot]);
            return;
        }
        if (RD8(OBJ->hit_taken[slot]) == 0) {
            return;
        }
        push = rd8(zPlayerPush);
        wr8(zPlayerPush, (uint8_t)(push | 0x10));
        speed = RD8(OBJ->vx_lo[slot]);
        other = RD8(OBJ->vx_lo[0]);
        difference = sub_bytes(speed, other, true);
        wr8(zPushXLo, difference.value);
        speed = RD8(OBJ->vx_hi[slot]);
        other = RD8(OBJ->vx_hi[0]);
        difference = sub_bytes(speed, other, difference.carry);
        wr8(zPushXHi, difference.value);
        if (RD8(OBJ->state[slot]) < 0x03) {
            return;
        }
        WR8(ZP->product.mid, 0x08);
        jsr_push(0xC7AB);
        probe = ProbeTerrain(0x02, slot, y, true);         /* C from the state's compare */
        probe_exit_shim(probe);
        jsr_pop();
        if ((probe.answer & 0x02) == 0) {
            return;
        }
        WR8(OBJ->work_c[probe.object], 0x02);
        return;
    }
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push | 0x30));
    push_by_speed(slot);
    WR8(OBJ->work_f[slot], 0x03);
    for (i = 0x2C; i < 0x34; i++) {
        wr8((uint16_t)(SaveBuffer + i), 0);
    }
}

void abi_PlatformCarry12DD(void)
{
    PlatformCarry12DD(cpu.x, cpu.y);
}

/*
 * @routine 0EBD:484 LoadAtSideWithPartner0EBD
 * @run 71:C484
 * WHAT IT DOES: Loads at one side of the screen with a kind $2D partner in the next slot; with that slot taken, gone.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void LoadAtSideWithPartner0EBD(uint8_t slot)
{
    uint8_t x, bit, index, value, partner;

    load_record(slot, 0xC487);
    x = RD8(OBJ->x_lo[0]);
    if (x < 0xC0 && x >= 0x40) {
        bit = random_byte(0xC495);
    } else {
        bit = (uint8_t)(RD8(OBJ->x_lo[0]) >> 7);       /* two ROLs bring bit 7 down to bit 0 */
    }
    index = (uint8_t)((bit & 0x01) << 2);
    value = table_byte(PARTNER_SIDES + 1, index);
    WR8(OBJ->x_hi[slot], value);
    value = table_byte(PARTNER_SIDES, index);
    WR8(OBJ->x_lo[slot], value);
    value = table_byte(PARTNER_SIDES + 3, index);
    WR8(OBJ->vx_hi[slot], value);
    value = table_byte(PARTNER_SIDES + 2, index);
    WR8(OBJ->vx_lo[slot], value);
    WR8(OBJ->y_hi[slot], 0);
    value = table_byte(PARTNER_HEIGHTS, (uint8_t)(random_byte(0xC4BF) & 0x07));
    WR8(OBJ->y_lo[slot], value);
    value = (uint8_t)(side_of_player(slot, 0xC4CB) & 0x01);
    WR8(OBJ->facing_left[slot], value);
    partner = (uint8_t)(slot + 1);
    if (RD8(OBJ->kind[partner]) != 0) {
        ClearObject(slot);
        return;
    }
    jsr_push(0xC4DE);
    ClearObjectInY(partner);
    jsr_pop();
    start_at_place(PARTNER_KIND, slot, partner, 0xC4E3);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[partner], value);
    WR8(OBJ->start_arg[partner], slot);
    WR8(OBJ->work_f[slot], partner);
}

void abi_LoadAtSideWithPartner0EBD(void)
{
    LoadAtSideWithPartner0EBD(cpu.x);
}

/*
 * @routine 09EB:2AD SinkOnWater09EB
 * @run 70:B2AD
 * WHAT IT DOES: Carries the player up while rising out of the water; at Y $A4: sound $A3, the water effects off, state on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void SinkOnWater09EB(uint8_t slot, uint8_t y)
{
    uint8_t push, to;

    WR8(ZP->temp08, 0x20);
    WR8(ZP->temp09, 0x2C);
    if (contact_shim(slot, &y, 0xB2B8)) {
        DEC8(OBJ->y_lo[0]);
        DEC8(OBJ->y_lo[0]);
    }
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push & 0xF9));
    jsr_push(0xB2C9);
    y = PickWaterLevel().y;
    jsr_pop();
    step_list(slot, WATER_LIST, &y, 0xB2D4);
    jsr_push(0xB2D7);
    y = SpawnEveryFew09EB_3C4(slot, y);
    jsr_pop();
    move_y(slot, 0xB2DA);
    if ((RD8(OBJ->work_g[slot]) & 0x01) == 0) {
        if (find_from30(&to, 0xB2E4)) {
            start_at_place(SPIT_KIND, slot, to, 0xB2EB);
        }
        y = to;
    }
    if (RD8(OBJ->y_hi[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= WATER_SURFACE) {
        return;
    }
    WR8(OBJ->work_l[slot], 0x40);
    sound(WATER_SOUND, slot, y, 0xB301);
    WR8(OBJ->y_lo[slot], WATER_SURFACE);
    WR8(OBJ->work_c[slot], 0x03);
    wr8(LevelYHi, 0);
    wr8(RasterWaterWanted, 0);
    wr8(zRasterEffect, 0);
    wr8(zRasterArg, 0);
    WR8(OBJ->work_i[slot], 0);
    INC8(OBJ->state[slot]);
}

void abi_SinkOnWater09EB(void)
{
    SinkOnWater09EB(cpu.x, cpu.y);
}

/*
 * @routine 117B:200 CarrierPlatform117B
 * @run 70:B200
 * WHAT IT DOES: A platform: stood on it goes down and carries the player; the player's flags keep it still.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
 */
void CarrierPlatform117B(uint8_t slot, uint8_t y)
{
    uint8_t hit, flags, push;

    hit = rd8(RichterColumnHit);
    hit = (uint8_t)(hit | rd8(RichterColumnHit + 1));
    hit = (uint8_t)(hit | rd8(RichterColumnHit + 2));
    if ((hit & 0x01) != 0) {
        WR8(OBJ->work_i[slot], 0);
        goto leave;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        if (RD8(OBJ->work_i[slot]) != 0) {
            DEC8(OBJ->work_i[slot]);
            return;
        }
    }
    WR8(ZP->temp08, 0x18);
    WR8(ZP->temp09, 0x1D);
    if (!contact_shim(slot, &y, 0xB22B)) {
        goto leave;
    }
    if (RD8(OBJ->work_d[slot]) == 0) {
        flags = RD8(OBJ->loop_flags[slot]);
        WR8(OBJ->loop_flags[slot], (uint8_t)(flags | 0x01));
        WR8(OBJ->vy_hi[slot], 0x01);
        WR8(OBJ->vy_lo[slot], 0xC0);
        INC8(OBJ->y_lo[slot]);
        INC8(OBJ->work_d[slot]);
        WR8(OBJ->work_i[slot], 0x10);
    }
    jsr_push(0xB252);
    MoveXWithScrollBand117B(slot);
    jsr_pop();
    push = rd8(zPlayerPush);
    wr8(zPlayerPush, (uint8_t)(push | 0x30));
    push_by_speed(slot);
    return;
leave:
    flags = RD8(OBJ->loop_flags[slot]);
    WR8(OBJ->loop_flags[slot], (uint8_t)(flags & 0xFE));
    WR8(OBJ->work_d[slot], 0);
}

void abi_CarrierPlatform117B(void)
{
    CarrierPlatform117B(cpu.x, cpu.y);
}

/*
 * @routine 0F6D:382 RiseSwayThenGo0F6D
 * @run 71:C382
 * WHAT IT DOES: Rises swaying to Y $C4, then waits $10 counts and goes.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void RiseSwayThenGo0F6D(uint8_t slot)
{
    uint8_t state, product;
    Sum sum;

    state = RD8(OBJ->state[slot]);
    if (state == 0) {
        load_record(slot, 0xC38A);
        WR8(OBJ->sprite_set[slot], 0x08);
        WR8(OBJ->frame[slot], 0x04);
        return;
    }
    if (state != 1) {
        if (DEC8(OBJ->work_e[slot]) == 0) {
            ClearObject(slot);
        }
        return;
    }
    if (RD8(OBJ->y_lo[slot]) >= SWAY_END_Y) {
        WR8(OBJ->y_lo[slot], SWAY_END_Y);
        WR8(OBJ->sprite_attr[slot], 0x10);
        WR8(OBJ->work_e[slot], SWAY_WAIT);
        INC8(OBJ->state[slot]);
        return;
    }
    WR8(ZP->temp00, 0x00);
    WR8(ZP->temp01, 0x01);
    product = RD8(OBJ->work_l[slot]);
    jsr_push(0xC3AD);
    (void)ScaleByCosine(product);
    jsr_pop();
    product = rd8(zProduct2);
    WR8(OBJ->vx_hi[slot], product);
    product = rd8(zProduct1);
    WR8(OBJ->vx_lo[slot], product);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0x80);
    sum = add_bytes(RD8(OBJ->work_m[slot]), 0x80, false);
    WR8(OBJ->work_m[slot], sum.value);
    sum = add_bytes(RD8(OBJ->work_l[slot]), 0x02, sum.carry);
    WR8(OBJ->work_l[slot], sum.value);
    move_x(slot, 0xC3D3);
    move_y(slot, 0xC3D6);
}

void abi_RiseSwayThenGo0F6D(void)
{
    RiseSwayThenGo0F6D(cpu.x);
}

/*
 * @routine 13FD:30D SeekingOrb13FD
 * @run 71:C30D
 * WHAT IT DOES: Turns toward the player as it moves, for its 16-bit lifetime, pulsing OBJ_WORK_G-H (sound $46 each pulse).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: no caller reads a register after it.
 */
void SeekingOrb13FD(uint8_t slot)
{
    uint8_t value, angle;
    AngleExit aim;
    TurnAngleResult turned;
    Sum low, high, sum;

    WR8(ZP->temp00, 0xC0);
    WR8(ZP->temp01, 0x01);
    angle = RD8(OBJ->work_j[slot]);
    jsr_push(0xC31B);
    (void)SetVelocityFromAngle(angle, slot);
    jsr_pop();
    move(slot, 0xC31E);
    jsr_push(0xC321);
    aim = AngleToPlayer(slot);
    jsr_pop();
    WR8(ZP->temp02, aim.a);
    WR8(ZP->temp00, 0x01);
    angle = RD8(OBJ->work_j[slot]);
    WR8(ZP->temp01, angle);
    jsr_push(0xC32F);
    turned = TurnAngleToward();
    jsr_pop();
    WR8(OBJ->work_j[slot], turned.equal ? turned.angle : turned.last.value);
    low = sub_bytes(RD8(OBJ->work_e[slot]), 0x01, true);
    WR8(OBJ->work_e[slot], low.value);
    high = sub_bytes(RD8(OBJ->work_d[slot]), 0x00, low.carry);
    WR8(OBJ->work_d[slot], high.value);
    if ((uint8_t)(high.value | RD8(OBJ->work_e[slot])) == 0) {
        ClearObject(slot);
        return;
    }
    value = RD8(OBJ->work_f[slot]);
    WR8(OBJ->work_f[slot], (uint8_t)(value + 0x04));
    WR8(ZP->temp00, 0);
    WR8(ZP->temp01, 0x0A);
    value = RD8(OBJ->work_k[slot]);
    jsr_push(0xC360);
    (void)ScaleBySine(value);
    jsr_pop();
    value = rd8(zProduct1);
    WR8(OBJ->work_h[slot], value);
    value = rd8(zProduct2);
    WR8(OBJ->work_g[slot], (uint8_t)(value + 0x0B));
    sum = add_bytes(RD8(OBJ->work_k[slot]), 0x02, false);
    WR8(OBJ->work_k[slot], sum.value);
    if (!sum.carry) {
        return;
    }
    sound(ORB_SOUND, slot, 0, 0xC37D);              /* Y 0, as ScaleBySine leaves it */
}

void abi_SeekingOrb13FD(void)
{
    SeekingOrb13FD(cpu.x);
}
