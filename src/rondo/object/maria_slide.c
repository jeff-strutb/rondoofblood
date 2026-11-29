/*
 * Maria's slide (01DF, bank $6D): state $0D, sliding with the direction held; $0F, the slide let go, and from it the
 * crawl on a mark under her feet (PlayerFeetOnMark); $0E, a slide gone off a floor. The slide slows each frame
 * (MariaSlideFriction) and ends in the crouch (state 2, frame $1B) when her animation has run.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_CROUCH = 2, STATE_SLIDE_AIR = 0x0E, STATE_SLIDE = 0x0F, STEP_CRAWL = 1,
    FRAME_CROUCHED = 0x1B, ANIMATION_CRAWL = 0x18, SLIDE_STEPS_HELD = 5, SLIDE_GRAVITY = 0x38, FALL_SPEED_TOP = 7,
    SLIDE_LAND_SLOW = 4, PAD_I = 0x01, PAD_DOWN = 0x40, PAD_RIGHT = 0x20, PAD_SIDES = 0xA0
};

#define MariaSlideFriction_TBL MariaSlideFriction
#define MariaSlideAirSpeeds_TBL MariaSlideAirSpeeds
#define MariaCrawlSpeeds_TBL MariaCrawlSpeeds

/*
 * What callers read: after her state frame nothing; MariaStateSlide reads nothing MariaStateSlideHeld leaves (it
 * loads A next). The shared probes' Z is read from their exit shims (SHIM_EXIT, maria.h).
 */

/* MariaReadColumns, then MariaHasNoFooting's C. */
static bool no_footing(uint16_t ret_columns, uint16_t ret_footing)
{
    FootingCheck footing;

    JSR_AT(ret_columns, (void)MariaReadColumns());
    JSR_AT(ret_footing, footing = MariaHasNoFooting());
    return footing.no_floor;
}


/*
 * @routine 01DF:103 MariaStateSlideHeld
 * @run 6D:B103
 * WHAT IT DOES: State $0D, sliding with the direction held: with footing at her Y she slides on; with none there,
 * footing one row lower takes her off the floor (MariaToSlideAir), and so does none one row higher either; footing
 * one row higher keeps her sliding there. Then a landing, a ledge to take hold of; from the slide's fifth
 * animation step on, while MariaUpHeld holds it, the slide slows and may slide again; else when her animation has
 * run, she crouches.
 * HOW: MariaReadColumns and MariaHasNoFooting at three heights (INC and DEC of her Y); MariaLandOnFloor,
 * MariaLedgeCheck and the JMP to MariaClimbStart; OBJ_ANIMATION_AT compared with 5; MariaUpHeld, MariaSlideSlow,
 * MariaSlideCheck and the JMP to MariaSlideStart; MariaAnimationWait, which ends the step while it runs; on into
 * MariaSlideEnd.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaStateSlideHeld(void)
{
    LedgeFound ledge;
    AnimationWaitEnd wait;
    bool up, slide;

    if (no_footing(0xB106, 0xB109)) {
        INC8(OBJ->y_lo[OBJECT_PLAYER]);
        if (!no_footing(0xB111, 0xB114)) {
            MariaToSlideAir();
            return;
        }
        DEC8(OBJ->y_lo[OBJECT_PLAYER]);
        DEC8(OBJ->y_lo[OBJECT_PLAYER]);
        if (no_footing(0xB11F, 0xB122)) {
            MariaToSlideAir();
            return;
        }
    }
    JSR_AT(0xB127, (void)MariaLandOnFloor());
    JSR_AT(0xB12A, ledge = ledge_found(MariaLedgeCheck()));
    if (ledge.found) {
        MariaClimbStart(ledge.column);
        return;
    }
    if (RD8(OBJ->animation_at[OBJECT_PLAYER]) >= SLIDE_STEPS_HELD) {
        JSR_AT(0xB139, up = MariaUpHeld());
        if (!up) {
            MariaSlideEnd();
            return;
        }
        if (RD8(OBJ->animation_at[OBJECT_PLAYER]) >= SLIDE_STEPS_HELD) {
            JSR_AT(0xB145, MariaSlideSlow());
            JSR_AT(0xB148, slide = MariaSlideCheck());
            if (slide) {
                MariaSlideStart();
                return;
            }
        }
    }
    jsr_push(0xB150);
    wait = MariaAnimationWait();
    if (wait.dropped) {
        return;                                           /* the wait took this routine's return */
    }
    jsr_pop();
    MariaSlideEnd();                                      /* on into it */
}

