/*
 * Maria's frame (01DD, bank $6D): the pad, the spike check while pushed, the state frame, the turn window, the item's
 * hearts, the animation's sound on a change and her hitbox; and the state frame: the death, falling off the bottom of
 * the map, the invincibility, the hit timer, a hit's damage or its cancel, the hold, and the state's handler
 * (MariaStateHandlers, eighteen states).
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0,
    STATE_HIT = 9, STATE_ITEM4 = 0x10,
    HIT_KIND_MASK = 0x07, HIT_KIND_FIVE = 5, HIT_KIND_THREE = 3, HIT_HELD_BIT = 0x20,
    ANIMATION_CRASH = 0x2A, ANIMATION_CRASH_AIR = 0x2B,
    HIT_TIMER = 0x30, SCRIPT_HIT_OVER = 9, SCRIPT_HELD_HIT = 1, SCRIPT_HOLD_START = 0, HOLD_PRESSES = 8,
    BELOW_THE_MAP = 0xFF, PAD_DIRECTIONS = 0xF0, SUB_STEP_LIFE_LOST = 4, SOUND_LIFE_LOST = 0x68, KEEP_LAST_POINT = 1,
    STATE_STAND_AT = 0xA5E2, STATE_WALK_AT = 0xA7EB, STATE_CROUCH_AT = 0xA89C, STATE_JUMP_AT = 0xAA6A,
    STATE_FALL_AT = 0xACA0, STATE_CLIMB_LOW_AT = 0xAD1A, STATE_CLIMB_HIGH_AT = 0xAF3A, STATE_HURT_AT = 0xB288,
    STATE_LANDED_AT = 0xAC1F, STATE_SLIDE_HELD_AT = 0xB103, STATE_SLIDE_AIR_AT = 0xB222, STATE_SLIDE_AT = 0xB1B5,
    STATE_ITEM4_AT = 0xB6AE, STATE_SEQUENCE_AT = 0xB8EA
};

#define MariaStateHandlers_TBL MariaStateHandlers

/*
 * What callers read: nothing after MariaFrame (every caller of $A000 writes A, X, Y and the flags first) and nothing
 * after MariaStateFrame (MariaCheckTurnWindow, next, loads A, and its callers X). The X and Y MariaInvincibleTick
 * gives its sounds are only pushed and pulled back: not game state.
 */


/*
 * @routine 01DD:000 MariaVecFrame
 * @run 6D:A000
 * WHAT IT DOES: Her overlay's first vector: goes to MariaFrame.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaFrame.
 */
void abi_MariaVecFrame(void)
{
    MariaFrame();
}


/*
 * @routine 01DD:2C8 MariaStateDispatch
 * @run 6D:A2C8
 * WHAT IT DOES: Runs her state's handler (MariaStateHandlers); below the map (Y high $FF) the pad's buttons are kept
 * and its directions dropped first.
 * HOW: The pad bytes ANDed with $F0; OBJ_STATE doubled, the JMP (table,X).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read. A word in the table that is none of her states' goes to the
 * routine at it with A and X the state doubled, N and Z from it, C bit 7 of the state.
 */
void MariaStateDispatch(void)
{
    uint8_t value, state, doubled, lo;
    uint16_t target;

    if (RD8(OBJ->y_hi[OBJECT_PLAYER]) == BELOW_THE_MAP) {
        value = (uint8_t)(RD8(ZP->pad_held) & PAD_DIRECTIONS);
        WR8(ZP->pad_held, value);
        value = (uint8_t)(RD8(ZP->pad_pressed) & PAD_DIRECTIONS);
        WR8(ZP->pad_pressed, value);
    }
    state = RD8(OBJ->state[OBJECT_PLAYER]);
    doubled = (uint8_t)(state << 1);
    lo = TBL8(MariaStateHandlers, doubled);
    target = (uint16_t)(lo | (TBL8(MariaStateHandlers, doubled + 1) << 8));
    switch (target) {
    case STATE_STAND_AT:
        MariaStateStand();
        break;
    case STATE_WALK_AT:
        MariaStateWalk();
        break;
    case STATE_CROUCH_AT:
        MariaStateCrouch();
        break;
    case STATE_JUMP_AT:
        MariaStateJump();
        break;
    case STATE_FALL_AT:
        MariaStateFall();
        break;
    case STATE_CLIMB_LOW_AT:
        MariaStateClimbLow();
        break;
    case STATE_CLIMB_HIGH_AT:
        MariaStateClimbHigh();
        break;
    case STATE_HURT_AT:
        MariaStateHurt();
        break;
    case STATE_LANDED_AT:
        MariaStateLanded();
        break;
    case STATE_SLIDE_HELD_AT:
        MariaStateSlideHeld();
        break;
    case STATE_SLIDE_AIR_AT:
        MariaStateSlideAir();
        break;
    case STATE_SLIDE_AT:
        MariaStateSlide();
        break;
    case STATE_ITEM4_AT:
        MariaStateItem4();
        break;
    case STATE_SEQUENCE_AT:
        MariaStateSequence();
        break;
    default:
        cpu.a = doubled;                                  /* its code, entered as the JMP leaves the processor */
        cpu.x = doubled;
        abi_nz(doubled);
        abi_flag(P_C, (state & 0x80) != 0);
        run_routine(target);
        break;
    }
}

