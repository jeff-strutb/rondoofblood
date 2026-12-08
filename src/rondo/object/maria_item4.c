/*
 * Item 4's state ($10) and her pad sequence's move ($11), 01DF-01E0 in bank $6D.
 *
 * Item 4 is a state of its own (MariaThrowItem starts it): its steps by OBJ_SUBSTATE (MariaItem4Steps) are the start,
 * which copies its tiles in VRAM four words a frame ($6Fxx to $6Cxx, OBJ_WORK_D counting to $20), a walk with the
 * pad's overrides, and the air. Button II pressed with up held ends it (MariaItem4End).
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0, SLOT_ITEM = 5,
    STEP_WALK = 1, STEP_AIR = 2, STEP_FELL = 2,
    ANIMATION_ITEM4_LAND = 0x28, FRAME_ITEM4_STILL = 0x42, FRAME_SEQUENCE_END = 0x46, SEQUENCE_LAND_TIMER = 0x0C,
    ITEM4_END_TIMER = 0x30, ITEM4_LOW_Y = 0xB0, ITEM4_VY_LO = 0x80, ITEM4_VY_HI = 0xFE, ITEM4_GRAVITY = 0x48,
    FALL_SPEED_TOP = 7, ITEM4_HARD = 6, SOUND_ITEM4_HARD = 0x30, SOUND_ITEM4_LAND = 0x4A,
    MARK_FLOOR = 0x24, MARK_DOWN_ONLY = 0x20,
    TILES_FROM_HI = 0x6F, TILES_TO_HI = 0x6C, TILES_ROW = 0x10, TILES_WORDS = 4, TILES_PAGE = 0x10, TILES_HIGH = 0x40,
    TILES_DONE = 0x20,
    PAD_II = 0x02, PAD_UP = 0x10, PAD_RIGHT = 0x20, PAD_LEFT = 0x80,
    ITEM4_STEP_START = 0xB6BD, ITEM4_STEP_WALK = 0xB76B, ITEM4_STEP_AIR = 0xB831
};

#define MariaItem4Steps_TBL MariaItem4Steps
#define MariaItem4WalkSpeeds_TBL MariaItem4WalkSpeeds

/*
 * What callers read: after her state frame nothing. Inside: MariaItem4CopyTiles and MariaItem4Blocked give the Z
 * their callers branch on, MariaItem4Cancel the C. The shared probes' exits are read from their shims (SHIM_EXIT).
 * The PHP and PLP around a nudge push and pull the flags back with nothing reading the byte: not game state.
 */

static void item4_other_side_off(void);

/* The floor check's column and the solid read under it: Z set is solid ground there. */
static bool solid_under_floor(uint16_t ret_columns, uint16_t ret_floor, uint16_t ret_solid, uint8_t *column)
{
    FloorResult floor;
    ColumnRead solid;

    JSR_AT(ret_columns, (void)MariaReadColumns());
    JSR_AT(ret_floor, floor = MariaFloorCheck());
    if (floor.how == FLOOR_NONE) {
        return false;
    }
    *column = floor.column;
    JSR_AT(ret_solid, solid = MariaSolidUnderColumn(floor.column));
    return solid_answer(solid) == 0;                  /* BEQ on its answer: the AND #$81, or the LDA #$00 */
}

/* Bits 2 and 5 (a mark) in any of her three columns' answers. */
static bool columns_marked(void)
{
    uint8_t value;

    value = RD8(PVARS->column_hit[0]);
    value |= RD8(PVARS->column_hit[1]);
    value |= RD8(PVARS->column_hit[2]);
    return (value & MARK_FLOOR) != 0;
}


