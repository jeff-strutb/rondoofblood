; @routine 05CB:79B ThrowOnCounts05CB
; @run 70:B79B
; @stop B7D7
; WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowOnCounts05CBCounts = $B7D7 ; counts that throw
ThrowOnCounts05CBSpeeds = $B7DF ; vx_hi, vy_hi by entry
ThrowOnCounts05CB:
    lda a:OBJ_WORK_D,x
    and #$3F
    cly
ThrowOnCounts05CB_at1:
    cmp a:ThrowOnCounts05CBCounts,y
    beq ThrowOnCounts05CB_at0
    iny
    cpy #$08
    bcc ThrowOnCounts05CB_at1
    rts
ThrowOnCounts05CB_at0:
    stx z:zRichterObject
    sty z:zHitSlot
    jsr VecFindFreeSlotFrom20
    bcc ThrowOnCounts05CB_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    lda #$18
    jsr VecSoundCommand
    lda z:zHitSlot
    asl a
    tax
    lda a:ThrowOnCounts05CBSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:ThrowOnCounts05CBSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zRichterObject
ThrowOnCounts05CB_at2:
    rts

; @routine 09EB:4AB ThrowOnCounts09EB
; @run 70:B4AB
; @stop B4E7
; WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowOnCounts09EBCounts = $B4E7 ; counts that throw
ThrowOnCounts09EBSpeeds = $B4EF ; vx_hi, vy_hi by entry
ThrowOnCounts09EB:
    cly
ThrowOnCounts09EB_at1:
    lda a:OBJ_WORK_G,x
    and #$1F
    cmp a:ThrowOnCounts09EBCounts,y
    beq ThrowOnCounts09EB_at0
    iny
    cpy #$08
    bcc ThrowOnCounts09EB_at1
    rts
ThrowOnCounts09EB_at0:
    stx z:zRichterObject
    sty z:zHitSlot
    jsr VecFindFreeSlotFrom30
    bcc ThrowOnCounts09EB_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    lda #$18
    jsr VecSoundCommand
    lda z:zHitSlot
    asl a
    tax
    lda a:ThrowOnCounts09EBSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:ThrowOnCounts09EBSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zRichterObject
ThrowOnCounts09EB_at2:
    rts

; @routine 09EC:27C LoadTwoSpeeds09EC
; @run 70:BA7C
; @stop BAB5
; WHAT IT DOES: Loads, takes a first step by slot and then its speed.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadTwoSpeeds09ECSteps = $BAB5 ; first speed by slot
LoadTwoSpeeds09ECSpeeds = $BAC5 ; speed by slot
LoadTwoSpeeds09EC:
    lda a:OBJ_STATE,x
    bne ListFallThenClear09EC
    jsr VecLoadObjectRecord
    txa
    sec
    sbc #$25
    asl a
    tay
    lda a:LoadTwoSpeeds09ECSteps,y
    sta a:OBJ_VX_HI,x
    lda a:LoadTwoSpeeds09ECSteps+1,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    tya
    asl a
    tay
    lda a:LoadTwoSpeeds09ECSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadTwoSpeeds09ECSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadTwoSpeeds09ECSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:LoadTwoSpeeds09ECSpeeds+2,y
    sta a:OBJ_VY_LO,x
    rts

; @routine 09EC:2E5 ListFallThenClear09EC
; @run 70:BAE5
; @stop BB0D
; WHAT IT DOES: Plays the list at $BB0D, falls and is cleared below the screen.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFallThenClear09EC:
    lda #$BB
    sta z:zTemp11
    lda #$0D
    sta z:zTemp10
    jsr VecStepObjectFrames
    lda a:OBJ_VY_LO,x
    clc
    adc #$18
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_Y_HI,x
    beq ListFallThenClear09EC_at0
    jmp VecClearObject
ListFallThenClear09EC_at0:
    rts

; @routine 0EBE:5A4 LoadLeapByDistance0EBE
; @run 71:CDA4
; @stop CDDF
; WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadLeapByDistance0EBESpeeds = $CDDF ; vx by distance
LoadLeapByDistance0EBE:
    lda a:OBJ_STATE,x
    bne ListFall24_0EBE
    jsr VecLoadObjectRecord
    lda #$F0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    jsr VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    lda a:LoadLeapByDistance0EBESpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadLeapByDistance0EBESpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$FC
    sta a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VY_LO,x
    jsr VecSideOfPlayer
    and #$01
    beq LoadLeapByDistance0EBE_at0
    jsr VecNegateVelocityX
