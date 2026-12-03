; Stage 0's object dispatchers: asm/rondo/object/stage00_objects_a.s converted for the SA-1. Conventions:
; snes/game/player_input.s's head.
;
; Each goes to a handler by the object's state through a table (the generated ones, batch2_data.s, which hold
; the handlers' addresses on the SNES): the address is put in zTemp00-01 and jumped through, as the original.
; The proof compares zTemp00-01 as the pointer to the handler (the original's address for the same handler).

.p816
.include "state.inc"

.export ByState025AAEFC, SoundWhenHurtThenByStateBADE, ScriptByWaveThenByStateBECE
.export StageGateByState, FlyInAndAnnounce025B, HoldByWorkE025B, HoldByWorkD025B
.import ByState025AAEFCHandlers, SoundWhenHurtThenByStateBADEHandlers, ScriptByWaveThenByStateBECEHandlers
.import SoundWhenHurtInStatesOneToThree, StartScriptByWaveBit

.segment "CODE"
.a8
.i8

; @original ByState025AAEFC 70:AEFC
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers (ByState025AAEFCHandlers) by the state doubled; the handler's address in zTemp00-01,
; jumped through.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last instruction, call or jump left them.
; @proof pointer zTemp00 StartBossWhenStageC0OrLoad
; @proof pointer zTemp00 CountdownThenNextState
; @proof pointer zTemp00 CountdownThenSpawnPieces
; @proof pointer zTemp00 HoldScrollStepThenNextState
; @proof pointer zTemp00 SpawnRowsWhenScrollAtZero
; @proof pointer zTemp00 StartChannel81OnceThenStepScrollTable
; @proof pointer zTemp00 NextStateThenStepScrollTable
; @proof pointer zTemp00 StageScrollTableVector
; @proof pointer zTemp00 StepScrollThenMoveOrFadeOut
; @proof pointer zTemp00 CountdownThenStartScript80
ByState025AAEFC:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState025AAEFCHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original SoundWhenHurtThenByStateBADE 70:BAC9
; WHAT IT DOES: Plays the hurt sound in states 1 to 3, then goes to the state's handler.
; HOW: SoundWhenHurtInStatesOneToThree, then a table of handlers by the state doubled.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last instruction, call or jump left them.
; @proof pointer zTemp00 LoadRecordAimAtPlayer
; @proof pointer zTemp00 StepListThenCountdownNextState
; @proof pointer zTemp00 StepListThenSound43AtZero
; @proof pointer zTemp00 SeekObject19ThenHitAndClear
; @proof pointer zTemp00 JumpByPhaseTable025C40D
; @proof pointer zTemp00 StageFlyerSlow
; @proof pointer-part zTemp10 AnimList_BB69
SoundWhenHurtThenByStateBADE:
.a8
.i8
    CALL SoundWhenHurtInStatesOneToThree
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda SoundWhenHurtThenByStateBADEHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original ScriptByWaveThenByStateBECE 70:BEB9
; WHAT IT DOES: Starts the wave bit's script, then goes to the state's handler.
; HOW: StartScriptByWaveBit, then a table of handlers by the state doubled.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last instruction, call or jump left them.
; @proof pointer zTemp00 LoadRecordWithSound1C
; @proof pointer zTemp00 FollowObject19ThenLaunch
; @proof pointer zTemp00 StepListThenSpawnUntilHurt
; @proof pointer zTemp00 StepListSlowSideways
; @proof pointer-part zTemp10 AnimList_BF16
; @proof pointer-part zTemp10 AnimList_BF8E
ScriptByWaveThenByStateBECE:
.a8
.i8
    CALL StartScriptByWaveBit
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ScriptByWaveThenByStateBECEHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @disc load stage 0
; @disc code StageGateByStateHandlers 6B:99CD 7 pick=9A5F:StageGateRise
; @disc bytes FlyInX 70:B44E 35 at=FlyInY:5,FlyInXHi:10,FlyInYHi:15,FlyInVx:20,FlyInVy:25,FlyInFrames:30

; @original StageGateByState 6B:99BB
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers (StageGateByStateHandlers) by the state doubled; the handler's address in zTemp00-01,
; jumped through.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
StageGateByState:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda StageGateByStateHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)
; The state table's entry at 6B:99EA is the RTS that ends StageGateShow (6B:99DB, converted in its own file): a state
; with nothing to do. Its address in the table is this routine's.
; @entry StageGateStateRts 6B:99EA
StageGateStateRts:
.a8
.i8
    rts

