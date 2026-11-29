/*
 * Maria's objects (her overlay's $C000-$DFFF, bank $6E: sectors 01E1-01E4): what object/maria_objects*.c share.
 *
 * The exits use maria.h's Regs and MExit. A callee's result that is a plain register set (Ended, Sum, ScaleResult,
 * SoleSlot) becomes Regs here. Before a call that goes to the routine at a run address (a stage overlay's entry at
 * $8006 or $8009), the exit so far is given to the processor (ox_flush): that routine is entered with the registers
 * the assembly has there, and what it leaves is in the processor; what follows is counted from it.
 */
#ifndef RONDO_MARIA_OBJECTS_H
#define RONDO_MARIA_OBJECTS_H

#include "maria.h"
#include "enemy_objects.h"

/* Ended (A, N and Z, C, V, Y; X kept) as Regs. */
static inline Regs regs_of_ended(Ended e)
{
    Regs r = regs_kept();

    if (e.a_set) {
        r = r_a_only(r, e.a);
    }
    if (e.nz_set) {
        r = r_nz(r, e.nz);
    }
    if (e.c_set) {
        r = r_c(r, e.c);
    }
    if (e.v_set) {
        r = r_v(r, e.v);
    }
    if (e.y_set) {
        r = r_y_only(r, e.y);
    }
    return r;
}

/* An add's or a subtract's result in A: N and Z from it, C and V. */
static inline Regs regs_of_sum(Sum s)
{
    return r_v(r_c(r_lda(regs_kept(), s.value), s.carry), s.overflow);
}

/* A velocity from a table (MariaSetVelocityXFromTable, MariaSetVelocityYFromTable): A the high byte, C the entry's
 * bit 7, Y the doubled entry. */
static inline Regs regs_of_velocity_table(ObjArm r)
{
    return r_c(r_y_only(r_lda(regs_kept(), r.first), r.y), r.flag);
}

/* SetVelocityFromAngle: A, N and Z, C, V when an add ran, Y 0. */
static inline Regs regs_of_scale(ScaleResult s)
{
    Regs r = r_c(r_y_only(r_a_only(regs_kept(), s.a), 0), s.carry);

    r = r_nz(r, s.nz);
    if (s.v_set) {
        r = r_v(r, s.overflow);
    }
    return r;
}

/* StartSoleScriptSlot: Y the script; A the script started or slot 3's kind refused, N and Z from it, C started. */
static inline Regs regs_of_sole_slot(SoleSlot s)
{
    return r_c(r_y_only(r_lda(regs_kept(), s.started ? s.script : s.busy_kind), s.script), s.started);
}

/* The exit so far, into the processor, before a call to the routine at a run address. */
static inline void ox_flush(MExit *e)
{
    mx_exit(*e);
    *e = mx_none();
}

/* A JSR: its frame with the disc's return address around the call. */
#ifndef JSR
#define JSR(ret, call) do { jsr_push(ret); call; jsr_pop(); } while (0)
#endif

/* object/maria_objects_kind2.c: the state routines give back X, the slot; the rest take it. */
uint8_t MariaKind2(void);
uint8_t MariaKind2Start(void);
uint8_t MariaKind2Walk(void);
uint8_t MariaKind2State2(void);
uint8_t MariaKind2Air(void);
uint8_t MariaKind2State5(void);
void MariaKind2Turn(uint8_t slot);
void MariaKind2Edge(uint8_t slot);
void MariaKind2Land(uint8_t slot);
void MariaKind2Clear(uint8_t slot);
void MariaKind2Walk2(uint8_t slot);
void MariaKind2Leap(uint8_t slot);
void MariaKind2Drop(uint8_t slot);
void MariaKind2Step(uint8_t slot);
void MariaKind2Special(uint8_t slot);

/* Z as an animation step leaves it: set when the animation stopped or its value is 0. */
static inline bool animation_z(AnimationStep r)
{
    if (r.exact) {
        return r.nz == 0;
    }
    return r.how != FRAME_SHOWN || r.frame == 0;
}

/* What a terrain read found: the answer in A, and N as the read left it. */
typedef struct {
    uint8_t answer;
    bool negative;
} ProbeRead;

/*
 * The stage overlay's terrain read ($8006, StageTileRead) of the point in zTemp00-03, reached with X the object and
 * A, N, Z, C and V from the add that made the point's last byte: a stage overlay whose read has no C is entered with
 * the processor as the call leaves it.
 */
