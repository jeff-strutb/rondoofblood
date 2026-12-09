/*
 * Maria walking (state 1) and crouching (state 2), and the slide she starts from a crouch (01DD-01DF, bank $6D).
 *
 * The crouch's steps by OBJ_SUBSTATE (MariaCrouchSteps): crouched, the crouching attack, nothing, the crouch's start,
 * standing up. Its ground checks, like the stand's, end the step themselves when one fires (PLA, PLA and a JMP), and
 * MariaAnimationWait ends a step while the animation runs the same way.
 *
 * The slide: jump pressed while crouched with a direction held, not at that edge of the screen, and nothing of bit 1
 * ahead of her. It is state $0D with the direction still held, else $0F, at X speed $02C0 the way she faces. A tile
 * of bit 3 under her (or 8 rows less below) starts MariaBit3Burst; otherwise slots 1 and 2 are replaced as kind 4.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_SLIDE_HELD = 0x0D, STATE_SLIDE = 0x0F,
    STEP_ATTACK = 1, STEP_RISE = 4,
    ANIMATION_CROUCH_RISE = 0x0F, ANIMATION_CROUCH_ATTACK = 0x21, ANIMATION_SLIDE_HELD = 0x16, ANIMATION_SLIDE = 0x17,
    PAD_RIGHT = 0x20, PAD_LEFT = 0x80, PAD_SIDES = 0xA0,
    EDGE_LEFT = 0x10, EDGE_RIGHT = 0xF0, AHEAD_BELOW = 0x10, NEAR_BELOW = 0x08, TILE_AHEAD_BLOCKS = 0x02,
    TILE_BIT3 = 0x08, BURST_SOUND = 0x23, BURST_KIND = 1, BURST_SCRIPT = 8, BURST_DROP = 0x10,
    BURST_TYPE = 0x9A, BURST_OBJECTS = 6, SCRIPT_SLOT_PLAYER = 7, KIND_REPLACED = 4, KIND_REPLACED_5 = 5,
    CROUCH_STEP_DOWN = 0xA8AD, CROUCH_STEP_ATTACK = 0xA912, CROUCH_STEP_NONE = 0xA8AC, CROUCH_STEP_START = 0xA923,
    CROUCH_STEP_RISE = 0xA93A
};

#define MariaCrouchSteps_TBL MariaCrouchSteps
#define MariaSlideAhead_TBL MariaSlideAhead
#define MariaSlideSpeeds_TBL MariaSlideSpeeds

/*
 * What callers read: after her state frame nothing. MariaCrouchChecks returns whether it dropped its caller's
 * return; MariaSlideCheck the C its callers branch on; MariaReadAhead the bit they test. The stage's terrain read
 * (MariaReadBelow) takes no register: TerrainTileRead never reads X and loads Y before it reads it.
 */

/* PLA PLA: her caller's return taken off the stack. */
static void drop_caller(void)
{
    (void)pull8();
    (void)pull8();
}


