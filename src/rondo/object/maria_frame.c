/*
 * Maria's player overlay (01DD, $A000 in bank $6D): its vectors, her start, the spike check while she is pushed,
 * her death, and the moves that stand, crouch and drop her.
 *
 * Most of these are Richter's (richter_state.c) at her addresses, some with her own numbers: her start fills the
 * health to $5C and keeps no PlayerAttackKind clear in the stand; her spike check ends a state $10 through
 * MariaClearSlot5AsKind9; her death's wait holds her at Y $00FF and, while another object is out, sets its timer back
 * to one frame instead of waiting on.
 */
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "maria.h"

enum {
    OBJECT_PLAYER = 0, OBJECT_FIRST_OTHER = 1, OBJECT_END = 0x10, OBJECT_SLOT5 = 5,
    LIST_CHANNEL_PLAYER = 7, LIST_KIND_2 = 2, SCRIPT_SLOT_PLAYER = 7,
    START_NEW = 0xA139, START_HEALTH = 0xA13F, START_STAND = 0xA158, START_CLEAR = 0xA143,
    START_FIELD94 = 0x10, HEALTH_FULL = 0x5C, START_LIVE = 1, START_STANDING = 1,
    STATE_STAND = 0, STATE_CROUCH = 2, STATE_FALL = 4, STATE_DYING = 9, STATE_HIT = 9, STATE_10 = 0x10,
    STEP_CROUCH = 3, ANIMATION_STAND = 1, ANIMATION_CROUCH = 0x0E, ANIMATION_FALL = 0x0D,
    FALL_VY_HI = 2, FALL_WORK_D = 4,
    CAMERA_PUSH_IGNORED = 0x18, PUSH_ON_FLOOR = 0x01, HIT_KIND_SPIKE = 6, SPIKE_HIT_TIMER = 0x10, TILE_SPIKE = 0x02,
    SPIKE_COLUMNS = 3,
    DYING_Y_LO = 0xFF, DEATH_SUB_STEP = 5, SCRIPT_DEATH = 9, DEATH_TIMER = 0x40, DYING_HOLD = 1,
    SOUND_DEATH = 0x60, SLOT5_KIND = 9, SOUND_SLOT5 = 0x19, HIT_SCRIPT = 8
};

/*
 * What callers read: nothing after her state frame or any of her vectors (every caller writes A, X, Y and the flags
 * first), so the routines here give back only what one of her own routines branches on.
 */

/* ------------------------------------------------------------------------------------------------ vectors */


/*
 * @routine 01DD:003 MariaVecStart
 * @run 6D:A003
 * WHAT IT DOES: Her overlay's second vector: goes to MariaStart.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaStart.
 */
void abi_MariaVecStart(void)
{
    abi_MariaStart();
}


/*
 * @routine 01DD:012 MariaVecAnimationSound
 * @run 6D:A012
 * WHAT IT DOES: Goes to MariaAnimationSound.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaAnimationSound.
 */
void MariaVecAnimationSound(void)
{
    MariaAnimationSound();
}

void abi_MariaVecAnimationSound(void)
{
    MariaVecAnimationSound();
}


/*
 * @routine 01DD:018 MariaVecSetAnimation
 * @run 6D:A018
 * WHAT IT DOES: Goes to MariaSetAnimation.
 * HOW: One jump.
 * WAITS: no.
 * Entry: A the animation. Exit: nothing its callers read (the stage's fall pose goes on to MariaVecAnimationSound).
 */
void MariaVecSetAnimation(uint8_t animation)
{
    (void)MariaSetAnimation(animation);
}

void abi_MariaVecSetAnimation(void)
{
    MariaVecSetAnimation(cpu.a);
}


/*
 * @routine 01DD:01B MariaVecAnimationTick
 * @run 6D:A01B
 * WHAT IT DOES: Goes to MariaAnimationTick.
 * HOW: One jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (the stage's landings go on to MariaVecAnimationSound).
 */
void MariaVecAnimationTick(void)
{
    (void)MariaAnimationTick();
}

void abi_MariaVecAnimationTick(void)
{
    MariaVecAnimationTick();
}


/*
 * @routine 01DD:01E MariaVecObjectApplyVelocity
 * @run 6D:A01E
 * WHAT IT DOES: Goes to MariaObjectApplyVelocity.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaObjectApplyVelocity.
 */
void abi_MariaVecObjectApplyVelocity(void)
{
    abi_MariaObjectApplyVelocity();
}


/*
 * @routine 01DD:027 MariaVecApplyMoveAndPush
 * @run 6D:A027
 * WHAT IT DOES: Goes to MariaApplyMoveAndPush.
 * HOW: One jump.
 * WAITS: no.
 * Entry, exit: as MariaApplyMoveAndPush.
 */