void abi_MariaStateDispatch(void)
{
    MariaStateDispatch();
}


/*
 * @routine 01DD:299 MariaHeldFrame
 * @run 6D:A299
 * WHAT IT DOES: The hold on her (PlayerHeld), outside the hit's state: its first frame starts script 0 and counts
 * PlayerHeldCount to 1; each frame a button is newly pressed counts it on, and at 8 the hold ends (script 9) and the
 * state's handler runs; else the frame ends here. Not held, the state's handler.
 * HOW: PlayerHeld, OBJ_STATE, PlayerHeldCount, zPadPressed; MariaStartHitScript; on into MariaStateDispatch.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaHeldFrame(void)
{
    if (RD8(PVARS->held) == 0 || RD8(OBJ->state[OBJECT_PLAYER]) == STATE_HIT) {
        MariaStateDispatch();
        return;
    }
    if (RD8(PVARS->held_count) == 0) {
        JSR_AT(0xA2AE, MariaStartHitScript(SCRIPT_HOLD_START));
        INC8(PVARS->held_count);
    }
    if (RD8(ZP->pad_pressed) == 0) {
        return;
    }
    INC8(PVARS->held_count);
    if (RD8(PVARS->held_count) != HOLD_PRESSES) {
        return;
    }
    WR8(PVARS->held, 0);
    JSR_AT(0xA2C8, MariaStartHitScript(SCRIPT_HIT_OVER));
    MariaStateDispatch();                                 /* on into it */
}

void abi_MariaHeldFrame(void)
{
    MariaHeldFrame();
}


/*
 * @routine 01DD:282 MariaHitTaken
 * @run 6D:A282
 * WHAT IT DOES: A hit paid for in health: the hit timer $30; held, the held hit's script 1 and the hit cleared; else
 * her hit reaction. Then as MariaHeldFrame.
 * HOW: PlayerHeld; MariaStartHitScript or MariaHitReact; a branch, or a run on, into MariaHeldFrame.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaHitTaken(void)
{
    WR8(OBJ->anim_timer[OBJECT_PLAYER], HIT_TIMER);
    if (RD8(PVARS->held) != 0) {
        JSR_AT(0xA291, MariaStartHitScript(SCRIPT_HELD_HIT));
        WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
        MariaHeldFrame();
        return;
    }
    JSR_AT(0xA299, MariaHitReact());
    MariaHeldFrame();                                     /* on into it */
}

void abi_MariaHitTaken(void)
{
    MariaHitTaken();
}


/*
 * @routine 01DD:307 MariaOutOfHealth
 * @run 6D:A307
 * WHAT IT DOES: No health left: with PlayerKeepsLastPoint 1 she keeps one point and the hit is paid as
 * MariaHitTaken; else, held by a hit of bit 5 PlayerHeld is set, and the life is lost: zSubStep 4, the door's gate and
 * the top cleared, her hitbox off, sound $68.
 * HOW: The stores; the JMP to MariaHitTaken; the tail JMP to SoundCommand.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads (the SoundCommand it ends in only pushes the X and Y it is given
 * and pulls them back: not game state).
 */
