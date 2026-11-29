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
#include "calls_b7.h"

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
/* LDA #list, LDX #slot, JSR StartListChannelKind2. */
static void list_channel2(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartListChannelKind2(number, at_slot);
    jsr_pop();
}

/* JSR FindFreeSlotFrom50's vector: true when a slot was found, in Y. */
static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
    jsr_pop();
}

static void stop_here(uint8_t slot)
{
    WR8(OBJ->vx_hi[slot], 0);
    WR8(OBJ->vx_lo[slot], 0);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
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

static bool find_free_30(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    return found;
}

static void move_x(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocityX(slot);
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

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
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

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
    jsr_pop();
}

static FrameStep step_list_both(uint8_t slot, uint16_t list, uint8_t *y, uint16_t ret)
{
    FrameStep step;

    WR8(ZP->temp10, (uint8_t)list);
    WR8(ZP->temp11, (uint8_t)(list >> 8));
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

static bool find_free_50(uint8_t *to, uint16_t ret)
{
    uint8_t found_a;
    bool found;

    jsr_push(ret);
    *to = FindFreeSlotFrom50(&found_a, &found);
    jsr_pop();
    return found;
}

/*
 * @routine 117A:6FC RasterByLevelX117A
 * @run 70:AEFC
 * WHAT IT DOES: In state 0 loads the record; later raster effect $1D below level X $3A0, none above (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RasterByLevelX117A(uint8_t slot)
{
    uint8_t screen;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    screen = rd8(ScrollXHiScreen);
    if (screen >= 0x03) {
        if (screen >= 0x04) {
            WR8(ZP->raster_effect, 0x00);
            return;
        }
        if (rd8(ScrollXLo) >= 0xA0) {
            WR8(ZP->raster_effect, 0x00);
            return;
        }
    }
    WR8(ZP->raster_effect, 0x1D);
}

void abi_RasterByLevelX117A(void)
{
    RasterByLevelX117A(cpu.x);
}

/*
 * @routine 117D:563 ListSpeedProbe117D
 * @run 71:C563
 * WHAT IT DOES: Plays the list at $C58B, the X speed by OBJ_WORK_F, and probes with height 6 (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpeedProbe117D(uint8_t slot)
{
    uint8_t entry, speed;

    (void)step_list(slot, 0xC58B, false, 0xC56E);
    entry = (uint8_t)(RD8(OBJ->work_f[slot]) << 1);
    speed = rd8((uint16_t)(0xC587 + 1 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xC587 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    WR8(ZP->product.mid, 0x06);
    cpu.x = slot;                               /* the resident probe takes the registers */
    cpu.y = entry;
    cpu.a = 0x06;
    abi_nz(cpu.a);
    call_routine(0xC586, 0xAB3A);
}

void abi_ListSpeedProbe117D(void)
{
    ListSpeedProbe117D(cpu.x);
}

/*
 * @routine 161D:66F ListSpeedProbe161D
 * @run 71:C66F
 * WHAT IT DOES: Plays the list at $C695, the X speed by OBJ_WORK_E, and probes with height 12 (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpeedProbe161D(uint8_t slot)
{
    uint8_t entry, speed;

    (void)step_list(slot, 0xC695, true, 0xC67A);
    entry = (uint8_t)(RD8(OBJ->work_e[slot]) << 1);
    speed = rd8((uint16_t)(0xC6A2 + 1 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xC6A2 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    WR8(ZP->product.mid, 0x0C);
    cpu.x = slot;                               /* the resident probe takes the registers */
    cpu.y = entry;
    cpu.a = 0x0C;
    abi_nz(cpu.a);
    call_routine(0xC692, 0xAB3A);
}

void abi_ListSpeedProbe161D(void)
{
    ListSpeedProbe161D(cpu.x);
}

