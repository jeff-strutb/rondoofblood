/*
 * Maria's objects (her overlay, bank $6E): items 3, 6 and 8, each an object whose kind is the item's number
 * (MariaThrowItem puts it in slot 5, or 8), and kind 20, the pieces item 6 breaks into.
 *
 * Item 3 flies along an angle (OBJ_FLY_ANGLE) at a speed (OBJ_FLY_SPEED) that grows, turning a little every eighth
 * frame. Item 6 walks the terrain, then breaks into six pieces of kind 20 that fly out. Item 8 is eight objects in
 * slots 5 to 12, each circling out along its own angle while it scales its fall by the cosine.
 *
 * A handler and its state routines read the slot from zRichterObject, as the assembly's LDX does, and return the X
 * they leave, which is all MariaRunObjects reads. The routines reached by a branch take the slot.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"
#include "maria_objects.h"

enum {
    OBJECT_PLAYER = 0, SLOT_ITEM = 5, BELOW_SCREEN = 1, ABOVE = 0xFF, ROWS = 8, BIT4 = 0x10,
    I3_ACROSS = 0xF0, I3_DOWN = 0xF0, I3_DY = 4, I3_DX = 5, I3_HALF_H = 0x20, I3_HALF_W = 0x10, I3_WORK_N = 0x0C,
    I3_SPEED_HI = 2, I3_ANIMATION = 8, I3_WORK_N_LATE = 0x0D, I3_SPEED_STEP = 0x30, I3_TURN_FRAMES = 0x07,
    I3_EDGE_LEFT = 0x30, I3_EDGE_RIGHT = 0xD0,
    I6_HALF_H = 8, I6_HALF_W = 5, I6_VX = 9, I6_VY = 7, I6_FALL_LO = 0x24, I6_WORK_N = 0x0C, I6_SPRITE_SET = 1,
    I6_FRAME = 0x2D, I6_LAND_ANIMATION = 0x0B, I6_PIECES_END = 0x0B, KIND_I6_PIECE = 0x14, I6_BROKEN_FRAME = 0x30,
    I6_TIMER = 0x20,
    P_FALL_LO = 0xD0, P_FALL_HI = 0xFF, P_HALF_H = 4, P_HALF_W = 6, P_DX = 0xFC, P_WORK_N = 5, P_FIRST_SLOT = 6,
    I8_LAST_KIND_SLOT = 7, KIND_I8 = 8, I8_SOUND = 0x0A, I8_HALF_H = 8, I8_HALF_W = 5, I8_WORK_N = 6, I8_VX = 0x0F,
    I8_SPEED = 0x80, I8_TURN = 4, HITBOX_STRUCK = 2,
    I3_START = 0xCF47, I3_FLY = 0xCF8F, I3_RUSH = 0xCFCA
};

#define MariaItem3States_TBL MariaItem3States
#define MariaKind2WallAhead_TBL MariaKind2WallAhead
#define MariaItem3Angles_TBL MariaItem3Angles
#define MariaItem3Turns_TBL MariaItem3Turns
#define MariaPieceFacings_TBL MariaPieceFacings
#define MariaPieceVyLo_TBL MariaPieceVyLo
#define MariaPieceVyHi_TBL MariaPieceVyHi
#define MariaPieceVx_TBL MariaPieceVx
#define MariaItem8Adds_TBL MariaItem8Adds
#define MariaItem8Timers_TBL MariaItem8Timers
#define MariaItem8Angles_TBL MariaItem8Angles
#define MariaItem8Animations_TBL MariaItem8Animations


/*
 * @routine 01E2:73B MariaItem3
 * @run 6E:CF3B
 * WHAT IT DOES: The handler of item 3's object (kind 3): its state's routine from MariaItem3States (start, fly,
 * rush).
 * HOW: MariaStateDoubled, then the JMP (table,X).
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
 * reads nothing else.
 */
