/*
 * Maria in the air (01DE, bank $6D): the jump (states 3, 11 and 12), the fall (state 4), the hard landing (state $0A),
 * her second jump in the air, and how she lands: on the floor, on a marked floor (the ledge marks bits 2 and 5 of a
 * column), or onto a ledge's hold from the jump.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_CROUCH = 2, STATE_JUMP = 3, STATE_LANDED = 0x0A, STATE_LANDING_LOW = 0x0D,
    STEP_SECOND_JUMP = 4,
    ANIMATION_LANDED = 0x10, ANIMATION_SECOND_JUMP = 0x0C, ANIMATION_SECOND_JUMP_UP = 0x14, ANIMATION_HOVER = 0x11,
    FRAME_CROUCHED = 0x1B, HOVER_STEPS = 4,
    SOUND_LANDED = 2, HARD_LANDING = 6, LANDING_SPEED_TOP = 7,
    SECOND_JUMP_VY_HI = 0xFD, FALL_GRAVITY = 0x48, LIGHT_GRAVITY = 0x30, FALL_SPEED_TOP = 7,
    MARK_FLOOR = 0x24, MARK_DOWN_ONLY = 0x20, MARK_TOO_HIGH = 0x10, FEET_ROW_LIMIT = 3, FEET_FALL_VY_HI = 3,
    PAD_UP = 0x10, PAD_RIGHT = 0x20, PAD_LEFT = 0x80,
    LEDGE_ACROSS = 8, LEDGE_BACK = 0xF8, LEDGE_LOW_BELOW = 0x0E, LEDGE_FAR_BELOW = 0x1E, LEDGE_FLOOR_BELOW = 0x16,
    LEDGE_BIT = 0x04, HOLD_STOPPED = 0xFF, LEDGE_BEHIND_POSES = 2
};

#define MariaLedgeStates_TBL MariaLedgeStates
#define MariaLedgeFrames_TBL MariaLedgeFrames
#define MariaLedgeAnimations_TBL MariaLedgeAnimations
#define MariaLedgeNudgeX_TBL MariaLedgeNudgeX
#define MariaLedgeNudgeY_TBL MariaLedgeNudgeY
#define MariaLedgeNudgeXBehind_TBL MariaLedgeNudgeXBehind
#define MariaLedgeNudgeYBehind_TBL MariaLedgeNudgeYBehind
#define MariaFallDriftSpeeds_TBL MariaFallDriftSpeeds

/*
 * What callers read: after her state frame nothing. MariaFeetOnMarkedFloor gives the C its callers branch on,
 * MariaLedgeFloorBelow the bit they test, MariaLedgeHoldAt the facing it leaves in X; MariaJumpLand takes the column
 * the floor check left in X. The shared probes give their exits only through their shims (SHIM_EXIT, maria.h).
 */

static void ledge_ahead(void);

/* The floor check's C (a floor found) and its X (the column). */
static bool floor_here(FloorResult floor)
{
    return floor.how != FLOOR_NONE;
}

/* MariaMarkedAbove's Z: no column of bit $02 above her. */
static bool marked_none(MarkedColumns marked)
{
    return marked.column < 0 || (marked.answer & 0x02) == 0;
}

/* MariaOnMarkedFloor's C: she stands on a marked floor (or one marked for down). */
static bool on_marked(MarkedFloor floor)
{
    return floor.how == FLOOR_MARKED || floor.how == FLOOR_MARKED_DOWN;
}

/* $AA76 on, $ACA0 on: the columns, the floor and, under the floor's column, solid ground: then her landing. */
static bool lands(uint16_t ret_columns, uint16_t ret_floor, uint16_t ret_solid)
{
    FloorResult floor;
    ColumnRead solid;

    JSR_AT(ret_columns, (void)MariaReadColumns());
    JSR_AT(ret_floor, floor = MariaFloorCheck());
    if (!floor_here(floor)) {
        return false;
    }
    JSR_AT(ret_solid, solid = MariaSolidUnderColumn(floor.column));
    if (solid_answer(solid) != 0) {                   /* BNE on its answer */
        return false;
    }
    MariaJumpLand(floor.column);
    return true;
}