/*
 * @routine 117F:156 WaitOnLeader117F
 * @run 71:D156
 * WHAT IT DOES: Keeps the place of the slot OBJ_WORK_L names until it reaches state 3 and OBJ_WORK_D counts out (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaitOnLeader117F(uint8_t slot)
{
    uint8_t leader, index, frame;

    leader = RD8(OBJ->work_l[slot]);
    copy_back(leader, slot, 0xD15C);
    if (RD8(OBJ->state[leader]) < 0x03) {
        return;
    }
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    index = RD8(OBJ->work_m[slot]);
    frame = rd8((uint16_t)(0xD17A + index));
    WR8(OBJ->frame[slot], frame);
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->state[slot]);
}

void abi_WaitOnLeader117F(void)
{
    WaitOnLeader117F(cpu.x);
}

/*
 * @routine 12DE:71E StartEightAtBE_12DE
 * @run 71:CF1E
 * WHAT IT DOES: Sound $19 and eight kind $2B objects numbered at Y $BE (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
void StartEightAtBE_12DE(uint8_t slot, uint8_t y)
{
    uint8_t to, count;

    sound(0x19, slot, y, 0xCF23);
    WR8(ZP->temp00, 0);
    do {
        if (!find_free_30(&to, 0xCF28)) {
            return;
        }
        start_at_place(0x2B, slot, to, 0xCF2F);
        WR8(OBJ->y_lo[to], 0xBE);
        count = RD8(ZP->temp00);
        WR8(OBJ->work_d[to], count);
        (void)INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x08);
}

void abi_StartEightAtBE_12DE(void)
{
    StartEightAtBE_12DE(cpu.x, cpu.y);
}

/*
 * @routine 13FB:6CC FallProbeToA8_13FB
 * @run 70:B6CC
 * WHAT IT DOES: Moves and falls with a terrain probe; at Y $A8 it stops there with C set (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool FallProbeToA8_13FB(uint8_t slot, uint8_t y)
{
    GravityResult fall;

    move(slot, 0xB6CF);
    jsr_push(0xB6D2);
    fall = ApplyGravity(slot);
    jsr_pop();
    WR8(ZP->product.mid, 0x04);
    jsr_push(0xB6DB);
    (void)ProbeTerrain(0x22, slot, y, fall.gained ? fall.carried : true);
    jsr_pop();
    if (RD8(OBJ->y_lo[slot]) < 0xA8) {
        return false;
    }
    WR8(OBJ->y_lo[slot], 0xA8);
    WR8(OBJ->vy_hi[slot], 0);
    WR8(OBJ->vy_lo[slot], 0);
    return true;
}

void abi_FallProbeToA8_13FB(void)
{
    bool landed = FallProbeToA8_13FB(cpu.x, cpu.y);

    abi_flag(P_C, landed);                      /* a caller branches on C */
}

/*
 * @routine 13FD:420 SwingFallToBC_13FD
 * @run 71:C420
 * WHAT IT DOES: Swings and falls; from Y $BC zRasterStage 0 and the object cleared (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SwingFallToBC_13FD(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xC423, 0xC3F2);                /* the resident swing */
    add_vy(slot, 0x0C, false);
    move_y(slot, 0xC437);
    if (RD8(OBJ->y_lo[slot]) < 0xBC) {
        return;
    }
    wr8(zRasterStage, 0);
    jsr_push(0xC443);
    ClearObject(slot);
    jsr_pop();
}

void abi_SwingFallToBC_13FD(void)
{
    SwingFallToBC_13FD(cpu.x);
}

/*
 * @routine 16CC:385 LoadTossFromSlot17_16CC
 * @run 70:BB85
 * WHAT IT DOES: Loads the record at slot $11's place with a random X speed and a falling Y speed (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadTossFromSlot17_16CC(uint8_t slot)
{
    RandomResult r;

    load_record(slot, 0xBB88);
    copy_back(0x11, slot, 0xBB8D);
    r = random_(0xBB90);
    WR8(OBJ->vx_hi[slot], (uint8_t)((r.value & 0x03) + 0xFD));
    r = random_(0xBB9B);
    WR8(OBJ->vx_lo[slot], r.value);
    WR8(OBJ->vy_hi[slot], 0x02);
    WR8(OBJ->vy_lo[slot], 0xC0);
}

void abi_LoadTossFromSlot17_16CC(void)
{
    LoadTossFromSlot17_16CC(cpu.x);
}

/*
 * @routine 0B4D:13F CountThenStart21_0B4D
 * @run 71:C13F
 * WHAT IT DOES: Counts OBJ_WORK_D: every other count steps a phase and runs $C164; at zero a kind $21 object in slot $11 and cleared (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenStart21_0B4D(uint8_t slot)
{
    uint8_t angle;

    if (DEC8(OBJ->work_d[slot]) == 0) {
        start_at_place(0x21, slot, 0x11, 0xC14B);
        ClearObject(slot);
        return;
    }
    if ((RD8(OBJ->work_d[slot]) & 0x01) != 0) {
        return;
    }
    angle = RD8(OBJ->work_e[slot]);
    angle = (uint8_t)((uint8_t)(angle + 0x13) & 0x3F);
    WR8(OBJ->work_e[slot], angle);
    cpu.x = slot;                               /* the resident patterns take the registers */
    cpu.a = angle;
    abi_nz(angle);
    call_routine(0xC163, 0xC164);
}