uint8_t MariaItem3(void)
{
    uint8_t index, lo;
    uint16_t target;

    JSR_AT(0xCF3E, index = MariaStateDoubled().first);
    lo = TBL8(MariaItem3States, index);
    target = (uint16_t)(lo | (TBL8(MariaItem3States, index + 1) << 8));
    switch (target) {
    case I3_START:
        return MariaItem3Start();
    case I3_FLY:
        return MariaItem3Fly();
    case I3_RUSH:
        return MariaItem3Rush();
    default:
        cpu.x = index;                                   /* a word that is none of these: its code, at the JMP */
        run_routine(target);
        return cpu.x;
    }
}

void abi_MariaItem3(void)
{
    cpu.x = MariaItem3();
}


/*
 * @routine 01E2:747 MariaItem3Start
 * @run 6E:CF47
 * WHAT IT DOES: State 0 of item 3's object: from her (facing and flip), $10 back and $10 up from her, a hitbox $20
 * by $40 at 5 across and 4 down, live, OBJ_WORK_N $0C; its angle by facing (MariaItem3Angles), speed $0200; then
 * animation 8 and its next state.
 * HOW: MariaObjectFromPlayer, MariaObjectAtPlayer; the tail JMP to MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem3Start(void)
{
    uint8_t slot = RD8(ZP->richter_object);

    JSR_AT(0xCF4C, (void)MariaObjectFromPlayer(slot));
    WR8(ZP->temp04, I3_ACROSS);
    WR8(ZP->temp06, I3_DOWN);
    JSR_AT(0xCF57, (void)MariaObjectAtPlayer(slot));
    WR8(OBJ->hitbox_dy[slot], I3_DY);
    WR8(OBJ->hitbox_dx[slot], I3_DX);
    WR8(OBJ->hitbox_half_h[slot], I3_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], I3_HALF_W);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], I3_WORK_N);
    WR8(OBJ->fly_angle[slot], TBL8(MariaItem3Angles, RD8(OBJ->facing_left[slot])));
    WR8(OBJ->fly_speed_lo[slot], 0);
    WR8(OBJ->fly_speed_hi[slot], I3_SPEED_HI);
    MariaObjectStartAnimation(slot, I3_ANIMATION);
    return slot;
}

void abi_MariaItem3Start(void)
{
    cpu.x = MariaItem3Start();
}


/*
 * @routine 01E2:78F MariaItem3Fly
 * @run 6E:CF8F
 * WHAT IT DOES: State 1 of item 3's object: it moves; while its animation runs its angle turns by MariaItem3Turns the
 * way it faces and its velocity follows (on into MariaObjectVelocityFromWork); when the animation has stopped,
 * OBJ_WORK_N $0D, the next animation and its next state.
 * HOW: MariaObjectMove, MariaObjectAnimationRunning's Z; MariaObjectSetAnimation, the tail JMP to MariaObjectNextState.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem3Fly(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t facing, value;
    AnimationStep running;

    JSR_AT(0xCF94, (void)MariaObjectMove(slot));
    JSR_AT(0xCF97, running = MariaObjectAnimationRunning(slot));
    if (animation_z(running)) {
        WR8(OBJ->work_n[slot], I3_WORK_N_LATE);
        value = (uint8_t)(RD8(OBJ->work_a[slot]) + 1);
        JSR_AT(0xCFA5, (void)MariaObjectSetAnimation(slot, value));
        (void)MariaObjectNextState(slot);
        return slot;
    }
    facing = RD8(OBJ->facing_left[slot]);
    value = RD8(OBJ->fly_angle[slot]);
    WR8(OBJ->fly_angle[slot], (uint8_t)(value + TBL8(MariaItem3Turns, facing)));
    MariaObjectVelocityFromWork(slot);                    /* on into it */
    return slot;
}

void abi_MariaItem3Fly(void)
{
    cpu.x = MariaItem3Fly();
}


/*
 * @routine 01E2:7CA MariaItem3Rush
 * @run 6E:CFCA
 * WHAT IT DOES: State 2 of item 3's object: it animates, its speed grows by $0030 a frame, every eighth frame its angle
 * turns by the second pair of MariaItem3Turns; its velocity follows and it moves; on a screen past the first with its
 * X from $30 to $CF it is cleared.
 * HOW: MariaObjectAnimationTick, the 16-bit add, zWaveCounter, a BSR to MariaObjectVelocityFromWork, MariaObjectMove;
 * the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result).
 */
