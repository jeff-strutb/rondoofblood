; Stage 4's (the overlay of sectors 07DA-07E0) object handlers: asm/rondo/object/stage04_objects_h.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export BatSwoop07DF, FallBurstAtLine07DF, CandleBox07DF
.export BreakWhenHitOrPassed07DF, StandWithBox07DF, ByState07DFD402
.export LoadBreakable07DF, CountWhileHit07DF, ByArgument07DFD465
.export BySubstate07DFD477, StartBreakingByArgument07DF, RiseThenBecomeByArgument07DF
.export TakeHitByArgument07DF, PlayerInState2_07DF, ByState07DFD52D
.export LeaveWhenClearedAtEnd07DF, FallingSpikeTrap07E0, FlickeringTorch07E0
.export RaisedWhenFlag07E0, PictureByArgument07E0, ByState07E0D929
.export ExitDoorWhenHit07E0, NextWhenPart2_07E0, FlagAfterFourWaits07E0
.export SetExitWhenFlagCleared07E0

.segment "CODE"
.a8
.i8

; @disc load stage 4
; @disc bytes BatSwoop07DFList 71:D08F 9
; @disc bytes BatSwoop07DFDives 71:D098 32
; @disc bytes FallBurstAtLine07DFList 71:D08F 9
; @disc bytes CandleBox07DFList 71:D344 5
; @disc bytes StandWithBox07DFList 71:D38E 11
; @disc code ByState07DFD402States 71:D414 3 map=4000:69,6000:6A,8000:6B pick=D41A:LoadBreakable07DF,D44C:CountWhileHit07DF,D465:ByArgument07DFD465
; @disc bytes LoadBreakable07DFWaits 71:D3EE 2
; @disc bytes LoadBreakable07DFSizes 71:D3F2 4
; @disc bytes LoadBreakable07DFOffsets 71:D3F6 4
; @disc code ByArgument07DFD465Handlers 71:D3FA 2 map=4000:69,6000:6A,8000:6B pick=D477:BySubstate07DFD477,D477:BySubstate07DFD477
; @disc code BySubstate07DFD477Substates 71:D489 2 map=4000:69,6000:6A,8000:6B pick=D48D:StartBreakingByArgument07DF,D4A5:RiseThenBecomeByArgument07DF
; @disc bytes StartBreakingByArgument07DFFrames 71:D3EA 2
; @disc bytes StartBreakingByArgument07DFWaits 71:D3EC 2
; @disc bytes RiseThenBecomeByArgument07DFKinds 71:D3F0 2
; @disc bytes RiseThenBecomeByArgument07DFList 71:D524 9
; @disc code TakeHitByArgument07DFHandlers 71:D3FE 2 map=4000:69,6000:6A,8000:6B pick=D501:PlayerInState2_07DF,D501:PlayerInState2_07DF
; @disc code ByState07DFD52DStates 71:D53F 5 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,D549:LeaveWhenClearedAtEnd07DF,D579:SetUpSlotChain07DF,D711:SwingSlotChain07DF,D671:ShakeAnchorOrSag07DF
; @disc bytes FlickeringTorch07E0List 71:D8DF 11
; @disc bytes FlickeringTorch07E0Scripts 71:D8EA 2
; @disc code ByState07E0D929States 71:D93B 5 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,D947:ExitDoorWhenHit07E0,D990:NextWhenPart2_07E0,D99A:FlagAfterFourWaits07E0,D9B9:SetExitWhenFlagCleared07E0


; @original BatSwoop07DF 71:D029
; WHAT IT DOES: Steps the list at $D08F, bobbing on the cosine and flying. Within $60 of the player, one time in 128, takes a
; random dive speed (turned by facing) and goes on.
; HOW: ScaleByCosine, NextRandom.
; 16-bit: zTemp10, zTemp00, SpriteFlipMask, OBJ_VY, OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BatSwoop07DF:
.a8
.i8
    rep #$20
.a16
    lda #.loword(BatSwoop07DFList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    rep #$20
.a16
    lda #$0040
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_PIECE_NEXT,x
    CALL VecScaleByCosine
    SLOT2F
    rep #$20