void abi_CountThenStart21_0B4D(void)
{
    CountThenStart21_0B4D(cpu.x);
}

/*
 * @routine 0E0B:735 ListAtFrame40Spawn0E0B
 * @run 70:B735
 * WHAT IT DOES: Plays the list at $B75A; at its frame $40 a kind $2A object in slot $50; when it ends, substate on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListAtFrame40Spawn0E0B(uint8_t slot)
{
    FrameStep step = step_list(slot, 0xB75A, true, 0xB740);

    if (step == FRAME_LIST_ENDED) {
        (void)INC8(OBJ->substate[slot]);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x40) {
        return;
    }
    clear_slot(0x50, 0xB750);
    start_at_place(0x2A, slot, 0x50, 0xB755);
}

void abi_ListAtFrame40Spawn0E0B(void)
{
    ListAtFrame40Spawn0E0B(cpu.x);
}

/*
 * @routine 10CC:42B ListLandScript10CC
 * @run 70:BC2B
 * WHAT IT DOES: Plays the list at $BC50 falling; on landing script $AF and substate 1 (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListLandScript10CC(uint8_t slot, uint8_t y)
{
    step_list_y(slot, 0xBC50, true, &y, 0xBC36);
    cpu.x = slot;
    cpu.y = y;
    call_routine(0xBC39, 0xBA02);                /* the resident landing answers in C */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    push8(slot);
    script_at(0xAF, 0x08, 0xBC43);
    (void)pull8();
    restart_animation(slot);
    WR8(OBJ->substate[slot], 0x01);
}

void abi_ListLandScript10CC(void)
{
    ListLandScript10CC(cpu.x, cpu.y);
}