static inline ProbeRead maria_tile_read(uint8_t object, Sum last)
{
    ProbeRead found;
    TileRead read;

    cpu.x = object;
    cpu.a = last.value;
    abi_nz(last.value);
    abi_flag(P_C, last.carry);
    abi_flag(P_V, last.overflow);
    read = StageTileRead();
    found.answer = tile_answer(read);
    switch (read.kind) {
    case TILE_PAST_HANDLED:
        found.negative = ((uint8_t)(read.attribute - 0x9C) & 0x80) != 0;   /* the compare with $9C */
        break;
    case TILE_BY_ORIGINAL:
        found.negative = (cpu.p & P_N) != 0;
        break;
    default:
        found.negative = (found.answer & 0x80) != 0;
        break;
    }
    return found;
}

/* object/maria_objects_slots.c */
void MariaObjectAtPlayerPlace(uint8_t object);
bool MariaObjectAnimationWait(uint8_t object);
uint8_t MariaObjectKind1(void);
uint8_t MariaObjectKind3(void);
uint8_t MariaObjectKind4(void);
void MariaRunCompanions(void);
uint8_t MariaRunCompanionKind(uint8_t slot);
uint8_t MariaObjectSlot(void);                                       /* object/richter_objects.c */

/* object/maria_objects_items.c */
void MariaObjectSetFall(uint8_t object, uint8_t low, bool carry);
uint8_t MariaItem7Part(void);
uint8_t MariaItem4Object(void);
uint8_t MariaObjectKind9(void);
void MariaObjectClearAfterSpeeds(uint8_t object);
void MariaObjectFallStart7(uint8_t object);

/* object/maria_objects_kind10.c */
uint8_t MariaItem4Extra(void);
uint8_t MariaItem4ExtraStart(void);
uint8_t MariaItem4ExtraFollow(void);
uint8_t MariaItem4ExtraHeld(void);
uint8_t MariaSequenceObject(void);
uint8_t MariaSequenceObjectStart(void);
uint8_t MariaSequenceObjectRise(void);
void MariaSequenceObjectClear(uint8_t slot);
uint8_t MariaSequenceObjectTurn(void);
uint8_t MariaSequenceObjectFall(void);

/* object/maria_objects_kind23.c */
uint8_t MariaKind17(void);
uint8_t MariaKind23(void);
uint8_t MariaKind24(void);

/* object/maria_objects_items2.c */
uint8_t MariaItem3(void);
uint8_t MariaItem3Start(void);
uint8_t MariaItem3Fly(void);
uint8_t MariaItem3Rush(void);
uint8_t MariaItem6(void);
uint8_t MariaItem6Piece(void);
void MariaItem6PieceHitbox(uint8_t slot);
void MariaItem6PieceFly(uint8_t slot);
uint8_t MariaItem8(void);

/* object/maria_objects_kind19.c */
uint8_t MariaKind11(void);
uint8_t MariaKind18(void);
uint8_t MariaKind19(void);
uint8_t MariaKind19Start(void);
uint8_t MariaKind19Aim(void);
uint8_t MariaKind19Wait(void);
uint8_t MariaKind19Fall(void);
uint8_t MariaKind19WaitLast(void);
uint8_t MariaKind19End(void);
void MariaObjectAimAtPlace(uint8_t slot);

/* object/maria_objects_kind15.c */
uint8_t MariaKind16(void);
void MariaKind16Clear(uint8_t slot);
uint8_t MariaKind16Start(void);
uint8_t MariaKind16Fly(void);
uint8_t MariaKind16Wait(void);
uint8_t MariaKind16Drift(void);
void MariaObjectFlyReset(uint8_t slot);
void MariaObjectFlyAlong(uint8_t slot);
uint8_t MariaKind16Circle(void);
uint8_t MariaKind22(void);
uint8_t MariaKind15(void);
void MariaKind15Clear(uint8_t slot);
uint8_t MariaKind15Start(void);
uint8_t MariaKind15Fly(void);
uint8_t MariaKind15Swoop(void);
uint8_t MariaKind15Ride(void);
void MariaObjectSteerByPad(uint8_t slot);
uint8_t MariaKind15Spawn(void);
uint8_t MariaKind15Rain(void);

/* object/maria_objects_crash.c */
uint8_t MariaCrash1Object(void);
void MariaCrash1Clear(uint8_t slot);
uint8_t MariaCrash1Start(void);
void MariaCrash1Enter(uint8_t slot);
void MariaCrash1Wait(uint8_t slot);
uint8_t MariaCrash1Come(void);
uint8_t MariaCrash1Cross(void);
uint8_t MariaCrash1Go(void);
void MariaCrash1Leave(uint8_t slot);