uint8_t MariaItem3Rush(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t facing, value;
    Sum s;

    JSR_AT(0xCFCF, (void)MariaObjectAnimationTick(slot));
    value = RD8(OBJ->fly_speed_lo[slot]);
    s = add_bytes(value, I3_SPEED_STEP, false);
    WR8(OBJ->fly_speed_lo[slot], s.value);
    value = RD8(OBJ->fly_speed_hi[slot]);
    WR8(OBJ->fly_speed_hi[slot], add_bytes(0, value, s.carry).value);
    if ((RD8(ZP->wave_counter) & I3_TURN_FRAMES) == 0) {
        facing = RD8(OBJ->facing_left[slot]);
        value = RD8(OBJ->fly_angle[slot]);
        WR8(OBJ->fly_angle[slot], (uint8_t)(value + TBL8(MariaItem3Turns, facing + 2)));
    }
    JSR_AT(0xCFF4, MariaObjectVelocityFromWork(slot));
    JSR_AT(0xCFF7, (void)MariaObjectMove(slot));
    if (RD8(OBJ->x_hi[slot]) == 0) {
        return slot;                                      /* the branch to the RTS at $CFC5 */
    }
    value = RD8(OBJ->x_lo[slot]);
    if (value < I3_EDGE_LEFT || value >= I3_EDGE_RIGHT) {
        return slot;
    }
    ClearObject(slot);
    return slot;
}

void abi_MariaItem3Rush(void)
{
    cpu.x = MariaItem3Rush();
}


