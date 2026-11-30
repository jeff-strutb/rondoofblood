; vecs.s -- set D (ANALYSIS-NATIVE.md: the kernel), the system vector table's stubs (vectors.s, 0043:000-0F3) that
; stage 0 reaches under one bank state, hand-ported: each goes on to its routine (native, or translated by its R_
; name under the banks the stub is entered with).

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_VecKernelStart, Native_VecStartScriptSlot0Kind2, Native_VecStartScriptSlot0Kind3, Native_VecStartScriptSlotKind3
.export Native_VecAngleToPlayer, Native_VecClearObjectExceptPlace, Native_VecTurnAngleToward, Native_VecClearScriptSlot
.export Native_VecAddScoreByte, Native_VecDistanceYToPlayer, Native_VecSideOfPlayer, Native_VecMoveAndLand
.export Native_VecStopOnLandingFrontColumn, Native_VecApplyGravity, Native_VecPlayerWallLeft, Native_VecPlayerWallRight
.export Native_VecCdPlayRepeat, Native_VecCdPlayOnce, Native_VecBackupFormat, Native_VecAdpcmPlayFromDisc
.export Native_VecStopOnLandingNoMove

.export Native_VecResetGameState, Native_VecClearScreenState, Native_VecSoundCommand, Native_VecSoundStopAll
.export Native_VecClearVdcControlHigh, Native_VecApplyVelocity, Native_VecNextRandom, Native_VecClearObject
.export Native_VecClearEnemySlots, Native_VecClearObjectInY, Native_VecApplyVelocityX, Native_VecApplyVelocityY
.export Native_VecScaleByCosine, Native_VecRecordObjectEvent, Native_VecRecordEvent, Native_VecBitOfIndex
.export Native_VecCdPlayAgain, Native_VecNegateVelocityX, Native_VecNegateVelocityY, Native_VecFadeAndStopSound
.export Native_VecStopSound, Native_VecAddScoreWord, Native_VecAdpcmLoad, Native_VecAngleToPlayerOffset
.export Native_VecAngleToPoint, Native_VecStartObjectAtPlace, Native_VecCopyObjectPlace, Native_VecCopyObjectPlaceBack
.export Native_VecFindFreeSlotFrom30, Native_VecFindFreeSlotFrom20, Native_VecFindFreeSlotFrom50, Native_VecBackupRead
.export Native_VecBackupWrite
.segment "GAME"
.a8
.i8

Native_VecKernelStart:              ; 0043:000
    jmp Native_KernelStart
Native_VecStartScriptSlot0Kind2:    ; 0043:030
    jmp R_StartScriptSlot0Kind2__6A787979
Native_VecStartScriptSlot0Kind3:    ; 0043:036
    jmp R_StartScriptSlot0Kind3__6A787979
Native_VecStartScriptSlotKind3:     ; 0043:039
    jmp R_StartScriptSlotKind3__6A787979
Native_VecAngleToPlayer:            ; 0043:04B
    jmp R_AngleToPlayer__6A787979
Native_VecClearObjectExceptPlace:   ; 0043:05A
    jmp R_ClearObjectExceptPlace__6A6B6D6E
Native_VecTurnAngleToward:          ; 0043:06C
    jmp R_TurnAngleToward__6A787979
Native_VecClearScriptSlot:          ; 0043:078
    jmp R_ClearScriptSlot__6A6Bxxxx
Native_VecAddScoreByte:             ; 0043:08A
    jmp R_AddScoreByte__6A787979
Native_VecDistanceYToPlayer:        ; 0043:0B1
    jmp R_DistanceYToPlayer__6A787979
Native_VecSideOfPlayer:             ; 0043:0B4
    jmp R_SideOfPlayer__6A787979
Native_VecMoveAndLand:              ; 0043:0B7
    jmp R_MoveAndLand__6A787979
Native_VecStopOnLandingFrontColumn: ; 0043:0BD
    jmp R_StopOnLandingFrontColumn__6A787979
Native_VecApplyGravity:             ; 0043:0CC
    jmp R_ApplyGravity__6A6B7071