/*
 * @routine 01DD:7EB MariaStateWalk
 * @run 6D:A7EB
 * WHAT IT DOES: State 1, walking: the columns under her and a floor (one row lower if not), else she falls; the jump,
 * a landing, the item crash, the attack, a ledge, MariaUpHeld's crouch; then her animation ticks and, while the way she
 * faces is held, she keeps the walking speed; let go, she stands.
 * HOW: MariaReadColumns and MariaFloorCheck (twice, with INC of her Y between), MariaJumpPressed, MariaLandOnFloor,
 * MariaTryItemCrash, MariaUseItem, MariaLedgeCheck, MariaUpHeld, each carry set ending in its JMP; MariaAnimationTick;
 * BBR5 or BBR7 of zPadHeld by OBJ_FACING_LEFT; the tail JMPs to MariaSpeedWalk and MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateWalk(void)
{
    FloorResult floor;
    ItemCrash crash;
    TurnWindow use;
    LedgeFound ledge;
    bool jump, up;

    JSR_AT(0xA7EE, (void)MariaReadColumns());
    JSR_AT(0xA7F1, floor = MariaFloorCheck());
    if (floor.how == FLOOR_NONE) {
        INC8(OBJ->y_lo[OBJECT_PLAYER]);
        JSR_AT(0xA7F9, (void)MariaReadColumns());
        JSR_AT(0xA7FC, floor = MariaFloorCheck());
        if (floor.how == FLOOR_NONE) {
            MariaToFall();
            return;
        }
    }
    JSR_AT(0xA804, jump = MariaJumpPressed());
    if (jump) {
        MariaJump();
        return;
    }
    JSR_AT(0xA80C, (void)MariaLandOnFloor());
    JSR_AT(0xA80F, crash = MariaTryItemCrash());
    if (crash.how == CRASH_STARTED) {
        MariaCrashOnGround();
        return;
    }
    JSR_AT(0xA817, use = MariaUseItem());
    if (use.end.c_set && use.end.c) {
        (void)MariaAttack();
        return;
    }
    JSR_AT(0xA81F, ledge = ledge_found(MariaLedgeCheck()));
    if (ledge.found) {
        MariaClimbStart(ledge.column);
        return;
    }
    JSR_AT(0xA827, up = MariaUpHeld());
    if (up) {
        MariaCrouch();
        return;
    }
    JSR_AT(0xA82F, (void)MariaAnimationTick());
    if (RD8(OBJ->facing_left[OBJECT_PLAYER]) == 0) {
        if (!(RD8(ZP->pad_held) & PAD_RIGHT)) {
            MariaStand();
            return;
        }
        MariaSpeedWalk();
        return;
    }
    if (!(RD8(ZP->pad_held) & PAD_LEFT)) {
        MariaStand();
        return;
    }
    MariaSpeedWalk();
}

void abi_MariaStateWalk(void)
{
    MariaStateWalk();
}


/*
 * @routine 01DE:09C MariaStateCrouch
 * @run 6D:A89C
 * WHAT IT DOES: State 2, crouching: the step's handler from MariaCrouchSteps (crouched, the attack, nothing, going
 * down, standing up).
 * HOW: MariaStepIndex, then the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateCrouch(void)
{
    uint8_t step, doubled, lo;
    uint16_t target;

    JSR_AT(0xA89F, step = MariaStepIndex());
    doubled = (uint8_t)(step << 1);
    lo = TBL8(MariaCrouchSteps, doubled);
    target = (uint16_t)(lo | (TBL8(MariaCrouchSteps, doubled + 1) << 8));
    switch (target) {
    case CROUCH_STEP_DOWN:
        MariaCrouchFrame();
        break;
    case CROUCH_STEP_ATTACK:
        MariaCrouchAttackFrame();
        break;
    case CROUCH_STEP_NONE:
        MariaCrouchIdle();
        break;
    case CROUCH_STEP_START:
        MariaCrouchStart();
        break;
    case CROUCH_STEP_RISE:
        MariaStandUp();
        break;
    default:
        cpu.a = doubled;                                  /* its code, entered as the JMP leaves the processor */
        cpu.x = doubled;
        abi_nz(doubled);
        abi_flag(P_C, (step & 0x80) != 0);
        run_routine(target);
        break;
    }
}

void abi_MariaStateCrouch(void)
{
    MariaStateCrouch();
}


/*
 * @routine 01DE:0AC MariaCrouchIdle
 * @run 6D:A8AC
 * WHAT IT DOES: Step 2 of the crouch: nothing.
 * HOW: RTS.
 * WAITS: no.
 * Entry: nothing. Exit: all registers and flags kept.
 */
void MariaCrouchIdle(void)
{
}

void abi_MariaCrouchIdle(void)
{
    MariaCrouchIdle();
}


/*
 * @routine 01DE:0AD MariaCrouchFrame
 * @run 6D:A8AD
 * WHAT IT DOES: Step 0 of the crouch: the crouch's checks; with neither up nor a mark above her (MariaUpOrMarkedAbove
 * clear), she starts to stand; a slide, she slides; else she faces the way the pad was pressed.
 * HOW: MariaCrouchChecks, MariaUpOrMarkedAbove's carry, MariaSlideCheck's carry and the JMP to MariaSlideStart; zPadPressed
 * on into MariaFaceByPad.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaCrouchFrame(void)
{
    UpOrMarked up;
    bool slide;

    jsr_push(0xA8B0);
    if (MariaCrouchChecks()) {
        return;                                           /* the checks took this routine's return */
    }
    jsr_pop();
    JSR_AT(0xA8B3, up = MariaUpOrMarkedAbove());
    if (!up.c) {
        MariaCrouchRise();
        return;
    }
    JSR_AT(0xA8B8, slide = MariaSlideCheck());
    if (slide) {
        MariaSlideStart();
        return;
    }
    MariaFaceByPad(RD8(ZP->pad_pressed));                 /* on into it */
}

