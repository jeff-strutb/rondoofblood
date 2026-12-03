; asm/rondo/system/vectors.s converted for the SA-1: the kernel's table of vectors, each a jump to a routine. A vector whose name another file
; of snes/game already defines (VecStartListChannelKind2, VecStartScriptSlotKind1, VecStartScriptSlotKind4, VecStartScriptSlotKind2, VecApplyVelocity, VecSetVelocityFromAngle, VecNextRandom, VecClearObject, VecClearObjectInY, VecApplyVelocityX, VecApplyVelocityY, VecScaleByCosine, VecAngleToPlayerOffset, VecAngleToPoint, VecPlayerAndCameraFrame, VecSoundIfOnFirstScreen) is left to that file. Conventions: snes/game/player_input.s head.

.p816
.include "state.inc"

.export VecKernelStart, VecResetGameState, VecClearScreenState, VecStartListChannel0Kind2, VecStartScriptSlot0Kind1
.export VecSelectVramWriteAddress, VecSelectVramReadAddress, VecSelectVramData, VecSelectVdcControl, VecClearVdcControlHigh
.export VecStartScriptSlot0Kind2, VecStartScriptSlot0Kind3, VecStartScriptSlotKind3, VecStartListChannelKind3, VecClearListChannels, VecStartSoleScriptSlot
.export VecAngleToPlayer, VecAngleFromDelta, VecClearEnemySlots, VecClearObjectExceptPlace, VecScaleBySine, VecTurnAngleToward
.export VecRecordObjectEvent, VecRecordEvent, VecBitOfIndex, VecClearScriptSlot, VecCdPlayAgain, VecNegateVelocityX
.export VecNegateVelocityY, VecFadeAndStopSound, VecStopSound, VecAddScoreByte, VecAddScoreWord
.export VecStreamFullWalk, VecStreamScrollStep, VecStartObjectAtPlace, VecCopyObjectPlace, VecCopyObjectPlaceBack, VecStepObjectFrames
.export VecProbeTerrain, VecDistanceXToPlayer, VecDistanceYToPlayer, VecSideOfPlayer, VecMoveAndLand, VecStopOnLanding
.export VecStopOnLandingFrontColumn, VecFindFreeSlotFrom30, VecFindFreeSlotFrom20, VecFindFreeSlotFrom50, VecDrawTileScript, VecApplyGravity
.export VecApplyGravityUnlimited, VecLoadObjectRecord, VecPlayerDistanceSum, VecPlayerWallLeft, VecPlayerWallRight, VecCdPlayRepeat
.export VecCdPlayOnce, VecBackupRead, VecBackupWrite, VecBackupFormat, VecAdpcmPlayFromDisc, VecStopOnLandingNoMove

.segment "CODE"
.a8
.i8

; @original VecKernelStart 69:4000
; WHAT IT DOES: The kernel's vector to KernelStart.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as KernelStart.
VecKernelStart:
.a8
.i8
    JUMP KernelStart

; @original VecResetGameState 69:4006
; WHAT IT DOES: The kernel's vector to ResetGameState.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ResetGameState.
VecResetGameState:
.a8
.i8
    JUMP ResetGameState

; @original VecClearScreenState 69:4009
; WHAT IT DOES: The kernel's vector to ClearScreenState.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ClearScreenState.
VecClearScreenState:
.a8
.i8
    JUMP ClearScreenState

; @original VecStartListChannel0Kind2 69:400C
; WHAT IT DOES: The kernel's vector to StartListChannel0Kind2.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartListChannel0Kind2.
VecStartListChannel0Kind2:
.a8
.i8
    JUMP StartListChannel0Kind2

; @original VecStartScriptSlot0Kind1 69:4012
; WHAT IT DOES: The kernel's vector to StartScriptSlot0Kind1.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartScriptSlot0Kind1.
VecStartScriptSlot0Kind1:
.a8
.i8
    JUMP StartScriptSlot0Kind1

; VecSoundCommand: the sound agent's snes/sound/spc/sound_calls.s defines it (integration, item 8).

; VecSoundStopAll: the sound agent's snes/sound/spc/sound_calls.s defines it (integration, item 8).

; @original VecSelectVramWriteAddress 69:4021
; WHAT IT DOES: The kernel's vector to SelectVramWriteAddress.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as SelectVramWriteAddress.
VecSelectVramWriteAddress:
.a8
.i8
    JUMP SelectVramWriteAddress

; @original VecSelectVramReadAddress 69:4024
; WHAT IT DOES: The kernel's vector to SelectVramReadAddress.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as SelectVramReadAddress.
VecSelectVramReadAddress:
.a8
.i8
    JUMP SelectVramReadAddress