void abi_MariaStateSlideHeld(void)
{
    MariaStateSlideHeld();
}


/*
 * @routine 01DF:150 MariaSlideEnd
 * @run 6D:B150
 * WHAT IT DOES: Ends her slide in the crouch: no speed, frame $1B, state 2, step 0.
 * HOW: MariaStopMoving, the stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaSlideEnd(void)
{
    JSR_AT(0xB153, MariaStopMoving());
    WR8(OBJ->frame[OBJECT_PLAYER], FRAME_CROUCHED);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_CROUCH);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaSlideEnd(void)
{
    MariaSlideEnd();
}


/*
 * @routine 01DF:163 MariaToSlideAir
 * @run 6D:B163
 * WHAT IT DOES: Her slide goes off the floor: the X speed the way she faces (MariaSlideAirSpeeds), state $0E, step 0.
 * HOW: The table by the facing doubled; the stores.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaToSlideAir(void)
{
    uint8_t index = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) << 1);

    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaSlideAirSpeeds, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaSlideAirSpeeds, index + 1));
    WR8(OBJ->state[OBJECT_PLAYER], STATE_SLIDE_AIR);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
}

void abi_MariaToSlideAir(void)
{
    MariaToSlideAir();
}


/*
 * @routine 01DF:17F MariaSlideSlow
 * @run 6D:B17F
 * WHAT IT DOES: Slows her slide: while she has X speed, the friction the way she faces is added (MariaSlideFriction);
 * when the speed's sign turns over, she stops along X.
 * HOW: A 16-bit add; the high byte's sign before (in zTemp00) and after; MariaStopX.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its one caller reads (it goes on to MariaSlideCheck).
 */
void MariaSlideSlow(void)
{
    uint8_t index, value, before;
    Sum lo;

    value = RD8(OBJ->vx_hi[OBJECT_PLAYER]);
    value = (uint8_t)(value | RD8(OBJ->vx_lo[OBJECT_PLAYER]));
    if (value == 0) {
        return;
    }
    index = (uint8_t)(RD8(OBJ->facing_left[OBJECT_PLAYER]) << 1);
    value = RD8(OBJ->vx_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, TBL8(MariaSlideFriction, index), false);
    WR8(OBJ->vx_lo[OBJECT_PLAYER], lo.value);
    before = RD8(OBJ->vx_hi[OBJECT_PLAYER]);
    WR8(ZP->temp00, before);
    value = add_bytes(before, TBL8(MariaSlideFriction, index + 1), lo.carry).value;
    WR8(OBJ->vx_hi[OBJECT_PLAYER], value);
    if (((value ^ RD8(ZP->temp00)) & 0x80) != 0) {
        JSR_AT(0xB1AA, MariaStopX());
    }
}

void abi_MariaSlideSlow(void)
{
    MariaSlideSlow();
}