/*
 * @routine 12DB:581 ListCountSoundSpawn12DB
 * @run 70:B581
 * WHAT IT DOES: Plays the list at $B5A6 while OBJ_WORK_E counts; then sound $25, a kind $29 object, state 2 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListCountSoundSpawn12DB(uint8_t slot, uint8_t y)
{
    uint8_t to;

    step_list_y(slot, 0xB5A6, true, &y, 0xB58C);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    sound(0x25, slot, y, 0xB596);
    if (!find_free_50(&to, 0xB599)) {
        return;
    }
    start_at_place(0x29, slot, to, 0xB5A0);
    WR8(OBJ->state[slot], 0x02);
}

void abi_ListCountSoundSpawn12DB(void)
{
    ListCountSoundSpawn12DB(cpu.x, cpu.y);
}

/*
 * @routine 12DD:57C ListSoundAt48_12DD
 * @run 71:C57C
 * WHAT IT DOES: Plays the list at $C5A1 with sound $79 at frame $48; when it ends, state 3 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSoundAt48_12DD(uint8_t slot, uint8_t y)
{
    FrameStep step = step_list_both(slot, 0xC5A1, &y, 0xC587);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->state[slot], 0x03);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    if (RD8(OBJ->frame[slot]) != 0x48) {
        return;
    }
    sound(0x79, slot, y, 0xC597);
}

void abi_ListSoundAt48_12DD(void)
{
    ListSoundAt48_12DD(cpu.x, cpu.y);
}

/*
 * @routine 12DE:5A6 ListThenShoot13_12DE
 * @run 71:CDA6
 * WHAT IT DOES: Plays the list at $CDCB; then sound $21, a kind $3A object in slot $13, state 3 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenShoot13_12DE(uint8_t slot, uint8_t y)
{
    if (step_list_both(slot, 0xCDCB, &y, 0xCDB1) != FRAME_LIST_ENDED) {
        return;
    }
    sound(0x21, slot, y, 0xCDB8);
    clear_slot(0x13, 0xCDBD);
    start_at_place(0x3A, slot, 0x13, 0xCDC2);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenShoot13_12DE(void)
{
    ListThenShoot13_12DE(cpu.x, cpu.y);
}

/*
 * @routine 16CB:64A CountScriptSpawn16CB
 * @run 70:B64A
 * WHAT IT DOES: Counts OBJ_WORK_D; then script $96 and a kind $2B object; with no free slot the count stays out (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountScriptSpawn16CB(uint8_t slot)
{
    uint8_t to;

    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    push8(slot);
    script_at(0x96, 0x05, 0xB657);
    (void)pull8();
    if (!find_free_30(&to, 0xB65B)) {
        WR8(OBJ->work_d[slot], 0);
        return;
    }
    start_at_place(0x2B, slot, to, 0xB662);
    WR8(OBJ->work_d[slot], 0xC0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_CountScriptSpawn16CB(void)
{
    CountScriptSpawn16CB(cpu.x);
}

/*
 * @routine 18DB:22A ListThenSpawn26_18DB
 * @run 70:B22A
 * WHAT IT DOES: Plays the list at $B24F; then a kind $26 object in slot $18 at Y $5E with sound $91, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenSpawn26_18DB(uint8_t slot)
{
    if (step_list(slot, 0xB24F, true, 0xB235) != FRAME_LIST_ENDED) {
        return;
    }
    clear_slot(0x18, 0xB23C);
    start_at_place(0x26, slot, 0x18, 0xB241);
    sound(0x91, slot, 0x18, 0xB246);
    WR8(OBJ->y_lo[0x18], 0x5E);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenSpawn26_18DB(void)
{
    ListThenSpawn26_18DB(cpu.x);
}

/*
 * @routine 0B4C:4FC StartPairFacing0B4C
 * @run 70:BCFC
 * WHAT IT DOES: Faces the player and starts a kind $2D object in slot $51 and a $2E in slot $11, substate on (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartPairFacing0B4C(uint8_t slot)
{
    uint8_t value;

    value = side_bit(slot, 0xBCFF);
    WR8(OBJ->facing_left[slot], value);
    clear_slot(0x51, 0xBD09);
    start_at_place(0x2D, slot, 0x51, 0xBD0E);
    value = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x51], value);
    clear_slot(0x11, 0xBD19);
    start_at_place(0x2E, slot, 0x11, 0xBD1E);
    (void)INC8(OBJ->substate[slot]);
}

void abi_StartPairFacing0B4C(void)
{
    StartPairFacing0B4C(cpu.x);
}

/*
 * @routine 0E0B:4E9 ListLandSounds0E0B
 * @run 70:B4E9
 * WHAT IT DOES: Plays the list at $B50F while falling; on landing sounds $CE and $4A, substate on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListLandSounds0E0B(uint8_t slot, uint8_t y)
{
    Mover mover;

    step_list_y(slot, 0xB50F, true, &y, 0xB4F4);
    jsr_push(0xB4F9);
    mover = StopOnLanding(0x04, slot, y, false);
    jsr_pop();
    if (!mover_landed(mover)) {
        return;
    }
    sound(0xCE, slot, mover.wall.column, 0xB500);    /* Y as the wall probe left it */
    sound(0x4A, slot, mover.wall.column, 0xB505);
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListLandSounds0E0B(void)
{
    ListLandSounds0E0B(cpu.x, cpu.y);
}

/*
 * @routine 0EBF:1E4 StateByPlace0EBF
 * @run 71:D1E4
 * WHAT IT DOES: State 3 off the screen along X, 4 along Y, else by the player's distance from a table (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StateByPlace0EBF(uint8_t slot, bool carry)
{
    Sum distance;
    uint8_t index, state;

    WR8(OBJ->substate[slot], 0);
    if (RD8(OBJ->x_hi[slot]) != 0) {
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    if (RD8(OBJ->y_hi[slot]) != 0) {
        WR8(OBJ->state[slot], 0x04);
        return;
    }
    jsr_push(0xD200);
    distance = PlayerDistanceSum(slot, carry);
    jsr_pop();
    index = (uint8_t)(distance.value & 0x0F);
    state = rd8((uint16_t)(0xD20A + index));
    WR8(OBJ->state[slot], state);
}

void abi_StateByPlace0EBF(void)
{
    StateByPlace0EBF(cpu.x, (cpu.p & P_C) != 0);
}

/*
 * @routine 101C:46F ListSpawnOrEnd101C
 * @run 70:BC6F
 * WHAT IT DOES: Plays the list at $BC95; on new frames the spawn at $BC4D for step 8; when it ends, state 1 (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListSpawnOrEnd101C(uint8_t slot, uint8_t y)
{
    FrameStep step = step_list_both(slot, 0xBC95, &y, 0xBC7A);

    if (step == FRAME_LIST_ENDED) {
        WR8(OBJ->frame[slot], 0x74);
        WR8(OBJ->state[slot], 0x01);
        WR8(OBJ->substate[slot], 0);
        return;
    }
    if (step != FRAME_CHANGED) {
        return;
    }
    WR8(ZP->temp00, 0x08);
    WR8(ZP->temp01, 0);
    cpu.x = slot;                               /* the resident spawn takes the registers */
    cpu.y = y;
    run_routine(0xBC4D);
}