; @original VecSelectVramData 69:4027
; WHAT IT DOES: The kernel's vector to SelectVramData.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as SelectVramData.
VecSelectVramData:
.a8
.i8
    JUMP SelectVramData

; @original VecSelectVdcControl 69:402A
; WHAT IT DOES: The kernel's vector to SelectVdcControl.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as SelectVdcControl.
VecSelectVdcControl:
.a8
.i8
    JUMP SelectVdcControl

; @original VecClearVdcControlHigh 69:402D
; WHAT IT DOES: The kernel's vector to ClearVdcControlHigh.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ClearVdcControlHigh.
VecClearVdcControlHigh:
.a8
.i8
    JUMP ClearVdcControlHigh

; @original VecStartScriptSlot0Kind2 69:4030
; WHAT IT DOES: The kernel's vector to StartScriptSlot0Kind2.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartScriptSlot0Kind2.
VecStartScriptSlot0Kind2:
.a8
.i8
    JUMP StartScriptSlot0Kind2

; @original VecStartScriptSlot0Kind3 69:4036
; WHAT IT DOES: The kernel's vector to StartScriptSlot0Kind3.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartScriptSlot0Kind3.
VecStartScriptSlot0Kind3:
.a8
.i8
    JUMP StartScriptSlot0Kind3

; @original VecStartScriptSlotKind3 69:4039
; WHAT IT DOES: The kernel's vector to StartScriptSlotKind3.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartScriptSlotKind3.
VecStartScriptSlotKind3:
.a8
.i8
    JUMP StartScriptSlotKind3

; @original VecStartListChannelKind3 69:403C
; WHAT IT DOES: The kernel's vector to StartListChannelKind3.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartListChannelKind3.
VecStartListChannelKind3:
.a8
.i8
    JUMP StartListChannelKind3

; @original VecClearListChannels 69:403F
; WHAT IT DOES: The kernel's vector to ClearListChannels.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ClearListChannels.
VecClearListChannels:
.a8
.i8
    JUMP ClearListChannels

; @original VecStartSoleScriptSlot 69:4042
; WHAT IT DOES: The kernel's vector to StartSoleScriptSlot.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartSoleScriptSlot.
VecStartSoleScriptSlot:
.a8
.i8
    JUMP StartSoleScriptSlot

; @original VecAngleToPlayer 69:404B
; WHAT IT DOES: The kernel's vector to AngleToPlayer.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as AngleToPlayer.
VecAngleToPlayer:
.a8
.i8
    JUMP AngleToPlayer

; @original VecAngleFromDelta 69:404E
; WHAT IT DOES: The kernel's vector to AngleFromDelta.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as AngleFromDelta.
VecAngleFromDelta:
.a8
.i8
    JUMP AngleFromDelta

; @original VecClearEnemySlots 69:4057
; WHAT IT DOES: The kernel's vector to ClearEnemySlots.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ClearEnemySlots.
VecClearEnemySlots:
.a8
.i8
    JUMP ClearEnemySlots

; @original VecClearObjectExceptPlace 69:405A
; WHAT IT DOES: The kernel's vector to ClearObjectExceptPlace.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ClearObjectExceptPlace.
VecClearObjectExceptPlace:
.a8
.i8
    JUMP ClearObjectExceptPlace

; @original VecScaleBySine 69:4066
; WHAT IT DOES: The kernel's vector to ScaleBySine.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ScaleBySine.
VecScaleBySine:
.a8
.i8
    JUMP ScaleBySine

; @original VecTurnAngleToward 69:406C
; WHAT IT DOES: The kernel's vector to TurnAngleToward.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as TurnAngleToward.
VecTurnAngleToward:
.a8
.i8
    JUMP TurnAngleToward

; @original VecRecordObjectEvent 69:406F
; WHAT IT DOES: The kernel's vector to RecordObjectEvent.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as RecordObjectEvent.
VecRecordObjectEvent:
.a8
.i8
    JUMP RecordObjectEvent

; @original VecRecordEvent 69:4072
; WHAT IT DOES: The kernel's vector to RecordEvent.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as RecordEvent.
VecRecordEvent:
.a8
.i8
    JUMP RecordEvent

; @original VecBitOfIndex 69:4075
; WHAT IT DOES: The kernel's vector to BitOfIndex.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as BitOfIndex.
VecBitOfIndex:
.a8
.i8
    JUMP BitOfIndex

; @original VecClearScriptSlot 69:4078
; WHAT IT DOES: The kernel's vector to ClearScriptSlot.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ClearScriptSlot.
VecClearScriptSlot:
.a8
.i8
    JUMP ClearScriptSlot

