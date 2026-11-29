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
#include "calls_b14.h"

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

static void gravity(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyGravity(slot);
    jsr_pop();
}

/* JSR FindFreeSlotFrom30's vector: true when a slot was found, in Y. */
static void move(uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)ApplyVelocity(slot);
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

static void script_at(uint8_t number, uint8_t at_slot, uint16_t ret)
{
    jsr_push(ret);
    (void)StartScriptSlotKind1(number, at_slot);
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

static void copy_back(uint8_t from, uint8_t slot, uint16_t ret)
{
    jsr_push(ret);
    (void)CopyObjectPlaceBack(from, slot);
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

/*
 * @routine 0EBE:386 FaceAndAnimate0EBE
 * @run 71:CB86
 * WHAT IT DOES: Faces the player and runs that side's frame list.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
FrameStep FaceAndAnimate0EBE(uint8_t slot, uint8_t *y)
{
    uint8_t side, value;

    side = side_bit(slot, 0xCB89);                /* Y is the caller's: it picks the list */
    WR8(OBJ->facing_left[slot], side);
    value = rd8((uint16_t)(0xCB9B + *y));
    WR8(ZP->temp10, value);
    value = rd8((uint16_t)(0xCB9B + 1 + *y));
    WR8(ZP->temp11, value);
    return StepObjectFrames(slot, y);
}

void abi_FaceAndAnimate0EBE(void)
{
    uint8_t y = cpu.y;
    FrameStep step = FaceAndAnimate0EBE(cpu.x, &y);

    step_frames_exit_shim(step, y);
}

/*
 * @routine 0EBF:19C FaceAndAnimate0EBF
 * @run 71:D19C
 * WHAT IT DOES: Faces the player and runs that side's frame list.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
FrameStep FaceAndAnimate0EBF(uint8_t slot, uint8_t *y)
{
    uint8_t side, value;

    side = side_bit(slot, 0xD19F);                /* Y is the caller's: it picks the list */
    WR8(OBJ->facing_left[slot], side);
    value = rd8((uint16_t)(0xD1B1 + *y));
    WR8(ZP->temp10, value);
    value = rd8((uint16_t)(0xD1B1 + 1 + *y));
    WR8(ZP->temp11, value);
    return StepObjectFrames(slot, y);
}

void abi_FaceAndAnimate0EBF(void)
{
    uint8_t y = cpu.y;
    FrameStep step = FaceAndAnimate0EBF(cpu.x, &y);

    step_frames_exit_shim(step, y);
}

/*
 * @routine 161C:01C FaceAndAnimate161C
 * @run 70:B81C
 * WHAT IT DOES: Faces the player and runs that side's frame list.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
FrameStep FaceAndAnimate161C(uint8_t slot, uint8_t *y)
{
    uint8_t side, value;

    side = side_bit(slot, 0xB81F);                /* Y is the caller's: it picks the list */
    WR8(OBJ->facing_left[slot], side);
    value = rd8((uint16_t)(0xB831 + *y));
    WR8(ZP->temp10, value);
    value = rd8((uint16_t)(0xB831 + 1 + *y));
    WR8(ZP->temp11, value);
    return StepObjectFrames(slot, y);
}

void abi_FaceAndAnimate161C(void)
{
    uint8_t y = cpu.y;
    FrameStep step = FaceAndAnimate161C(cpu.x, &y);

    step_frames_exit_shim(step, y);
}

/*
 * @routine 05CC:4D8 LoadFrameByArg05CC
 * @run 70:BCD8
 * WHAT IT DOES: In state 0 loads, with the start argument as the frame, in sprite set 6.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadFrameByArg05CC(uint8_t slot)
{
    uint8_t arg;

    if (RD8(OBJ->state[slot]) != 0) {
        return;
    }
    load_record(slot, 0xBCE0);
    arg = RD8(OBJ->start_arg[slot]);
    WR8(OBJ->frame[slot], arg);
    WR8(OBJ->sprite_set[slot], 0x06);
}

void abi_LoadFrameByArg05CC(void)
{
    LoadFrameByArg05CC(cpu.x);
}

/*
 * @routine 13FC:04B ListThenSubstate13FC
 * @run 70:B84B
 * WHAT IT DOES: Runs $B6CC and the list at $B85F; at its end the substate counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenSubstate13FC(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xB84E, 0xB6CC);                /* the resident fall and probe */
    if (step_list(slot, 0xB85F, true, 0xB859) != FRAME_LIST_ENDED) {
        return;
    }
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenSubstate13FC(void)
{
    ListThenSubstate13FC(cpu.x);
}