void MariaOutOfHealth(void)
{
    WR8(ZP->player_health, 0);
    if (RD8(PVARS2->keeps_last_point) == KEEP_LAST_POINT) {
        INC8(ZP->player_health);
        MariaHitTaken();
        return;
    }
    if (RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_HELD_BIT) {
        WR8(PVARS->held, 1);
    }
    WR8(ZP->player_health, 0);
    WR8(ZP->sub_step, SUB_STEP_LIFE_LOST);
    WR8(PVARS->door_ready, 0);
    WR8(PVARS->may_leave_top, 0);
    WR8(OBJ->hitbox_on[OBJECT_PLAYER], 0);
    (void)SoundCommand(SOUND_LIFE_LOST, 0, 0);
}

void abi_MariaOutOfHealth(void)
{
    MariaOutOfHealth();
}

/* $A265 on: the hit's damage off her health (OBJ_HEALTH and a half); out of it, the life lost, else the hit. */
static void hit_damage(void)
{
    uint8_t value;
    Sum left;

    value = (uint8_t)(RD8(OBJ->health[OBJECT_PLAYER]) >> 1);
    value = (uint8_t)(value + RD8(OBJ->health[OBJECT_PLAYER]));
    WR8(OBJ->health[OBJECT_PLAYER], value);
    value = RD8(ZP->player_health);
    left = sub_bytes(value, RD8(OBJ->health[OBJECT_PLAYER]), true);
    WR8(ZP->player_health, left.value);
    if (!left.carry || left.value == 0) {
        MariaOutOfHealth();
        return;
    }
    MariaHitTaken();
}


/*
 * @routine 01DD:1E9 MariaStateFrame
 * @run 6D:A1E9
 * WHAT IT DOES: A frame of her state. Dying, the death's wait. Off the bottom of the map (Y high 1, or Y low $FF on
 * the screen above), she dies. Then the invincibility; while the hit timer runs no hit is taken, and when it ends with
 * no hold or slowing, script 9; a hit: of kind 5 with her not above the map, or of kind 3 or more in the item crash
 * or item 4's state, it is dropped; else its damage is half again more, paid from her health: none left, out of
 * health; else MariaHitTaken. Then the hold and the state's handler.
 * HOW: PlayerDying, her Y; MariaInvincibleTick; OBJ_ANIM_TIMER, PlayerHeld, PlayerSlowTimer; OBJ_HIT_TAKEN's kind,
 * OBJ_ANIMATION and OBJ_STATE; OBJ_HEALTH (the hit's damage) with LSR and ADC; zPlayerHealth's SBC; branches and JMPs to
 * MariaDyingStep, MariaDie, MariaOutOfHealth, MariaHitTaken, MariaHeldFrame and MariaStateDispatch.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its one caller (MariaFrame) reads: MariaCheckTurnWindow, next, loads A first.
 */
void MariaStateFrame(void)
{
    uint8_t value, kind;

    if (RD8(PVARS2->dying) != 0) {
        MariaDyingStep();
        return;
    }
    value = RD8(OBJ->y_hi[OBJECT_PLAYER]);
    if (!(value & 0x80)) {
        if ((uint8_t)(value - 1) == 0 || RD8(OBJ->y_lo[OBJECT_PLAYER]) >= BELOW_THE_MAP) {
            MariaDie();
            return;
        }
    }
    JSR_AT(0xA200, (void)MariaInvincibleTick(0, 0));
    if (RD8(OBJ->anim_timer[OBJECT_PLAYER]) != 0) {
        WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
        if (DEC8(OBJ->anim_timer[OBJECT_PLAYER]) != 0) {
            MariaHeldFrame();
            return;
        }
        value = RD8(PVARS->held);
        value |= RD8(PVARS->slow_timer_lo);
        value |= RD8(PVARS->slow_timer_hi);
        if (value == 0) {
            JSR_AT(0xA220, MariaStartHitScript(SCRIPT_HIT_OVER));
        }
    }
    if (RD8(OBJ->hit_taken[OBJECT_PLAYER]) == 0) {
        MariaHeldFrame();
        return;
    }
    if ((RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK) == HIT_KIND_FIVE && RD8(PVARS->may_leave_top) == 0) {
        WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
        MariaStateDispatch();
        return;
    }
    value = RD8(OBJ->animation[OBJECT_PLAYER]);
    if (value == ANIMATION_CRASH || value == ANIMATION_CRASH_AIR) {
        kind = (uint8_t)(RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK);
        if (kind >= HIT_KIND_THREE) {
            hit_damage();
            return;
        }
        WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
        MariaStateDispatch();
        return;
    }
    if (RD8(OBJ->state[OBJECT_PLAYER]) != STATE_ITEM4) {
        hit_damage();
        return;
    }
    kind = (uint8_t)(RD8(OBJ->hit_taken[OBJECT_PLAYER]) & HIT_KIND_MASK);
    if (kind >= HIT_KIND_THREE) {
        JSR_AT(0xA299, MariaHitReact());                  /* the BCS to MariaHitTaken's JSR */
        MariaHeldFrame();
        return;
    }
    WR8(OBJ->hit_taken[OBJECT_PLAYER], 0);
    MariaStateDispatch();
}