LoadLeapByDistance0EBE_at0:
    rts

; @routine 0EBE:5EF ListFall24_0EBE
; @run 71:CDEF
; @stop CE0E
; WHAT IT DOES: Plays the list at $CBD1, falls and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFall24_0EBE:
    lda #$CB
    sta z:zTemp11
    lda #$D1
    sta z:zTemp10
    jsr VecStepObjectFrames
    lda a:OBJ_VY_LO,x
    clc
    adc #$24
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jmp VecApplyVelocity

; @routine 0EBF:3F1 AimAwayThenDelay0EBF
; @run 71:D3F1
; @stop D422
; WHAT IT DOES: Takes a speed by the player's side and a random delay.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
AimAwayThenDelay0EBFSpeeds = $D422 ; vx by side
AimAwayThenDelay0EBFDelays = $D426 ; random delay
AimAwayThenDelay0EBF:
    lda a:OBJ_SUBSTATE,x
    bne FlyUntilCount0EBF
    jsr VecSideOfPlayer
    and #$01
    asl a
    tay
    lda a:AimAwayThenDelay0EBFSpeeds,y
    sta a:OBJ_VX_HI,x
    lda a:AimAwayThenDelay0EBFSpeeds+1,y
    sta a:OBJ_VX_LO,x
    jsr VecNextRandom
    and #$07
    tay
    lda a:AimAwayThenDelay0EBFDelays,y
    sta a:OBJ_WORK_D,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    inc a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 0EBF:42E FlyUntilCount0EBF
; @run 71:D42E
; @stop D444
; WHAT IT DOES: Animates and moves along X until OBJ_WORK_D runs out, then state 5.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyUntilCount0EBF:
    ldy #$02
    jsr FaceAndAnimate0EBF
    dec a:OBJ_WORK_D,x
    beq FlyUntilCount0EBF_at0
    jmp VecApplyVelocityX
FlyUntilCount0EBF_at0:
    lda #$05
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 101B:208 LoadByArgSpeeds101B
; @run 70:B208
; @stop B249
; WHAT IT DOES: Loads, frame and speed by argument, mirrored by facing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadByArgSpeeds101BSpeeds = $B249 ; speed by argument
LoadByArgSpeeds101B:
    lda a:OBJ_STATE,x
    bne BeatFallMove101B
    jsr VecLoadObjectRecord
    lda a:OBJ_SPRITE_ATTR,x
    ora #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda a:OBJ_START_ARG,x
    clc
    adc a:OBJ_WORK_E,x
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda a:LoadByArgSpeeds101BSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadByArgSpeeds101BSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadByArgSpeeds101BSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:LoadByArgSpeeds101BSpeeds+2,y
    sta a:OBJ_VY_LO,x
    lda a:OBJ_FACING_LEFT,x
    beq LoadByArgSpeeds101B_at0
    jsr VecNegateVelocityX
LoadByArgSpeeds101B_at0:
    rts

; @routine 101B:269 BeatFallMove101B
; @run 70:B269
; @stop B281
; WHAT IT DOES: Starts the beat's pieces, falls and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BeatFallMove101B:
    jsr StartKind9BOnBeat101B
    lda a:OBJ_VY_LO,x
    clc
    adc #$26
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    rts

; @routine 10CC:631 LoadAimByFacing10CC
; @run 70:BE31
; @stop BE55
; WHAT IT DOES: Loads and takes a speed by facing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAimByFacing10CCSpeeds = $BE55 ; vx by facing
LoadAimByFacing10CC:
    lda a:OBJ_STATE,x
    bne FallWhenSlot16Ready10CC
    jsr VecLoadObjectRecord
    lda #$01
    sta a:OBJ_FRAME,x
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:LoadAimByFacing10CCSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadAimByFacing10CCSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda #$FA
    sta a:OBJ_VY_HI,x
    rts