void abi_MariaCrouchFrame(void)
{
    MariaCrouchFrame();
}


/*
 * @routine 01DE:0BF MariaFaceByPad
 * @run 6D:A8BF
 * WHAT IT DOES: Faces her the way a pad byte holds right or left (bit 5 right, bit 7 left); neither or both, no change.
 * HOW: AND #$A0 and two compares; STZ then INC of OBJ_FACING_LEFT.
 * WAITS: no.
 * Entry: A the pad's bits. Exit: nothing its callers read (MariaSlideCheck goes on to MariaJumpPressed).
 */
void MariaFaceByPad(uint8_t pad)
{
    uint8_t sides = (uint8_t)(pad & PAD_SIDES);

    if (sides == 0 || sides == PAD_SIDES) {
        return;
    }
    WR8(OBJ->facing_left[OBJECT_PLAYER], 0);
    if (sides == PAD_RIGHT) {
        return;
    }
    INC8(OBJ->facing_left[OBJECT_PLAYER]);
}

void abi_MariaFaceByPad(void)
{
    MariaFaceByPad(cpu.a);
}


/*
 * @routine 01DE:0D2 MariaCrouchRise
 * @run 6D:A8D2
 * WHAT IT DOES: Starts her standing up from the crouch: animation $0F, step 4.
 * HOW: MariaSetAnimation, then the store.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrouchRise(void)
{
    JSR_AT(0xA8D7, (void)MariaSetAnimation(ANIMATION_CROUCH_RISE));
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_RISE);
}

void abi_MariaCrouchRise(void)
{
    MariaCrouchRise();
}


/*
 * @routine 01DE:0DD MariaCrouchChecks
 * @run 6D:A8DD
 * WHAT IT DOES: The checks a crouch's step makes first: the columns under her; no footing, she falls; a landing; then
 * the item crash and the attack button. When one fires, the step ends there: its return address is pulled and the
 * fall, the item crash or the crouching attack runs in its place.
 * HOW: MariaReadColumns, MariaHasNoFooting, MariaLandOnFloor, MariaTryItemCrash, MariaUseItem; PLA, PLA and the JMP to
 * MariaToFall, MariaCrashOnGround or MariaCrouchAttack.
 * WAITS: no.
 * Entry: nothing. Exit: true when it dropped its caller's return (PLA PLA) and went on to her fall, crash or attack:
 * the caller then ends at once. False: nothing its callers read (each makes its next call).
 */
bool MariaCrouchChecks(void)
{
    FootingCheck footing;
    ItemCrash crash;
    TurnWindow use;

    JSR_AT(0xA8E0, (void)MariaReadColumns());
    JSR_AT(0xA8E3, footing = MariaHasNoFooting());
    if (footing.no_floor) {
        drop_caller();
        MariaToFall();
        return true;
    }
    JSR_AT(0xA8E8, (void)MariaLandOnFloor());
    JSR_AT(0xA8EB, crash = MariaTryItemCrash());
    if (crash.how == CRASH_STARTED) {
        drop_caller();
        MariaCrashOnGround();
        return true;
    }
    JSR_AT(0xA8F0, use = MariaUseItem());
    if (use.end.c_set && use.end.c) {
        drop_caller();
        MariaCrouchAttack();
        return true;
    }
    return false;
}

void abi_MariaCrouchChecks(void)
{
    (void)MariaCrouchChecks();
}


