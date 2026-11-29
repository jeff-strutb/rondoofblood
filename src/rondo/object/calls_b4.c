/*
 * More calling routines of stages $09 to $10 and the secret stages: frame lists, moves, spawns, scripts, sounds.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "stage_enemies_l7.h"
#include "stage_enemies_l8.h"
#include "richter.h"
#include "calls_b4.h"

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

/* A free slot looked for from $30 (or $20) and, when found, an object of a kind started in it. */
static uint8_t start_in_free_slot(uint8_t slot, bool from20, uint8_t kind, uint16_t find_ret, uint16_t start_ret)
{
    uint8_t found_a, to;
    bool found;

    jsr_push(find_ret);
    to = from20 ? FindFreeSlotFrom20(&found_a, &found) : FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    if (found) {
        start_at_place(kind, slot, to, start_ret);
    }
    return to;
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

static void load_record_tail_(uint8_t slot)
{
    uint8_t nz;
    bool carry;

    (void)LoadObjectRecord(slot, &nz, &carry);
}

static void clear_slot(uint8_t object, uint16_t ret)
{
    jsr_push(ret);
    ClearObjectInY(object);
    jsr_pop();
}

/*
 * @routine 12DE:1A3 MoveYThenClearOffScreen12DE
 * @run 71:C9A3
 * WHAT IT DOES: Moves along Y; off the screen above, or below and still falling, the object is cleared (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void MoveYThenClearOffScreen12DE(uint8_t slot)
{
    uint8_t high;

    move_y(slot, 0xC9A6);
    high = RD8(OBJ->y_hi[slot]);
    if (high == 0) {
        return;
    }
    if ((high & 0x80) != 0) {
        ClearObject(slot);
        return;
    }
    if ((RD8(OBJ->vy_hi[slot]) & 0x80) == 0) {
        ClearObject(slot);
    }
}

void abi_MoveYThenClearOffScreen12DE(void)
{
    MoveYThenClearOffScreen12DE(cpu.x);
}

/*
 * @routine 13FB:651 ListThenState213FB_651
 * @run 70:B651
 * WHAT IT DOES: Plays the frame list at $B667; when it ends, state 2 with substate 0 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenState213FB_651(uint8_t slot)
{
    if (step_list(slot, 0xB667, true, 0xB65C) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenState213FB_651(void)
{
    ListThenState213FB_651(cpu.x);
}

/*
 * @routine 13FB:6F0 ListThenState213FB_6F0
 * @run 70:B6F0
 * WHAT IT DOES: Plays the frame list at $B706; when it ends, state 2 with substate 0 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenState213FB_6F0(uint8_t slot)
{
    if (step_list(slot, 0xB706, true, 0xB6FB) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenState213FB_6F0(void)
{
    ListThenState213FB_6F0(cpu.x);
}

/*
 * @routine 13FC:515 ListThenState213FC_515
 * @run 70:BD15
 * WHAT IT DOES: Plays the frame list at $BD2B; when it ends, state 2 with substate 0 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenState213FC_515(uint8_t slot)
{
    if (step_list(slot, 0xBD2B, true, 0xBD20) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenState213FC_515(void)
{
    ListThenState213FC_515(cpu.x);
}

/*
 * @routine 161B:303 FollowSource161B
 * @run 70:B303
 * WHAT IT DOES: Keeps the place of the slot OBJ_WORK_D names: cleared once it is empty, state on once it is not kind $2C (Stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FollowSource161B(uint8_t slot)
{
    uint8_t source, kind;

    source = RD8(OBJ->work_d[slot]);
    jsr_push(0xB309);
    (void)CopyObjectPlaceBack(source, slot);
    jsr_pop();
    kind = RD8(OBJ->kind[source]);
    if (kind == 0) {
        ClearObject(slot);
        return;
    }
    if (kind != 0x2C) {
        (void)INC8(OBJ->state[slot]);
    }
}

void abi_FollowSource161B(void)
{
    FollowSource161B(cpu.x);
}

/*
 * @routine 18DB:4CA ListThenWait18DB
 * @run 70:B4CA
 * WHAT IT DOES: Plays the frame list at $B4E0; when it ends, OBJ_WORK_E 48 and substate on (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWait18DB(uint8_t slot)
{
    if (step_list(slot, 0xB4E0, true, 0xB4D5) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_e[slot], 0x30);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenWait18DB(void)
{
    ListThenWait18DB(cpu.x);
}

/*
 * @routine 0E0C:6C1 SpawnWithSoundAtRandom0E0C
 * @run 70:BEC1
 * WHAT IT DOES: One frame in 16: sound $13 and a kind $9B object in a free slot (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnWithSoundAtRandom0E0C(uint8_t slot)
{
    RandomResult r;
    uint8_t found_a, to;
    bool found;

    jsr_push(0xBEC4);
    r = NextRandom();
    jsr_pop();
    if ((r.value & 0x0F) != 0) {
        return;
    }
    jsr_push(0xBECB);
    to = FindFreeSlotFrom30(&found_a, &found);
    jsr_pop();
    if (!found) {
        return;
    }
    sound(0x13, slot, to, 0xBED2);
    start_at_place(0x9B, slot, to, 0xBED7);
}

void abi_SpawnWithSoundAtRandom0E0C(void)
{
    SpawnWithSoundAtRandom0E0C(cpu.x);
}

/*
 * @routine 117D:13E ListThenSubstate117D
 * @run 71:C13E
 * WHAT IT DOES: Plays the frame list at $C155; when it ends, the animation restarted and substate on (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenSubstate117D(uint8_t slot)
{
    if (step_list(slot, 0xC155, false, 0xC149) != FRAME_LIST_ENDED) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenSubstate117D(void)
{
    ListThenSubstate117D(cpu.x);
}

/*
 * @routine 117F:694 SoundE2AndClearNext117F
 * @run 71:D694
 * WHAT IT DOES: The hit box off, sound $E2, the next slot cleared, OBJ_WORK_D 64, substate on (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundE2AndClearNext117F(uint8_t slot, uint8_t y)
{
    uint8_t next;

    WR8(OBJ->hitbox_on[slot], 0);
    sound(0xE2, slot, y, 0xD69C);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xD6A2);
    WR8(OBJ->work_d[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SoundE2AndClearNext117F(void)
{
    SoundE2AndClearNext117F(cpu.x, cpu.y);
}

/*
 * @routine 12DC:50F FaceByBitThenNear12DC
 * @run 70:BD0F
 * WHAT IT DOES: Faces by A's bit 0; unless $BCDB leaves C set, an object $70 dots or more from the player goes to state 2 (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceByBitThenNear12DC(uint8_t slot, uint8_t value)
{
    PlayerDistance d;

    WR8(OBJ->facing_left[slot], (uint8_t)(value & 0x01));
    cpu.x = slot;
    call_routine(0xBD17, 0xBCDB);                /* the resident count answers in C */
    if ((cpu.p & P_C) != 0) {
        return;
    }
    jsr_push(0xBD1C);
    d = DistanceXToPlayer(slot);
    jsr_pop();
    if (d.distance < 0x70) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
}