/*
 * @routine 01DE:1F0 MariaGravityLight
 * @run 6D:A9F0
 * WHAT IT DOES: Light gravity: her Y speed $0030 more, held to $07xx on the way down (the low byte cleared there).
 * HOW: A 16-bit add; a high byte of 7 or more, not negative, clears the low.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaGravityLight(void)
{
    uint8_t value;
    Sum lo;

    value = RD8(OBJ->vy_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, LIGHT_GRAVITY, false);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], lo.value);
    value = RD8(OBJ->vy_hi[OBJECT_PLAYER]);
    value = add_bytes(value, 0, lo.carry).value;
    WR8(OBJ->vy_hi[OBJECT_PLAYER], value);
    if (!(value & 0x80) && value >= FALL_SPEED_TOP) {
        WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    }
}

void abi_MariaGravityLight(void)
{
    MariaGravityLight();
}


/*
 * @routine 01DE:241 MariaFeetOnMarkedFloor
 * @run 6D:AA41
 * WHAT IT DOES: Whether her feet land on a marked floor: below row $10, under her feet a mark of bit 5, or of bit 2
 * with up held, and the feet's row in it (zTemp02) under 3: C set. A row of 3 or more starts her falling at $0300
 * instead, C clear.
 * HOW: MariaReadUnderFeet; the tests; the tails of MariaOnMarkedFloor (SEC or CLC, RTS).
 * WAITS: no.
 * Entry: nothing. Exit: C (the result) set when her feet are on a marked floor she lands on (through
 * MariaOnMarkedFloor's SEC; its CLC otherwise); its callers branch on C and read nothing else.
 */
bool MariaFeetOnMarkedFloor(void)
{
    ColumnRead under;
    Cpu after;
    uint8_t marks;

    if (RD8(OBJ->y_lo[OBJECT_PLAYER]) < MARK_TOO_HIGH) {
        return false;
    }
    JSR_AT(0xAA4B, under = MariaReadUnderFeet());
    SHIM_EXIT(after, under_feet_exit_shim(under));
    marks = (uint8_t)(after.a & MARK_FLOOR);
    if (marks == 0) {
        return false;
    }
    if ((marks & MARK_DOWN_ONLY) == 0 && !(RD8(ZP->pad_held) & PAD_UP)) {
        return false;
    }
    if (RD8(ZP->temp02) >= FEET_ROW_LIMIT) {
        return true;
    }
    WR8(OBJ->vy_hi[OBJECT_PLAYER], FEET_FALL_VY_HI);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    return false;
}

void abi_MariaFeetOnMarkedFloor(void)
{
    abi_flag(P_C, MariaFeetOnMarkedFloor());
}

/* $AA86 on, $ACCB on: the marked floors: true when she landed on one (the routine has ended). */
static bool marked_landing(uint16_t ret_on, uint16_t ret_feet)
{
    MarkedFloor floor;
    bool feet;

    JSR_AT(ret_on, floor = MariaOnMarkedFloor());
    if (on_marked(floor)) {
        MariaLandOnMarked();
        return true;
    }
    JSR_AT(ret_feet, feet = MariaFeetOnMarkedFloor());
    if (feet) {
        MariaLandOnMarkedFeet();
        return true;
    }
    return false;
}


/*
 * @routine 01DE:26A MariaStateJump
 * @run 6D:AA6A
 * WHAT IT DOES: States 3, 11 and 12, the jump: a turn in the air until one is counted (zFieldC6); on the way down, the
 * landings (floor, marked floor, marked floor under her feet) and the bit-3 burst; the jump's gravity; her animation;
 * the item press noted; the attack button; in step 0, the jump pressed again is her second jump.
 * HOW: MariaAirTurn; the Y speed's sign; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn's Z, MariaOnMarkedFloor,
 * MariaFeetOnMarkedFloor, MariaCheckBit3Under; MariaJumpGravity, MariaAnimationTick, MariaNoteItemPress, MariaUseItem,
 * MariaJumpPressed; each ending in its tail JMP.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateJump(void)
{
    TurnWindow use;
    bool jump;

    if (RD8(ZP->fieldc6) == 0) {
        JSR_AT(0xAA71, (void)MariaAirTurn());
    }
    if (!(RD8(OBJ->vy_hi[OBJECT_PLAYER]) & 0x80)) {
        if (lands(0xAA79, 0xAA7C, 0xAA81)) {
            return;
        }
        if (marked_landing(0xAA89, 0xAA91)) {
            return;
        }
        JSR_AT(0xAA99, MariaCheckBit3Under());
    }
    JSR_AT(0xAA9C, MariaJumpGravity());
    JSR_AT(0xAA9F, (void)MariaAnimationTick());
    JSR_AT(0xAAA2, (void)MariaNoteItemPress());
    JSR_AT(0xAAA5, use = MariaUseItem());
    if (use.end.c_set && use.end.c) {
        (void)MariaAttack();
        return;
    }
    if (RD8(OBJ->substate[OBJECT_PLAYER]) != 0) {
        return;
    }
    JSR_AT(0xAAB2, jump = MariaJumpPressed());
    if (jump) {
        MariaSecondJump();
    }
}

void abi_MariaStateJump(void)
{
    MariaStateJump();
}


/*
 * @routine 01DE:2B8 MariaJumpLand
 * @run 6D:AAB8
 * WHAT IT DOES: Lands her on the floor her column found: lifted onto it; with a mark above her, the walls tried as in
 * state $0D; then a soft landing stands her, a hard one (Y speed $06xx or more, or the mark still above) is state $0A
 * with animation $10, slots 1 and 2 replaced as kind 5 and sound 2, and no speed.
 * HOW: MariaLiftByColumn, MariaMarkedAbove's Z, PlayerWallLeft and PlayerWallRight; MariaStand by its tail JMP, or
 * MariaPadForcesOff, MariaReplaceSlotsOneTwoKind5, SoundCommand, MariaSetAnimation and the tail JMP to MariaStopMoving.
 * WAITS: no.
 * Entry: X the column (the floor check's; MariaLiftByColumn takes it). Exit: nothing its callers read.
 */