.a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityY
    inc OBJ_PIECE_NEXT,x
    CALL VecApplyVelocityX
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs BatSwoop07DF_at1
    CALL VecNextRandom
    cmp #$02
    bcs BatSwoop07DF_at1
    CALL VecNextRandom
    and #$07
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda BatSwoop07DFDives,y
    sta OBJ_VX,x
    lda BatSwoop07DFDives+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda OBJ_FACING_LEFT,x
    beq BatSwoop07DF_at0
    CALL VecNegateVelocityX
BatSwoop07DF_at0:
    inc OBJ_STATE,x
BatSwoop07DF_at1:
    rts

; @original FallBurstAtLine07DF 71:D0B8
; WHAT IT DOES: Steps the list at $D08F and falls, bursting debris at Y $D0-$DF.
; HOW: DebrisWithSound07DE, ApplyGravityUnlimited.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object, Y as the dispatch left it (the frame list's step keeps it when it holds, and the debris sound
; takes it). Exit: X kept; no caller reads more (it ends an object's handler).
FallBurstAtLine07DF:
.a8
.i8
    rep #$20
.a16
    lda #.loword(BatSwoop07DFList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    and #$F0
    cmp #$D0
    bne FallBurstAtLine07DF_at0
    CALL DebrisWithSound07DE
FallBurstAtLine07DF_at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original CandleBox07DF 71:D2E4
; WHAT IT DOES: State 0 loads the record as frame 1; later steps the list at $D344 and checks for breaking ($D2FD).
; HOW: StepObjectFrames.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Past state 0 it runs on into
; BreakWhenHitOrPassed07DF.
CandleBox07DF:
.a8
.i8
    lda OBJ_STATE,x
    bne CandleBox07DF_at0
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FRAME,x
    rts
CandleBox07DF_at0:
    rep #$20
.a16
    lda #.loword(CandleBox07DFList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames

; @original BreakWhenHitOrPassed07DF 71:D2FD
; WHAT IT DOES: Passed by the object in slot $4D within $50, or five hits taken: records the event, becomes the kind
; OBJ_START_ARG holds, and starts in a free slot from $50 a kind $9C rising (kind $38) or a kind $9B.
; HOW: RightOfObject4DWithin, FindFreeSlotFrom50.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BreakWhenHitOrPassed07DF:
.a8
.i8
    lda #$50
    CALL RightOfObject4DWithin
    bcs BreakWhenHitOrPassed07DF_at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc BreakWhenHitOrPassed07DF_end
BreakWhenHitOrPassed07DF_at0:
    CALL VecRecordObjectEvent
    lda OBJ_KIND,x
    sta <zTemp00
    lda OBJ_START_ARG,x
    sta OBJ_KIND,x
    lda #$10
    sta OBJ_INVULN_TIMER,x
    stz OBJ_STATE,x
    CALL VecFindFreeSlotFrom50
    bcc BreakWhenHitOrPassed07DF_end
    lda <zTemp00
    cmp #$38
    bne @out1
    JUMP StartTypeAndLaunchUp
@out1:
    lda #$9B
    CALL VecStartObjectAtPlace
BreakWhenHitOrPassed07DF_end:         ; the original's StartTypeAndLaunchUp_end, an RTS (enemies_stage04_temp.s)
    rts

; @original StandWithBox07DF 71:D36D
; WHAT IT DOES: State 0 loads the record as sprite set 6, half height $14; later steps the list at $D38E and checks for
; breaking ($D2FD).
; HOW: StepObjectFrames, then into BreakWhenHitOrPassed07DF.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StandWithBox07DF:
.a8
.i8
    lda OBJ_STATE,x
    bne StandWithBox07DF_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$14
    sta OBJ_HITBOX_HALF_H,x
    rts
StandWithBox07DF_at0:
    rep #$20
.a16
    lda #.loword(StandWithBox07DFList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    jmp BreakWhenHitOrPassed07DF

; @original ByState07DFD402 71:D402
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $D414.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DFD402:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DFD402States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LoadBreakable07DF 71:D41A
; WHAT IT DOES: Loads the record as frame 5, the hit box and wait the argument picks.
; HOW: Tables by argument.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadBreakable07DF:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$05
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    lda LoadBreakable07DFSizes,y
    sta OBJ_HITBOX_HALF_W,x
    lda LoadBreakable07DFSizes+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda LoadBreakable07DFOffsets,y
    sta OBJ_HITBOX_DX,x
    lda LoadBreakable07DFOffsets+1,y
    sta OBJ_HITBOX_DY,x
    ldy OBJ_START_ARG,x
    lda LoadBreakable07DFWaits,y
    sta OBJ_PIECE_NEXT,x
    sta OBJ_PIECE_PLACE,x
    rts

; @original CountWhileHit07DF 71:D44C
; WHAT IT DOES: While hit ($D4E1), counts OBJ_PIECE_PLACE down and at zero goes on; otherwise reloads it.
; HOW: TakeHitByArgument07DF.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountWhileHit07DF:
.a8
.i8
    jsr TakeHitByArgument07DF
    bcc CountWhileHit07DF_at1
    lda OBJ_PIECE_PLACE,x
    beq CountWhileHit07DF_at0
    dec OBJ_PIECE_PLACE,x
    rts
CountWhileHit07DF_at0:
    inc OBJ_STATE,x
    rts
CountWhileHit07DF_at1:
    lda OBJ_PIECE_NEXT,x
    sta OBJ_PIECE_PLACE,x
    rts

; @original ByArgument07DFD465 71:D465
; WHAT IT DOES: Goes to the handler for OBJ_START_ARG.
; HOW: A table of handlers at $D3FA.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the argument's handler leaves them.
ByArgument07DFD465:
.a8
.i8
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda ByArgument07DFD465Handlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original BySubstate07DFD477 71:D477
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers at $D489.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate07DFD477:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
.a16
    lda BySubstate07DFD477Substates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original StartBreakingByArgument07DF 71:D48D
; WHAT IT DOES: The frame and wait the argument picks, sound $3A, next substate.
; HOW: Tables.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartBreakingByArgument07DF:
.a8
.i8
    ldy OBJ_START_ARG,x
    lda StartBreakingByArgument07DFFrames,y
    sta OBJ_FRAME,x
    lda StartBreakingByArgument07DFWaits,y
    sta OBJ_PIECE_PLACE,x
    lda #$3A
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

; @original RiseThenBecomeByArgument07DF 71:D4A5
; WHAT IT DOES: Kind $88 results step the list at $D524. Rises a dot a frame while the wait counts, then records the event and
; becomes the kind the argument picks at rest.
; HOW: A table of kinds.
; 16-bit: zTemp10, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RiseThenBecomeByArgument07DF:
.a8
.i8
    ldy OBJ_START_ARG,x
    lda RiseThenBecomeByArgument07DFKinds,y
    cmp #$88
    bne RiseThenBecomeByArgument07DF_at0
    rep #$20
.a16
    lda #.loword(RiseThenBecomeByArgument07DFList)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
RiseThenBecomeByArgument07DF_at0:
    SLOT2X
    dec OBJ_Y,x
    XKEEP
    dec OBJ_PIECE_PLACE,x
    bne RiseThenBecomeByArgument07DF_at1
    CALL VecRecordObjectEvent
    ldy OBJ_START_ARG,x
    lda RiseThenBecomeByArgument07DFKinds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
RiseThenBecomeByArgument07DF_at1:
    rts

; @original TakeHitByArgument07DF 71:D4E1
; WHAT IT DOES: Clears the invulnerability; a hit type of 1-4 goes to the handler for OBJ_START_ARG, else carry clear.
; HOW: A table of handlers at $D3FE.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: C clear when it took no hit of 1 to 4; else as the argument's handler leaves it (C its
; answer), which CountWhileHit07DF tests.
TakeHitByArgument07DF:
.a8
.i8
    stz OBJ_INVULN_TIMER,x
    lda OBJ_HIT_TAKEN,x
    beq TakeHitByArgument07DF_at0
    cmp #$05
    bcs TakeHitByArgument07DF_at0
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
.a16
    lda TakeHitByArgument07DFHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)