/*
 * @routine 01DF:6AE MariaStateItem4
 * @run 6D:B6AE
 * WHAT IT DOES: State $10, item 4: slot 5's hitbox off, then the step's handler from MariaItem4Steps (start, walk,
 * air).
 * HOW: STZ, MariaStepIndex, the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateItem4(void)
{
    uint8_t step, doubled, lo;
    uint16_t target;

    WR8(OBJ->hitbox_on[SLOT_ITEM], 0);
    JSR_AT(0xB6B4, step = MariaStepIndex());
    doubled = (uint8_t)(step << 1);
    lo = TBL8(MariaItem4Steps, doubled);
    target = (uint16_t)(lo | (TBL8(MariaItem4Steps, doubled + 1) << 8));
    switch (target) {
    case ITEM4_STEP_START:
        MariaItem4Start();
        break;
    case ITEM4_STEP_WALK:
        MariaItem4Walk();
        break;
    case ITEM4_STEP_AIR:
        MariaItem4Air();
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

void abi_MariaStateItem4(void)
{
    MariaStateItem4();
}


/*
 * @routine 01DF:6BD MariaItem4Start
 * @run 6D:B6BD
 * WHAT IT DOES: Item 4's step 0: the columns, a landing; while her animation runs, nothing more; then its tiles copied,
 * four words a frame; when they are done, on a floor her column stands on or with a mark under her, she lands
 * (MariaItem4Landed); else standing still, in the air.
 * HOW: MariaReadColumns, MariaLandOnFloor, MariaAnimationWait (which ends the step while it runs); MariaItem4CopyTiles's
 * Z; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn, the columns' bits 2 and 5; MariaItem4Still and the JMP to
 * MariaItem4ToAir.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaItem4Start(void)
{
    AnimationWaitEnd wait;
    uint8_t column;
    bool done;

    JSR_AT(0xB6C0, (void)MariaReadColumns());
    JSR_AT(0xB6C3, (void)MariaLandOnFloor());
    jsr_push(0xB6C6);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;
    }
    jsr_pop();
    JSR_AT(0xB6C9, done = MariaItem4CopyTiles());
    if (!done) {
        return;
    }
    if (solid_under_floor(0xB6CF, 0xB6D2, 0xB6D7, &column) || columns_marked()) {
        MariaItem4Landed();
        return;
    }
    JSR_AT(0xB6E9, MariaItem4Still());
    MariaItem4ToAir();
}

void abi_MariaItem4Start(void)
{
    MariaItem4Start();
}


/*
 * @routine 01DF:6EC MariaItem4Landed
 * @run 6D:B6EC
 * WHAT IT DOES: Item 4 on the ground: animation $28, standing still, step 1.
 * HOW: MariaSetAnimation, MariaItem4Still, the store.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaItem4Landed(void)
{
    JSR_AT(0xB6F1, (void)MariaSetAnimation(ANIMATION_ITEM4_LAND));
    JSR_AT(0xB6F4, MariaItem4Still());
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_WALK);
}

void abi_MariaItem4Landed(void)
{
    MariaItem4Landed();
}


/*
 * @routine 01DF:6FA MariaItem4CopyTiles
 * @run 6D:B6FA
 * WHAT IT DOES: Copies four VRAM words of item 4's tiles, $10 apart, from $6Fxx to $6Cxx at the row OBJ_WORK_D gives
 * (from $10 on, $40 more and $10 less), and counts OBJ_WORK_D on; Z set once it reaches $20.
 * HOW: zTemp00, zTemp01 and zTemp03 set up; a BSR to MariaCopyVramWord four times; INC of OBJ_WORK_D, CMP #$20.
 * WAITS: no.
 * Entry: nothing. Exit: Z (true) when OBJ_FLASH_FRAMES has counted to $20; its one caller branches on it.
 */
bool MariaItem4CopyTiles(void)
{
    uint8_t row = RD8(OBJ->flash_frames[OBJECT_PLAYER]);
    uint8_t word, value;

    if (row >= TILES_PAGE) {
        row = (uint8_t)((uint8_t)(row - TILES_PAGE) | TILES_HIGH);
    }
    WR8(ZP->temp00, row);
    WR8(ZP->temp01, TILES_FROM_HI);
    WR8(ZP->temp03, TILES_TO_HI);
    for (word = 0; word < TILES_WORDS; word++) {
        JSR_AT(0xB713, MariaCopyVramWord());
        value = RD8(ZP->temp00);
        WR8(ZP->temp00, (uint8_t)(value + TILES_ROW));
    }
    INC8(OBJ->flash_frames[OBJECT_PLAYER]);
    return RD8(OBJ->flash_frames[OBJECT_PLAYER]) == TILES_DONE;
}

void abi_MariaItem4CopyTiles(void)
{
    abi_nz(MariaItem4CopyTiles() ? 0 : 1);
}


/*
 * @routine 01DF:728 MariaCopyVramWord
 * @run 6D:B728
 * WHAT IT DOES: Copies one VRAM word: read from zTemp01:zTemp00, written to zTemp03:zTemp00.
 * HOW: The VDC's read address, then its write address, from the data ports; the data selected; the word read from the
 * data ports and written back to them, low byte first.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its one caller reads (it loads A next).
 */