/*
 * @routine 01E3:00A MariaItem6
 * @run 6E:D00A
 * WHAT IT DOES: The handler of item 6's object (kind 6), by state. 0: from her, 2 across and 2 up, a hitbox $10 by $0A,
 * live; X speed entry 9 the way it faces, Y speed entry 7, a fall of $0024, OBJ_WORK_N $0C, sprite set 1, frame $2D,
 * its next state. 1: it moves and falls; below the screen it is cleared; on the way down 8 rows above solid ground it
 * lands (its Y up by the row, stopped, Y speed entry $0E on bit 4, animation $0B); with something of bit 1 ahead it
 * stops along X. 2: it moves; when its animation has stopped, slots after it up to $0A are emptied and become pieces of
 * kind 20 at slot 5's place and flip, and it shows frame $30 for $20 frames. 3: it moves until that timer runs out,
 * then is cleared.
 * HOW: DEC of the state in A for each; the calls named; the tail JMPs to MariaObjectNextState, MariaKind2Clear,
 * MariaObjectStartAnimation and ClearObject.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaItem6(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t state = RD8(OBJ->state[slot]);
    uint8_t answer, value, piece, y_hi;
    AnimationStep running;

    if (state == 0) {
        JSR_AT(0xD014, (void)MariaObjectFromPlayer(slot));
        WR8(ZP->temp04, 2);
        WR8(ZP->temp06, 0xFE);
        JSR_AT(0xD01F, (void)MariaObjectAtPlayer(slot));
        WR8(OBJ->hitbox_half_h[slot], I6_HALF_H);
        WR8(OBJ->hitbox_half_w[slot], I6_HALF_W);
        WR8(OBJ->hitbox_on[slot], 1);
        JSR_AT(0xD033, (void)MariaSetVelocityXFromTable(slot, I6_VX));
        JSR_AT(0xD036, (void)MariaObjectFacingVelocity(slot));
        JSR_AT(0xD03B, (void)MariaSetVelocityYFromTable(slot, I6_VY));
        WR8(OBJ->fall_lo[slot], I6_FALL_LO);
        WR8(OBJ->fall_hi[slot], 0);
        WR8(OBJ->work_n[slot], I6_WORK_N);
        WR8(OBJ->sprite_set[slot], I6_SPRITE_SET);
        WR8(OBJ->frame[slot], I6_FRAME);
        (void)MariaObjectNextState(slot);
        return slot;
    }
    if (state == 1) {
        JSR_AT(0xD05D, (void)MariaObjectMove(slot));
        JSR_AT(0xD060, (void)MariaObjectFallCapped(slot));
        y_hi = RD8(OBJ->y_hi[slot]);
        if (y_hi == BELOW_SCREEN) {
            MariaKind2Clear(slot);
            return slot;
        }
        if (y_hi != ABOVE && !(RD8(OBJ->vy_hi[slot]) & 0x80)) {
            JSR_AT(0xD078, answer = MariaObjectProbeBelowAny(slot, ROWS));
            if (answer != 0) {
                JSR_AT(0xD07F, answer = MariaObjectProbeBelow(slot, 0));
                if (answer == 0) {
                    JSR_AT(0xD096, answer = MariaObjectProbeBelowAny(slot, ROWS));
                    push8(answer);
                    value = RD8(OBJ->y_lo[slot]);
                    WR8(OBJ->y_lo[slot], (uint8_t)(value - RD8(ZP->temp02)));
                    JSR_AT(0xD0A3, MariaObjectStop(slot));
                    WR8(OBJ->y_frac[slot], 0);
                    answer = pull8();
                    if (answer & BIT4) {
                        JSR_AT(0xD0B0, (void)MariaSetVelocityYFromTable(slot, 0x0E));
                    }
                    MariaObjectStartAnimation(slot, I6_LAND_ANIMATION);
                    return slot;
                }
            }
        }
        JSR_AT(0xD08B, answer = MariaObjectProbeAtBit1(slot, TBL8(MariaKind2WallAhead, RD8(OBJ->facing_left[slot])), 0));
        if (answer != 0) {
            JSR_AT(0xD090, MariaObjectStopX(slot));
        }
        return slot;
    }
    if (state == 2) {
        JSR_AT(0xD0BB, (void)MariaObjectMove(slot));
        JSR_AT(0xD0BE, running = MariaObjectAnimationRunning(slot));
        if (!animation_z(running)) {
            return slot;
        }
        push8(slot);
        piece = slot;
        do {
            piece++;
            JSR_AT(0xD0C6, ClearObject(piece));
            value = RD8(OBJ->x_lo[SLOT_ITEM]);
            WR8(OBJ->x_lo[piece], value);
            value = RD8(OBJ->x_hi[SLOT_ITEM]);
            WR8(OBJ->x_hi[piece], value);
            value = RD8(OBJ->y_lo[SLOT_ITEM]);
            WR8(OBJ->y_lo[piece], value);
            value = RD8(OBJ->y_hi[SLOT_ITEM]);
            WR8(OBJ->y_hi[piece], value);
            WR8(OBJ->kind[piece], KIND_I6_PIECE);
            value = RD8(OBJ->sprite_flip[SLOT_ITEM]);
            WR8(OBJ->sprite_flip[piece], value);
        } while (piece != I6_PIECES_END);
        slot = pull8();
        WR8(OBJ->frame[slot], I6_BROKEN_FRAME);
        WR8(OBJ->hurt_timer[slot], I6_TIMER);
        (void)MariaObjectNextState(slot);
        return slot;
    }
    JSR_AT(0xD0FE, (void)MariaObjectMove(slot));
    if (DEC8(OBJ->hurt_timer[slot]) == 0) {
        ClearObject(slot);
    }
    return slot;
}

void abi_MariaItem6(void)
{
    cpu.x = MariaItem6();
}


/*
 * @routine 01E3:107 MariaItem6Piece
 * @run 6E:D107
 * WHAT IT DOES: The handler of kind 20, one of item 6's pieces (slots 6 to 11). State 0: its facing, Y speed and X
 * speed entry by its slot (MariaPieceFacings, MariaPieceVyLo and Hi, MariaPieceVx), a fall of $FFD0 (rising), then
 * its hitbox (MariaItem6PieceHitbox). Later states: MariaItem6PieceFly.
 * HOW: The slot less 6 indexes the tables; MariaSetVelocityXFromTable, MariaObjectFacingVelocity; on into
 * MariaItem6PieceHitbox; the branch to MariaItem6PieceFly.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaItem6Piece(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index;

    if (RD8(OBJ->state[slot]) != 0) {
        MariaItem6PieceFly(slot);
        return slot;
    }
    index = (uint8_t)(slot - P_FIRST_SLOT);
    WR8(OBJ->facing_left[slot], TBL8(MariaPieceFacings, index));
    WR8(OBJ->fall_lo[slot], P_FALL_LO);
    WR8(OBJ->fall_hi[slot], P_FALL_HI);
    WR8(OBJ->vy_lo[slot], TBL8(MariaPieceVyLo, index));
    WR8(OBJ->vy_hi[slot], TBL8(MariaPieceVyHi, index));
    JSR_AT(0xD135, (void)MariaSetVelocityXFromTable(slot, TBL8(MariaPieceVx, index)));
    JSR_AT(0xD138, (void)MariaObjectFacingVelocity(slot));
    MariaItem6PieceHitbox(slot);                          /* on into it */
    return slot;
}