void abi_ListSpawnOrEnd101C(void)
{
    ListSpawnOrEnd101C(cpu.x, cpu.y);
}

/*
 * @routine 101E:553 StartSix9A_101E
 * @run 71:CD53
 * WHAT IT DOES: Starts up to six kind $9A objects numbered in OBJ_WORK_E, Y kept (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartSix9A_101E(uint8_t slot, uint8_t y)
{
    uint8_t to, index = 0, count;

    push8(y);
    do {
        WR8(ZP->spread_count, index);
        if (!find_free_30(&to, 0xCD5A)) {
            break;
        }
        WR8(OBJ->work_d[to], 0x01);
        start_at_place(0x9A, slot, to, 0xCD66);
        WR8(OBJ->sprite_flip[to], 0x80);
        count = RD8(ZP->spread_count);
        WR8(OBJ->work_e[to], count);
        index = RD8(ZP->spread_count);
        index++;
    } while (index < 0x06);
    (void)pull8();
}

void abi_StartSix9A_101E(void)
{
    StartSix9A_101E(cpu.x, cpu.y);
}

/*
 * @routine 161E:773 LoadDriftOrFall161E
 * @run 71:CF73
 * WHAT IT DOES: In state 0 loads and tosses; later falls, moves and runs on at $D03A (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadDriftOrFall161E(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xCF7B);
        WR8(OBJ->sprite_set[slot], 0x06);
        WR8(OBJ->frame[slot], 0x36);
        WR8(OBJ->vx_hi[slot], 0xFE);
        WR8(OBJ->vy_hi[slot], 0xFE);
        return;
    }
    gravity(slot, 0xCF93);
    move(slot, 0xCF96);
    cpu.x = slot;
    run_routine(0xD03A);
}

void abi_LoadDriftOrFall161E(void)
{
    LoadDriftOrFall161E(cpu.x);
}

/*
 * @routine 18DB:43D StartByAnimationStep18DB
 * @run 70:B43D
 * WHAT IT DOES: At animation steps 7 and 8, a kind $29 object in slot $30 or $31 with the facing and sound $4D (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartByAnimationStep18DB(uint8_t slot)
{
    uint8_t step, to, facing;

    step = RD8(OBJ->anim_step[slot]);
    if (step != 0x07 && step != 0x08) {
        return;
    }
    to = (uint8_t)(step - 0x07 + 0x30);
    clear_slot(to, 0xB452);
    start_at_place(0x29, slot, to, 0xB457);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[to], facing);
    sound(0x4D, slot, to, 0xB462);
}

void abi_StartByAnimationStep18DB(void)
{
    StartByAnimationStep18DB(cpu.x);
}

/*
 * @routine 18DC:1DE ListThenTwoScripts18DC
 * @run 70:B9DE
 * WHAT IT DOES: Plays the list at $BA04; then scripts $85 and $87, OBJ_WORK_E 64, substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenTwoScripts18DC(uint8_t slot)
{
    if (step_list(slot, 0xBA04, true, 0xB9E9) != FRAME_LIST_ENDED) {
        return;
    }
    push8(slot);
    script_at(0x85, 0x04, 0xB9F3);
    script_at(0x87, 0x05, 0xB9FA);
    (void)pull8();
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenTwoScripts18DC(void)
{
    ListThenTwoScripts18DC(cpu.x);
}

/*
 * @routine 088B:5D5 LandAtB5_088B
 * @run 70:B5D5
 * WHAT IT DOES: Falls until landing or Y $B5, then sound $9C and substate on (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandAtB5_088B(uint8_t slot, uint8_t y)
{
    Mover mover;

    if (RD8(OBJ->y_lo[slot]) < 0xB5) {
        WR8(OBJ->frame[slot], 0x0A);
        jsr_push(0xB5E6);
        mover = StopOnLanding(0x04, slot, y, false);
        jsr_pop();
        if (!mover_landed(mover)) {
            return;
        }
        y = mover.wall.column;                   /* Y as the wall probe left it */
    }
    sound(0x9C, slot, y, 0xB5ED);
    restart_animation(slot);
    WR8(OBJ->y_lo[slot], 0xB5);
    (void)INC8(OBJ->substate[slot]);
}