void MariaCopyVramWord(void)
{
    uint8_t value;

    JSR_AT(0xB72B, SelectVramReadAddress());
    value = RD8(ZP->temp00);
    WR8(VDC->data_lo, value);
    value = RD8(ZP->temp01);
    WR8(VDC->data_hi, value);
    JSR_AT(0xB738, SelectVramWriteAddress());
    value = RD8(ZP->temp00);
    WR8(VDC->data_lo, value);
    value = RD8(ZP->temp03);
    WR8(VDC->data_hi, value);
    JSR_AT(0xB745, SelectVramData());
    value = RD8(VDC->data_lo);
    WR8(VDC->data_lo, value);
    value = RD8(VDC->data_hi);
    WR8(VDC->data_hi, value);
}

void abi_MariaCopyVramWord(void)
{
    MariaCopyVramWord();
}


/*
 * @routine 01DF:752 MariaItem4Jump
 * @run 6D:B752
 * WHAT IT DOES: Item 4's jump: lifted three rows, Y speed $FE80, then in the air.
 * HOW: MariaLiftThree, the stores, on into MariaItem4ToAir.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaItem4Jump(void)
{
    JSR_AT(0xB755, MariaLiftThree());
    WR8(OBJ->vy_lo[OBJECT_PLAYER], ITEM4_VY_LO);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], ITEM4_VY_HI);
    MariaItem4ToAir();                                    /* on into it */
}

void abi_MariaItem4Jump(void)
{
    MariaItem4Jump();
}


/*
 * @routine 01DF:75F MariaItem4ToAir
 * @run 6D:B75F
 * WHAT IT DOES: Item 4 in the air: the pad's third and fourth overrides cleared, step 2.
 * HOW: The stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaItem4ToAir(void)
{
    WR8(PVARS->pad_overrides[2], 0);
    WR8(PVARS->pad_overrides[3], 0);
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_AIR);
}

void abi_MariaItem4ToAir(void)
{
    MariaItem4ToAir();
}

/* $B7E1 on: a step the way she faces, then the other side's pad override off. */
static void item4_step(void)
{
    uint8_t index;

    JSR_AT(0xB7E4, (void)MariaAnimationTick());
    index = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) << 1);
    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaItem4WalkSpeeds, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaItem4WalkSpeeds, index + 1));
    item4_other_side_off();
}


/*
 * @routine 01DF:76B MariaItem4Walk
 * @run 6D:B76B
 * WHAT IT DOES: Item 4's walk (step 1): no X speed; called off, it ends; the columns and her footing (a row lower too,
 * else in the air); on a mark the pad's third and fourth overrides follow whether she is low on the screen ($B0); the
 * jump; a landing; then right or left held and not blocked a pixel that way, she walks ($0050 or $FFB0) with her
 * animation; else she stands still.
 * HOW: MariaStopX, MariaItem4Cancel and the JMP to MariaItem4End; MariaReadColumns, MariaHasNoFooting, the columns' bits;
 * MariaJumpPressed and the JMP to MariaItem4Jump; MariaLandOnFloor; BBR5 and BBR7 of zPadHeld; MariaItem4Blocked under
 * PHP and PLP; MariaAnimationTick, MariaItem4WalkSpeeds.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaItem4Walk(void)
{
    FootingCheck footing;
    bool cancel, jump, open;

    JSR_AT(0xB76E, MariaStopX());
    JSR_AT(0xB771, cancel = MariaItem4Cancel());
    if (cancel) {
        MariaItem4End();
        return;
    }
    JSR_AT(0xB779, (void)MariaReadColumns());
    JSR_AT(0xB77C, footing = MariaHasNoFooting());
    if (footing.no_floor) {
        if (columns_marked()) {
            WR8(PVARS->pad_overrides[2], 0);
            WR8(PVARS->pad_overrides[3], 0);
            if (RD8(OBJ->y_lo[OBJECT_PLAYER]) >= ITEM4_LOW_Y) {
                WR8(PVARS->pad_overrides[2], 1);
                WR8(PVARS->pad_overrides[3], 1);
            }
        } else {
            INC8(OBJ->y_lo[OBJECT_PLAYER]);
            JSR_AT(0xB791, (void)MariaReadColumns());
            JSR_AT(0xB794, footing = MariaHasNoFooting());
            if (footing.no_floor) {
                MariaItem4ToAir();
                return;
            }
        }
    }
    JSR_AT(0xB7B1, jump = MariaJumpPressed());
    if (jump) {
        MariaItem4Jump();
        return;
    }
    JSR_AT(0xB7B9, (void)MariaLandOnFloor());
    if (RD8(ZP->pad_held) & PAD_RIGHT) {
        WR8(OBJ->facing_left[OBJECT_PLAYER], 0);
        INC8(OBJ->x_lo[OBJECT_PLAYER]);
        JSR_AT(0xB7C4, open = MariaItem4Blocked());
        push8(0);                                         /* PHP: the flags kept across the nudge back */
        DEC8(OBJ->x_lo[OBJECT_PLAYER]);
        (void)pull8();
    } else if (RD8(ZP->pad_held) & PAD_LEFT) {
        WR8(OBJ->facing_left[OBJECT_PLAYER], 1);
        DEC8(OBJ->x_lo[OBJECT_PLAYER]);
        JSR_AT(0xB7DA, open = MariaItem4Blocked());
        push8(0);
        INC8(OBJ->x_lo[OBJECT_PLAYER]);
        (void)pull8();
    } else {
        MariaItem4Still();
        return;
    }
    if (open) {
        item4_step();
        return;
    }
    JSR_AT(0xB7FA, MariaStopX());
    MariaItem4Still();                                    /* on into it */
}