void abi_FaceByBitThenNear12DC(void)
{
    FaceByBitThenNear12DC(cpu.x, cpu.a);
}

/*
 * @routine 13FD:2D4 LoadThenStateOrDrop13FD
 * @run 71:C2D4
 * WHAT IT DOES: Loads the record; a start argument means state 3, else the object is put at Y $70 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenStateOrDrop13FD(uint8_t slot)
{
    load_record(slot, 0xC2D7);
    if (RD8(OBJ->start_arg[slot]) != 0) {
        WR8(OBJ->state[slot], 0x03);
        return;
    }
    WR8(OBJ->y_hi[slot], 0);
    WR8(OBJ->y_lo[slot], 0x70);
}

void abi_LoadThenStateOrDrop13FD(void)
{
    LoadThenStateOrDrop13FD(cpu.x);
}

/*
 * @routine 16CB:66F CountThenScript97_16CB
 * @run 70:B66F
 * WHAT IT DOES: Counts OBJ_WORK_D; at zero script $97 starts, the count 192, substate on (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenScript97_16CB(uint8_t slot)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    script_kept_x(slot, 0x97, 0x05, 0xB67C);
    WR8(OBJ->work_d[slot], 0xC0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_CountThenScript97_16CB(void)
{
    CountThenScript97_16CB(cpu.x);
}

/*
 * @routine 18DB:1D2 LoadSpawnScript18DB
 * @run 70:B1D2
 * WHAT IT DOES: Loads the record, starts a kind $25 object in slot $11 and script $82 (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSpawnScript18DB(uint8_t slot)
{
    load_record(slot, 0xB1D5);
    clear_slot(0x11, 0xB1DA);
    start_at_place(0x25, slot, 0x11, 0xB1DF);
    script_kept_x(slot, 0x82, 0x08, 0xB1E7);
}

void abi_LoadSpawnScript18DB(void)
{
    LoadSpawnScript18DB(cpu.x);
}

/*
 * @routine 18DB:327 CountThenSound91_18DB
 * @run 70:B327
 * WHAT IT DOES: Counts OBJ_WORK_E; at zero sound $91 and the substate the table gives for OBJ_WORK_F (Stage 10's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenSound91_18DB(uint8_t slot, uint8_t y)
{
    uint8_t index, substate;

    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    sound(0x91, slot, y, 0xB331);
    index = (uint8_t)(RD8(OBJ->work_f[slot]) & 0x0F);
    substate = rd8((uint16_t)(0xB33E + index));
    WR8(OBJ->substate[slot], substate);
}

void abi_CountThenSound91_18DB(void)
{
    CountThenSound91_18DB(cpu.x, cpu.y);
}

/*
 * @routine 088B:543 StartRow088B_543
 * @run 70:B543
 * WHAT IT DOES: Starts 3 kind $2B objects at this place, each told its number in OBJ_WORK_D (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t StartRow088B_543(uint8_t slot)
{
    uint8_t found_a, to, count, index = 0;
    bool found;

    do {
        WR8(ZP->spread_count, index);
        jsr_push(0xB549);
        to = FindFreeSlotFrom30(&found_a, &found);
        jsr_pop();
        start_at_place(0x2B, slot, to, 0xB54E);
        count = RD8(ZP->spread_count);
        WR8(OBJ->work_d[to], count);
        index = RD8(ZP->spread_count);
        index++;
    } while (index < 3);
    return index;
}

void abi_StartRow088B_543(void)
{
    cpu.y = StartRow088B_543(cpu.x);                 /* the Y the following sound call keeps */
}