/*
 * @routine 01DF:1B5 MariaStateSlide
 * @run 6D:B1B5
 * WHAT IT DOES: State $0F. Step 0, the slide let go: the mark under her feet noted, then as the held slide; if that
 * crouched her with a mark under her feet, she crawls (animation $18, state $0F, step 1). Step 1, the crawl: footing
 * at her Y or a row lower, else off the floor; the mark noted, her animation; off the mark the crawl ends in the
 * crouch, on it she stops, and with right or left held crawls that way ($0080 or $FF80).
 * HOW: MariaFeetMarked, MariaStateSlideHeld, PlayerFeetOnMark; MariaReadColumns and MariaHasNoFooting, MariaAnimationTick,
 * MariaStopX, TST of zPadHeld, MariaCrawlSpeeds; the JMPs to MariaToSlideAir and MariaSlideEnd.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateSlide(void)
{
    uint8_t index;

    if (RD8(OBJ->substate[OBJECT_PLAYER]) == 0) {
        JSR_AT(0xB1BD, (void)MariaFeetMarked());
        JSR_AT(0xB1C0, MariaStateSlideHeld());
        if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_CROUCH) {
            return;
        }
        if (RD8(PVARS->feet_on_mark) == 0) {
            return;
        }
        JSR_AT(0xB1D1, (void)MariaSetAnimation(ANIMATION_CRAWL));
        WR8(OBJ->state[OBJECT_PLAYER], STATE_SLIDE);
        WR8(OBJ->substate[OBJECT_PLAYER], STEP_CRAWL);
        return;
    }
    if (no_footing(0xB1E0, 0xB1E3)) {
        INC8(OBJ->y_lo[OBJECT_PLAYER]);
        if (no_footing(0xB1EB, 0xB1EE)) {
            MariaToSlideAir();
            return;
        }
    }
    JSR_AT(0xB1F6, (void)MariaFeetMarked());
    JSR_AT(0xB1F9, (void)MariaAnimationTick());
    if (RD8(PVARS->feet_on_mark) == 0) {
        MariaSlideEnd();
        return;
    }
    JSR_AT(0xB201, MariaStopX());
    if (!(RD8(ZP->pad_held) & PAD_SIDES)) {
        return;
    }
    index = (RD8(ZP->pad_held) & PAD_RIGHT) ? 0 : 2;
    WR8(OBJ->vx_lo[OBJECT_PLAYER], TBL8(MariaCrawlSpeeds, index));
    WR8(OBJ->vx_hi[OBJECT_PLAYER], TBL8(MariaCrawlSpeeds, index + 1));
}

void abi_MariaStateSlide(void)
{
    MariaStateSlide();
}


/*
 * @routine 01DF:222 MariaStateSlideAir
 * @run 6D:B222
 * WHAT IT DOES: State $0E, a slide gone off the floor: a floor her column stands on lands her, and slow enough, with
 * button I and down held, she slides on from it (her Y up by the column's row); the marked-floor landings, the bit-3
 * burst; gravity $0038, held at $07xx; the jump pressed is her second jump; her animation.
 * HOW: MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn's Z; the JMPs to MariaSlideStart and MariaJumpLand;
 * MariaOnMarkedFloor, MariaFeetOnMarkedFloor, MariaCheckBit3Under; the 16-bit add; MariaJumpPressed and the JMP to
 * MariaSecondJump; the tail JMP to MariaAnimationTick.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads.
 */
void MariaStateSlideAir(void)
{
    FloorResult floor;
    ColumnRead solid;
    MarkedFloor marked;
    Cpu after;
    uint8_t value;
    Sum lo;
    bool feet, jump;

    JSR_AT(0xB225, (void)MariaReadColumns());
    JSR_AT(0xB228, floor = MariaFloorCheck());
    if (floor.how != FLOOR_NONE) {
        JSR_AT(0xB22D, solid = MariaSolidUnderColumn(floor.column));
        SHIM_EXIT(after, column_read_exit_shim(solid));
        if (after.p & P_Z) {
            if (RD8(OBJ->vy_hi[OBJECT_PLAYER]) < SLIDE_LAND_SLOW && (RD8(ZP->pad_held) & PAD_I)
                && (RD8(ZP->pad_held) & PAD_DOWN)) {
                value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
                WR8(OBJ->y_lo[OBJECT_PLAYER], (uint8_t)(value - RD8(PVARS->column_row[floor.column])));
                MariaSlideStart();
                return;
            }
            MariaJumpLand(floor.column);
            return;
        }
    }
    JSR_AT(0xB232, marked = MariaOnMarkedFloor());
    if (marked.how == FLOOR_MARKED || marked.how == FLOOR_MARKED_DOWN) {
        MariaLandOnMarked();
        return;
    }
    JSR_AT(0xB23A, feet = MariaFeetOnMarkedFloor());
    if (feet) {
        MariaLandOnMarkedFeet();
        return;
    }
    JSR_AT(0xB242, MariaCheckBit3Under());
    value = RD8(OBJ->vy_lo[OBJECT_PLAYER]);
    lo = add_bytes(value, SLIDE_GRAVITY, false);
    WR8(OBJ->vy_lo[OBJECT_PLAYER], lo.value);
    value = RD8(OBJ->vy_hi[OBJECT_PLAYER]);
    value = add_bytes(value, 0, lo.carry).value;
    WR8(OBJ->vy_hi[OBJECT_PLAYER], value);
    if (!(value & 0x80) && value >= FALL_SPEED_TOP) {
        WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    }
    JSR_AT(0xB25F, jump = MariaJumpPressed());
    if (jump) {
        MariaSecondJump();
        return;
    }
    (void)MariaAnimationTick();
}

void abi_MariaStateSlideAir(void)
{
    MariaStateSlideAir();
}