void abi_MariaStateFrame(void)
{
    MariaStateFrame();
}


/*
 * @routine 01DD:050 MariaFrame
 * @run 6D:A050
 * WHAT IT DOES: One frame of Maria: the pad, forced from OBJ_WORK_F while OBJ_WORK_E counts down, else read (with
 * PlayerStartPose cleared); the forced presses ORed in; the pad's overrides cleared; the attack delay counted down; her
 * pad sequence; the spike check while pushed; the state frame; the turn window; the item's hearts; the animation's
 * sound when her animation changed; her hitbox from her tables by animation.
 * HOW: OBJ_FRAME kept on the stack across the frame's calls; MariaAnimationHitboxIndex by animation, four bytes of
 * MariaAnimationHitbox.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaFrame(void)
{
    uint8_t value, before, index, offset;

    if (RD8(OBJ->work_e[OBJECT_PLAYER]) != 0) {
        DEC8(OBJ->work_e[OBJECT_PLAYER]);
        value = RD8(ZP->pad_held);
        WR8(ZP->pad_previous, value);
        value = RD8(OBJ->work_f[OBJECT_PLAYER]);
        WR8(ZP->pad_held, value);
        WR8(ZP->pad_pressed, value);
    } else {
        WR8(PVARS2->start_pose, 0);
        JSR_AT(0xA06B, (void)MariaReadPad());
    }
    value = RD8(PVARS->forced_press);
    value |= RD8(ZP->pad_pressed);
    value |= RD8(PVARS->forced_press_b);
    WR8(ZP->pad_pressed, value);
    before = RD8(OBJ->frame[OBJECT_PLAYER]);
    push8(before);
    JSR_AT(0xA07C, MariaClearPadOverrides());
    if (RD8(OBJ->event_id[OBJECT_PLAYER]) != 0) {
        DEC8(OBJ->event_id[OBJECT_PLAYER]);
    }
    JSR_AT(0xA087, (void)MariaPadSequence());
    JSR_AT(0xA08A, MariaHitWhilePushed());
    JSR_AT(0xA08D, MariaStateFrame());
    JSR_AT(0xA090, (void)MariaCheckTurnWindow());
    JSR_AT(0xA093, (void)MariaCheckItemHearts());
    before = pull8();
    if ((uint8_t)(before ^ RD8(OBJ->frame[OBJECT_PLAYER])) != 0) {
        JSR_AT(0xA09C, MariaAnimationSound());
    }
    value = RD8(OBJ->frame[OBJECT_PLAYER]);
    index = TBL8(MariaAnimationHitboxIndex, value);
    offset = (uint8_t)(index << 2);
    WR8(OBJ->hitbox_dx[OBJECT_PLAYER], TBL8(MariaAnimationHitbox, offset));
    WR8(OBJ->hitbox_dy[OBJECT_PLAYER], TBL8(MariaAnimationHitbox, offset + 1));
    WR8(OBJ->hitbox_half_w[OBJECT_PLAYER], TBL8(MariaAnimationHitbox, offset + 2));
    WR8(OBJ->hitbox_half_h[OBJECT_PLAYER], TBL8(MariaAnimationHitbox, offset + 3));
}

void abi_MariaFrame(void)
{
    MariaFrame();
}
