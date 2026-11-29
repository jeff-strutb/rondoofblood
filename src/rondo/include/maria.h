/*
 * Maria's player overlay (sectors 01DD-01E4, loaded by scene $01 at $A000-$DFFF: $A000-$BFFF bank $6D, $C000-$DFFF
 * bank $6E): what her own files (object/maria_*.c) share.
 *
 * Her routines take and return what their callers really pass and read; registers appear only in the abi_
 * wrappers and where a value passes into code that has no C. Regs, below, is kept for claim_kind3_slot alone, whose
 * register exit Richter's copy in object/richter_objects.c still takes.
 */
#ifndef RONDO_MARIA_H
#define RONDO_MARIA_H

#include <stdbool.h>
#include <stdint.h>
#include "machine.h"
#include "ram.h"
#include "access.h"
#include "routines.h"
#include "enemy_objects.h"
#include "player_objects.h"
#include "richter.h"

/* A JSR: its frame with the disc's return address around the call. */
#define JSR_AT(ret, stmt) do { jsr_push(ret); stmt; jsr_pop(); } while (0)

/* Z as an animation step leaves it: set when the animation stopped or its value is 0. */
static inline bool animation_z(AnimationStep r)
{
    if (r.exact) {
        return r.nz == 0;
    }
    return r.how != FRAME_SHOWN || r.frame == 0;
}

/*
 * A typed callee whose C gives its exit only through its exit shim (the shared terrain and state code): the shim
 * applied to a copy of the processor right after the call, for the flag or register its caller branches on; the
 * processor is left as it was.
 */
#define SHIM_EXIT(out, shim_call) do { Cpu saved_ = cpu; shim_call; (out) = cpu; cpu = saved_; } while (0)

/*
 * What MariaLedgeCheck leaves for its callers: C, the answer, and X the column MariaClimbStart is given. Its C in
 * object/player_terrain.c gives them only through its exit shim, so they are read back from it (on a copy of the
 * processor, which is left as it was).
 */
typedef struct { bool found; uint8_t column; } LedgeFound;
void maria_ledge_check_exit_shim(MariaLedge check);
static inline LedgeFound ledge_found(MariaLedge ledge)
{
    Cpu saved = cpu;
    LedgeFound f;

    maria_ledge_check_exit_shim(ledge);
    f.found = (cpu.p & P_C) != 0;
    f.column = cpu.x;
    cpu = saved;
    return f;
}

enum { R_A = 0x01, R_X = 0x02, R_Y = 0x04, R_NZ = 0x08, R_C = 0x10, R_V = 0x20, R_B = 0x40 };

typedef struct {
    uint8_t a, x, y;
    uint8_t nz;     /* the value N and Z come from */
    bool n_on;      /* N set although nz is zero (a TST whose memory had bit 7) */
    bool c, v;
    bool b;         /* B, as a PLP leaves it */
    uint8_t set;
} Regs;

/* Nothing set: every register and flag as it was. */
static inline Regs regs_kept(void)
{
    Regs r = { 0 };

    return r;
}

/* N and Z from a value (an INC, a DEC, an AND, a compare's difference). */
static inline Regs r_nz(Regs r, uint8_t value)
{
    r.nz = value;
    r.n_on = false;
    r.set |= R_NZ;
    return r;
}

/* LDX, INX, TAX: X, with N and Z from it. */
static inline Regs r_ldx(Regs r, uint8_t value)
{
    r.x = value;
    r.set |= R_X;
    return r_nz(r, value);
}

/* CLA, CLX, CLY: the register only; the flags stand. */
static inline Regs r_a_only(Regs r, uint8_t value)
{
    r.a = value;
    r.set |= R_A;
    return r;
}

/* CMP, CPX, CPY: N and Z from the difference, C from no borrow. */
static inline Regs r_cmp(Regs r, uint8_t reg, uint8_t operand)
{
    r = r_nz(r, (uint8_t)(reg - operand));
    r.c = reg >= operand;
    r.set |= R_C;
    return r;
}