void abi_MariaItem4Walk(void)
{
    MariaItem4Walk();
}

/* $B7FF on: the pad override of the side she does not face, off. */
static void item4_other_side_off(void)
{
    uint8_t side = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) ^ 0x01);

    WR8(PVARS->pad_overrides[2 + side], 0);
}


/*
 * @routine 01DF:7FA MariaItem4Still
 * @run 6D:B7FA
 * WHAT IT DOES: Item 4 standing still: frame $42; then the pad override of the side she faces away from cleared.
 * HOW: The store; OBJ_FACING_LEFT XOR 1 indexes PadOverrides' third byte on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaItem4Still(void)
{
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_ITEM4_STILL);
    item4_other_side_off();
}

void abi_MariaItem4Still(void)
{
    MariaItem4Still();
}


/*
 * @routine 01E0:00D MariaItem4Blocked
 * @run 6D:B80D
 * WHAT IT DOES: Whether item 4's walk is blocked at the low columns: with a mark under her (bits 2 or 5 of the three
 * columns), any of bits 2 and 5 of MariaLowColumnsBlocked's answer, else its bit 5.
 * HOW: MariaLowColumnsBlocked, the AND; then CPX #2 and CPX #0, whose branches both go to the RTS.
 * WAITS: no.
 * Entry: nothing. Exit: Z (the result): set when the way ahead is open (no blocking bits, or X 2 or 0 from the
 * column check); its callers branch on it after the nudge back (PHP, PLP).
 */
bool MariaItem4Blocked(void)
{
    LowColumns low;
    Cpu after;
    bool marked = columns_marked();
    uint8_t answer;

    JSR_AT(marked ? 0xB81D : 0xB824, low = MariaLowColumnsBlocked());
    SHIM_EXIT(after, maria_low_columns_exit_shim(low));
    answer = (uint8_t)(after.a & (marked ? MARK_FLOOR : MARK_DOWN_ONLY));
    return answer == 0 || after.x == 2 || after.x == 0;
}

void abi_MariaItem4Blocked(void)
{
    abi_nz(MariaItem4Blocked() ? 0 : 1);
}