/* object/maria_objects_crash0.c */
uint8_t MariaCrash0Object(void);
void MariaCrash0Clear(uint8_t slot);
uint8_t MariaCrash0Start(void);
uint8_t MariaCrash0Rise(void);
uint8_t MariaCrash0Hover(void);
uint8_t MariaCrash0Rain(void);
uint8_t MariaCrash0Leave(void);
uint8_t MariaCrash0Drop(uint8_t slot);
uint8_t MariaCrash0Piece(void);

/* object/maria_objects_attack.c */
uint8_t MariaAttackObject(void);
uint8_t MariaAttackStart(void);
uint8_t MariaAttackFly(void);
uint8_t MariaAttackFall(void);
uint8_t MariaAttackReturn(void);
uint8_t MariaItem5(void);
uint8_t MariaItem5Pair(uint8_t slot);
uint8_t MariaItem5Start(void);
uint8_t MariaItem5Fly(void);
void MariaObjectState2Work6(uint8_t slot);
uint8_t MariaItem5Fall(void);
uint8_t MariaItem5Return(void);

/* object/maria_objects_probe.c: the terrain at a point offset from an object; each answer as A leaves it. */
uint8_t MariaObjectProbe(uint8_t object);
uint8_t MariaObjectProbeAt(uint8_t object, uint8_t across, uint8_t down);
uint8_t MariaObjectProbeAtBit1(uint8_t object, uint8_t across, uint8_t down);
uint8_t MariaObjectProbeAtSolid(uint8_t object, uint8_t across, uint8_t down);
uint8_t MariaObjectProbeBelow(uint8_t object, uint8_t down);
uint8_t MariaObjectProbeBelowAny(uint8_t object, uint8_t down);

/* Defined elsewhere, typed, and not declared in routines.h or maria.h. */
Sum MariaObjectAgainstScroll(uint8_t object);                       /* object/richter_objects.c */
ObjArm MariaStateDoubled(void);                                     /* object/player_leaves.c */
uint8_t MariaObjectNextState(uint8_t object);                       /* object/richter_objects.c */
Sum MariaObjectAtPlayer(uint8_t object);                            /* object/richter_objects.c */
AnimationStep MariaObjectSetAnimation(uint8_t object, uint8_t animation); /* object/richter_objects.c */
AnimationStep MariaObjectAnimationTick(uint8_t object);             /* object/richter_objects.c */
AnimationStep MariaObjectAnimationRunning(uint8_t object);          /* object/richter_objects.c */
ObjArm MariaSetVelocityYFromTable(uint8_t slot, uint8_t entry);     /* object/player_leaves.c */
ObjArm MariaSetVelocityXFromTable(uint8_t slot, uint8_t entry);     /* object/player_leaves.c */
Ended MariaObjectFacingVelocity(uint8_t object);                    /* object/richter_objects.c */
Ended MariaObjectFallCapped(uint8_t object);                        /* object/richter_objects.c */
AxisMove MariaObjectMove(uint8_t object);                           /* object/richter_objects.c */
AxisMove MariaObjectApplyVelocity(uint8_t object);                  /* object/richter_objects.c */
ObjectFromPlayer MariaObjectFromPlayer(uint8_t object);             /* object/richter_objects.c */
uint8_t MariaObjectMarkOn(uint8_t object);                          /* object/richter_objects.c */
void MariaObjectClear(uint8_t object);                              /* object/richter_objects.c */
Ended MariaObjectAccelerate(uint8_t object);                        /* object/richter_objects.c */
Ended MariaObjectNearPlayer(uint8_t object);                        /* object/richter_objects.c */
void RichterObjectStopX(uint8_t slot);                              /* object/richter_objects.c */
void RichterObjectStopY(uint8_t slot);                              /* object/richter_objects.c */

/* object/maria_objects.c */
void MariaObjectStopX(uint8_t object);
void MariaObjectStop(uint8_t object);
void MariaObjectStopY(uint8_t object);
void MariaObjectMarkOff(uint8_t object);
void MariaClearObjectsBut(void);
void MariaObjectPlaceByState(uint8_t object);
void MariaClaimKind3Slot(uint8_t object);
void MariaObjectStartAnimation(uint8_t object, uint8_t animation);
bool MariaObjectHitByChecked(uint8_t object);
void MariaObjectAbovePlayer(uint8_t object);
void MariaObjectFrameFromPlayer(uint8_t object);
void MariaObjectVelocityFromWork(uint8_t object);
void MariaStartScriptSlot3(uint8_t object, uint8_t script);
bool MariaObjectFarOffScreen(uint8_t object);
void MariaObjectFrame24Next(uint8_t object);
void MariaObjectFrameByPlayerFrame(uint8_t object);
void MariaObjectFrame25(uint8_t object);

#endif
