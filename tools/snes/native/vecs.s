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