void abi_MariaVecApplyMoveAndPush(void)
{
    abi_MariaApplyMoveAndPush();
}

/* ------------------------------------------------------------------------------------------------ the start */


/*
 * @routine 01DD:12A MariaStart
 * @run 6D:A12A
 * WHAT IT DOES: Starts Maria as zField8A says: a new run, the health, the stand or the clear; each goes on into the
 * next, so all end standing with her animation's list started.
 * HOW: zField8A doubled is the index into MariaStartHandlers; the JMP (table,X) reads the word there.
 * WAITS: no.
 * Entry: nothing its routines read as a value (MariaClearWork's block move pushes A, X and Y and pulls them back:
 * not game state). Exit: nothing its callers read. A word in the table that is not one of the four goes to the
 * routine at it with A and X the index, N and Z from it, C bit 7 of zField8A.
 */
void MariaStart(void)
{
    uint8_t how = RD8(ZP->field8a);
    uint8_t doubled = (uint8_t)(how << 1);
    uint8_t lo = TBL8(MariaStartHandlers, doubled);
    uint16_t target = (uint16_t)(lo | (TBL8(MariaStartHandlers, (uint8_t)(doubled + 1)) << 8));

    switch (target) {
    case START_NEW:
        MariaStartNew();
        break;
    case START_HEALTH:
        MariaStartHealth();
        break;
    case START_STAND:
        MariaStartStand();
        break;
    case START_CLEAR:
        MariaStartClear();
        break;
    default:
        cpu.a = doubled;                                  /* its code, entered as the JMP leaves the processor */
        cpu.x = doubled;
        abi_nz(doubled);
        abi_flag(P_C, (how & 0x80) != 0);
        run_routine(target);
        break;
    }
}

void abi_MariaStart(void)
{
    MariaStart();
}


/*
 * @routine 01DD:139 MariaStartNew
 * @run 6D:A139
 * WHAT IT DOES: Starts a new run: clears zField93 and sets zField94 to $10, then as MariaStartHealth.
 * HOW: Runs on into it.
 * WAITS: no.
 * Entry: nothing. Exit: as MariaStartStand.
 */
void MariaStartNew(void)
{
    WR8(ZP->field93, 0);
    WR8(ZP->field94, START_FIELD94);
    MariaStartHealth();
}

void abi_MariaStartNew(void)
{
    MariaStartNew();
}


/*
 * @routine 01DD:13F MariaStartHealth
 * @run 6D:A13F
 * WHAT IT DOES: Fills her health ($5C), then as MariaStartClear.
 * HOW: Runs on into it.
 * WAITS: no.
 * Entry: nothing. Exit: as MariaStartStand.
 */
void MariaStartHealth(void)
{
    WR8(ZP->player_health, HEALTH_FULL);
    MariaStartClear();
}

void abi_MariaStartHealth(void)
{
    MariaStartHealth();
}


/*
 * @routine 01DD:143 MariaStartClear
 * @run 6D:A143
 * WHAT IT DOES: Clears the player's work and her object (keeping her place and facing), makes her hitbox live, sets
 * OBJ_WORK_N and gives her a frame of the hit timer; then as MariaStartStand.
 * HOW: MariaClearWork, MariaClearKeepPlace, three stores of 1, and on into MariaStartStand.
 * WAITS: no.
 * Entry: nothing (MariaClearWork's block move pushes A, X and Y and pulls them back: not game state, so the C gives
 * it 0). Exit: as MariaStartStand.
 */
void MariaStartClear(void)
{
    JSR_AT(0xA146, MariaClearWork(0, 0, 0));
    JSR_AT(0xA149, (void)MariaClearKeepPlace());
    WR8(OBJ->hitbox_on[OBJECT_PLAYER], START_LIVE);
    WR8(OBJ->work_n[OBJECT_PLAYER], START_LIVE);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], START_LIVE);
    MariaStartStand();
}

void abi_MariaStartClear(void)
{
    MariaStartClear();
}