/* The wrapper's last step: what the routine set, into the processor. */
static inline void regs_exit(Regs r)
{
    if (r.set & R_A) {
        cpu.a = r.a;
    }
    if (r.set & R_X) {
        cpu.x = r.x;
    }
    if (r.set & R_Y) {
        cpu.y = r.y;
    }
    if (r.set & R_NZ) {
        abi_nz(r.nz);
        if (r.n_on) {
            abi_flag(P_N, true);
        }
    }
    if (r.set & R_C) {
        abi_flag(P_C, r.c);
    }
    if (r.set & R_V) {
        abi_flag(P_V, r.v);
    }
    if (r.set & R_B) {
        abi_flag(P_B, r.b);
    }
}

/* MariaInvincibleTick (object/richter_state.c); its result type is in richter.h. */
InvincibleTick MariaInvincibleTick(uint8_t x, uint8_t y);          /* object/richter_state.c */
EndedX richter_check_item_hearts_exit_shim(ObjArm r);              /* object/player_input.c */
ObjArm MariaCheckItemHearts(void);                                 /* object/player_input.c */
TurnWindow MariaPadSequence(void);                                 /* object/player_input.c */
TurnWindow MariaCheckTurnWindow(void);                             /* object/player_input.c */
uint8_t MariaReadPad(void);                                        /* object/player_input.c */

/* Her disc tables, read in the bank her overlay maps them in (TBL8, access.h). */
#define MariaAnimationSounds_TBL MariaAnimationSounds          /* $C1A8, bank $6E: the list by animation */
#define MariaFootYByState_TBL MariaFootYByState                /* $A118, bank $6D: the feet's row by state */
#define MariaStartHandlers_TBL MariaStartHandlers              /* $A131, bank $6D: four words by zField8A */
#define MariaAnimationHitboxIndex_TBL MariaAnimationHitboxIndex /* $C200, bank $6E: hitbox index by animation */
#define MariaAnimationHitbox_TBL MariaAnimationHitbox          /* $C258, bank $6E: four bytes a hitbox */
#define MariaHitTimers_TBL MariaHitTimers                      /* $A35E, bank $6D: hit timer by kind */

/* Defined elsewhere, typed, and not declared in routines.h. */
typedef struct { uint8_t keep; CommandCall sound; } FadeStop;      /* system/game_mode.c */
FadeStop FadeAndStopSound(uint8_t kept_x, uint8_t kept_y);         /* system/game_mode.c */
void abi_FadeAndStopSound(void);                                   /* system/game_mode.c */
void ClearObject(uint8_t object);                                  /* object/lifecycle.c */
void MariaClearWork(uint8_t a, uint8_t x, uint8_t y);              /* object/richter_state.c */
uint8_t MariaClearKeepPlace(void);                                 /* object/richter_state.c */
void MariaStartHitScript(uint8_t script);                          /* object/richter_state.c */
void MariaPadForcesOff(void);                                      /* object/richter_state.c */
AnimationStep MariaSetAnimation(uint8_t animation);                /* object/player_input.c */
AnimationStep MariaAnimationTick(void);                            /* object/player_input.c */
ColumnOffset MariaColumnOffset(uint8_t column);                    /* object/player_terrain.c */
TileRead MariaReadAbove(uint8_t row, bool on_the_map);             /* object/player_terrain.c */
AnimationStep MariaAnimationRunning(void);                         /* object/player_input.c */
FootingCheck MariaHasNoFooting(void);                              /* object/player_terrain.c */
LandingLift MariaLandOnFloor(void);                                /* object/player_terrain.c */
bool MariaJumpPressed(void);                                       /* object/player_terrain.c */
bool MariaUpHeld(void);                                            /* object/player_terrain.c */
ItemCrash MariaTryItemCrash(void);                                 /* object/player_input.c */
TurnWindow MariaUseItem(void);                                     /* object/player_input.c */
uint8_t MariaStepIndex(void);                                      /* object/richter_state.c */
AnimationWaitEnd MariaAnimationWait(void);                         /* object/player_input.c */
uint8_t MariaClearSlotAsKind(uint8_t slot, uint8_t kind);          /* object/richter_objects.c */
Ended MariaReplaceSlotsOneTwo(void);                               /* object/richter_objects.c */
void under_feet_exit_shim(ColumnRead one);                         /* object/player_terrain.c */
ColumnRead MariaReadUnderFeet(void);                               /* object/player_terrain.c */
ColumnRead MariaSolidUnderColumn(uint8_t column);                  /* object/player_terrain.c */
MarkedFloor MariaOnMarkedFloor(void);                              /* object/richter_state.c */
Sum MariaFallGravity(void);                                        /* object/richter_state.c */
EndedTst MariaAirTurn(void);                                       /* object/richter_state.c */
ObjArm MariaNoteItemPress(void);                                   /* object/player_input.c */
uint8_t MariaClaimSlotsB(void);                                    /* object/richter_objects.c */
TileRead MariaReadOnScreen(uint8_t row, bool carry);               /* object/player_terrain.c */
TurnWindow MariaUseItemFromThrow(void);                            /* object/player_input.c */
LowColumns MariaLowColumnsBlocked(void);                           /* object/player_terrain.c */
void MariaClearPadOverrides(void);                                 /* object/player_input.c */