void abi_MariaItem6Piece(void)
{
    cpu.x = MariaItem6Piece();
}


/*
 * @routine 01E3:138 MariaItem6PieceHitbox
 * @run 6E:D138
 * WHAT IT DOES: An item piece's hitbox: $08 high, $0C wide, 4 to the left, live; OBJ_WORK_N 5; animation 0 and its
 * next state.
 * HOW: The stores, then the tail JMP to MariaObjectStartAnimation.
 * WAITS: no.
 * Entry: X the object. Exit: X kept; its callers read only X after it (each reaches it by a tail JMP or on into it,
 * ending a handler).
 */
void MariaItem6PieceHitbox(uint8_t slot)
{
    WR8(OBJ->hitbox_half_h[slot], P_HALF_H);
    WR8(OBJ->hitbox_half_w[slot], P_HALF_W);
    WR8(OBJ->hitbox_dx[slot], P_DX);
    WR8(OBJ->hitbox_on[slot], 1);
    WR8(OBJ->work_n[slot], P_WORK_N);
    MariaObjectStartAnimation(slot, 0);
}

void abi_MariaItem6PieceHitbox(void)
{
    MariaItem6PieceHitbox(cpu.x);
}


/*
 * @routine 01E3:156 MariaItem6PieceFly
 * @run 6E:D156
 * WHAT IT DOES: An item 6 piece after its start: it animates, moves and falls, and is cleared above the screen.
 * HOW: MariaObjectAnimationTick, MariaObjectMove, MariaObjectFallCapped; the tail JMP to ClearObject.
 * WAITS: no.
 * Entry: X the object. Exit: X kept.
 */
void MariaItem6PieceFly(uint8_t slot)
{
    JSR_AT(0xD159, (void)MariaObjectAnimationTick(slot));
    JSR_AT(0xD15C, (void)MariaObjectMove(slot));
    JSR_AT(0xD15F, (void)MariaObjectFallCapped(slot));
    if (RD8(OBJ->y_hi[slot]) == ABOVE) {
        ClearObject(slot);
    }
}

void abi_MariaItem6PieceFly(void)
{
    MariaItem6PieceFly(cpu.x);
}


/*
 * @routine 01E3:182 MariaItem8
 * @run 6E:D182
 * WHAT IT DOES: The handler of item 8's objects (kind 8, slots 5 to 12). State 0: the one in slot 5 makes slots 6 to
 * 12 kind 8 as well and plays sound $0A; each starts from her (2 across, 2 up), a hitbox $10 by $0A, live, OBJ_WORK_N
 * 6, X speed entry $0F, facing right, with its own angle, delay and animation by slot (MariaItem8Angles,
 * MariaItem8Timers, MariaItem8Animations). Later: while its delay runs it shows no frame and moves against the scroll;
 * then it falls along the cosine of its angle (speed $0080), the angle turning by 4 a frame, and moves. Struck by an
 * object whose hitbox is 2 with OBJ_WORK_P 1 or 2, it ends next frame (timer 1, no hitbox); when its animation has
 * stopped, the item's first use is due again and it is cleared.
 * HOW: The slot less 5 indexes the tables; SoundCommand; ScaleByCosine and zProduct1-2; OBJ_HIT_BY_SLOT;
 * MariaObjectAnimationRunning; the tail JMPs to MariaObjectStartAnimation, MariaObjectAgainstScroll and ClearObject.
 * The add of MariaItem8Adds to $80 at $D1F8 is made and its result left unused, as the assembly does.
 * WAITS: no.
 * Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
 */