/*
 * @routine 01DD:158 MariaStartStand
 * @run 6D:A158
 * WHAT IT DOES: Marks the item's first use to come, stands her, and runs on into MariaAnimationSound.
 * HOW: MariaStand, then the sound's instructions.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaStartStand(void)
{
    WR8(PVARS->item_first_use, START_STANDING);
    JSR_AT(0xA160, MariaStand());
    MariaAnimationSound();
}

void abi_MariaStartStand(void)
{
    MariaStartStand();
}


/*
 * @routine 01DD:160 MariaAnimationSound
 * @run 6D:A160
 * WHAT IT DOES: Starts the list that goes with her animation on the player's list channel.
 * HOW: MariaAnimationSounds by OBJ_FRAME, then StartListChannelKind2 with X 7 (the tail JMP through the kernel's
 * vector at $400F).
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaAnimationSound(void)
{
    uint8_t animation = RD8(OBJ->frame[OBJECT_PLAYER]);

    (void)StartListChannelKind2(TBL8(MariaAnimationSounds, animation), LIST_CHANNEL_PLAYER);
}

void abi_MariaAnimationSound(void)
{
    MariaAnimationSound();
}

/* ------------------------------------------------------------------------------------------------ stand, crouch, fall */


/*
 * @routine 01DE:040 MariaStand
 * @run 6D:A840
 * WHAT IT DOES: Stands her: may not leave the top, state 0, step 0, animation 1, all speed gone.
 * HOW: MariaSetAnimation, then the tail JMP to MariaStopMoving.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (they end her state's frame, or go on to MariaAnimationSound).
 */
void MariaStand(void)
{
    WR8(PVARS->may_leave_top, 0);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_STAND);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    JSR_AT(0xA852, (void)MariaSetAnimation(ANIMATION_STAND));
    MariaStopMoving();
}

void abi_MariaStand(void)
{
    MariaStand();
}


/*
 * @routine 01DE:055 MariaCrouch
 * @run 6D:A855
 * WHAT IT DOES: Crouches her: the pad's forced presses off, state 2, step 3, animation $0E, all speed gone.
 * HOW: MariaPadForcesOff, MariaSetAnimation, and on into MariaStopMoving.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read (they end her state's frame).
 */
void MariaCrouch(void)
{
    JSR_AT(0xA858, MariaPadForcesOff());
    WR8(OBJ->state[OBJECT_PLAYER], STATE_CROUCH);
    WR8(OBJ->substate[OBJECT_PLAYER], STEP_CROUCH);
    JSR_AT(0xA867, (void)MariaSetAnimation(ANIMATION_CROUCH));
    MariaStopMoving();
}

void abi_MariaCrouch(void)
{
    MariaCrouch();
}


/*
 * @routine 01DE:067 MariaStopMoving
 * @run 6D:A867
 * WHAT IT DOES: Stops her along Y and X.
 * HOW: Zeroes the Y speed and runs on into MariaStopX.
 * WAITS: no.
 * Entry: nothing. Exit: all registers and flags kept.
 */
void MariaStopMoving(void)
{
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], 0);
    MariaStopX();
}

void abi_MariaStopMoving(void)
{
    MariaStopMoving();
}


/*
 * @routine 01DE:06D MariaStopX
 * @run 6D:A86D
 * WHAT IT DOES: Stops her along X.
 * HOW: Zeroes the X speed.
 * WAITS: no.
 * Entry: nothing. Exit: all registers and flags kept.
 */
void MariaStopX(void)
{
    WR8(OBJ->vx_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vx_hi[OBJECT_PLAYER], 0);
}

void abi_MariaStopX(void)
{
    MariaStopX();
}


/*
 * @routine 01DE:074 MariaToFall
 * @run 6D:A874
 * WHAT IT DOES: Drops her: state 4, step 0, animation $0D, Y speed $0200 down, OBJ_WORK_D 4, no X speed, and the pad's
 * forced presses off.
 * HOW: MariaSetAnimation, the stores, MariaStopX, and on into MariaPadForcesOff.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its callers read.
 */
void MariaToFall(void)
{
    WR8(OBJ->state[OBJECT_PLAYER], STATE_FALL);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    JSR_AT(0xA883, (void)MariaSetAnimation(ANIMATION_FALL));
    WR8(OBJ->vy_lo[OBJECT_PLAYER], 0);
    WR8(OBJ->vy_hi[OBJECT_PLAYER], FALL_VY_HI);
    WR8(OBJ->work_d[OBJECT_PLAYER], FALL_WORK_D);
    JSR_AT(0xA895, MariaStopX());
    MariaPadForcesOff();
}

void abi_MariaToFall(void)
{
    MariaToFall();
}

/* ------------------------------------------------------------------------------------------------ the spike check */


/*
 * @routine 01DD:0EF MariaSpikeBelow
 * @run 6D:A0EF
 * WHAT IT DOES: Probes three points at her feet for a tile with bit 1 set (a spike).
 * HOW: Each point's X from MariaColumnOffset pulled one pixel in toward her, its Y from MariaFootYByState by state;
 * the terrain from MariaReadAbove.
 * WAITS: no.
 * Entry: nothing. Exit: Z clear (true) when a spike was found; its one caller (MariaHitWhilePushed) branches on Z
 * and reads nothing else.
 */