/*
 * @routine 088B:55B StartRow088B_55B
 * @run 70:B55B
 * WHAT IT DOES: Starts 16 kind $2C objects at this place, each told its number in OBJ_WORK_D (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t StartRow088B_55B(uint8_t slot)
{
    uint8_t found_a, to, count, index = 0;
    bool found;

    do {
        WR8(ZP->spread_count, index);
        jsr_push(0xB561);
        to = FindFreeSlotFrom20(&found_a, &found);
        jsr_pop();
        start_at_place(0x2C, slot, to, 0xB566);
        count = RD8(ZP->spread_count);
        WR8(OBJ->work_d[to], count);
        index = RD8(ZP->spread_count);
        index++;
    } while (index < 16);
    return index;
}

void abi_StartRow088B_55B(void)
{
    cpu.y = StartRow088B_55B(cpu.x);                 /* the Y the following sound call keeps */
}

/*
 * @routine 088C:017 LoadSpeedByWorkD088C
 * @run 70:B817
 * WHAT IT DOES: Loads the record, takes the X speed and OBJ_WORK_F the table gives for OBJ_WORK_D, and moves (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadSpeedByWorkD088C(uint8_t slot)
{
    uint8_t entry, speed;

    load_record(slot, 0xB81A);
    entry = (uint8_t)(RD8(OBJ->work_d[slot]) << 1);
    speed = rd8((uint16_t)(0xB82F + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xB830 + entry));
    WR8(OBJ->work_f[slot], speed);
    move_x(slot, 0xB82E);
}

void abi_LoadSpeedByWorkD088C(void)
{
    LoadSpeedByWorkD088C(cpu.x);
}

/*
 * @routine 0B4D:0CD CountThenDraw0B4D
 * @run 71:C0CD
 * WHAT IT DOES: Counts OBJ_WORK_D; at zero frame 5, tile script 6 plus the start argument, state on (secret stage 06's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CountThenDraw0B4D(uint8_t slot)
{
    uint8_t item;

    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    WR8(OBJ->frame[slot], 0x05);
    item = (uint8_t)(RD8(OBJ->start_arg[slot]) + 0x06);
    jsr_push(0xC0E1);
    (void)DrawTileScript(item, 0);
    jsr_pop();
    (void)INC8(OBJ->state[slot]);
}

void abi_CountThenDraw0B4D(void)
{
    CountThenDraw0B4D(cpu.x);
}

/*
 * @routine 0E0B:769 WaitForSlotSpawn0E0B
 * @run 70:B769
 * WHAT IT DOES: Frame $43; once slot $50 is empty, slot $11 cleared, OBJ_WORK_D 96, substate on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaitForSlotSpawn0E0B(uint8_t slot)
{
    WR8(OBJ->frame[slot], 0x43);
    if (RD8(OBJ->kind[0x50]) != 0) {
        return;
    }
    clear_slot(0x11, 0xB778);
    WR8(OBJ->work_d[slot], 0x60);
    (void)INC8(OBJ->substate[slot]);
}

void abi_WaitForSlotSpawn0E0B(void)
{
    WaitForSlotSpawn0E0B(cpu.x);
}

/*
 * @routine 101E:36C StartRowAndClear101E
 * @run 71:CB6C
 * WHAT IT DOES: Starts kind $C3 objects at this place in slots $11 to $18 with its flip bits, then clears itself (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartRowAndClear101E(uint8_t slot)
{
    uint8_t object = 0x11, flip;

    do {
        clear_slot(object, 0xCB71);
        start_at_place(0xC3, slot, object, 0xCB76);
        flip = RD8(OBJ->sprite_flip[slot]);
        WR8(OBJ->sprite_flip[object], flip);
        object++;
    } while (object < 0x19);
    ClearObject(slot);
}

void abi_StartRowAndClear101E(void)
{
    StartRowAndClear101E(cpu.x);
}

/*
 * @routine 117D:029 LandInFront117D
 * @run 71:C029
 * WHAT IT DOES: Runs $BBD8 and falls with a front probe; on landing OBJ_WORK_G 12, frame $3B, substate on (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandInFront117D(uint8_t slot, uint8_t y)
{
    Mover mover;

    cpu.x = slot;
    cpu.y = y;
    call_routine(0xC02C, 0xBBD8);                /* the resident landing by row; it keeps Y */
    jsr_push(0xC031);
    mover = StopOnLandingFrontColumn(0x0C, slot, cpu.y, false);
    jsr_pop();
    if (!mover_landed(mover)) {
        return;
    }
    WR8(OBJ->work_g[slot], 0x0C);
    WR8(OBJ->frame[slot], 0x3B);
    (void)INC8(OBJ->substate[slot]);
}