/*
 * @routine 01DE:102 MariaCrouchAttack
 * @run 6D:A902
 * WHAT IT DOES: Her attack from the crouch: what the attack button said (MariaAttack); if it started her attack's
 * object, step 1 and animation $21.
 * HOW: MariaAttack's Z; the tail JMP to MariaSetAnimation.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrouchAttack(void)
{
    bool started;

    JSR_AT(0xA905, started = MariaAttack());
    if (!started) {
        return;
    }
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_ATTACK);
    (void)MariaSetAnimation(ANIMATION_CROUCH_ATTACK);
}

void abi_MariaCrouchAttack(void)
{
    MariaCrouchAttack();
}


/*
 * @routine 01DE:112 MariaCrouchAttackFrame
 * @run 6D:A912
 * WHAT IT DOES: Step 1 of the crouch, the attack: while her animation runs, as step 0; when it has stopped, the attack
 * button's outcome cleared and back to step 0.
 * HOW: MariaAnimationRunning's Z; the JMP to MariaCrouchFrame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrouchAttackFrame(void)
{
    AnimationStep running;

    JSR_AT(0xA915, running = MariaAnimationRunning());
    if (!animation_z(running)) {
        MariaCrouchFrame();
        return;
    }
    WR8(PVARS->attack_kind, 0);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaCrouchAttackFrame(void)
{
    MariaCrouchAttackFrame();
}


/*
 * @routine 01DE:123 MariaCrouchStart
 * @run 6D:A923
 * WHAT IT DOES: Step 3 of the crouch, going down: the pad's forced presses off, the crouch's checks, a slide; while her
 * animation runs, nothing more; when it has stopped, step 0.
 * HOW: MariaPadForcesOff, MariaCrouchChecks, MariaSlideCheck and the JMP to MariaSlideStart; MariaAnimationWait, which
 * ends the step while the animation runs.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaCrouchStart(void)
{
    AnimationWaitEnd wait;
    bool slide;

    JSR_AT(0xA926, MariaPadForcesOff());
    jsr_push(0xA929);
    if (MariaCrouchChecks()) {
        return;
    }
    jsr_pop();
    JSR_AT(0xA92C, slide = MariaSlideCheck());
    if (slide) {
        MariaSlideStart();
        return;
    }
    jsr_push(0xA934);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;
    }
    jsr_pop();
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaCrouchStart(void)
{
    MariaCrouchStart();
}


/*
 * @routine 01DE:13A MariaStandUp
 * @run 6D:A93A
 * WHAT IT DOES: Step 4 of the crouch, standing up: the stand's ground checks; while her animation runs, nothing more;
 * when it has stopped, she stands.
 * HOW: MariaGroundChecks, MariaAnimationWait, then the tail JMP to MariaStand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStandUp(void)
{
    AnimationWaitEnd wait;

    jsr_push(0xA93D);
    if (MariaGroundChecks()) {
        return;
    }
    jsr_pop();
    jsr_push(0xA940);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;
    }
    jsr_pop();
    MariaStand();
}

void abi_MariaStandUp(void)
{
    MariaStandUp();
}


/*
 * @routine 01DE:7DF MariaReplaceSlotsOneTwoKind5
 * @run 6D:AFDF
 * WHAT IT DOES: As MariaReplaceSlotsOneTwo, with kind 5: slots 1 and 2 cleared as kind 5, each unless it holds kind 1
 * or 2.
 * HOW: Y 5, then a branch into MariaReplaceSlotsOneTwo past its LDY: OBJ_KIND compared with 1 and 2; a BSR to
 * MariaClearSlotAsKind for slot 1, a run on into it for slot 2.
 * WAITS: no.
 * Entry: nothing. Exit: X 2, Y 5; MariaLandOnMarked's SoundCommand takes them (the driver keeps X and Y).
 */
void MariaReplaceSlotsOneTwoKind5(void)
{
    uint8_t slot, kind;

    for (slot = 1; slot <= 2; slot++) {
        kind = RD8(OBJ->kind[slot]);
        if (kind == 1 || kind == 2) {
            continue;
        }
        if (slot == 1) {
            JSR_AT(0xAFCB, (void)MariaClearSlotAsKind(slot, KIND_REPLACED_5));
        } else {
            (void)MariaClearSlotAsKind(slot, KIND_REPLACED_5);
        }
    }
}

void abi_MariaReplaceSlotsOneTwoKind5(void)
{
    MariaReplaceSlotsOneTwoKind5();
}


/*
 * @routine 01DE:7E3 MariaCheckBit3Under
 * @run 6D:AFE3
 * WHAT IT DOES: Starts MariaBit3Burst when any of the three columns under her read bit 3.
 * HOW: RichterColumnHit's first three ORed; a branch into MariaBit3Burst.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each loads A or calls next).
 */
void MariaCheckBit3Under(void)
{
    uint8_t value;

    value = RD8(PVARS->column_hit[0]);
    value |= RD8(PVARS->column_hit[1]);
    value |= RD8(PVARS->column_hit[2]);
    if (value & TILE_BIT3) {
        MariaBit3Burst();
    }
}

void abi_MariaCheckBit3Under(void)
{
    MariaCheckBit3Under();
}