void MariaJumpLand(uint8_t column)
{
    MarkedColumns marked;
    bool hard = false;

    JSR_AT(0xAABB, (void)MariaLiftByColumn(column));
    JSR_AT(0xAABE, marked = MariaMarkedAbove());
    if (!marked_none(marked)) {
        WR8(OBJ->state[OBJECT_PLAYER], STATE_LANDING_LOW);
        JSR_AT(0xAAC8, (void)PlayerWallLeft());
        JSR_AT(0xAACB, (void)PlayerWallRight());
        JSR_AT(0xAACE, marked = MariaMarkedAbove());
        hard = !marked_none(marked);
    }
    if (!hard && RD8(OBJ->vy_hi[OBJECT_PLAYER]) < HARD_LANDING) {
        MariaStand();
        return;
    }
    JSR_AT(0xAADD, MariaPadForcesOff());
    JSR_AT(0xAAE0, MariaReplaceSlotsOneTwoKind5());
    JSR_AT(0xAAE5, (void)SoundCommand(SOUND_LANDED, 0, 0));   /* the X and Y it pushes are not game state */
    WR8(OBJ->state[OBJECT_PLAYER], STATE_LANDED);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    JSR_AT(0xAAF4, (void)MariaSetAnimation(ANIMATION_LANDED));
    MariaStopMoving();
}

void abi_MariaJumpLand(void)
{
    MariaJumpLand(cpu.x);
}

/* $AB0F on: the landing on a mark: the sound of a hard one, the hold, then the ledge ahead or behind. */
static void land_on_mark(void)
{
    uint8_t value;
    Sum row;
    TileRead read;

    if (RD8(OBJ->vy_hi[OBJECT_PLAYER]) == LANDING_SPEED_TOP) {
        JSR_AT(0xAB19, MariaReplaceSlotsOneTwoKind5());
        /* X 2 and Y 5 as MariaReplaceSlotsOneTwoKind5 leaves them (its INX to slot 2, the kind): the driver keeps them */
        JSR_AT(0xAB1E, (void)SoundCommand(SOUND_LANDED, 2, 5));
    }
    WR8(PVARS->may_leave_top, 1);
    JSR_AT(0xAB26, MariaStopMoving());
    WR8(OBJ->x_frac[OBJECT_PLAYER], 0);
    WR8(OBJ->y_frac[OBJECT_PLAYER], 0);
    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(ZP->temp00, (uint8_t)(value + LEDGE_ACROSS));
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    row = add_bytes(value, LEDGE_LOW_BELOW, false);
    JSR_AT(0xAB3D, read = MariaReadBelow(row.value, row.carry));
    if (tile_answer(read) & LEDGE_BIT) {
        ledge_ahead();
        return;
    }
    MariaLandOnMarkedBack();
}