/* object/maria_frame.c */
bool MariaSpikeBelow(void);
void MariaHitWhilePushed(void);
void MariaDyingStep(void);
void MariaAnimationSound(void);
void abi_MariaAnimationSound(void);
void abi_MariaStart(void);
void MariaVecSetAnimation(uint8_t animation);
void MariaVecAnimationTick(void);
void MariaVecAnimationSound(void);
void MariaStopX(void);
void MariaStopMoving(void);
void MariaStand(void);
void MariaCrouch(void);
void MariaToFall(void);
void MariaStartStand(void);
void MariaStartClear(void);
void MariaStartHealth(void);
void MariaStartNew(void);
void MariaStart(void);
void MariaClearSlot5AsKind9(void);
void MariaDeathSound(void);
void MariaDie(void);
/* object/maria_attack.c */
bool MariaAttackSlot(uint8_t *slot);
void MariaStandAttack(void);
bool MariaSequenceMoveStart(void);
bool MariaThrowItem(void);
void MariaAttackAndThrow(void);
bool MariaAttack(void);
void MariaAttackFromUse(void);
void MariaCrashOnGround(void);
void MariaCrashInAir(void);
void MariaCrashRecover(void);
void MariaClimbHold(void);
void MariaCrashEnd(void);
void MariaCrashTurn(void);
void MariaCrashWait(void);
void MariaCrashSignal(void);
void MariaCrashRise(void);
void MariaCrashFall(void);
void MariaCrashLand(void);
void MariaCrashPhase(void);
void MariaCrashPhaseB(void);
void MariaCrashFrame(void);
void MariaSetAnimationZero(void);
void MariaSpeedWalk(void);
void MariaLiftThree(void);
void MariaJumpSpeed(void);
void MariaJump(void);
void MariaHitReact(void);

/* object/maria_stand.c */
bool MariaGroundChecks(void);
void MariaStandFrame(void);
void MariaStandAttackFrame(void);
void MariaStateStand(void);
void MariaClimbStart(uint8_t column);

/* object/maria_ground.c */
void MariaStateWalk(void);
void MariaStart9AObjects(uint8_t value, uint8_t from);
void MariaBit3Burst(void);
void MariaCheckBit3Under(void);
void MariaReplaceSlotsOneTwoKind5(void);
uint8_t MariaReadAhead(uint8_t distance);
bool MariaSlideCheck(void);
void MariaSlideStart(void);
void MariaFaceByPad(uint8_t pad);
void MariaCrouchRise(void);
void MariaCrouchAttack(void);
bool MariaCrouchChecks(void);
void MariaCrouchFrame(void);
void MariaCrouchIdle(void);
void MariaCrouchAttackFrame(void);
void MariaCrouchStart(void);
void MariaStandUp(void);
void MariaStateCrouch(void);