/*
 * @routine 088C:3E6 LoadScriptInStageFiveClear088C
 * @run 70:BBE6
 * WHAT IT DOES: Loads and clears the object, with script $92 first when the stage asked for is 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadScriptInStageFiveClear088C(uint8_t slot)
{
    load_record(slot, 0xBBE9);
    if (rd8(zStageRequested) == 0x05) {
        push8(slot);
        script_at(0x92, 0x05, 0xBBF7);
        (void)pull8();
    }
    ClearObject(slot);
}

void abi_LoadScriptInStageFiveClear088C(void)
{
    LoadScriptInStageFiveClear088C(cpu.x);
}

/*
 * @routine 101B:281 StartKind9BOnBeat101B
 * @run 70:B281
 * WHAT IT DOES: When bits 1-3 of the wave counter are the start argument, starts kind $9B here in a free slot.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void StartKind9BOnBeat101B(uint8_t slot)
{
    uint8_t beat, to;

    beat = (uint8_t)((rd8(zWaveCounter) >> 1) & 0x07);
    if (beat != RD8(OBJ->start_arg[slot])) {
        return;
    }
    if (!find_free_30(&to, 0xB28E)) {
        return;
    }
    start_at_place(0x9B, slot, to, 0xB295);
}

void abi_StartKind9BOnBeat101B(void)
{
    StartKind9BOnBeat101B(cpu.x);
}

/*
 * @routine 101B:7D8 RestartIntoStateTwo101B
 * @run 70:B7D8
 * WHAT IT DOES: Clears OBJ_WORK_E, runs $B73B and starts state 2 with its animation from the start.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void RestartIntoStateTwo101B(uint8_t slot)
{
    WR8(OBJ->work_e[slot], 0);
    cpu.x = slot;
    call_routine(0xB7DE, 0xB73B);                /* the resident speed by the player's side */
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
    restart_animation(slot);
}

void abi_RestartIntoStateTwo101B(void)
{
    RestartIntoStateTwo101B(cpu.x);
}

/*
 * @routine 101C:6ED LandThenFrame74_101C
 * @run 70:BEED
 * WHAT IT DOES: On landing shows frame $74 for 6 counts, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LandThenFrame74_101C(uint8_t slot, uint8_t y)
{
    Mover mover;

    jsr_push(0xBEF2);
    mover = StopOnLanding(0x06, slot, y, false);
    jsr_pop();
    if (!mover_landed(mover)) {
        return;
    }
    WR8(OBJ->frame[slot], 0x74);
    (void)INC8(OBJ->substate[slot]);
    WR8(OBJ->anim_timer[slot], 0x06);
}

void abi_LandThenFrame74_101C(void)
{
    LandThenFrame74_101C(cpu.x, cpu.y);
}

/*
 * @routine 101F:698 WakeWhenNear101F
 * @run 71:D698
 * WHAT IT DOES: With the player nearer than $50 across, the state counts on; OBJ_WORK_D $80, sprite attribute $10.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WakeWhenNear101F(uint8_t slot)
{
    if (near_x(slot, 0xD69B).distance >= 0x50) {
        return;
    }
    (void)INC8(OBJ->state[slot]);
    WR8(OBJ->work_d[slot], 0x80);
    WR8(OBJ->sprite_attr[slot], 0x10);
}

void abi_WakeWhenNear101F(void)
{
    WakeWhenNear101F(cpu.x);
}

/*
 * @routine 10CC:4FD SoundHitOffWait10CC
 * @run 70:BCFD
 * WHAT IT DOES: Sound $E6, hitbox off, raster stage 3, a wait of $40 in OBJ_WORK_E, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void SoundHitOffWait10CC(uint8_t slot, uint8_t y)
{
    sound(0xE6, slot, y, 0xBD02);
    WR8(OBJ->hitbox_on[slot], 0);
    wr8(zRasterStage, 0x03);
    WR8(OBJ->work_e[slot], 0x40);
    (void)INC8(OBJ->substate[slot]);
}

void abi_SoundHitOffWait10CC(void)
{
    SoundHitOffWait10CC(cpu.x, cpu.y);
}

/*
 * @routine 16CC:25E LoadByPieceSlot16CC
 * @run 70:BA5E
 * WHAT IT DOES: Loads; OBJ_WORK_E and the frame by the slot, counted from $11.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadByPieceSlot16CC(uint8_t slot)
{
    uint8_t piece, value;

    load_record(slot, 0xBA61);
    piece = (uint8_t)(slot - 0x11);
    value = rd8((uint16_t)(0xBA73 + piece));
    WR8(OBJ->work_e[slot], value);
    value = rd8((uint16_t)(0xBA78 + piece));
    WR8(OBJ->frame[slot], value);
}

void abi_LoadByPieceSlot16CC(void)
{
    LoadByPieceSlot16CC(cpu.x);
}

/*
 * @routine 09EC:23B LoadByPieceSlot09EC
 * @run 70:BA3B
 * WHAT IT DOES: Loads; OBJ_WORK_D by the slot counted from $20, frame $38 on from it.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadByPieceSlot09EC(uint8_t slot)
{
    uint8_t piece, value;

    load_record(slot, 0xBA3E);
    piece = (uint8_t)(slot - 0x20);
    value = rd8((uint16_t)(0xBA51 + piece));
    WR8(OBJ->work_d[slot], value);
    WR8(OBJ->frame[slot], (uint8_t)(piece + 0x38));
}

void abi_LoadByPieceSlot09EC(void)
{
    LoadByPieceSlot09EC(cpu.x);
}

/*
 * @routine 0B4C:6F3 ScriptByFrame0B4C
 * @run 70:BEF3
 * WHAT IT DOES: On frames $48-$4A starts that frame's script in slot 5.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
bool ScriptByFrame0B4C(uint8_t slot)
{
    uint8_t index;

    index = (uint8_t)(RD8(OBJ->frame[slot]) - 0x48);
    if (index >= 0x03) {
        return true;                             /* C as the compare with 3 leaves it; the script's start keeps it */
    }
    push8(slot);
    script_at(rd8((uint16_t)(0xBF09 + index)), 0x05, 0xBF07);
    (void)pull8();
    return false;
}