/*
 * @routine 01DE:2F7 MariaLandOnMarkedFeet
 * @run 6D:AAF7
 * WHAT IT DOES: Lands her on the marked floor under her feet: her Y moved by 8 less zTemp02 (the row the feet's read
 * left), then onto a ledge's hold.
 * HOW: The add and subtract, then a branch into MariaLandOnMarked's landing.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaLandOnMarkedFeet(void)
{
    uint8_t value = RD8(OBJ->y_lo[OBJECT_PLAYER]);

    value = (uint8_t)(value + 8);
    WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - RD8(ZP->temp02)));
    land_on_mark();
}

void abi_MariaLandOnMarkedFeet(void)
{
    MariaLandOnMarkedFeet();
}


/*
 * @routine 01DE:305 MariaLandOnMarked
 * @run 6D:AB05
 * WHAT IT DOES: Lands her on a marked floor: her Y up by column 0's row in its tile, then onto a ledge's hold.
 * HOW: A subtract of RichterColumnRow; the landing on a mark (MariaLandOnMarked_tail on).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaLandOnMarked(void)
{
    uint8_t value = RD8(OBJ->y_lo[OBJECT_PLAYER]);

    WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - RD8(PVARS->column_row[0])));
    land_on_mark();
}

void abi_MariaLandOnMarked(void)
{
    MariaLandOnMarked();
}

/* $AB41 on: the ledge ahead: nudged by the column she landed by, held, posed, then off a floor below. */
static void ledge_ahead(void)
{
    uint8_t column = RD8(PVARS->column_x[0]);
    uint8_t value, pose;
    bool floor;

    value = TBL8(MariaLedgeNudgeX, column);
    WR8(OBJ->x_lo[OBJECT_PLAYER], (uint8_t)(value + RD8(OBJ->x_lo[OBJECT_PLAYER])));
    value = TBL8(MariaLedgeNudgeY, column);
    value = (uint8_t)(value + RD8(OBJ->y_lo[OBJECT_PLAYER]));
    push8(column);
    JSR_AT(0xAB58, pose = MariaLedgeHoldAt(value));
    JSR_AT(0xAB5A, MariaLedgePose(pose));
    column = pull8();
    JSR_AT(0xAB5E, floor = MariaLedgeFloorBelow() != 0);
    if (floor) {
        return;
    }
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - TBL8(MariaLedgeNudgeY, column)));
}


/*
 * @routine 01DE:36B MariaLedgePose
 * @run 6D:AB6B
 * WHAT IT DOES: Gives her the hold on a ledge for a pose: frame, state and OBJ_ANIMATION from her tables.
 * HOW: MariaLedgeFrames, MariaLedgeStates, MariaLedgeAnimations by X.
 * WAITS: no.
 * Entry: X the pose. Exit: nothing its callers read (each pulls X next).
 */
void MariaLedgePose(uint8_t pose)
{
    WR8(OBJ->frame[OBJECT_PLAYER], TBL8(MariaLedgeFrames, pose));
    WR8(OBJ->state[OBJECT_PLAYER], TBL8(MariaLedgeStates, pose));
    WR8(OBJ->work_a[OBJECT_PLAYER], TBL8(MariaLedgeAnimations, pose));
}

void abi_MariaLedgePose(void)
{
    MariaLedgePose(cpu.x);
}


/*
 * @routine 01DE:37E MariaLedgeHoldAt
 * @run 6D:AB7E
 * WHAT IT DOES: Puts her Y at the ledge's, her animation stopped and step 0, and loads her facing.
 * HOW: The stores, then LDX of OBJ_FACING_LEFT.
 * WAITS: no.
 * Entry: A her new Y. Exit: X her facing (the result), which its callers pose her by.
 */
uint8_t MariaLedgeHoldAt(uint8_t y_lo)
{
    WR8(OBJ->y_lo[OBJECT_PLAYER], y_lo);
    WR8(OBJ->hurt_timer[OBJECT_PLAYER], HOLD_STOPPED);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    return RD8(OBJ->facing_left[OBJECT_PLAYER]);
}

void abi_MariaLedgeHoldAt(void)
{
    cpu.x = MariaLedgeHoldAt(cpu.a);
    abi_nz(cpu.x);
}

/* A read of the ledge's edge behind her, `below` rows down. */
static bool edge_behind(uint8_t below, uint16_t ret)
{
    uint8_t value;
    Sum row;
    TileRead read;

    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(ZP->temp00, (uint8_t)(value + LEDGE_BACK));
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    row = add_bytes(value, below, false);
    JSR_AT(ret, read = MariaReadBelow(row.value, row.carry));
    return (tile_answer(read) & LEDGE_BIT) != 0;
}


