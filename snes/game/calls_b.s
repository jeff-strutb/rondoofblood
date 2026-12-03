; calls_b.s: asm/rondo/object/calls_b.s converted for the SA-1 (snes/game/CONVENTIONS.md): 25 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SoundThenSubstate05CB_6F2, FallAndGo072C, State9AndTurnBack088B, Sound23ThenDebris0EBF
.export LoadThenSet0EC0_3C3, LoadThenSet101C_307, LoadThenFaceByArg101D, ClearAndFlag101F
.export LoadRecordTail10CD_331, ProbeHeight12Tail117C, ProbeHeightCall117E_2E7, StateOnWhenNear117F
.export ProbeHeightCall117F_46F, LoadThenDraw5_12DA, LoadClearFlagWait12DA, MoveY12DB_2A8
.export MoveX12DE_074, LoadThenSet161B_2FA, Fall161B, LoadThenSet161B_37F
.export LoadThenSet161B_63D, LoadThenSet161D_080, StepList161F_03A, StepList161F_052
.export SoundThenSubstate16CC_1FB

.segment "CODE"
.a8
.i8


; @original SoundThenSubstate05CB_6F2 70:B6F2
; WHAT IT DOES: Sound $87, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
SoundThenSubstate05CB_6F2:
.a8
.i8
    lda #$87
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

; @original FallAndGo072C 70:BEB5
; WHAT IT DOES: Gravity, the Y move, then the routine at $BE56 (secret stage 03's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
FallAndGo072C:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    CALL BurstAtHeightE0
    rts

; @original State9AndTurnBack088B 70:B22D
; WHAT IT DOES: State 9 with both speeds reversed (secret stage 04's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
State9AndTurnBack088B:
.a8
.i8
    lda #$09
    sta OBJ_STATE,x
    CALL VecNegateVelocityX
    JUMP VecNegateVelocityY

; @original Sound23ThenDebris0EBF 71:D7B5
; WHAT IT DOES: Sound $23, then on to the routine at $A90B with A 0 (Stage 09's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
Sound23ThenDebris0EBF:
.a8
.i8
    lda #$23
    CALL VecSoundCommand
    lda #$00
    JUMP StartDebrisBurst

; @original LoadThenSet0EC0_3C3 71:DBC3
; WHAT IT DOES: Loads the object's record, then facing left.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenSet0EC0_3C3:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FACING_LEFT,x
    rts

; @original LoadThenSet101C_307 70:BB07
; WHAT IT DOES: Loads the object's record, then OBJ_WORK_F 64.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenSet101C_307:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_F,x
    rts

; @original LoadThenFaceByArg101D 71:C2C3
; WHAT IT DOES: Loads the record; the start argument is the facing (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenFaceByArg101D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FACING_LEFT,x
    rts

; @original ClearAndFlag101F 71:D66E
; WHAT IT DOES: Sets zField92 and clears the object (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
ClearAndFlag101F:
.a8
.i8
    lda #$01
    sta <zField92
    JUMP VecClearObject

; @original LoadRecordTail10CD_331 71:C331
; WHAT IT DOES: Loads the object's record (secret stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadRecordTail10CD_331:
.a8
.i8
    JUMP VecLoadObjectRecord

; @original ProbeHeight12Tail117C 70:BF6E
; WHAT IT DOES: Probe height 12, then on to the routine at $AB3A (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: Exit: as the last call or load left them.
ProbeHeight12Tail117C:
.a8
.i8
    lda #$0C
    sta <zProduct1
    JUMP BounceAtWalls

; @original ProbeHeightCall117E_2E7 71:CAE7
; WHAT IT DOES: Probe height 16, then the routine at $AB3A (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: Exit: as the last call or load left them.
ProbeHeightCall117E_2E7:
.a8
.i8
    lda #$10
    sta <zProduct1
    CALL BounceAtWalls
    rts

; @original StateOnWhenNear117F 71:D073
; WHAT IT DOES: Counts the state on once the player is within 32 dots along X (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
StateOnWhenNear117F:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$20
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original ProbeHeightCall117F_46F 71:D46F
; WHAT IT DOES: Probe height 18, then the routine at $AB3A (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: Exit: as the last call or load left them.
ProbeHeightCall117F_46F:
.a8
.i8
    lda #$12
    sta <zProduct1
    CALL BounceAtWalls
    rts

; @original LoadThenDraw5_12DA 70:AF36
; WHAT IT DOES: Loads the record and draws tile script 5 (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenDraw5_12DA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original LoadClearFlagWait12DA 70:AFB1
; WHAT IT DOES: Loads the record, clears zField92, OBJ_WORK_D 160 (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadClearFlagWait12DA:
.a8
.i8
    CALL VecLoadObjectRecord
    stz <zField92
    lda #$A0
    sta OBJ_WORK_D,x
    rts

; @original MoveY12DB_2A8 70:B2A8
; WHAT IT DOES: Moves the object along Y (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
MoveY12DB_2A8:
.a8
.i8
    CALL VecApplyVelocityY
    rts

; @original MoveX12DE_074 71:C874
; WHAT IT DOES: Moves the object along X (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
MoveX12DE_074:
.a8
.i8
    CALL VecApplyVelocityX
    rts

; @original LoadThenSet161B_2FA 70:B2FA
; WHAT IT DOES: Loads the object's record, then the hit box's Y offset $23.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenSet161B_2FA:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$23
    sta OBJ_HITBOX_DY,x
    rts

; @original Fall161B 70:B319
; WHAT IT DOES: Gravity, then the Y move (Stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
Fall161B:
.a8
.i8
    CALL VecApplyGravity
    JUMP VecApplyVelocityY

; @original LoadThenSet161B_37F 70:B37F
; WHAT IT DOES: Loads the object's record, then OBJ_WORK_K 128.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenSet161B_37F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_K,x
    rts

; @original LoadThenSet161B_63D 70:B63D
; WHAT IT DOES: Loads the object's record, then OBJ_WORK_H 64.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenSet161B_63D:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_H,x
    rts

; @original LoadThenSet161D_080 71:C080
; WHAT IT DOES: Loads the object's record, then OBJ_WORK_K 240.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
LoadThenSet161D_080:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$F0
    sta OBJ_WORK_K,x
    rts

; @disc load stage 14
; @disc bytes List161F_D045 71:D045 13
; @original StepList161F_03A 71:D03A
; WHAT IT DOES: Plays the frame list at $D045 (Stage 0E's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call or load left them.
StepList161F_03A:
.a8
.i8
    lda #<List161F_D045
    sta <zTemp10
    lda #>List161F_D045
    sta <zTemp11
    JUMP VecStepObjectFrames

; @disc bytes List161F_D05D 71:D05D 13
; @original StepList161F_052 71:D052
; WHAT IT DOES: Plays the frame list at $D05D (Stage 0E's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call or load left them.
StepList161F_052:
.a8
.i8
    lda #<List161F_D05D
    sta <zTemp10
    lda #>List161F_D05D
    sta <zTemp11
    JUMP VecStepObjectFrames

; @original SoundThenSubstate16CC_1FB 70:B9FB
; WHAT IT DOES: Sound $2A, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call or load left them.
SoundThenSubstate16CC_1FB:
.a8
.i8
    lda #$2A
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