TakeHitByArgument07DF_at0:
    clc
    rts

; @original PlayerInState2_07DF 71:D501
; WHAT IT DOES: Carry set when the player is in state 2.
; HOW: A compare of slot 0's state.
; Entry: X the object. Exit: true (C set) when the player is in state 2.
PlayerInState2_07DF:
.a8
.i8
    lda OBJ_STATE
    cmp #$02
    beq PlayerInState2_07DF_at0
    clc
    rts
PlayerInState2_07DF_at0:
    sec
    rts

; @original ByState07DFD52D 71:D52D
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $D53F.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07DFD52D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07DFD52DStates,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original LeaveWhenClearedAtEnd07DF 71:D549
; WHAT IT DOES: With the door ready, the camera past $06B0 and no object of kind $25 in slots $10-$57: sub-step 3, attack flags
; 2, and on.
; HOW: The camera test is one 16-bit compare of ScrollX with $06B0; a walk of the kinds.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LeaveWhenClearedAtEnd07DF:
.a8
.i8
    lda PlayerDoorReady
    beq LeaveWhenClearedAtEnd07DF_at2
    rep #$20
.a16
    lda ScrollX
    cmp #$06B0
    sep #$20
.a8
    bcc LeaveWhenClearedAtEnd07DF_at2
    ldy #$10