void abi_LandAtB5_088B(void)
{
    LandAtB5_088B(cpu.x, cpu.y);
}

/*
 * @routine 09EC:3D9 LoadFaceOrListClear09EC
 * @run 70:BBD9
 * WHAT IT DOES: In state 0 loads with a random facing; later follows slot $10 playing the list at $BC00, then cleared (secret stage 05's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadFaceOrListClear09EC(uint8_t slot)
{
    RandomResult r;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBBE1);
        r = random_(0xBBE4);
        WR8(OBJ->facing_left[slot], (uint8_t)(r.value & 0x01));
        return;
    }
    copy_back(0x10, slot, 0xBBEF);
    if (step_list(slot, 0xBC00, true, 0xBBFA) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_LoadFaceOrListClear09EC(void)
{
    LoadFaceOrListClear09EC(cpu.x);
}

/*
 * @routine 0CAB:768 ListByFacingThenState3_0CAB
 * @run 70:B768
 * WHAT IT DOES: Plays the facing's frame list; then state 3 (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListByFacingThenState3_0CAB(uint8_t slot)
{
    uint8_t y;

    if (step_list_at(slot, RD8(OBJ->facing_left[slot]), 0xB78F, &y, 0xB77A) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_a[slot], 0x02);
    WR8(OBJ->frame[slot], 0x01);
    WR8(OBJ->state[slot], 0x03);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListByFacingThenState3_0CAB(void)
{
    ListByFacingThenState3_0CAB(cpu.x);
}

/*
 * @routine 0E0B:7C6 DissolveThenBecome21_0E0B
 * @run 70:B7C6
 * WHAT IT DOES: Dissolves patterns 0 to $11 while OBJ_WORK_D counts; then the slot becomes kind $21 (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveThenBecome21_0E0B(uint8_t slot)
{
    dissolve_step(slot, 0x00, 0x12, 0xB7D3, 0xB7ED);
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    stop_here(slot);
    WR8(OBJ->kind[slot], 0x21);
    WR8(OBJ->state[slot], 0);
}

void abi_DissolveThenBecome21_0E0B(void)
{
    DissolveThenBecome21_0E0B(cpu.x);
}

/*
 * @routine 101C:504 StartRowThenClear101C
 * @run 70:BD04
 * WHAT IT DOES: Starts eight kind $25 objects numbered in their start arguments, then clears itself (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartRowThenClear101C(uint8_t slot)
{
    uint8_t to, value;

    WR8(ZP->temp00, 0);
    do {
        if (!find_free_30(&to, 0xBD09)) {
            break;
        }
        start_at_place(0x25, slot, to, 0xBD10);
        value = RD8(OBJ->facing_left[slot]);
        WR8(OBJ->facing_left[to], value);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[to], value);
        WR8(OBJ->work_e[to], 0x8C);
        (void)INC8(ZP->temp00);
    } while (RD8(ZP->temp00) < 0x08);
    ClearObject(slot);
}

void abi_StartRowThenClear101C(void)
{
    StartRowThenClear101C(cpu.x);
}

/*
 * @routine 101C:5F9 FallAndScatter101C
 * @run 70:BDF9
 * WHAT IT DOES: Falls and every fourth frame throws a kind $9B object to either side (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallAndScatter101C(uint8_t slot)
{
    RandomResult r;
    uint8_t to;

    gravity(slot, 0xBDFC);
    move(slot, 0xBDFF);
    if ((RD8(ZP->wave_counter) & 0x03) != 0) {
        return;
    }
    if (!find_free_30(&to, 0xBE08)) {
        return;
    }
    start_at_place(0x9B, slot, to, 0xBE0F);
    r = random_(0xBE12);
    WR8(OBJ->vx_hi[to], (uint8_t)((r.value & 0x0F) - 0x08));
    move_x(to, 0xBE1E);                          /* SXY around it: the new object in X */
}

void abi_FallAndScatter101C(void)
{
    FallAndScatter101C(cpu.x);
}