; @original FlyInAndAnnounce025B 70:B36F
; WHAT IT DOES: Pieces flying in to their places with the fade held: after the flight, number 4 starts script $82,
; then $81..$83 in turn by state, and the last wait sets sub-step 3 and zField8C $83.
; HOW: Tables by the argument (FlyInX and its neighbours); the holds drop out of this routine (HoldByWorkE025B,
; HoldByWorkD025B) until their counts end. The place is two 16-bit stores (each built from its lo and hi table bytes through XBA); the speeds set
; only their high bytes, as bytes; X doubled for them, Y the argument, X put back.
; Entry: X the object. Exit: no caller reads a register (it ends an object's handler).
FlyInAndAnnounce025B:
.a8
.i8
    CALL SetBossFixedFields
    lda #$01
    sta <zFadeActive
    lda OBJ_STATE,x
    bne FlyInAndAnnounce025B_at0
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    tya
    clc
    adc #$1E
    sta OBJ_FRAME,x
    phx
    txa
    asl a
    tax
    lda FlyInXHi,y
    xba
    lda FlyInX,y
    rep #$20
.a16
    sta OBJ_X,x
    sep #$20
.a8
    lda FlyInYHi,y
    xba
    lda FlyInY,y
    rep #$20
.a16
    sta OBJ_Y,x
    sep #$20
.a8
    lda FlyInVx,y
    sta OBJ_VX+1,x
    lda FlyInVy,y
    sta OBJ_VY+1,x
    plx
    lda FlyInFrames,y
    sta OBJ_PIECE_NEXT,x
    rts
FlyInAndAnnounce025B_at0:
    dec a
    bne FlyInAndAnnounce025B_at3
    CALL VecApplyVelocity
    dec OBJ_PIECE_NEXT,x
    bne FlyInAndAnnounce025B_at2
    lda OBJ_START_ARG,x
    cmp #$04
    bne FlyInAndAnnounce025B_at1
    phx
    ldx #$05
    lda #$82
    CALL VecStartScriptSlotKind1
    plx
FlyInAndAnnounce025B_at1:
    inc OBJ_STATE,x
    lda #$05
    sta OBJ_PIECE_PLACE,x
FlyInAndAnnounce025B_at2:
    rts
FlyInAndAnnounce025B_at3:
    dec a
    bne FlyInAndAnnounce025B_at5
    lda OBJ_START_ARG,x
    cmp #$04
    bne FlyInAndAnnounce025B_at2
    lda BiosJoyTrigger
    and #$08
    bne FlyInAndAnnounce025B_at4
    jsr HoldByWorkD025B
    jsr HoldByWorkE025B
FlyInAndAnnounce025B_at4:
    lda #$0C
    CALL BiosCdFade
    phx
    lda #$81
    ldx #$05
    CALL VecStartScriptSlotKind2
    plx
    lda #$50
    sta OBJ_PIECE_NEXT,x
    inc OBJ_STATE,x
    rts
FlyInAndAnnounce025B_at5:
    dec a
    bne FlyInAndAnnounce025B_at6
    jsr HoldByWorkD025B
    phx
    lda #$82
    ldx #$05
    CALL VecStartScriptSlotKind2
    plx
    inc OBJ_STATE,x
    lda #$80
    sta OBJ_PIECE_NEXT,x
    rts
FlyInAndAnnounce025B_at6:
    dec a
    bne FlyInAndAnnounce025B_at7
    jsr HoldByWorkD025B
    phx
    lda #$83
    ldx #$05
    CALL VecStartScriptSlotKind2
    plx
    inc OBJ_STATE,x
    lda #$80
    sta OBJ_PIECE_NEXT,x
    rts
FlyInAndAnnounce025B_at7:
    jsr HoldByWorkD025B
    lda #$03
    sta <zSubStep
    lda #$83
    sta <zField8C
    rts

; @original HoldByWorkE025B 70:B441
; WHAT IT DOES: As HoldByWorkD025B on OBJ_PIECE_PLACE.
; HOW: A DEC, then a branch into HoldByWorkD025B's test.
; Entry: X the object. Exit: when it dropped its caller's return (a JSR of this file), its caller's caller goes on
; at once, A the second byte pulled; once the count ends, Z set and it returns.
HoldByWorkE025B:
.a8
.i8
    dec OBJ_PIECE_PLACE,x
    bra HoldByWorkD025B_at0

; @original HoldByWorkD025B 70:B446
; WHAT IT DOES: Counts the object's hold down; while it lasts the caller is not returned to: the return goes to the
; caller's caller.
; HOW: DEC OBJ_PIECE_NEXT; not zero, two PLA before the RTS.
; Entry: X the object. Exit: as HoldByWorkE025B.
HoldByWorkD025B:
.a8
.i8
    dec OBJ_PIECE_NEXT,x
HoldByWorkD025B_at0:
    beq HoldByWorkD025B_at1
    pla
    pla
HoldByWorkD025B_at1:
    rts