void abi_LandInFront117D(void)
{
    LandInFront117D(cpu.x, cpu.y);
}

/*
 * @routine 088B:4F6 AimAtPlayer088B
 * @run 70:B4F6
 * WHAT IT DOES: Aims at the player at speed $0480, OBJ_WORK_B 36, substate on (secret stage 04's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void AimAtPlayer088B(uint8_t slot)
{
    AngleExit angle;
    uint8_t value;

    jsr_push(0xB4F9);
    angle = AngleToPlayer(slot);
    jsr_pop();
    push8(angle.a);
    WR8(ZP->temp00, 0x80);
    WR8(ZP->temp01, 0x04);
    value = pull8();
    jsr_push(0xB506);
    (void)SetVelocityFromAngle(value, slot);
    jsr_pop();
    WR8(OBJ->work_b[slot], 0x24);
    (void)INC8(OBJ->substate[slot]);
}

void abi_AimAtPlayer088B(void)
{
    AimAtPlayer088B(cpu.x);
}

/*
 * @routine 0E0C:478 LoadOrListThenClear0E0C
 * @run 70:BC78
 * WHAT IT DOES: In state 0 loads the record; later plays the frame list at $BC91 and is cleared when it ends (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadOrListThenClear0E0C(uint8_t slot)
{
    if (RD8(OBJ->state[slot]) == 0) {
        load_record_tail_(slot);
        return;
    }
    if (step_list(slot, 0xBC91, true, 0xBC8B) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_LoadOrListThenClear0E0C(void)
{
    LoadOrListThenClear0E0C(cpu.x);
}

/*
 * @routine 0EC0:1DC FallListThenClear0EC0
 * @run 71:D9DC
 * WHAT IT DOES: Attribute $8B, moves along Y, plays the frame list at $D9F5 and is cleared when it ends (Stage 09's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallListThenClear0EC0(uint8_t slot)
{
    WR8(OBJ->sprite_attr[slot], 0x8B);
    move_y(slot, 0xD9E4);
    if (step_list(slot, 0xD9F5, true, 0xD9EF) != FRAME_LIST_ENDED) {
        return;
    }
    ClearObject(slot);
}

void abi_FallListThenClear0EC0(void)
{
    FallListThenClear0EC0(cpu.x);
}

/*
 * @routine 117F:05A LoadHitBoxAndSpawn117F
 * @run 71:D05A
 * WHAT IT DOES: Loads the record, hit-tested, OBJ_WORK_E 96, a kind $3D object in the next slot (Stage 0B's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadHitBoxAndSpawn117F(uint8_t slot)
{
    uint8_t next;

    load_record(slot, 0xD05D);
    WR8(OBJ->hitbox_on[slot], 0x02);
    WR8(OBJ->work_e[slot], 0x60);
    next = (uint8_t)(slot + 1);
    clear_slot(next, 0xD06D);
    start_at_place(0x3D, slot, next, 0xD072);
}

void abi_LoadHitBoxAndSpawn117F(void)
{
    LoadHitBoxAndSpawn117F(cpu.x);
}

/*
 * @routine 12DC:5AF SpawnWhileEarly12DC
 * @run 70:BDAF
 * WHAT IT DOES: In the first five animation steps, every eighth count of OBJ_WORK_H starts a kind $2E object (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t SpawnWhileEarly12DC(uint8_t slot, uint8_t y)
{
    if (RD8(OBJ->anim_step[slot]) >= 0x05) {
        return y;
    }
    if ((RD8(OBJ->work_h[slot]) & 0x07) != 0) {
        return y;
    }
    return start_in_free_slot(slot, false, 0x2E, 0xBDC0, 0xBDC7);
}

void abi_SpawnWhileEarly12DC(void)
{
    cpu.y = SpawnWhileEarly12DC(cpu.x, cpu.y);  /* the Y its caller carries on */
}