/*
 * @routine 01DE:7F1 MariaBit3Burst
 * @run 6D:AFF1
 * WHAT IT DOES: Sound $23; each of slots 2 and 1 that holds kind 1 is emptied and starts the hit's script 8; then six
 * objects of type $9A start where she is, 16 rows below her (MariaStart9AObjects with 0), her Y put back after.
 * HOW: SoundCommand; OBJ_KIND less one; ClearObject, MariaStartHitScript; her Y bytes on the stack around the 16-bit add.
 * The slots are counted down in X, which MariaStartHitScript leaves 7: after a hit the count goes on from slot 6.
 * WAITS: no.
 * Entry: nothing (SoundCommand and MariaStart9AObjects only push the X and Y they are given and pull them back: not
 * game state). Exit: nothing its callers read (each loads A next, or ends a frame).
 */
void MariaBit3Burst(void)
{
    uint8_t slot, kind, lo, hi;
    Sum low;

    JSR_AT(0xAFF6, (void)SoundCommand(BURST_SOUND, 0, 0));
    /* X counts the slots down; MariaStartHitScript leaves X 7, so after a hit the count runs on from slot 6. */
    slot = 2;
    do {
        kind = RD8(OBJ->kind[slot]);
        if ((uint8_t)(kind - 1) == 0) {
            JSR_AT(0xB001, ClearObject(slot));
            JSR_AT(0xB006, MariaStartHitScript(BURST_SCRIPT));
            slot = SCRIPT_SLOT_PLAYER;
        }
        slot--;
    } while (slot != 0);
    lo = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    push8(lo);
    low = add_bytes(lo, BURST_DROP, false);
    WR8(OBJ->y_lo[OBJECT_PLAYER], low.value);
    hi = RD8(OBJ->y_hi[OBJECT_PLAYER]);
    push8(hi);
    WR8(OBJ->y_hi[OBJECT_PLAYER], add_bytes(hi, 0, low.carry).value);
    JSR_AT(0xB01F, MariaStart9AObjects(0, 0));            /* A 0 (CLA); X 0 from the count, the source object */
    WR8(OBJ->y_hi[OBJECT_PLAYER], pull8());
    WR8(OBJ->y_lo[OBJECT_PLAYER], pull8());
}

void abi_MariaBit3Burst(void)
{
    MariaBit3Burst();
}


/*
 * @routine 01DF:028 MariaStart9AObjects
 * @run 6D:B028
 * WHAT IT DOES: Starts six objects of type $9A where object X is, in free slots from $30: each with OBJ_WORK_D the
 * value given and OBJ_WORK_E its number, 0 to 5. With no free slot, stops there.
 * HOW: zTemp00 the value, zBurstCount the count; FindFreeSlotFrom30, StartObjectAtPlace (both through the kernel's
 * vectors). Y is kept on the stack.
 * WAITS: no.
 * Entry: A the value for OBJ_WORK_D, X the object they start from (Y is pushed and pulled back: not game state).
 * Exit: nothing its one caller (MariaBit3Burst) reads: it pulls A next.
 */
void MariaStart9AObjects(uint8_t value, uint8_t from)
{
    uint8_t count = 0, slot, last = 0;
    bool found;

    WR8(ZP->temp00, value);
    push8(0);                                             /* PHY: the Y pushed is not game state */
    for (;;) {
        WR8(ZP->burst_count, count);
        JSR_AT(0xB031, slot = FindFreeSlotFrom30(&last, &found));
        if (!found) {
            break;
        }
        value = RD8(ZP->temp00);
        WR8(OBJ->work_d[slot], value);
        JSR_AT(0xB03D, (void)StartObjectAtPlace(BURST_TYPE, from, slot));
        value = RD8(ZP->burst_count);
        WR8(OBJ->work_e[slot], value);
        count = RD8(ZP->burst_count);
        count++;
        if (count >= BURST_OBJECTS) {
            break;
        }
    }
    (void)pull8();
}

void abi_MariaStart9AObjects(void)
{
    MariaStart9AObjects(cpu.a, cpu.x);
}


/*
 * @routine 01DF:04B MariaSlideCheck
 * @run 6D:B04B
 * WHAT IT DOES: Whether she slides from the crouch: she faces the way the pad holds (MariaFaceByPad); with the jump
 * pressed, short of the screen's edge that way ($10 left, $F0 right) and with no bit 1 ahead of her (7 across), C
 * set. Else C clear and her facing put back.
 * HOW: The facing on the stack; MariaFaceByPad with zPadHeld, MariaJumpPressed, the edge, MariaSlideAhead by the
 * facing and a BSR to MariaReadAhead.
 * WAITS: no.
 * Entry: nothing. Exit: C (the result) set when she may slide (her facing set by the pad); clear, her facing put
 * back. Its callers branch on C and read nothing else.
 */