/* object/maria_jump.c */
void MariaGravityLight(void);
void MariaJumpGravity(void);
void MariaLedgePose(uint8_t pose);
uint8_t MariaLedgeHoldAt(uint8_t y_lo);
uint8_t MariaLedgeFloorBelow(void);
void MariaLandOnMarked(void);
void MariaLandOnMarkedBack(void);
void MariaLandOnMarkedFeet(void);
bool MariaFeetOnMarkedFloor(void);
void MariaJumpLand(uint8_t column);
void MariaStateLanded(void);
void MariaSecondJump(void);
void MariaStateJump(void);
void MariaStateFall(void);

/* object/maria_climb.c */
uint8_t MariaReadAtOffset(uint8_t offset);
bool MariaJumpOrClimb(void);
uint8_t MariaOrForcedPressB(uint8_t bits);
void MariaNotePressesB(void);
bool MariaItemOrAttack(void);
void MariaClimbMove(void);
void MariaClimbPad(void);
void MariaClimbLetGo(void);
void MariaClimbAttack(void);
void MariaClimbLowFrame(void);
void MariaClimbHighFrame(void);
void MariaClimbWait(void);
void MariaClimbAcross(void);
void MariaClimbTurn(void);
void MariaClimbUp(void);
void MariaStateClimbLow(void);
void MariaStateClimbHigh(void);

/* object/maria_slide.c */
void MariaSlideEnd(void);
void MariaToSlideAir(void);
void MariaSlideSlow(void);
void MariaStateSlideHeld(void);
void MariaStateSlide(void);
void MariaStateSlideAir(void);

/* object/maria_hurt.c */
void MariaHurtSide(void);
void MariaHitEffects(void);
void MariaHitSoundAndEffects(void);
void MariaHurtKnockUp(void);
void MariaHurtDown(void);
void MariaHurtFromStand(void);
void MariaHurtFromCrouch(void);
void MariaHurtInAir(void);
void MariaHurtClimbKindFive(void);
void MariaHurtWhileClimbing(void);
void MariaHurtFromItem4(void);
void MariaHurtFromSequence(void);
void MariaHurtKindThree(void);
void MariaHurtKindFour(void);
void MariaHurtStart(void);
void MariaKnockSpeedX(void);
void MariaHurtSlide(void);
void MariaHurtSlideStart(void);
void MariaHurtResume(void);
void MariaHurtHoldFrame(void);
void MariaHurtDownStep(void);
void MariaHurtHeldLanding(void);
void MariaHurtHeldLandingFeet(void);
void MariaHurtLandOnMarked(void);
void MariaHurtLandOnMarkedFeet(void);
void MariaHurtKnocked(void);
void MariaHurtThrown(void);
void MariaHurtThrownLanded(void);
void MariaStateHurt(void);

/* object/maria_item4.c */
void MariaCopyVramWord(void);
bool MariaItem4CopyTiles(void);
bool MariaItem4Cancel(void);
void MariaItem4End(void);
void MariaItem4ToAir(void);
void MariaItem4Jump(void);
void MariaItem4Still(void);
bool MariaItem4Blocked(void);
void MariaItem4Landed(void);
void MariaItem4Start(void);
void MariaItem4Walk(void);
void MariaItem4Air(void);
void MariaStateItem4(void);
void MariaStateSequence(void);

/* object/maria_state.c */
void MariaStateDispatch(void);
void MariaHeldFrame(void);
void MariaHitTaken(void);
void MariaOutOfHealth(void);
void MariaStateFrame(void);
void MariaFrame(void);

/* object/maria_death.c */
void MariaDeathLeap(void);
void MariaDeathFrame(void);
void MariaVecDeathLeap(void);
void MariaVecClearObjectsBut(void);

void abi_MariaObjectApplyVelocity(void);                           /* object/richter_objects.c */
void abi_MariaApplyMoveAndPush(void);                              /* object/richter_state.c */

#endif