bool MariaSpikeBelow(void)
{
    ColumnOffset offset;
    TileRead read;
    uint8_t column, across, value, state;
    Sum row;

    for (column = 0; column < SPIKE_COLUMNS; column++) {
        JSR_AT(0xA0F3, offset = MariaColumnOffset(column));
        across = offset.value;
        if (across != 0) {
            across = (across & 0x80) ? (uint8_t)(across + 1) : (uint8_t)(across - 1);
        }
        value = RD8(OBJ->x_lo[OBJECT_PLAYER]);
        WR8(ZP->temp00, (uint8_t)(across + value));
        value = RD8(OBJ->y_lo[OBJECT_PLAYER]);
        state = RD8(OBJ->state[OBJECT_PLAYER]);
        row = add_bytes(value, TBL8(MariaFootYByState, state), false);
        /* The read may hand the tile to the stage's code, which is entered with X the point and Y the state. */
        cpu.x = column;
        cpu.y = state;
        JSR_AT(0xA10E, read = MariaReadAbove(row.value, row.carry));
        if (tile_answer(read) & TILE_SPIKE) {
            return true;
        }
    }
    return false;
}

void abi_MariaSpikeBelow(void)
{
    cpu.a = MariaSpikeBelow() ? TILE_SPIKE : 0;
    abi_nz(cpu.a);
}


/*
 * @routine 01E0:0B2 MariaClearSlot5AsKind9
 * @run 6D:B8B2
 * WHAT IT DOES: Empties object slot 5 and gives it kind 9, marks the item's first use to come, and plays sound $19.
 * HOW: ClearObject on slot 5, the stores, then the tail JMP to SoundCommand through the kernel's vector at $401B.
 * WAITS: no.
 * Entry: nothing (SoundCommand only pushes the Y it is given and pulls it back: not game state, so the C gives it
 * 0). Exit: nothing its callers read.
 */
void MariaClearSlot5AsKind9(void)
{
    JSR_AT(0xB8B7, ClearObject(OBJECT_SLOT5));
    WR8(PVARS->item_first_use, START_STANDING);
    WR8(OBJ->kind[OBJECT_SLOT5], SLOT5_KIND);
    (void)SoundCommand(SOUND_SLOT5, OBJECT_SLOT5, 0);
}

void abi_MariaClearSlot5AsKind9(void)
{
    MariaClearSlot5AsKind9();
}


/*
 * @routine 01DD:0BE MariaHitWhilePushed
 * @run 6D:A0BE
 * WHAT IT DOES: While she is pushed (bit 0 of zPlayerPush), outside camera mode $18, with no hit timer and not
 * above the map, a spike under her is a hit of kind 6 with timer $10; the state goes back to standing, and a state
 * $10 is ended first by MariaClearSlot5AsKind9.
 * HOW: MariaSpikeBelow, then the hit's fields.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller (MariaFrame) reads: MariaStateFrame, next, loads A first, and the X and Y
 * it passes on only reach pushes that are pulled back.
 */
void MariaHitWhilePushed(void)
{
    uint8_t held;
    bool spike;

    if (RD8(SCROLLLIM->camera_mode) == CAMERA_PUSH_IGNORED) {
        return;
    }
    if (!(RD8(ZP->player_push) & PUSH_ON_FLOOR)) {
        return;
    }
    held = RD8(OBJ->anim_timer[OBJECT_PLAYER]);
    held = (uint8_t)(held | RD8(PVARS->may_leave_top));
    if (held != 0) {
        return;
    }
    JSR_AT(0xA0D5, spike = MariaSpikeBelow());
    if (!spike) {
        return;
    }
    WR8(OBJ->hit_taken[OBJECT_PLAYER], HIT_KIND_SPIKE);
    WR8(OBJ->health[OBJECT_PLAYER], SPIKE_HIT_TIMER);
    if (RD8(OBJ->state[OBJECT_PLAYER]) == STATE_10) {
        JSR_AT(0xA0EB, MariaClearSlot5AsKind9());
    }
    WR8(OBJ->state[OBJECT_PLAYER], STATE_STAND);
}

void abi_MariaHitWhilePushed(void)
{
    MariaHitWhilePushed();
}

/* ------------------------------------------------------------------------------------------------ her death */