/*
 * @routine 01DE:38D MariaLandOnMarkedBack
 * @run 6D:AB8D
 * WHAT IT DOES: The landing on a mark when nothing is 8 across from her: the hold of the ledge behind her where the
 * point 8 back and $0E below reads bit 2; else of the ledge ahead where 8 back and $1E below does; else the one
 * behind.
 * HOW: Two reads by MariaReadBelow; the hold behind (poses 2 and 3, MariaLedgeNudgeXBehind and MariaLedgeNudgeYBehind),
 * or a branch into MariaLandOnMarked's hold ahead.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaLandOnMarkedBack(void)
{
    uint8_t column, value, pose;
    bool floor;

    if (!edge_behind(LEDGE_LOW_BELOW, 0xAB9E) && edge_behind(LEDGE_FAR_BELOW, 0xABB3)) {
        ledge_ahead();
        return;
    }
    column = RD8(PVARS->column_x[0]);
    value = TBL8(MariaLedgeNudgeXBehind, column);
    WR8(OBJ->x_lo[OBJECT_PLAYER], (uint8_t)(value + RD8(OBJ->x_lo[OBJECT_PLAYER])));
    value = TBL8(MariaLedgeNudgeYBehind, column);
    value = (uint8_t)(value + RD8(OBJ->y_lo[OBJECT_PLAYER]));
    push8(column);
    JSR_AT(0xABCE, pose = MariaLedgeHoldAt(value));
    JSR_AT(0xABD2, MariaLedgePose((uint8_t)(pose + LEDGE_BEHIND_POSES)));
    column = pull8();
    JSR_AT(0xABD5, floor = MariaLedgeFloorBelow() != 0);
    if (floor) {
        return;
    }
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - TBL8(MariaLedgeNudgeYBehind, column)));
}

void abi_MariaLandOnMarkedBack(void)
{
    MariaLandOnMarkedBack();
}


/*
 * @routine 01DE:3E2 MariaLedgeFloorBelow
 * @run 6D:ABE2
 * WHAT IT DOES: Reads the terrain at her X, $16 rows below her, for bit 2.
 * HOW: zTemp00 her X; MariaReadBelow with her Y plus $16 and its carry; AND #4.
 * WAITS: no.
 * Entry: nothing. Exit: A the read's bit 2 (the result), Z from it; its callers branch on Z.
 */
uint8_t MariaLedgeFloorBelow(void)
{
    uint8_t value;
    Sum row;
    TileRead read;

    value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
    WR8(ZP->temp00, value);
    value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
    row = add_bytes(value, LEDGE_FLOOR_BELOW, false);
    JSR_AT(0xABF0, read = MariaReadBelow(row.value, row.carry));
    return (uint8_t)(tile_answer(read) & LEDGE_BIT);
}

void abi_MariaLedgeFloorBelow(void)
{
    cpu.a = MariaLedgeFloorBelow();
    abi_nz(cpu.a);
}


/*
 * @routine 01DE:41F MariaStateLanded
 * @run 6D:AC1F
 * WHAT IT DOES: State $0A, after a hard landing: the columns under her; no footing, she falls; a landing; while her
 * animation runs, nothing more; when it has stopped, she crouches (state 2, step 0, frame $1B).
 * HOW: MariaReadColumns, MariaHasNoFooting and the JMP to MariaToFall, MariaLandOnFloor, MariaAnimationWait.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateLanded(void)
{
    FootingCheck footing;
    AnimationWaitEnd wait;

    JSR_AT(0xAC22, (void)MariaReadColumns());
    JSR_AT(0xAC25, footing = MariaHasNoFooting());
    if (footing.no_floor) {
        MariaToFall();
        return;
    }
    JSR_AT(0xAC2D, (void)MariaLandOnFloor());
    jsr_push(0xAC30);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;
    }
    jsr_pop();
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_CROUCHED);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_CROUCH);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaStateLanded(void)
{
    MariaStateLanded();
}


/*
 * @routine 01DE:440 MariaJumpGravity
 * @run 6D:AC40
 * WHAT IT DOES: Her jump's gravity, except in the hover: animation $11 on the way down in its first four steps.
 * HOW: OBJ_ANIMATION, the Y speed's sign and OBJ_ANIMATION_AT (the animation's step); the tail JMP to MariaFallGravity.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its one caller reads (it goes on to MariaAnimationTick).
 */