; @original VecCdPlayAgain 69:407B
; WHAT IT DOES: The kernel's vector to CdPlayAgain.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as CdPlayAgain.
VecCdPlayAgain:
.a8
.i8
    JUMP CdPlayAgain

; @original VecNegateVelocityX 69:407E
; WHAT IT DOES: The kernel's vector to NegateVelocityX.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as NegateVelocityX.
VecNegateVelocityX:
.a8
.i8
    JUMP NegateVelocityX

; @original VecNegateVelocityY 69:4081
; WHAT IT DOES: The kernel's vector to NegateVelocityY.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as NegateVelocityY.
VecNegateVelocityY:
.a8
.i8
    JUMP NegateVelocityY

; @original VecFadeAndStopSound 69:4084
; WHAT IT DOES: The kernel's vector to FadeAndStopSound.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as FadeAndStopSound.
VecFadeAndStopSound:
.a8
.i8
    JUMP FadeAndStopSound

; @original VecStopSound 69:4087
; WHAT IT DOES: The kernel's vector to StopSound.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StopSound.
VecStopSound:
.a8
.i8
    JUMP StopSound

; @original VecAddScoreByte 69:408A
; WHAT IT DOES: The kernel's vector to AddScoreByte.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as AddScoreByte.
VecAddScoreByte:
.a8
.i8
    JUMP AddScoreByte

; @original VecAddScoreWord 69:408D
; WHAT IT DOES: The kernel's vector to AddScoreWord.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as AddScoreWord.
VecAddScoreWord:
.a8
.i8
    JUMP AddScoreWord

; VecAdpcmLoad: the sound agent's snes/sound/spc/sound_calls.s defines it (integration, item 8).

; @original VecStreamFullWalk 69:4093
; WHAT IT DOES: The kernel's vector to StreamFullWalk.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StreamFullWalk.
VecStreamFullWalk:
.a8
.i8
    JUMP StreamFullWalk

; @original VecStreamScrollStep 69:4096
; WHAT IT DOES: The kernel's vector to StreamScrollStep.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StreamScrollStep.
VecStreamScrollStep:
.a8
.i8
    JUMP StreamScrollStep

; @original VecStartObjectAtPlace 69:409F
; WHAT IT DOES: The kernel's vector to StartObjectAtPlace.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StartObjectAtPlace.
VecStartObjectAtPlace:
.a8
.i8
    JUMP StartObjectAtPlace

; @original VecCopyObjectPlace 69:40A2
; WHAT IT DOES: The kernel's vector to CopyObjectPlace.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as CopyObjectPlace.
VecCopyObjectPlace:
.a8
.i8
    JUMP CopyObjectPlace

; @original VecCopyObjectPlaceBack 69:40A5
; WHAT IT DOES: The kernel's vector to CopyObjectPlaceBack.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as CopyObjectPlaceBack.
VecCopyObjectPlaceBack:
.a8
.i8
    JUMP CopyObjectPlaceBack

; @db caller
; @original VecStepObjectFrames 69:40A8
; WHAT IT DOES: The kernel's vector to StepObjectFrames.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StepObjectFrames.
VecStepObjectFrames:
.a8
.i8
    JUMP StepObjectFrames

; @original VecProbeTerrain 69:40AB
; WHAT IT DOES: The kernel's vector to ProbeTerrain.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ProbeTerrain.
VecProbeTerrain:
.a8
.i8
    JUMP ProbeTerrain

; @original VecDistanceXToPlayer 69:40AE
; WHAT IT DOES: The kernel's vector to DistanceXToPlayer.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as DistanceXToPlayer.
VecDistanceXToPlayer:
.a8
.i8
    JUMP DistanceXToPlayer

; @original VecDistanceYToPlayer 69:40B1
; WHAT IT DOES: The kernel's vector to DistanceYToPlayer.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as DistanceYToPlayer.
VecDistanceYToPlayer:
.a8
.i8
    JUMP DistanceYToPlayer

; @original VecSideOfPlayer 69:40B4
; WHAT IT DOES: The kernel's vector to SideOfPlayer.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as SideOfPlayer.
VecSideOfPlayer:
.a8
.i8
    JUMP SideOfPlayer

; @original VecMoveAndLand 69:40B7
; WHAT IT DOES: The kernel's vector to MoveAndLand.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as MoveAndLand.
VecMoveAndLand:
.a8
.i8
    JUMP MoveAndLand

; @original VecStopOnLanding 69:40BA
; WHAT IT DOES: The kernel's vector to StopOnLanding.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StopOnLanding.
VecStopOnLanding:
.a8
.i8
    JUMP StopOnLanding