/*
 * @routine 01E0:031 MariaItem4Air
 * @run 6D:B831
 * WHAT IT DOES: Item 4 in the air (step 2): called off, it ends; falling, on a floor her column stands on or a column
 * with bit 2 or 5 she lands: her Y up by the column's row, slots 1 and 2 as kind 5, sound $30 hard (Y speed $06xx or
 * more) or $4A, no speed, and on the ground; else the bit-3 burst; gravity $0048 held at $07xx; at $06xx or more down,
 * slot 5's hitbox is live.
 * HOW: MariaItem4Cancel and the JMP to MariaItem4End; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn, TST of
 * RichterColumnHit by X; MariaReplaceSlotsOneTwoKind5, SoundCommand, MariaStopMoving and the JMP to MariaItem4Landed;
 * MariaCheckBit3Under; the 16-bit add.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaItem4Air(void)
{
    uint8_t column = 0, value;
    Sum lo;
    bool cancel, landed = false;

    JSR_AT(0xB834, cancel = MariaItem4Cancel());
    if (cancel) {
        MariaItem4End();
        return;
    }
    if (!(RD8(OBJ->vy_hi[OBJECT_PLAYER]) & 0x80)) {
        landed = solid_under_floor(0xB841, 0xB844, 0xB849, &column);
        if (!landed) {
            for (column = 0; column < 3; column++) {
                if (RD8(PVARS->column_hit[column]) & MARK_FLOOR) {
                    landed = true;
                    break;
                }
            }
        }
        if (landed) {
            value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
            WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - RD8(PVARS->column_row[column])));
            JSR_AT(0xB899, MariaReplaceSlotsOneTwoKind5());
            if (RD8(OBJ->vy_hi[OBJECT_PLAYER]) >= ITEM4_HARD) {
                JSR_AT(0xB8A5, (void)SoundCommand(SOUND_ITEM4_HARD, column, 0));
            } else {
                JSR_AT(0xB8AC, (void)SoundCommand(SOUND_ITEM4_LAND, column, 0));
            }
            JSR_AT(0xB8AF, MariaStopMoving());
            MariaItem4Landed();
            return;
        }
        JSR_AT(0xB863, MariaCheckBit3Under());
    }
    value = RD8(OBJ->vy_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, ITEM4_GRAVITY, false);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], lo.value);
    value = RD8(OBJ->vy_hi[OBJECT_PLAYER]);
    value = add_bytes(value, 0, lo.carry).value;
    WR8(OBJ->vy_hi[OBJECT_PLAYER], value);
    if (!(value & 0x80) && value >= FALL_SPEED_TOP) {
        WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    }
    value = RD8(OBJ->vy_hi[OBJECT_PLAYER]);
    if (!(value & 0x80) && value >= ITEM4_HARD) {
        WR8(OBJ->hitbox_on[SLOT_ITEM], 1);
    }
}

void abi_MariaItem4Air(void)
{
    MariaItem4Air();
}


/*
 * @routine 01E0:0C6 MariaItem4End
 * @run 6D:B8C6
 * WHAT IT DOES: Ends item 4: slot 5 as kind 9 (MariaClearSlot5AsKind9), the hit timer $30; in the air (step 2) she
 * falls, else she jumps.
 * HOW: A BSR to MariaClearSlot5AsKind9; the JMPs to MariaToFall and MariaJump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaItem4End(void)
{
    JSR_AT(0xB8C8, MariaClearSlot5AsKind9());
    WR8(OBJ->anim_timer[OBJECT_PLAYER], ITEM4_END_TIMER);
    if (RD8(OBJ->substate[OBJECT_PLAYER]) == STEP_FELL) {
        MariaToFall();
        return;
    }
    MariaJump();
}

void abi_MariaItem4End(void)
{
    MariaItem4End();
}


/*
 * @routine 01E0:0DA MariaItem4Cancel
 * @run 6D:B8DA
 * WHAT IT DOES: Whether item 4 is called off: button II pressed with up held.
 * HOW: Bit 1 of zPadPressed, bit 4 of zPadHeld.
 * WAITS: no.
 * Entry: nothing. Exit: C (the result) set when II is pressed with up held; its callers branch on C.
 */
bool MariaItem4Cancel(void)
{
    if ((RD8(ZP->pad_pressed) & PAD_II) == 0) {
        return false;
    }
    return (RD8(ZP->pad_held) & PAD_UP) != 0;
}

void abi_MariaItem4Cancel(void)
{
    abi_flag(P_C, MariaItem4Cancel());
}


/*
 * @routine 01E0:0EA MariaStateSequence
 * @run 6D:B8EA
 * WHAT IT DOES: State $11, her pad sequence's move: her animation; at frame $46 with under $0C of its time left, she
 * stands on a floor her column stands on, else falls (and the step goes on), the attack's outcome cleared either way;
 * before that, the columns and a landing when she has footing.
 * HOW: MariaAnimationTick; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn and the JMP to MariaStand, or
 * MariaToFall; MariaReadColumns, MariaHasNoFooting, MariaLandOnFloor.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateSequence(void)
{
    FootingCheck footing;
    uint8_t column;

    JSR_AT(0xB8ED, (void)MariaAnimationTick());
    if (RD8(OBJ->frame[OBJECT_PLAYER]) == FRAME_SEQUENCE_END
        && RD8(OBJ->hurt_timer[OBJECT_PLAYER]) < SEQUENCE_LAND_TIMER) {
        if (solid_under_floor(0xB8FE, 0xB901, 0xB906, &column)) {
            WR8(PVARS->attack_kind, 0);
            MariaStand();
            return;
        }
        WR8(PVARS->attack_kind, 0);
        JSR_AT(0xB914, MariaToFall());
        INC8(OBJ->substate[OBJECT_PLAYER]);
        return;
    }
    JSR_AT(0xB91B, (void)MariaReadColumns());
    JSR_AT(0xB91E, footing = MariaHasNoFooting());
    if (!footing.no_floor) {
        JSR_AT(0xB923, (void)MariaLandOnFloor());
    }
}

void abi_MariaStateSequence(void)
{
    MariaStateSequence();
}
