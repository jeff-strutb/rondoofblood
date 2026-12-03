; More of the kernel's vectors (asm/rondo/system/vectors.s), each a jump to a routine now converted: the ones whose
; target is converted, here or in another file. The vectors whose target is not converted yet stay pending
; (snes/game/pending.d/batch3.inc names the ones the converted routines call). Conventions:
; snes/game/player_input.s's head.

.p816
.include "state.inc"

.export VecStartScriptSlotKind2, VecStartScriptSlotKind4, VecApplyVelocity, VecSetVelocityFromAngle, VecNextRandom, VecClearObjectInY, VecScaleByCosine, VecAngleToPlayerOffset, VecAngleToPoint, VecSoundIfOnFirstScreen

.import AngleToPlayerOffset, AngleToPoint, ApplyVelocity, ClearObjectInY, NextRandom, ScaleByCosine, SetVelocityFromAngle, SoundIfOnFirstScreen, StartScriptSlotKind2, StartScriptSlotKind4

.segment "CODE"
.a8
.i8

; @original VecStartScriptSlotKind2 69:4033
; WHAT IT DOES: The kernel's vector to StartScriptSlotKind2. HOW: A jump. Entry, exit: as StartScriptSlotKind2.
VecStartScriptSlotKind2:
.a8
.i8
    JUMP StartScriptSlotKind2

; @original VecStartScriptSlotKind4 69:4018
; WHAT IT DOES: The kernel's vector to StartScriptSlotKind4. HOW: A jump. Entry, exit: as StartScriptSlotKind4.
VecStartScriptSlotKind4:
.a8
.i8
    JUMP StartScriptSlotKind4

; @original VecApplyVelocity 69:4045
; WHAT IT DOES: The kernel's vector to ApplyVelocity. HOW: A jump. Entry, exit: as ApplyVelocity.
VecApplyVelocity:
.a8
.i8
    JUMP ApplyVelocity

; @original VecSetVelocityFromAngle 69:4048
; WHAT IT DOES: The kernel's vector to SetVelocityFromAngle. HOW: A jump. Entry, exit: as SetVelocityFromAngle.
VecSetVelocityFromAngle:
.a8
.i8
    JUMP SetVelocityFromAngle

; @original VecNextRandom 69:4051
; WHAT IT DOES: The kernel's vector to NextRandom. HOW: A jump. Entry, exit: as NextRandom.
VecNextRandom:
.a8
.i8
    JUMP NextRandom

; @original VecClearObjectInY 69:405D
; WHAT IT DOES: The kernel's vector to ClearObjectInY. HOW: A jump. Entry, exit: as ClearObjectInY.
VecClearObjectInY:
.a8
.i8
    JUMP ClearObjectInY

; @original VecScaleByCosine 69:4069
; WHAT IT DOES: The kernel's vector to ScaleByCosine. HOW: A jump. Entry, exit: as ScaleByCosine.
VecScaleByCosine:
.a8
.i8
    JUMP ScaleByCosine

; @original VecAngleToPlayerOffset 69:4099
; WHAT IT DOES: The kernel's vector to AngleToPlayerOffset. HOW: A jump. Entry, exit: as AngleToPlayerOffset.
VecAngleToPlayerOffset:
.a8
.i8
    JUMP AngleToPlayerOffset

; @original VecAngleToPoint 69:409C
; WHAT IT DOES: The kernel's vector to AngleToPoint. HOW: A jump. Entry, exit: as AngleToPoint.
VecAngleToPoint:
.a8
.i8
    JUMP AngleToPoint

; @original VecSoundIfOnFirstScreen 69:40F6
; WHAT IT DOES: The kernel's vector to SoundIfOnFirstScreen. HOW: A jump. Entry, exit: as SoundIfOnFirstScreen.
VecSoundIfOnFirstScreen:
.a8
.i8
    JUMP SoundIfOnFirstScreen