; @routine 10CC:659 FallWhenSlot16Ready10CC
; @run 70:BE59
; @stop BE6C
; WHAT IT DOES: Once slot $10's substate is 3 or more: frame $12, falls and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallWhenSlot16Ready10CC:
    lda a:OBJ_SUBSTATE+16
    cmp #$03
    bcc FallWhenSlot16Ready10CC_at0
    lda #$12
    sta a:OBJ_FRAME,x
    jsr VecApplyGravity
    jsr VecApplyVelocity
FallWhenSlot16Ready10CC_at0:
    rts

; @routine 117D:19C LaunchAtPlayerSide117D
; @run 71:C19C
; @stop C1CA
; WHAT IT DOES: Leaps by the player's side, frame $38, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LaunchAtPlayerSide117DSpeeds = $C1CA ; vx by side
LaunchAtPlayerSide117D:
    lda a:OBJ_SUBSTATE,x
    bne LandThenState3_117D
    jsr VecSideOfPlayer
    and #$01
    asl a
    tay
    lda a:LaunchAtPlayerSide117DSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LaunchAtPlayerSide117DSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$FD
    sta a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VY_LO,x
    stz a:OBJ_VY_LO,x
    lda #$38
    sta a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 117D:1CE LandThenState3_117D
; @run 71:C1CE
; @stop C1E4
; WHAT IT DOES: On landing, state 3.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenState3_117D:
    jsr LandOnRowThenDebris117C
    lda #$0C
    jsr VecStopOnLandingFrontColumn
    bcc LandThenState3_117D_at0
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda #$03
    sta a:OBJ_STATE,x
LandThenState3_117D_at0:
    rts

; @routine 12DB:0A4 LoadPieceByWork12DB
; @run 70:B0A4
; @stop B0D0
; WHAT IT DOES: Loads a piece with its frame and a speed from the table.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadPieceByWork12DBSpeeds = $B0D0 ; speed by entry
LoadPieceByWork12DB:
    lda a:OBJ_STATE,x
    bne FallUnlimitedThenClear12DB
    jsr VecLoadObjectRecord
    lda #$17
    sta a:OBJ_FRAME,x
    lda a:OBJ_WORK_D,x
    asl a
    asl a
    tay
    lda a:LoadPieceByWork12DBSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadPieceByWork12DBSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadPieceByWork12DBSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:LoadPieceByWork12DBSpeeds+2,y
    sta a:OBJ_VY_LO,x
    rts

; @routine 12DB:110 FallUnlimitedThenClear12DB
; @run 70:B110
; @stop B120
; WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallUnlimitedThenClear12DB:
    lda a:OBJ_Y_HI,x
    beq FallUnlimitedThenClear12DB_at0
    bmi FallUnlimitedThenClear12DB_at0
    jmp VecClearObject
FallUnlimitedThenClear12DB_at0:
    jsr VecApplyGravityUnlimited
    jmp VecApplyVelocity

; @routine 12DD:4F4 RestThenState4_12DD
; @run 71:C4F4
; @stop C50B
; WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 112 and goes to state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RestThenState4_12DD:
    lda a:OBJ_WORK_F,x
    bne RestThenState4_12DD_at0
    lda #$70
    sta a:OBJ_WORK_F,x
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
RestThenState4_12DD_at0:
    dec a:OBJ_WORK_F,x
    rts

; @routine 12DD:50B WalkThenCheckNear12DD
; @run 71:C50B
; @stop C534
; WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DD.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkThenCheckNear12DD:
    jsr WalkByStateList12DD
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    and #$03
    bne WalkThenCheckNear12DD_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    jsr VecDistanceXToPlayer
    cmp #$70
    bcs WalkThenCheckNear12DD_at1
WalkThenCheckNear12DD_at0:
    bra RestThenState4_12DD
WalkThenCheckNear12DD_at1:
    lda #$02
    sta a:OBJ_STATE,x
    rts

; @routine 12DE:392 RestThenState4_12DE
; @run 71:CB92
; @stop CBA9
; WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 160 and goes to state 4.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RestThenState4_12DE:
    lda a:OBJ_WORK_F,x
    bne RestThenState4_12DE_at0
    lda #$A0
    sta a:OBJ_WORK_F,x
    lda #$04
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts
RestThenState4_12DE_at0:
    dec a:OBJ_WORK_F,x
    rts