/*
 * @routine 01DD:197 MariaDyingStep
 * @run 6D:A197
 * WHAT IT DOES: The death's wait, from her state frame: holds her still at the top of the map (Y $00FF) with no
 * animation; when PlayerDyingTimer runs out, clears the objects from slot 1 up, and if one is still out sets the
 * timer back to one frame; with all of them gone, starts script 9 and ends the stage's step (zSubStep 5).
 * HOW: OBJ_KIND not zero is an object out. Entered by the state frame's branch.
 * WAITS: no.
 * Entry: nothing. Exit: nothing its caller reads (it ends her state's frame).
 */
void MariaDyingStep(void)
{
    uint8_t object;

    JSR_AT(0xA19A, MariaStopX());
    WR8(OBJ->y_lo[OBJECT_PLAYER], DYING_Y_LO);
    WR8(OBJ->y_hi[OBJECT_PLAYER], 0);
    WR8(OBJ->frame[OBJECT_PLAYER], 0);
    if (DEC8(PVARS2->dying_timer) != 0) {
        return;
    }
    for (object = OBJECT_FIRST_OTHER; object < OBJECT_END; object++) {
        if (RD8(OBJ->kind[object]) != 0) {
            WR8(PVARS2->dying_timer, DYING_HOLD);
            return;
        }
        JSR_AT(0xA1B4, ClearObject(object));
    }
    JSR_AT(0xA1BE, MariaStartHitScript(SCRIPT_DEATH));
    WR8(ZP->sub_step, DEATH_SUB_STEP);
    WR8(PVARS->door_ready, 0);
    WR8(PVARS2->dying, 0);
}

void abi_MariaDyingStep(void)
{
    MariaDyingStep();
}


/*
 * @routine 01DD:1E1 MariaDeathSound
 * @run 6D:A1E1
 * WHAT IT DOES: Fades the music out and plays the death's sound.
 * HOW: FadeAndStopSound, then the tail JMP to SoundCommand $60 through the kernel's vector at $401B.
 * WAITS: no.
 * Entry: nothing (FadeAndStopSound and SoundCommand only push the X and Y they are given and pull them back: not
 * game state, so the C gives them 0). Exit: nothing its callers read.
 */
void MariaDeathSound(void)
{
    JSR_AT(0xA1E4, (void)FadeAndStopSound(0, 0));
    (void)SoundCommand(SOUND_DEATH, 0, 0);
}

void abi_MariaDeathSound(void)
{
    MariaDeathSound();
}


/*
 * @routine 01DD:1CF MariaDie
 * @run 6D:A1CF
 * WHAT IT DOES: Starts her death: no health, PlayerDying counted up, its timer $40, the dying state (9), no X speed,
 * then the death's sound.
 * HOW: Entered by the state frame's branch when she has fallen off the bottom of the map; MariaStopX, then on into
 * MariaDeathSound.
 * WAITS: no.
 * Entry: nothing. Exit: as MariaDeathSound: nothing its caller reads (it ends her state's frame).
 */
void MariaDie(void)
{
    WR8(ZP->player_health, 0);
    INC8(PVARS2->dying);
    WR8(PVARS2->dying_timer, DEATH_TIMER);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_DYING);
    JSR_AT(0xA1E1, MariaStopX());
    MariaDeathSound();
}

void abi_MariaDie(void)
{
    MariaDie();
}


/*
 * @routine 01DD:334 MariaHitReact
 * @run 6D:A334
 * WHAT IT DOES: Her reaction to a hit: the pad's forced presses off, the hit timer by the hit's kind (MariaHitTimers),
 * the state and step she was in kept in OBJ_WORK_G and OBJ_WORK_H, state 9 step 0, and the hit's script 8.
 * HOW: The stores, then on into MariaStartHitScript.
 * WAITS: no.
 * Entry: nothing. Exit: as MariaStartHitScript with 8; its one caller goes on into MariaHeldFrame, which loads A
 * first and reads nothing it leaves.
 */
void MariaHitReact(void)
{
    uint8_t kind, value;

    JSR_AT(0xA337, MariaPadForcesOff());
    kind = (uint8_t)(RD8(OBJ->hit_taken[OBJECT_PLAYER]) & 0x07);
    WR8(OBJ->anim_timer[OBJECT_PLAYER], TBL8(MariaHitTimers, kind));
    value = RD8(OBJ->state[OBJECT_PLAYER]);
    WR8(OBJ->work_g[OBJECT_PLAYER], value);
    value = RD8(OBJ->substate[OBJECT_PLAYER]);
    WR8(OBJ->work_h[OBJECT_PLAYER], value);
    WR8(OBJ->state[OBJECT_PLAYER], STATE_HIT);
    WR8(OBJ->substate[OBJECT_PLAYER], 0);
    MariaStartHitScript(HIT_SCRIPT);
}

void abi_MariaHitReact(void)
{
    MariaHitReact();
}