LeaveWhenClearedAtEnd07DF_at1:
    lda OBJ_KIND,y
    cmp #$25
    beq LeaveWhenClearedAtEnd07DF_at2
    iny
    cpy #$58
    bcc LeaveWhenClearedAtEnd07DF_at1
    lda #$03
    sta <zSubStep
    lda #$02
    sta HitAttackFlags
    inc OBJ_STATE,x
LeaveWhenClearedAtEnd07DF_at2:
    rts

; @original FallingSpikeTrap07E0 71:D865
; WHAT IT DOES: State 0 loads the record. State 1 waits for the camera, then counts $20-$3F; state 2 counts and starts script
; $82 in the slot OBJ_START_ARG names with a count of $10; state 3 counts back to state 1 with sound $4F.
; HOW: Branches by state.
; Entry: X the object, Y as the dispatch left it (the last sound's Y). Exit: X kept; no caller reads more (it ends an
; object's handler).
FallingSpikeTrap07E0:
.a8
.i8
    lda OBJ_STATE,x
    bne FallingSpikeTrap07E0_at0
    JUMP VecLoadObjectRecord
FallingSpikeTrap07E0_at0:
    dec a
    bne FallingSpikeTrap07E0_at2
    SLOT2F
    lda OBJ_X,y
    YKEEP
    bne FallingSpikeTrap07E0_at1
    lda <zWaveCounter
    and #$1F
    clc
    adc #$20
    sta OBJ_PIECE_NEXT,x
    inc OBJ_STATE,x
FallingSpikeTrap07E0_at1:
    rts
FallingSpikeTrap07E0_at2:
    dec a
    bne FallingSpikeTrap07E0_at3
    dec OBJ_PIECE_NEXT,x
    bne FallingSpikeTrap07E0_at1
    phx
    lda OBJ_START_ARG,x
    tax
    lda #$82
    CALL VecStartScriptSlotKind1
    plx
    lda #$10
    sta OBJ_PIECE_NEXT,x
    inc OBJ_STATE,x
    rts
FallingSpikeTrap07E0_at3:
    dec OBJ_PIECE_NEXT,x
    bne FallingSpikeTrap07E0_at1
    lda #$01
    sta OBJ_STATE,x
    lda #$4F
    JUMP VecSoundCommand

; @original FlickeringTorch07E0 71:D8AE
; WHAT IT DOES: State 0 loads the record as sprite set 6. Then keeps the script of its slot running (one of two by the wave
; counter) and steps the list at $D8DF.
; HOW: StartScriptSlotKind1 when the slot is empty.
; 16-bit: zTemp10 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlickeringTorch07E0:
.a8
.i8
    lda OBJ_STATE,x
    bne FlickeringTorch07E0_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    rts
FlickeringTorch07E0_at0:
    phx
    lda OBJ_START_ARG,x
    tax
    lda ScriptSlotKind,x
    bne FlickeringTorch07E0_at1
    lda <zWaveCounter
    lsr a
    lsr a
    and #$01
    tay
    lda FlickeringTorch07E0Scripts,y
    CALL VecStartScriptSlotKind1
FlickeringTorch07E0_at1:
    plx
    rep #$20
.a16
    lda #.loword(FlickeringTorch07E0List)
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original RaisedWhenFlag07E0 71:D8EC
; WHAT IT DOES: State 0 loads the record as sprite set 6, frame $1D. Once zField8C is set, rises 2 a frame until off the top.
; HOW: Branches by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RaisedWhenFlag07E0:
.a8
.i8
    lda OBJ_STATE,x
    bne RaisedWhenFlag07E0_at1
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$1D
    sta OBJ_FRAME,x
RaisedWhenFlag07E0_at0:
    rts
RaisedWhenFlag07E0_at1:
    dec a
    bne RaisedWhenFlag07E0_at2
    lda <zField8C
    beq RaisedWhenFlag07E0_at0
    inc OBJ_STATE,x
    rts
RaisedWhenFlag07E0_at2:
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
    dec OBJ_Y,x
    dec OBJ_Y,x
    XKEEP
    bpl RaisedWhenFlag07E0_at0
    JUMP VecClearObject

; @original PictureByArgument07E0 71:D915
; WHAT IT DOES: State 0 loads the record with the frame OBJ_START_ARG, sprite set 6.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PictureByArgument07E0:
.a8
.i8
    lda OBJ_STATE,x
    bne PictureByArgument07E0_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
PictureByArgument07E0_at0:
    rts

; @original ByState07E0D929 71:D929
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $D93B.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X the object. Exit: as the handler leaves them.
ByState07E0D929:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState07E0D929States,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original ExitDoorWhenHit07E0 71:D947
; WHAT IT DOES: A first hit with kind 7 in slot 5 marks it caught. With the door ready and not held, a hit of 1 or 2 takes the
; exit OBJ_START_ARG's low digit plus one: sub-step 3, sound $90, a count of 4.
; HOW: Tests of the door and hit.
; Entry: X the object, Y as the dispatch left it (the sound's Y). Exit: X kept; no caller reads more (it ends an
; object's handler).
ExitDoorWhenHit07E0:
.a8
.i8
    lda OBJ_SWOOP_SPEED_LO,x
    bne ExitDoorWhenHit07E0_at0
    lda OBJ_HIT_TAKEN,x
    beq ExitDoorWhenHit07E0_at1
    lda OBJ_KIND+5
    cmp #$07
    bne ExitDoorWhenHit07E0_at1
    lda #$01
    sta PlayerKind7Caught
    inc OBJ_SWOOP_SPEED_LO,x
ExitDoorWhenHit07E0_at0:
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq ExitDoorWhenHit07E0_at1
    lda OBJ_HIT_TAKEN,x
    beq ExitDoorWhenHit07E0_at1
    cmp #$03
    bcs ExitDoorWhenHit07E0_at1
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda #$03
    sta <zSubStep
    lda #$90
    CALL VecSoundCommand
    inc OBJ_STATE,x
    stz OBJ_PIECE_PLACE,x
    lda #$04
    sta OBJ_PIECE_NEXT,x
ExitDoorWhenHit07E0_at1:
    rts

; @original NextWhenPart2_07E0 71:D990
; WHAT IT DOES: Goes on once zField85 is 2.
; HOW: A compare.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
NextWhenPart2_07E0:
.a8
.i8
    lda <zField85
    cmp #$02
    bne SetExitWhenFlagCleared07E0_at1
    inc OBJ_STATE,x
    rts

; @original FlagAfterFourWaits07E0 71:D99A
; WHAT IT DOES: After four waits of OBJ_PIECE_NEXT, goes on and sets zField8C bit 7.
; HOW: A count in OBJ_PIECE_PLACE.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FlagAfterFourWaits07E0:
.a8
.i8
    dec OBJ_PIECE_NEXT,x
    bne FlagAfterFourWaits07E0_at1
    inc OBJ_PIECE_PLACE,x
    lda OBJ_PIECE_PLACE,x
    cmp #$04
    bne FlagAfterFourWaits07E0_at0
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    rts
FlagAfterFourWaits07E0_at0:
    lda #$04
    sta OBJ_PIECE_NEXT,x
FlagAfterFourWaits07E0_at1:
    rts

; @original SetExitWhenFlagCleared07E0 71:D9B9
; WHAT IT DOES: Once zField8C bit 7 is clear, goes on; Richter's progress bit 0 sets this argument's high digit to $A. zField8C
; becomes the argument plus one.
; HOW: Reads of ProgressCharacter.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SetExitWhenFlagCleared07E0:
.a8
.i8
    lda <zField8C
    bmi SetExitWhenFlagCleared07E0_at1
    inc OBJ_STATE,x
    lda #$04
    sta OBJ_PIECE_NEXT,x
    lda ProgressCharacter
    and #$01
    beq SetExitWhenFlagCleared07E0_at0
    lda OBJ_START_ARG,x
    and #$0F
    ora #$A0
    sta OBJ_START_ARG,x
SetExitWhenFlagCleared07E0_at0:
    lda OBJ_START_ARG,x
    inc a
    sta <zField8C
SetExitWhenFlagCleared07E0_at1:
    rts