/*
 * @routine 13FC:405 NextSubstateByTable13FC
 * @run 70:BC05
 * WHAT IT DOES: The animation restarted, the substate the table gives for OBJ_WORK_L; substate 1 sounds $26 (secret stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void NextSubstateByTable13FC(uint8_t slot)
{
    uint8_t index, substate;

    restart_animation(slot);
    index = RD8(OBJ->work_l[slot]);
    substate = rd8((uint16_t)(0xBC1E + index));
    WR8(OBJ->substate[slot], substate);
    if (substate != 0x01) {
        return;
    }
    sound(0x26, slot, index, 0xBC1D);
}

void abi_NextSubstateByTable13FC(void)
{
    NextSubstateByTable13FC(cpu.x);
}

/*
 * @routine 16CB:58F SpawnFromCount32_16CB
 * @run 70:B58F
 * WHAT IT DOES: From OBJ_WORK_D 32, on even counts of OBJ_WORK_J starts a kind $22 object (secret stage 0E's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SpawnFromCount32_16CB(uint8_t slot)
{
    if (RD8(OBJ->work_d[slot]) < 0x20) {
        return;
    }
    if ((RD8(OBJ->work_j[slot]) & 0x01) != 0) {
        return;
    }
    (void)start_in_free_slot(slot, false, 0x22, 0xB5A0, 0xB5A7);
}

void abi_SpawnFromCount32_16CB(void)
{
    SpawnFromCount32_16CB(cpu.x);
}

/*
 * @routine 0CAC:15E ListThenWhenSlot24Gone0CAC
 * @run 70:B95E
 * WHAT IT DOES: Plays the frame list at $B8AB; once slot $18 is empty, the animation restarted and substate on (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWhenSlot24Gone0CAC(uint8_t slot)
{
    (void)step_list(slot, 0xB8AB, true, 0xB969);
    if (RD8(OBJ->kind[0x18]) != 0) {
        return;
    }
    restart_animation(slot);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenWhenSlot24Gone0CAC(void)
{
    ListThenWhenSlot24Gone0CAC(cpu.x);
}

/*
 * @routine 0CAC:145 ListAndSink0CAC
 * @run 70:B945
 * WHAT IT DOES: Plays the frame list at $B8AB while sinking a dot a frame; from Y $70 the substate on (secret stage 07's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListAndSink0CAC(uint8_t slot)
{
    (void)step_list(slot, 0xB8AB, true, 0xB950);
    (void)INC8(OBJ->y_lo[slot]);
    if (RD8(OBJ->y_lo[slot]) < 0x70) {
        return;
    }
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListAndSink0CAC(void)
{
    ListAndSink0CAC(cpu.x);
}

/*
 * @routine 0E0C:32D ListMoveCount0E0C_32D
 * @run 70:BB2D
 * WHAT IT DOES: Plays the frame list at $B972, moves with gravity and counts OBJ_WORK_E; at zero cleared (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListMoveCount0E0C_32D(uint8_t slot)
{
    (void)step_list(slot, 0xB972, true, 0xBB38);
    gravity(slot, 0xBB3B);
    move_y(slot, 0xBB3E);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    ClearObject(slot);
}

void abi_ListMoveCount0E0C_32D(void)
{
    ListMoveCount0E0C_32D(cpu.x);
}

/*
 * @routine 0E0C:4E0 ListMoveCount0E0C_4E0
 * @run 70:BCE0
 * WHAT IT DOES: Plays the frame list at $B972, moves with gravity and counts OBJ_WORK_E; at zero the state counted on (secret stage 08's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListMoveCount0E0C_4E0(uint8_t slot)
{
    (void)step_list(slot, 0xB972, true, 0xBCEB);
    move_y(slot, 0xBCEE);
    gravity(slot, 0xBCF1);
    if (DEC8(OBJ->work_e[slot]) != 0) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
}

void abi_ListMoveCount0E0C_4E0(void)
{
    ListMoveCount0E0C_4E0(cpu.x);
}

/*
 * @routine 101B:73B SpeedByPlayerSide101B
 * @run 70:B73B
 * WHAT IT DOES: Faces the player and takes the X speed of that side and OBJ_WORK_E (Stage 0A's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: Y the table index (the side bit eor OBJ_WORK_E, doubled; two callers pass it into
 * MoveAndLand), C that eor's bit 7, A the X speed's low byte, N and Z from it. X kept.
 */