void abi_ScriptByFrame0B4C(void)
{
    abi_flag(P_C, ScriptByFrame0B4C(cpu.x));
}

/*
 * @routine 101B:124 ListThenStateTwo101B
 * @run 70:B124
 * WHAT IT DOES: Runs the list at $B13A; at its end state 2.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenStateTwo101B(uint8_t slot)
{
    if (step_list(slot, 0xB13A, true, 0xB12F) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->state[slot], 0x02);
    WR8(OBJ->substate[slot], 0);
}

void abi_ListThenStateTwo101B(void)
{
    ListThenStateTwo101B(cpu.x);
}

/*
 * @routine 0EBC:0BE CallWhenLowAndDue0EBC
 * @run 70:B8BE
 * WHAT IT DOES: With OBJ_WORK_G 0 and OBJ_WORK_F at least $B8 runs $B3E4.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void CallWhenLowAndDue0EBC(uint8_t slot)
{
    (void)RD8(OBJ->y_lo[slot]);                  /* compared with $D8; either way the code goes on */
    if (RD8(OBJ->work_g[slot]) != 0) {
        return;
    }
    if (RD8(OBJ->work_f[slot]) < 0xB8) {
        return;
    }
    cpu.x = slot;
    call_routine(0xB8D4, 0xB3E4);                /* the resident fall */
}

void abi_CallWhenLowAndDue0EBC(void)
{
    CallWhenLowAndDue0EBC(cpu.x);
}

/*
 * @routine 12DB:08D ClearUnlessScriptFive12DB
 * @run 70:B08D
 * WHAT IT DOES: Once script slot 3's kind is not 5: sets slot 0's OBJ_WORK_E and F, asks the mode (zModeEvents bit 0) and clears.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ClearUnlessScriptFive12DB(uint8_t slot)
{
    if (rd8((uint16_t)(ScriptSlotKind + 3)) == 0x05) {
        return;
    }
    WR8(OBJ->work_e[0], 0x04);
    WR8(OBJ->work_f[0], 0x10);
    wr8(zModeEvents, (uint8_t)(rd8(zModeEvents) | 0x01));
    ClearObject(slot);
}

void abi_ClearUnlessScriptFive12DB(void)
{
    ClearUnlessScriptFive12DB(cpu.x);
}

/*
 * @routine 16CB:267 WaitThenScriptSound16CB
 * @run 70:B267
 * WHAT IT DOES: When OBJ_WORK_D runs out: script $82 in slot 5, substate on, sound $25.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void WaitThenScriptSound16CB(uint8_t slot, uint8_t y)
{
    if (DEC8(OBJ->work_d[slot]) != 0) {
        return;
    }
    push8(slot);
    script_at(0x82, 0x05, 0xB274);
    (void)pull8();
    (void)INC8(OBJ->substate[slot]);
    sound(0x25, slot, y, 0xB27D);
}

void abi_WaitThenScriptSound16CB(void)
{
    WaitThenScriptSound16CB(cpu.x, cpu.y);
}

/*
 * @routine 05CB:734 ListThenWait05CB
 * @run 70:B734
 * WHAT IT DOES: Runs $B706 and the list at $B74D; at its end a wait of $F0, substate on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void ListThenWait05CB(uint8_t slot)
{
    cpu.x = slot;
    call_routine(0xB737, 0xB706);                /* the resident sink */
    if (step_list(slot, 0xB74D, true, 0xB742) != FRAME_LIST_ENDED) {
        return;
    }
    WR8(OBJ->work_e[slot], 0xF0);
    (void)INC8(OBJ->substate[slot]);
}