bool MariaSlideCheck(void)
{
    uint8_t before, facing, value;
    bool jump;

    before = RD8(OBJ->facing_left[OBJECT_PLAYER]);
    push8(before);
    JSR_AT(0xB054, MariaFaceByPad(RD8(ZP->pad_held)));
    JSR_AT(0xB057, jump = MariaJumpPressed());
    if (jump) {
        facing = RD8(OBJ->facing_left[OBJECT_PLAYER]);
        value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
        if (facing != 0 ? value > EDGE_LEFT : value < EDGE_RIGHT) {
            facing = RD8(OBJ->facing_left[OBJECT_PLAYER]);
            JSR_AT(0xB078, value = MariaReadAhead(TBL8(MariaSlideAhead, facing)));
            if (value == 0) {
                (void)pull8();
                return true;
            }
        }
    }
    WR8(OBJ->facing_left[OBJECT_PLAYER], pull8());
    return false;
}

void abi_MariaSlideCheck(void)
{
    abi_flag(P_C, MariaSlideCheck());
}


/*
 * @routine 01DF:083 MariaReadAhead
 * @run 6D:B083
 * WHAT IT DOES: Reads the terrain a given distance across from her and 16 rows below, for bit 1.
 * HOW: The distance plus her X to zTemp00, her Y plus $10 and its carry, MariaReadBelow; AND #2.
 * WAITS: no.
 * Entry: A the distance across. Exit: A the read's bit 1 (the result), Z from it; its one caller branches on Z.
 */
uint8_t MariaReadAhead(uint8_t distance)
{
    uint8_t value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    Sum row;
    TileRead read;

    WR8(ZP->temp00, (uint8_t)(distance + value));
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    row = add_bytes(value, AHEAD_BELOW, false);
    JSR_AT(0xB092, read = MariaReadBelow(row.value, row.carry));
    return (uint8_t)(tile_answer(read) & TILE_AHEAD_BLOCKS);
}

void abi_MariaReadAhead(void)
{
    cpu.a = MariaReadAhead(cpu.a);
    abi_nz(cpu.a);
}

/* A read of the tile at her X, `below` rows down, for bit 3. */
static bool bit3_below(uint8_t below, uint16_t ret)
{
    uint8_t value;
    Sum row;
    TileRead read;

    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    row = add_bytes(value, below, false);
    JSR_AT(ret, read = MariaReadBelow(row.value, row.carry));
    return (tile_answer(read) & TILE_BIT3) != 0;
}


/*
 * @routine 01DF:097 MariaSlideStart
 * @run 6D:B097
 * WHAT IT DOES: Starts her slide: a tile of bit 3 under her (16 rows below, or else 8) starts MariaBit3Burst,
 * otherwise slots 1 and 2 are replaced as kind 4; she stops, takes the slide's speed the way she faces, and is in
 * state $0D (animation $16) with left or right still held, else state $0F (animation $17), step 0.
 * HOW: MariaReadBelow twice at her X; MariaBit3Burst or MariaReplaceSlotsOneTwo; MariaStopMoving; MariaSlideSpeeds by
 * the facing doubled; TST of zPadHeld; the tail JMP to MariaSetAnimation.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaSlideStart(void)
{
    uint8_t index;

    if (bit3_below(AHEAD_BELOW, 0xB0A5)) {
        JSR_AT(0xB0AC, MariaBit3Burst());
    } else if (bit3_below(NEAR_BELOW, 0xB0BC)) {
        JSR_AT(0xB0C3, MariaBit3Burst());
    } else {
        JSR_AT(0xB0C8, (void)MariaReplaceSlotsOneTwo());
    }
    JSR_AT(0xB0CB, MariaStopMoving());
    index = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) << 1);
    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaSlideSpeeds, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaSlideSpeeds, index + 1));
    if (RD8(ZP->pad_held) & PAD_SIDES) {
        WR8(OBJ->state[OBJECT_PLAYER], STATE_SLIDE_HELD);
        WR8(OBJ->substate[OBJECT_PLAYER], 0);
        (void)MariaSetAnimation(ANIMATION_SLIDE_HELD);
        return;
    }
    WR8(OBJ->state[OBJECT_PLAYER], STATE_SLIDE);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    (void)MariaSetAnimation(ANIMATION_SLIDE);
}

void abi_MariaSlideStart(void)
{
    MariaSlideStart();
}
