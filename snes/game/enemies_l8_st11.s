; The first boss's frame routines, part one: asm/rondo/object/enemies_l8_st11.s converted for the SA-1 (the
; routines Stage 0 runs). Conventions: snes/game/player_input.s's head; snes/game/batch1.inc for the word
; fields reached with the slot doubled. The boss's scroll quantities are the camera's (snes/game/camera.s's
; ScrollX and the rest, one word for the original's low and high byte arrays): the original's ScrollXLo+n is
; ScrollX+2n and ScrollXHi+n is ScrollX+2n+1. A branch the original makes to an RTS of another routine is made
; to an RTS of its own here.

.p816
.include "state.inc"
.include "huc.inc"
.include "batch1.inc"

.export LoadRecordOrCapPlayerX, StartAtX120OrApplyVelocity, SetBossFixedFields, CountdownThenNextState
.export SetTimerThenNextState, SpawnPiece21Mask1F, SpawnPiece21UnlessMasked, CountdownThenSpawnPieces
.export HoldScrollStepThenNextState

.import VecLoadObjectRecord, VecApplyVelocity, VecFindFreeSlotFrom30, VecStartObjectAtPlace, VecNextRandom
.import StepVerticalScrollTable

.segment "CODE"
.a8
.i8

; @original LoadRecordOrCapPlayerX 70:AEBA
; WHAT IT DOES: In state 0 loads the object's record; later it keeps the player's X (low byte) below $C0.
; HOW: A test of the state, a tail jump into VecLoadObjectRecord, or a compare and a store.
; Entry: X object. Exit: as VecLoadObjectRecord in state 0; otherwise the compare, A $BF when it was capped.
LoadRecordOrCapPlayerX:
.a8
.i8
    lda OBJ_STATE,x
    bne @capped
    JUMP VecLoadObjectRecord
@capped:
    lda OBJ_X
    cmp #$C0
    bcc @done
    lda #$BF
    sta OBJ_X
@done:
    rts

; @original StartAtX120OrApplyVelocity 70:AECF
; WHAT IT DOES: In state 0 loads the object's record and sets its frame $6F, X position $0120, Y position $0038
; and X speed -$0020; later it moves by its speed.
; HOW: A test of the state, a tail jump into VecApplyVelocity, or VecLoadObjectRecord and the stores; the place
; and speed words as three 16-bit stores by the slot doubled in Y (kept, the flags C and V kept meanwhile); A $E0 with N set and Z clear is set
; by a final LDA #$E0 (the original's ORA #0 after the PLY).
; Entry: X object. Exit: as VecApplyVelocity, or A $E0 (N set, Z clear) with C, V and Y from VecLoadObjectRecord.
StartAtX120OrApplyVelocity:
.a8
.i8
    lda OBJ_STATE,x
    beq @start
    JUMP VecApplyVelocity
@start:
    CALL VecLoadObjectRecord
    lda #$6F
    sta OBJ_FRAME,x
    phy
    php
    txa
    asl a
    tay
    plp
    rep #$20
.a16
    lda #$0120
    sta OBJ_X,y
    lda #$0038
    sta OBJ_Y,y
    lda #$FFE0
    sta OBJ_VX,y
    sep #$20
.a8
    ply
    lda #$E0                    ; A $E0, N set, Z clear again (PLY took them)
    rts

; @original SetBossFixedFields 70:AF22
; WHAT IT DOES: Sets the fixed fields of slot 0: OBJ_WORK_E $10, OBJ_FRAME 0 and OBJ_WORK_F $40.
; HOW: Three stores.
; Entry: nothing. Exit: A $40, N and Z from it. X, Y, C and V kept.
SetBossFixedFields:
.a8
.i8
    lda #$10
    sta OBJ_WORK_E
    stz OBJ_FRAME
    lda #$40
    sta OBJ_WORK_F
    rts

; @original CountdownThenNextState 70:AF76
; WHAT IT DOES: Sets the fixed fields; counts the object's OBJ_WORK_D down; at zero clears it and goes to the
; next state; before that it may spawn a piece.
; HOW: SetBossFixedFields, a memory decrement, then SetTimerThenNextState with A 0 (the original's CLA; N and
; Z are dead there, the INC after it takes them) or the run on into SpawnPiece21Mask1F.
; Entry: X object. Exit: as the routine it ends in.
CountdownThenNextState:
.a8
.i8
    jsr SetBossFixedFields
    dec OBJ_WORK_D,x
    bne SpawnPiece21Mask1F
    lda #$00

; @original SetTimerThenNextState 70:AF7F
; WHAT IT DOES: Sets the object's OBJ_WORK_D to A and goes to the next state.
; HOW: A store and an INC.
; Entry: A the timer, X object. Exit: the new state's N and Z.
SetTimerThenNextState:
.a8
.i8
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts

; @original SpawnPiece21Mask1F 70:AF86
; WHAT IT DOES: SpawnPiece21UnlessMasked with the mask $1F.
; HOW: A load, running into the next routine.
; Entry: X object. Exit: as SpawnPiece21UnlessMasked.
SpawnPiece21Mask1F:
.a8
.i8
    lda #$1F

; @original SpawnPiece21UnlessMasked 70:AF88
; WHAT IT DOES: When A and the scroll byte ScrollXLo+5 have no bit in common, starts an object of type $21 in a
; free slot of $30 to $3F at the object's place.
; HOW: An AND, VecFindFreeSlotFrom30 and a tail jump into VecStartObjectAtPlace (started in Y even when none
; was free).
; Entry: A the mask, X object. Exit: the AND, or the start's A and N, Z with Y and C from the slot search.
SpawnPiece21UnlessMasked:
.a8
.i8
    and ScrollX+10
    bne @done
    CALL VecFindFreeSlotFrom30
    lda #$21
    JUMP VecStartObjectAtPlace
@done:
    rts

; @original CountdownThenSpawnPieces 70:AF95
; WHAT IT DOES: Sets the fixed fields and counts OBJ_WORK_D down; at zero sets it to $40 and goes to the next
; state; before that it may spawn a piece and, once in a while, a second one.
; HOW: SetBossFixedFields, SetTimerThenNextState or SpawnPiece21UnlessMasked, a compare of the scroll byte,
; VecNextRandom, VecFindFreeSlotFrom30 and VecStartObjectAtPlace.
; Entry: X object. Exit: the last instruction that ran.
CountdownThenSpawnPieces:
.a8
.i8
    jsr SetBossFixedFields
    dec OBJ_WORK_D,x
    bne @spawn
    bra SetTimerThenNextState
@spawn:
    lda #$7F
    jsr SpawnPiece21UnlessMasked
    lda ScrollX+10
    and #$7F
    cmp #$40
    bne @done
    CALL VecNextRandom
    and #$03
    bne @done
    CALL VecFindFreeSlotFrom30
    lda #$21
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
@done:
    rts

; @original HoldScrollStepThenNextState 70:AFC1
; WHAT IT DOES: Sets the fixed fields, steps the scroll table (StepVerticalScrollTable), clears the scroll step
; ScrollStepXHi+1, and when the scroll's high byte is $FF and its low byte $80 sets the timer to $80 and goes
; to the next state; otherwise lowers the step by 2.
; HOW: SetBossFixedFields, StepVerticalScrollTable, loads and compares of the scroll bytes, a jump into
; SetTimerThenNextState or two memory decrements.
; 16-bit: ScrollX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: the second decrement's N and Z, or as SetTimerThenNextState.
HoldScrollStepThenNextState:
.a8
.i8
    jsr SetBossFixedFields
    CALL StepVerticalScrollTable
    stz ScrollStepX+3
    rep #$20
.a16
    lda ScrollX+2
    cmp #$FF80
    sep #$20
.a8
    bne @slow
    jmp SetTimerThenNextState
@slow:
    dec ScrollStepX+3
    dec ScrollStepX+3
HoldScrollStepThenNextState_scroll:        ; $AFDD, the RTS the bne of SpawnPiece21UnlessMasked and its neighbours reach
    rts

; ---- the routines of asm/rondo/object/enemies_l8_st11.s the first conversion did not reach ----
.include "slot.inc"


.export StartBossWhenStageC0OrLoad, StepScrollThenMoveOrFadeOut

.segment "CODE"
.a8
.i8

; @original StartBossWhenStageC0OrLoad 70:AF30
; WHAT IT DOES: Sets the fixed fields (SetBossFixedFields). When the requested stage zStageRequested is $C0 it starts
; list $84 on channel 0 and script $8E in slot 5, clears the enemy slots, clears the frames of slots $56 and $57,
; starts five objects of type $2B from the slots 0 to 4 into free slots of $30 to $3F (OBJ_START_ARG the number),
; advances ScrollXHi+1 and plays the track again (CdPlayAgain). Otherwise it loads the object's record, sets
; OBJ_WORK_D $80 and advances ScrollXHi+1.
; HOW: SetBossFixedFields, StartListChannelKind2, StartScriptSlotKind1, ClearEnemySlots, a loop of FindFreeSlotFrom30
; and StartObjectAtPlace, CdPlayAgain, LoadObjectRecord.
; Entry: X object, Y kept for the track call. Exit: as the last instruction that ran. The $C0 arm ran in no script;
; the draft stops there and the arm is written from the decoded bytes.
StartBossWhenStageC0OrLoad:
.a8
.i8
    jsr SetBossFixedFields
    lda <zStageRequested
    cmp #$C0
    bne @at0
    phx
    ldx #$00
    lda #$84
    CALL VecStartListChannelKind2
    ldx #$05
    lda #$8E
    CALL VecStartScriptSlotKind1
    CALL VecClearEnemySlots
    stz OBJ_FRAME+86
    stz OBJ_FRAME+87
    ldx #$00
@at1:
    CALL VecFindFreeSlotFrom30
    lda #$2B
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_START_ARG,y
    inx
    cpx #$05
    bne @at1
    plx
    inc ScrollX+3
    CALL VecCdPlayAgain
    rts
@at0:
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_D,x
    inc ScrollX+3
    rts

; @original StepScrollThenMoveOrFadeOut 70:AFDE
; WHAT IT DOES: Runs StepVerticalScrollTable. When slots 0's state and OBJ_SUBSTATE and Y speed high byte are all 0
; and the byte at $3BC3 is not 0 it acts by OBJ_WORK_I: at 0 it speeds up the object named by OBJ_START_ARG by $0010,
; sets ScrollStepXHi+1 to the negative of its X speed high byte, sets slot 0's OBJ_WORK_E $10 and OBJ_WORK_F 0, hands
; slot 0's sprite set, frame and facing to the object named by OBJ_START_ARG and clears slot 0's frame; when
; ScrollXHi+1 is $FE it then sets the timer $40 and goes to the next state. At 1 it clears OBJ_WORK_I, clears the
; object named by OBJ_START_ARG, makes it kind $31, sets slot 0's OBJ_WORK_E $10 and OBJ_WORK_F 0 and fades the CD
; with type $0C.
; HOW: StepVerticalScrollTable, tests, a 16-bit add of $0010 into OBJ_VX, the compare of ScrollX word 1 with $FF80 as one 16-bit compare, ClearObjectInY, cd_fade (the card's volume fade), a tail
; jump into SetTimerThenNextState. 16-bit: OBJ_X/Y/VX/VY as native words where both halves move together (slot doubled in Y or X); a half touched alone stays a byte access.
; Entry: X object. Exit: as the last instruction that ran; with the fade, as cd_fade leaves them. The byte at $3BC3
; and $3BF0 keep their address form until they have names. The OBJ_WORK_I not 0 arm ran in no script; the draft stops
; there.
StepScrollThenMoveOrFadeOut:
.a8
.i8
    CALL StepVerticalScrollTable
    lda OBJ_STATE
    ora OBJ_SUBSTATE
    beq :+
    jmp HoldScrollStepThenNextState_scroll
    :
    lda OBJ_VY+1
    beq :+
    jmp HoldScrollStepThenNextState_scroll
    :
    lda RichterColumnHit
    bne :+
    jmp HoldScrollStepThenNextState_scroll
    :
    lda OBJ_WORK_I,x
    beq :+
    jmp @at0
    :
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VX,y
    adc #$0010
    sta OBJ_VX,y
    sep #$20
.a8
    lda #$00
    sec
    sbc OBJ_VX+1,y
    sta ScrollStepX+3
    lda #$10
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    ldy OBJ_START_ARG,x
    lda OBJ_SPRITE_SET
    sta OBJ_SPRITE_SET,y
    lda OBJ_FRAME
    sta OBJ_FRAME,y
    lda OBJ_FACING_LEFT
    sta OBJ_FACING_LEFT,y
    stz OBJ_FRAME
    ldy ScrollX+3
    lda #$40
    iny
    iny
    bne @at1
    jmp SetTimerThenNextState
@at1:
    rts
@at0:
    stz OBJ_WORK_I,x
    ldy OBJ_START_ARG,x
    CALL VecClearObjectInY
    lda #$31
    sta OBJ_KIND,y
    lda #$10
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda #$0C
    JUMP BiosCdFade