uint8_t MariaItem8(void)
{
    uint8_t slot = RD8(ZP->richter_object);
    uint8_t index, value, hitter, i;
    AnimationStep running;

    if (RD8(OBJ->state[slot]) == 0) {
        if (slot == SLOT_ITEM) {
            for (i = 0; i != I8_LAST_KIND_SLOT; i++) {
                WR8(OBJ->kind[SLOT_ITEM + 1 + i], KIND_I8);
            }
            JSR_AT(0xD19D, (void)SoundCommand(I8_SOUND, slot, I8_LAST_KIND_SLOT));   /* Y 7, as the loop left it */
        }
        JSR_AT(0xD1A0, (void)MariaObjectFromPlayer(slot));
        WR8(ZP->temp04, 2);
        WR8(ZP->temp06, 0xFE);
        JSR_AT(0xD1AB, (void)MariaObjectAtPlayer(slot));
        WR8(OBJ->hitbox_half_h[slot], I8_HALF_H);
        WR8(OBJ->hitbox_half_w[slot], I8_HALF_W);
        WR8(OBJ->hitbox_on[slot], 1);
        WR8(OBJ->work_n[slot], I8_WORK_N);
        JSR_AT(0xD1C4, (void)MariaSetVelocityXFromTable(slot, I8_VX));
        JSR_AT(0xD1C7, (void)MariaObjectFacingVelocity(slot));
        index = (uint8_t)(slot - SLOT_ITEM);
        WR8(OBJ->fly_angle[slot], TBL8(MariaItem8Angles, index));
        WR8(OBJ->anim_timer[slot], TBL8(MariaItem8Timers, index));
        WR8(OBJ->facing_left[slot], 0);
        MariaObjectStartAnimation(slot, TBL8(MariaItem8Animations, index));
        return slot;
    }
    if (RD8(OBJ->anim_timer[slot]) != 0) {
        WR8(OBJ->frame[slot], 0);
        DEC8(OBJ->anim_timer[slot]);
        (void)MariaObjectAgainstScroll(slot);
        return slot;
    }
    index = (uint8_t)(slot - SLOT_ITEM);
    WR8(ZP->temp00, I8_SPEED);
    (void)TBL8(MariaItem8Adds, index);                    /* its add's A is overwritten unread */
    WR8(ZP->temp01, 0);
    value = RD8(OBJ->fly_angle[slot]);
    JSR_AT(0xD206, (void)ScaleByCosine(value));
    value = RD8(OBJ->fly_angle[slot]);
    WR8(OBJ->fly_angle[slot], (uint8_t)(value + I8_TURN));
    value = RD8(ZP->product.mid);
    WR8(OBJ->vy_lo[slot], value);
    value = RD8(ZP->product.hi);
    WR8(OBJ->vy_hi[slot], value);
    JSR_AT(0xD21C, (void)MariaObjectMove(slot));
    hitter = RD8(OBJ->hit_by_slot[slot]);
    if (RD8_IDX(COL(OBJ->hitbox_on), hitter) == HITBOX_STRUCK) {
        value = RD8(OBJ->work_p[slot]);
        if (value == 1 || value == 2) {
            WR8(OBJ->hurt_timer[slot], 1);
            WR8(OBJ->work_p[slot], 0);
            WR8(OBJ->hitbox_on[slot], 0);
            return slot;
        }
    }
    JSR_AT(0xD234, running = MariaObjectAnimationRunning(slot));
    if (!animation_z(running)) {
        return slot;
    }
    WR8(PVARS->item_first_use, 1);
    ClearObject(slot);
    return slot;
}

void abi_MariaItem8(void)
{
    cpu.x = MariaItem8();
}