/*
 * @routine 101E:3AF LoadFrameByWorkD101E
 * @run 71:CBAF
 * WHAT IT DOES: Loads the record with slot $10's flip; the frame by OBJ_WORK_D, hit-tested only for piece $E (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadFrameByWorkD101E(uint8_t slot)
{
    uint8_t value, index;

    load_record(slot, 0xCBB2);
    value = RD8(OBJ->sprite_flip[0x10]);
    WR8(OBJ->sprite_flip[slot], value);
    if (RD8(OBJ->work_d[slot]) != 0x0E) {
        WR8(OBJ->hitbox_on[slot], 0);
        WR8(OBJ->sprite_attr[slot], 0x10);
    }
    index = RD8(OBJ->work_d[slot]);
    value = rd8((uint16_t)(0xCBD6 + index));
    WR8(OBJ->frame[slot], value);
    WR8(OBJ->work_i[slot], 0x05);
}

void abi_LoadFrameByWorkD101E(void)
{
    LoadFrameByWorkD101E(cpu.x);
}

/*
 * @routine 10CC:512 LandThenStartPair10CC
 * @run 70:BD12
 * WHAT IT DOES: On landing, frame $9C and kind $2F and $30 objects in slots $11 and $12, substate on (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenStartPair10CC(uint8_t slot)
{
    uint8_t facing;

    cpu.x = slot;
    call_routine(0xBD15, 0xBA02);                /* the resident landing answers in C */
    if ((cpu.p & P_C) == 0) {
        return;
    }
    WR8(OBJ->frame[slot], 0x9C);
    clear_slot(0x11, 0xBD21);
    start_at_place(0x2F, slot, 0x11, 0xBD26);
    facing = RD8(OBJ->facing_left[slot]);
    WR8(OBJ->facing_left[0x11], facing);
    clear_slot(0x12, 0xBD30);
    start_at_place(0x30, slot, 0x12, 0xBD35);
    (void)INC8(OBJ->substate[slot]);
}

void abi_LandThenStartPair10CC(void)
{
    LandThenStartPair10CC(cpu.x);
}

/*
 * @routine 10CC:5BA DissolveThenBecome29_10CC
 * @run 70:BDBA
 * WHAT IT DOES: Dissolves patterns 0 to $D while OBJ_WORK_E counts; then the slot becomes kind $29 (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void DissolveThenBecome29_10CC(uint8_t slot)
{
    dissolve_step(slot, 0x00, 0x0E, 0xBDC7, 0xBDE1);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    stop_here(slot);
    WR8(OBJ->kind[slot], 0x29);
    WR8(OBJ->state[slot], 0);
}

void abi_DissolveThenBecome29_10CC(void)
{
    DissolveThenBecome29_10CC(cpu.x);
}

/*
 * @routine 10CD:217 LoadOrChannelWhenFrame71_10CD
 * @run 71:C217
 * WHAT IT DOES: In state 0 loads with scroll band 1 and frame $71; cleared once slot $10 shows it, else list channel $9C (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadOrChannelWhenFrame71_10CD(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xC21F);
        WR8(OBJ->scroll_band[slot], 0x01);
        WR8(OBJ->frame[slot], 0x71);
        return;
    }
    if (RD8(OBJ->frame[0x10]) == 0x71) {
        ClearObject(slot);
        return;
    }
    push8(slot);
    list_channel2(0x9C, 0x04, 0xC23C);
    (void)pull8();
}

void abi_LoadOrChannelWhenFrame71_10CD(void)
{
    LoadOrChannelWhenFrame71_10CD(cpu.x);
}

/*
 * @routine 10CB:383 ScriptByFrameMatch10CB
 * @run 70:B383
 * WHAT IT DOES: Counts OBJ_WORK_F; when the count is in the table, script $83 plus its place (secret stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ScriptByFrameMatch10CB(uint8_t slot)
{
    uint8_t count, index = 0;

    if (RD8(OBJ->frame[slot]) == 0) {
        return;
    }
    count = RD8(OBJ->work_f[slot]);
    if ((count & 0x80) != 0) {
        return;
    }
    (void)INC8(OBJ->work_f[slot]);
    while (count != rd8((uint16_t)(0xB3A8 + index))) {
        index++;
        if (index >= 0x16) {
            return;
        }
    }
    push8(slot);
    script_at((uint8_t)(index + 0x83), 0x05, 0xB3A6);
    (void)pull8();
}

void abi_ScriptByFrameMatch10CB(void)
{
    ScriptByFrameMatch10CB(cpu.x);
}