Speed101B SpeedByPlayerSide101B(uint8_t slot)
{
    Speed101B left;
    SideResult side;
    uint8_t bit, entry, row, speed;

    jsr_push(0xB73E);
    side = SideOfPlayer(slot);
    jsr_pop();
    bit = (uint8_t)(side.sides & 0x01);
    WR8(OBJ->facing_left[slot], bit);
    row = (uint8_t)(bit ^ RD8(OBJ->work_e[slot]));
    entry = (uint8_t)(row << 1);
    speed = rd8((uint16_t)(0xB756 + entry));
    WR8(OBJ->vx_hi[slot], speed);
    speed = rd8((uint16_t)(0xB755 + entry));
    WR8(OBJ->vx_lo[slot], speed);
    left.y = entry;
    left.carry = (row & 0x80) != 0;
    left.speed_lo = speed;
    return left;
}

void abi_SpeedByPlayerSide101B(void)
{
    Speed101B left = SpeedByPlayerSide101B(cpu.x);

    cpu.a = left.speed_lo;
    cpu.y = left.y;
    abi_nz(left.speed_lo);
    abi_flag(P_C, left.carry);
}

/*
 * @routine 12DE:648 RunThenCountClear12DE
 * @run 71:CE48
 * WHAT IT DOES: Runs $CE5E over patterns 4 to $11 while OBJ_WORK_G counts; at zero the object is cleared (Stage 0C's overlay).
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RunThenCountClear12DE(uint8_t slot)
{
    wr8(WorkByteA, 0x04);
    wr8(WorkByteB, 0x12);
    cpu.x = slot;                               /* the resident dissolve step takes the registers */
    cpu.a = 0x12;
    abi_nz(cpu.a);
    call_routine(0xCE55, 0xCE5E);
    if (DEC8(OBJ->work_g[slot]) != 0) {
        return;
    }
    jsr_push(0xCE5D);
    ClearObject(slot);
    jsr_pop();
}

void abi_RunThenCountClear12DE(void)
{
    RunThenCountClear12DE(cpu.x);
}