; @routine 12DE:3A9 WalkThenCheckNear12DE
; @run 71:CBA9
; @stop CBD2
; WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DE.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkThenCheckNear12DE:
    jsr WalkByTable12DE
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    and #$03
    bne WalkThenCheckNear12DE_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
    jsr VecDistanceXToPlayer
    cmp #$70
    bcs WalkThenCheckNear12DE_at1
WalkThenCheckNear12DE_at0:
    bra RestThenState4_12DE
WalkThenCheckNear12DE_at1:
    lda #$02
    sta a:OBJ_STATE,x
    rts

; @routine 12DE:6B6 LoadAimFromAbove12DE
; @run 71:CEB6
; @stop CEEA
; WHAT IT DOES: Loads, steps by slot $10's facing and aims 20 above the player.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAimFromAbove12DESteps = $CEEA ; first vx_hi by facing
LoadAimFromAbove12DE:
    lda a:OBJ_STATE,x
    bne FallThenBurst12DE
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT+16
    lda a:LoadAimFromAbove12DESteps,y
    sta a:OBJ_VX_HI,x
    lda #$E0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    stz z:zTemp08
    stz z:zTemp09
    lda #$14
    sta z:zTemp0A
    stz z:zTemp0B
    jsr VecAngleToPlayerOffset
    pha
    lda #$00
    sta z:zTemp00
    lda #$06
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    rts

; @routine 12DE:6EC FallThenBurst12DE
; @run 71:CEEC
; @stop CF0D
; WHAT IT DOES: Plays the list at $CF0D and moves; from Y $C0 starts the eight and is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenBurst12DE:
    lda #$0D
    sta z:zTemp10
    lda #$CF
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    lda a:OBJ_Y_HI,x
    bne FallThenBurst12DE_at0
    lda a:OBJ_Y_LO,x
    cmp #$C0
    bcc FallThenBurst12DE_at0
    jsr StartEightAtBE_12DE
    jsr VecClearObject
FallThenBurst12DE_at0:
    rts

; @routine 161B:741 LoadRandomPiece161B
; @run 70:B741
; @stop B773
; WHAT IT DOES: Loads a piece with its frame and a speed from the table.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadRandomPiece161BSpeeds = $B773 ; speed by entry
LoadRandomPiece161B:
    lda a:OBJ_STATE,x
    bne FallUnlimitedThenClear161B
    jsr VecLoadObjectRecord
    jsr VecNextRandom
    and #$03
    clc
    adc #$13
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda a:LoadRandomPiece161BSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadRandomPiece161BSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadRandomPiece161BSpeeds+3,y
    sta a:OBJ_VY_HI,x
    lda a:LoadRandomPiece161BSpeeds+2,y
    sta a:OBJ_VY_LO,x
    rts

; @routine 161B:793 FallUnlimitedThenClear161B
; @run 70:B793
; @stop B7A3
; WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FallUnlimitedThenClear161B:
    lda a:OBJ_Y_HI,x
    beq FallUnlimitedThenClear161B_at0
    bmi FallUnlimitedThenClear161B_at0
    jmp VecClearObject
FallUnlimitedThenClear161B_at0:
    jsr VecApplyGravityUnlimited
    jmp VecApplyVelocity

; @routine 161C:219 LoadLeapByDistance161C
; @run 70:BA19
; @stop BA54
; WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadLeapByDistance161CSpeeds = $BA54 ; vx by distance
LoadLeapByDistance161C:
    lda a:OBJ_STATE,x
    bne ListFall24_161C
    jsr VecLoadObjectRecord
    lda #$F0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    jsr VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    lda a:LoadLeapByDistance161CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadLeapByDistance161CSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$FB
    sta a:OBJ_VY_HI,x
    lda #$80
    sta a:OBJ_VY_LO,x
    jsr VecSideOfPlayer
    and #$01
    beq LoadLeapByDistance161C_at0
    jsr VecNegateVelocityX
LoadLeapByDistance161C_at0:
    rts