Native_VecPlayerWallLeft:           ; 0043:0DB
    jmp R_PlayerWallLeft__6A787979
Native_VecPlayerWallRight:          ; 0043:0DE
    jmp R_PlayerWallRight__6A787979
Native_VecCdPlayRepeat:             ; 0043:0E1
    jmp Native_CdPlayRepeat
Native_VecCdPlayOnce:               ; 0043:0E4
    jmp Native_CdPlayOnce
Native_VecBackupFormat:             ; 0043:0ED
    jmp Native_BackupFormat
Native_VecAdpcmPlayFromDisc:        ; 0043:0F0
    jmp Native_AdpcmPlayFromDisc
Native_VecStopOnLandingNoMove:      ; 0043:0F3
    jmp R_StopOnLandingNoMove__6A787979

; The stubs reached under several bank states whose routine is native: one stub for all of them.
Native_VecResetGameState:           ; 0043:006
    jmp Native_ResetGameState
Native_VecClearScreenState:         ; 0043:009
    jmp Native_ClearScreenState
Native_VecSoundCommand:             ; 0043:01B
    jmp Native_SoundCommand
Native_VecSoundStopAll:             ; 0043:01E
    jmp Native_SoundStopAll
Native_VecClearVdcControlHigh:      ; 0043:02D
    jmp Native_ClearVdcControlHigh
Native_VecApplyVelocity:            ; 0043:045
    jmp Native_ApplyVelocity
Native_VecNextRandom:               ; 0043:051
    jmp Native_NextRandom
Native_VecClearObject:              ; 0043:054
    jmp Native_ClearObject
Native_VecClearEnemySlots:          ; 0043:057
    jmp Native_ClearEnemySlots
Native_VecClearObjectInY:           ; 0043:05D
    jmp Native_ClearObjectInY
Native_VecApplyVelocityX:           ; 0043:060
    jmp Native_ApplyVelocityX
Native_VecApplyVelocityY:           ; 0043:063
    jmp Native_ApplyVelocityY
Native_VecScaleByCosine:            ; 0043:069
    jmp Native_ScaleByCosine
Native_VecRecordObjectEvent:        ; 0043:06F
    jmp Native_RecordObjectEvent
Native_VecRecordEvent:              ; 0043:072
    jmp Native_RecordEvent
Native_VecBitOfIndex:               ; 0043:075
    jmp Native_BitOfIndex
Native_VecCdPlayAgain:              ; 0043:07B
    jmp Native_CdPlayAgain
Native_VecNegateVelocityX:          ; 0043:07E
    jmp Native_NegateVelocityX
Native_VecNegateVelocityY:          ; 0043:081
    jmp Native_NegateVelocityY
Native_VecFadeAndStopSound:         ; 0043:084
    jmp Native_FadeAndStopSound
Native_VecStopSound:                ; 0043:087
    jmp Native_StopSound
Native_VecAddScoreWord:             ; 0043:08D
    jmp Native_AddScoreWord
Native_VecAdpcmLoad:                ; 0043:090
    jmp Native_AdpcmLoad
Native_VecAngleToPlayerOffset:      ; 0043:099
    jmp Native_AngleToPlayerOffset
Native_VecAngleToPoint:             ; 0043:09C
    jmp Native_AngleToPoint
Native_VecStartObjectAtPlace:       ; 0043:09F
    jmp Native_StartObjectAtPlace
Native_VecCopyObjectPlace:          ; 0043:0A2
    jmp Native_CopyObjectPlace
Native_VecCopyObjectPlaceBack:      ; 0043:0A5
    jmp Native_CopyObjectPlaceBack
Native_VecFindFreeSlotFrom30:       ; 0043:0C0
    jmp Native_FindFreeSlotFrom30
Native_VecFindFreeSlotFrom20:       ; 0043:0C3
    jmp Native_FindFreeSlotFrom20
Native_VecFindFreeSlotFrom50:       ; 0043:0C6
    jmp Native_FindFreeSlotFrom50
Native_VecBackupRead:               ; 0043:0E7
    jmp Native_BackupRead
Native_VecBackupWrite:              ; 0043:0EA
    jmp Native_BackupWrite