void abi_ListThenWait05CB(void)
{
    ListThenWait05CB(cpu.x);
}

/*
 * @routine 088B:4DD FallThenLandCall088B
 * @run 70:B4DD
 * WHAT IT DOES: Moves and falls; above Y $18, or no longer rising, runs $B784 and the substate counts on.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FallThenLandCall088B(uint8_t slot)
{
    move(slot, 0xB4E0);
    gravity(slot, 0xB4E3);
    if (RD8(OBJ->y_lo[slot]) >= 0x18) {
        if ((RD8(OBJ->vy_hi[slot]) & 0x80) != 0) {
            return;
        }
    }
    cpu.x = slot;
    call_routine(0xB4F2, 0xB784);                /* the resident timers' clear */
    (void)INC8(OBJ->substate[slot]);
}

void abi_FallThenLandCall088B(void)
{
    FallThenLandCall088B(cpu.x);
}

/*
 * @routine 09EC:31A LoadThenRideSlot10_09EC
 * @run 70:BB1A
 * WHAT IT DOES: Loads in state 0; after it stays at slot $10's place running the list at $BB33.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void LoadThenRideSlot10_09EC(uint8_t slot)
{
    uint8_t y = 0x10;

    if (RD8(OBJ->state[slot]) == 0) {
        load_record(slot, 0xBB22);
        return;
    }
    copy_back(0x10, slot, 0xBB28);
    WR8(ZP->temp10, 0x33);
    WR8(ZP->temp11, 0xBB);
    (void)StepObjectFrames(slot, &y);
}

void abi_LoadThenRideSlot10_09EC(void)
{
    LoadThenRideSlot10_09EC(cpu.x);
}

/*
 * @routine 0E0C:56E StartSevenKind26_0E0C
 * @run 70:BD6E
 * WHAT IT DOES: Starts numbered kind $26 objects in slots $18-$1E.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
uint8_t StartSevenKind26_0E0C(uint8_t slot)
{
    uint8_t object = 0x18, value;

    WR8(ZP->temp00, 0);
    do {
        clear_slot(object, 0xBD75);
        start_at_place(0x26, slot, object, 0xBD7A);
        value = RD8(ZP->temp00);
        WR8(OBJ->start_arg[object], value);
        (void)INC8(ZP->temp00);
        object++;
    } while (object < 0x1F);
    return object;
}

void abi_StartSevenKind26_0E0C(void)
{
    cpu.y = StartSevenKind26_0E0C(cpu.x);    /* the Y its caller's sound command keeps */
}

/*
 * @routine 0F6C:7FD FaceCallStateTwelve0F6C
 * @run 70:BFFD
 * WHAT IT DOES: Faces the player, OBJ_WORK_D 1, runs $C35F and goes to state 12.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: X object. Exit: as the last call, compare or load left them.
 */
void FaceCallStateTwelve0F6C(uint8_t slot)
{
    uint8_t side;

    side = side_bit(slot, 0xC000);
    WR8(OBJ->facing_left[slot], side);
    WR8(OBJ->work_d[slot], 0x01);
    cpu.x = slot;
    call_routine(0xC00D, 0xC35F);                /* the resident list restart */
    WR8(OBJ->state[slot], 0x0C);
    WR8(OBJ->substate[slot], 0);
}

void abi_FaceCallStateTwelve0F6C(void)
{
    FaceCallStateTwelve0F6C(cpu.x);
}

/*
 * @routine 0EBF:57F ClearOneEmptyOf20to27_0EBF
 * @run 71:D57F
 * WHAT IT DOES: Finds an empty slot in $20-$27 and clears it; carry set when there is one.
 * HOW: The calls in turn.
 * WAITS: no.
 * Entry: Exit: as the last call, compare or load left them.
 */
bool ClearOneEmptyOf20to27_0EBF(uint8_t *empty)
{
    uint8_t object = 0x20;

    while (RD8(OBJ->kind[object]) != 0) {
        object++;
        if (object >= 0x28) {
            *empty = object;
            return false;
        }
    }
    clear_slot(object, 0xD590);
    *empty = object;
    return true;
}

void abi_ClearOneEmptyOf20to27_0EBF(void)
{
    uint8_t object;
    bool found = ClearOneEmptyOf20to27_0EBF(&object);

    cpu.y = object;                             /* its caller takes C and the slot in Y */
    abi_flag(P_C, found);
}