; @original VecStopOnLandingFrontColumn 69:40BD
; WHAT IT DOES: The kernel's vector to StopOnLandingFrontColumn.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StopOnLandingFrontColumn.
VecStopOnLandingFrontColumn:
.a8
.i8
    JUMP StopOnLandingFrontColumn

; @original VecFindFreeSlotFrom30 69:40C0
; WHAT IT DOES: The kernel's vector to FindFreeSlotFrom30.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as FindFreeSlotFrom30.
VecFindFreeSlotFrom30:
.a8
.i8
    JUMP FindFreeSlotFrom30

; @original VecFindFreeSlotFrom20 69:40C3
; WHAT IT DOES: The kernel's vector to FindFreeSlotFrom20.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as FindFreeSlotFrom20.
VecFindFreeSlotFrom20:
.a8
.i8
    JUMP FindFreeSlotFrom20

; @original VecFindFreeSlotFrom50 69:40C6
; WHAT IT DOES: The kernel's vector to FindFreeSlotFrom50.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as FindFreeSlotFrom50.
VecFindFreeSlotFrom50:
.a8
.i8
    JUMP FindFreeSlotFrom50

; @original VecDrawTileScript 69:40C9
; WHAT IT DOES: The kernel's vector to DrawTileScript.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as DrawTileScript.
VecDrawTileScript:
.a8
.i8
    JUMP DrawTileScript

; @original VecApplyGravity 69:40CC
; WHAT IT DOES: The kernel's vector to ApplyGravity.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ApplyGravity.
VecApplyGravity:
.a8
.i8
    JUMP ApplyGravity

; @original VecApplyGravityUnlimited 69:40CF
; WHAT IT DOES: The kernel's vector to ApplyGravityUnlimited.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as ApplyGravityUnlimited.
VecApplyGravityUnlimited:
.a8
.i8
    JUMP ApplyGravityUnlimited

; @original VecLoadObjectRecord 69:40D2
; WHAT IT DOES: The kernel's vector to LoadObjectRecord.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as LoadObjectRecord.
VecLoadObjectRecord:
.a8
.i8
    JUMP LoadObjectRecord

; @original VecPlayerDistanceSum 69:40D5
; WHAT IT DOES: The kernel's vector to PlayerDistanceSum.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as PlayerDistanceSum.
VecPlayerDistanceSum:
.a8
.i8
    JUMP PlayerDistanceSum

; @original VecPlayerWallLeft 69:40DB
; WHAT IT DOES: The kernel's vector to PlayerWallLeft.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as PlayerWallLeft.
VecPlayerWallLeft:
.a8
.i8
    JUMP PlayerWallLeft

; @original VecPlayerWallRight 69:40DE
; WHAT IT DOES: The kernel's vector to PlayerWallRight.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as PlayerWallRight.
VecPlayerWallRight:
.a8
.i8
    JUMP PlayerWallRight

; @original VecCdPlayRepeat 69:40E1
; WHAT IT DOES: The kernel's vector to CdPlayRepeat.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as CdPlayRepeat.
VecCdPlayRepeat:
.a8
.i8
    JUMP CdPlayRepeat

; @original VecCdPlayOnce 69:40E4
; WHAT IT DOES: The kernel's vector to CdPlayOnce.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as CdPlayOnce.
VecCdPlayOnce:
.a8
.i8
    JUMP CdPlayOnce

; @original VecBackupRead 69:40E7
; WHAT IT DOES: The kernel's vector to BackupRead.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as BackupRead.
VecBackupRead:
.a8
.i8
    JUMP BackupRead

; @original VecBackupWrite 69:40EA
; WHAT IT DOES: The kernel's vector to BackupWrite.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as BackupWrite.
VecBackupWrite:
.a8
.i8
    JUMP BackupWrite

; @original VecBackupFormat 69:40ED
; WHAT IT DOES: The kernel's vector to BackupFormat.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as BackupFormat.
VecBackupFormat:
.a8
.i8
    JUMP BackupFormat

; @original VecAdpcmPlayFromDisc 69:40F0
; WHAT IT DOES: The kernel's vector to AdpcmPlayFromDisc.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as AdpcmPlayFromDisc.
VecAdpcmPlayFromDisc:
.a8
.i8
    JUMP AdpcmPlayFromDisc

; @original VecStopOnLandingNoMove 69:40F3
; WHAT IT DOES: The kernel's vector to StopOnLandingNoMove.
; HOW: One jump, as CALL then return (the caller's return is the routine's).
; Entry, exit: as StopOnLandingNoMove.
VecStopOnLandingNoMove:
.a8
.i8
    JUMP StopOnLandingNoMove