void MariaJumpGravity(void)
{
    if (RD8(OBJ->work_a[OBJECT_PLAYER]) == ANIMATION_HOVER && !(RD8(OBJ->vy_hi[OBJECT_PLAYER]) & 0x80)
        && RD8(OBJ->animation_at[OBJECT_PLAYER]) < HOVER_STEPS) {
        return;
    }
    (void)MariaFallGravity();
}

void abi_MariaJumpGravity(void)
{
    MariaJumpGravity();
}


/*
 * @routine 01DE:457 MariaSecondJump
 * @run 6D:AC57
 * WHAT IT DOES: Her second jump in the air: slots 11 to 14 claimed (MariaClaimSlotsB), the turn count cleared, state 3
 * step 4, Y speed $FD00 up, animation $0C; with right or left held she faces that way and takes the walking speed,
 * else animation $14.
 * HOW: MariaClaimSlotsB, MariaStopMoving, MariaSetAnimation; BBS5 and BBS7 of zPadHeld (two reads); the tail JMPs to
 * MariaSetAnimation and MariaSpeedWalk.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
 */
void MariaSecondJump(void)
{
    uint8_t facing;

    JSR_AT(0xAC5A, (void)MariaClaimSlotsB());
    WR8(ZP->fieldc6, 0);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_JUMP);
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_SECOND_JUMP);
    JSR_AT(0xAC69, MariaStopMoving());
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], SECOND_JUMP_VY_HI);
    JSR_AT(0xAC78, (void)MariaSetAnimation(ANIMATION_SECOND_JUMP));
    if (RD8(ZP->pad_held) & PAD_RIGHT) {
        facing = 0;
    } else if (RD8(ZP->pad_held) & PAD_LEFT) {
        facing = 1;
    } else {
        (void)MariaSetAnimation(ANIMATION_SECOND_JUMP_UP);
        return;
    }
    WR8(OBJ->facing_left[OBJECT_PLAYER], facing);
    MariaSpeedWalk();
}

void abi_MariaSecondJump(void)
{
    MariaSecondJump();
}


/*
 * @routine 01DE:4A0 MariaStateFall
 * @run 6D:ACA0
 * WHAT IT DOES: State 4, the fall: a floor her column stands on lands her; when the drift delay (OBJ_FALL_DRIFT_DELAY)
 * runs out she takes the drift's speed; the marked-floor landings, the bit-3 burst; gravity $0048, held at $07xx; her
 * animation; in step 0 the item press, the attack button and the second jump.
 * HOW: MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn; DEC of the delay, MariaFallDriftSpeeds; MariaOnMarkedFloor,
 * MariaFeetOnMarkedFloor, MariaCheckBit3Under; the 16-bit add; MariaAnimationTick, MariaNoteItemPress, MariaUseItem,
 * MariaJumpPressed; each ending in its tail JMP.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateFall(void)
{
    TurnWindow use;
    uint8_t value, index;
    Sum lo;
    bool jump;

    if (lands(0xACA3, 0xACA6, 0xACAB)) {
        return;
    }
    if (RD8(OBJ->work_d[OBJECT_PLAYER]) != 0 && DEC8(OBJ->work_d[OBJECT_PLAYER]) == 0) {
        index = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) << 1);
        WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaFallDriftSpeeds, index));
        WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaFallDriftSpeeds, index + 1));
    }
    if (marked_landing(0xACCE, 0xACD6)) {
        return;
    }
    JSR_AT(0xACDE, MariaCheckBit3Under());
    value = RD8(OBJ->vy_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, FALL_GRAVITY, false);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], lo.value);
    value = RD8(OBJ->vy_hi[OBJECT_PLAYER]);
    value = add_bytes(value, 0, lo.carry).value;
    WR8(OBJ->vy_hi[OBJECT_PLAYER], value);
    if (!(value & 0x80) && value >= FALL_SPEED_TOP) {
        WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    }
    JSR_AT(0xACFB, (void)MariaAnimationTick());
    if (RD8(OBJ->substate[OBJECT_PLAYER]) != 0) {
        return;
    }
    JSR_AT(0xAD05, (void)MariaNoteItemPress());
    JSR_AT(0xAD08, use = MariaUseItem());
    if (use.end.c_set && use.end.c) {
        (void)MariaAttack();
        return;
    }
    JSR_AT(0xAD10, jump = MariaJumpPressed());
    if (jump) {
        MariaSecondJump();
    }
}

void abi_MariaStateFall(void)
{
    MariaStateFall();
}