; @routine 161C:264 ListFall24_161C
; @run 70:BA64
; @stop BA83
; WHAT IT DOES: Plays the list at $B867, falls and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFall24_161C:
    lda #$B8
    sta z:zTemp11
    lda #$67
    sta z:zTemp10
    jsr VecStepObjectFrames
    lda a:OBJ_VY_LO,x
    clc
    adc #$24
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jmp VecApplyVelocity

; @routine 161C:5F2 LoadHopScatter161C
; @run 70:BDF2
; @stop BE2C
; WHAT IT DOES: Loads, steps up and out by facing, then a random X speed and a hop.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadHopScatter161CSteps = $BE2C ; first vx_hi by facing
LoadHopScatter161CSpeeds = $BE2E ; random vx
LoadHopScatter161C:
    lda a:OBJ_STATE,x
    bne ListFallMove161C
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:LoadHopScatter161CSteps,y
    sta a:OBJ_VX_HI,x
    lda #$F0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$07
    asl a
    tay
    lda a:LoadHopScatter161CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:LoadHopScatter161CSpeeds,y
    sta a:OBJ_VX_LO,x
    lda #$FB
    sta a:OBJ_VY_HI,x
    lda a:OBJ_FACING_LEFT,x
    beq LoadHopScatter161C_at0
    jsr VecNegateVelocityX
LoadHopScatter161C_at0:
    rts

; @routine 161C:63E ListFallMove161C
; @run 70:BE3E
; @stop BE5D
; WHAT IT DOES: Plays the list at $BE5D, falls and moves.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFallMove161C:
    lda #$BE
    sta z:zTemp11
    lda #$5D
    sta z:zTemp10
    jsr VecStepObjectFrames
    lda a:OBJ_VY_LO,x
    clc
    adc #$1A
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    adc #$00
    sta a:OBJ_VY_HI,x
    jmp VecApplyVelocity

; @routine 161D:47B LoadBySlot161D
; @run 71:C47B
; @stop C4A0
; WHAT IT DOES: Loads and takes a heading by slot and facing, then HomeUntilCount161D.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadBySlot161DHeadings = $C4A0 ; heading by slot
LoadBySlot161DTurns = $C4A3 ; added by facing
LoadBySlot161D:
    lda a:OBJ_STATE,x
    bne HomeUntilCount161D
    jsr VecLoadObjectRecord
    txa
    sec
    sbc #$12
    tay
    lda a:LoadBySlot161DHeadings,y
    ldy a:OBJ_FACING_LEFT,x
    clc
    adc a:LoadBySlot161DTurns,y
    sta a:OBJ_WORK_D,x
    lda #$02
    sta a:OBJ_WORK_E,x
    lda #$F0
    sta a:OBJ_WORK_G,x
    rts

; @routine 161D:4A5 HomeUntilCount161D
; @run 71:C4A5
; @stop C4FE
; WHAT IT DOES: Flies on its heading, speeding up, turning to the player every other frame; becomes kind $9C after OBJ_WORK_G.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HomeUntilCount161D:
    dec a:OBJ_WORK_G,x
    beq HomeUntilCount161D_at0
    lda #$FE
    sta z:zTemp10
    lda #$C4
    sta z:zTemp11
    jsr VecStepObjectFrames
    lda a:OBJ_WORK_F,x
    sta z:zTemp00
    lda a:OBJ_WORK_E,x
    sta z:zTemp01
    lda a:OBJ_WORK_D,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_WORK_F,x
    clc
    adc #$10
    sta a:OBJ_WORK_F,x
    lda a:OBJ_WORK_E,x
    adc #$00
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_G,x
    and #$01
    bne HomeUntilCount161D_at1
    jsr VecAngleToPlayer
    sta z:zTemp02
    lda #$01
    sta z:zTemp00
    lda a:OBJ_WORK_D,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    sta a:OBJ_WORK_D,x
HomeUntilCount161D_at1:
    rts
HomeUntilCount161D_at0:
    lda #$9C
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    rts

; @routine 18DC:64B LoadSoundByArg18DC
; @run 70:BE4B
; @stop BE6C
; WHAT IT DOES: Loads with sound $4B and a delay by argument, then HoldThenFlicker18DC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadSoundByArg18DCDelays = $BE6C ; delay by argument
LoadSoundByArg18DC:
    lda a:OBJ_STATE,x
    bne HoldThenFlicker18DC
    jsr VecLoadObjectRecord
    lda #$4B
    jsr VecSoundCommand
    lda #$41
    sta a:OBJ_FRAME,x
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    ldy a:OBJ_START_ARG,x
    lda a:LoadSoundByArg18DCDelays,y
    sta a:OBJ_WORK_D,x
    rts

; @routine 18DC:66E HoldThenFlicker18DC
; @run 70:BE6E
; @stop BE8B
; WHAT IT DOES: Waits OBJ_WORK_D, then plays the list at $BE8B and is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
HoldThenFlicker18DC:
    lda a:OBJ_WORK_D,x
    beq HoldThenFlicker18DC_at0
    dec a:OBJ_WORK_D,x
    rts
HoldThenFlicker18DC_at0:
    stz a:OBJ_SPRITE_ATTR,x
    lda #$8B
    sta z:zTemp10
    lda #$BE
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne HoldThenFlicker18DC_at1
    jmp VecClearObject
HoldThenFlicker18DC_at1:
    rts

; @routine 18DC:6A2 LoadAngleByArg18DC
; @run 70:BEA2
; @stop BED4
; WHAT IT DOES: Loads, steps by facing and takes a heading by facing and argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAngleByArg18DCSteps = $BED4 ; first vx_hi by facing
LoadAngleByArg18DCHeadings = $BED6 ; heading by facing and argument
LoadAngleByArg18DC:
    lda a:OBJ_STATE,x
    bne ListMoveChannel18DC
    jsr VecLoadObjectRecord
    ldy a:OBJ_FACING_LEFT,x
    lda a:LoadAngleByArg18DCSteps,y
    sta a:OBJ_VX_HI,x
    lda #$04
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda #$00
    sta z:zTemp00
    lda #$07
    sta z:zTemp01
    lda a:OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc a:OBJ_START_ARG,x
    tay
    lda a:LoadAngleByArg18DCHeadings,y
    jsr VecSetVelocityFromAngle
    rts

; @routine 18DC:6DE ListMoveChannel18DC
; @run 70:BEDE
; @stop BEFF
; WHAT IT DOES: Plays the list at $BEFF, moves and starts list channel 5 by its frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListMoveChannel18DC:
    lda #$FF
    sta z:zTemp10
    lda #$BE
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyVelocity
    lda a:OBJ_FRAME,x
    sec
    sbc #$6B
    lsr a
    lsr a
    clc
    adc #$88
    phx
    ldx #$05
    jsr VecStartListChannelKind2
    plx
    rts

; @routine 18DC:794 LoadRandomUp18DC
; @run 70:BF94
; @stop BFD3
; WHAT IT DOES: Loads, steps at random, then a random X speed by facing, falling fast.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadRandomUp18DCSpeeds = $BFD5 ; vx by facing and chance
LoadRandomUp18DC:
    lda a:OBJ_STATE,x
    bne ListMoveSlowing18DC
    jsr VecLoadObjectRecord
    jsr VecNextRandom
    and #$3F
    sec
    sbc #$20
    sta a:OBJ_VX_HI,x
    lda #$E0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    lda a:OBJ_FACING_LEFT,x
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    and #$03
    asl a
    clc
    adc z:zTemp00
    tay
    lda a:LoadRandomUp18DCSpeeds,y
    sta a:OBJ_VX_LO,x
    lda a:LoadRandomUp18DCSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda #$0C
    sta a:OBJ_VY_HI,x
    rts

; @routine 18DC:7E5 ListMoveSlowing18DC
; @run 70:BFE5
; @stop C00A
; WHAT IT DOES: Plays the list at $C00A and is cleared at its end; moves, losing 1 of the Y speed a frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListMoveSlowing18DC:
    lda #$0A
    sta z:zTemp10
    lda #$C0
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne ListMoveSlowing18DC_at0
    jmp VecClearObject
ListMoveSlowing18DC_at0:
    jsr VecApplyVelocity
    lda a:OBJ_VY_LO,x
    sec
    sbc #$00
    sta a:OBJ_VY_LO,x
    lda a:OBJ_VY_HI,x
    sbc #$01
    sta a:OBJ_VY_HI,x
    rts
