; Object calls, calls_b39: asm/rondo/object/calls_b39.s converted for the SA-1 (36 routines).
.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.export ThrowOnCounts05CB, ThrowOnCounts09EB, LoadTwoSpeeds09EC, ListFallThenClear09EC, LoadLeapByDistance0EBE, ListFall24_0EBE
.export AimAwayThenDelay0EBF, FlyUntilCount0EBF, LoadByArgSpeeds101B, BeatFallMove101B, LoadAimByFacing10CC, FallWhenSlot16Ready10CC
.export LaunchAtPlayerSide117D, LandThenState3_117D, LoadPieceByWork12DB, FallUnlimitedThenClear12DB, RestThenState4_12DD, WalkThenCheckNear12DD
.export RestThenState4_12DE, WalkThenCheckNear12DE, LoadAimFromAbove12DE, FallThenBurst12DE, LoadRandomPiece161B, FallUnlimitedThenClear161B
.export LoadLeapByDistance161C, ListFall24_161C, LoadHopScatter161C, ListFallMove161C, LoadBySlot161D, HomeUntilCount161D
.export LoadSoundByArg18DC, HoldThenFlicker18DC, LoadAngleByArg18DC, ListMoveChannel18DC, LoadRandomUp18DC, ListMoveSlowing18DC

.segment "CODE"
.a8
.i8

; @original ThrowOnCounts05CB 70:B79B
; WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: X the object; Y and C, which the caller takes on.
; @disc load scene 5 0 22 24
; @disc bytes ThrowOnCounts05CBCounts 70:B7D7 24
; @disc bytes ThrowOnCounts05CBSpeeds 70:B7DF 16
ThrowOnCounts05CB:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$3F
    CLY_KEEP
@at1:
    cmp ThrowOnCounts05CBCounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    stx <zRichterObject
    sty <zHitSlot
    CALL VecFindFreeSlotFrom20
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zHitSlot
    asl a
    tax
    lda ThrowOnCounts05CBSpeeds,x
    phy
    pha
    tya
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda ThrowOnCounts05CBSpeeds+1,x
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at2:
    rts

; @original ThrowOnCounts09EB 70:B4AB
; WHAT IT DOES: When the count's low bits are one of a table's values, throws a kind $9E piece with that entry's speeds, sound $18.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: X the object; Y and C, which the caller takes on.
; @disc load scene 5 0 37 39
; @disc bytes ThrowOnCounts09EBCounts 70:B4E7 24
; @disc bytes ThrowOnCounts09EBSpeeds 70:B4EF 16
ThrowOnCounts09EB:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_G,x
    and #$1F
    cmp ThrowOnCounts09EBCounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    stx <zRichterObject
    sty <zHitSlot
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zHitSlot
    asl a
    tax
    lda ThrowOnCounts09EBSpeeds,x
    phy
    pha
    tya
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda ThrowOnCounts09EBSpeeds+1,x
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at2:
    rts

; @original LoadTwoSpeeds09EC 70:BA7C
; WHAT IT DOES: Loads, takes a first step by slot and then its speed.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadTwoSpeeds09ECSteps 70:BAB5 48
; @disc bytes LoadTwoSpeeds09ECSpeeds 70:BAC5 32
LoadTwoSpeeds09EC:
.a8
.i8
    lda OBJ_STATE,x
    bne ListFallThenClear09EC
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$25
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda LoadTwoSpeeds09ECSteps,y
    sta OBJ_VX+1,x
    lda LoadTwoSpeeds09ECSteps+1,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    tya
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadTwoSpeeds09ECSpeeds,y
    sta OBJ_VX,x
    lda LoadTwoSpeeds09ECSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original ListFallThenClear09EC 70:BAE5
; WHAT IT DOES: Plays the list at $BB0D, falls and is cleared below the screen.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames09EC_30D 70:BB0D 14
ListFallThenClear09EC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames09EC_30D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    JUMP VecClearObject
@at0:
    rts

; @original LoadLeapByDistance0EBE 71:CDA4
; WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes LoadLeapByDistance0EBESpeeds 71:CDDF 16
LoadLeapByDistance0EBE:
.a8
.i8
    lda OBJ_STATE,x
    bne ListFall24_0EBE
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadLeapByDistance0EBESpeeds,y
    sta OBJ_VX,x
    lda #$FC80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original ListFall24_0EBE 71:CDEF
; WHAT IT DOES: Plays the list at $CBD1, falls and moves.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames0EBE_3D1 71:CBD1 10
ListFall24_0EBE:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames0EBE_3D1)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0024
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocity

; @original AimAwayThenDelay0EBF 71:D3F1
; WHAT IT DOES: Takes a speed by the player's side and a random delay.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes AimAwayThenDelay0EBFSpeeds 71:D422 12
; @disc bytes AimAwayThenDelay0EBFDelays 71:D426 8
AimAwayThenDelay0EBF:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne FlyUntilCount0EBF
    CALL VecSideOfPlayer
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda AimAwayThenDelay0EBFSpeeds,y
    xba
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$07
    tay
    lda AimAwayThenDelay0EBFDelays,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
    rts

; @original FlyUntilCount0EBF 71:D42E
; WHAT IT DOES: Animates and moves along X until OBJ_WORK_D runs out, then state 5.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FlyUntilCount0EBF:
.a8
.i8
    ldy #$02
    CALL FaceAndAnimate0EBF
    dec OBJ_WORK_D,x
    beq @at0
    JUMP VecApplyVelocityX
@at0:
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original LoadByArgSpeeds101B 70:B208
; WHAT IT DOES: Loads, frame and speed by argument, mirrored by facing.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes LoadByArgSpeeds101BSpeeds 70:B249 32
LoadByArgSpeeds101B:
.a8
.i8
    lda OBJ_STATE,x
    bne BeatFallMove101B
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_START_ARG,x
    clc
    adc OBJ_WORK_E,x
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadByArgSpeeds101BSpeeds,y
    sta OBJ_VX,x
    lda LoadByArgSpeeds101BSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original BeatFallMove101B 70:B269
; WHAT IT DOES: Starts the beat's pieces, falls and moves.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
BeatFallMove101B:
.a8
.i8
    CALL StartKind9BOnBeat101B
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0026
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    rts

; @original LoadAimByFacing10CC 70:BE31
; WHAT IT DOES: Loads and takes a speed by facing.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 67 69
; @disc bytes LoadAimByFacing10CCSpeeds 70:BE55 4
LoadAimByFacing10CC:
.a8
.i8
    lda OBJ_STATE,x
    bne FallWhenSlot16Ready10CC
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FRAME,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadAimByFacing10CCSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FA
    sta OBJ_VY+1,x
    plx
    rts

; @original FallWhenSlot16Ready10CC 70:BE59
; WHAT IT DOES: Once slot $10's substate is 3 or more: frame $12, falls and moves.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallWhenSlot16Ready10CC:
.a8
.i8
    lda OBJ_SUBSTATE+16
    cmp #$03
    bcc @at0
    lda #$12
    sta OBJ_FRAME,x
    CALL VecApplyGravity
    CALL VecApplyVelocity
@at0:
    rts

; @original LaunchAtPlayerSide117D 71:C19C
; WHAT IT DOES: Leaps by the player's side, frame $38, substate on.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes LaunchAtPlayerSide117DSpeeds 71:C1CA 4
LaunchAtPlayerSide117D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne LandThenState3_117D
    CALL VecSideOfPlayer
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LaunchAtPlayerSide117DSpeeds,y
    sta OBJ_VX,x
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$38
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original LandThenState3_117D 71:C1CE
; WHAT IT DOES: On landing, state 3.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
LandThenState3_117D:
.a8
.i8
    CALL LandOnRowThenDebris117C
    lda #$0C
    CALL VecStopOnLandingFrontColumn
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original LoadPieceByWork12DB 70:B0A4
; WHAT IT DOES: Loads a piece with its frame and a speed from the table.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes LoadPieceByWork12DBSpeeds 70:B0D0 64
LoadPieceByWork12DB:
.a8
.i8
    lda OBJ_STATE,x
    bne FallUnlimitedThenClear12DB
    CALL VecLoadObjectRecord
    lda #$17
    sta OBJ_FRAME,x
    lda OBJ_WORK_D,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadPieceByWork12DBSpeeds,y
    sta OBJ_VX,x
    lda LoadPieceByWork12DBSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original FallUnlimitedThenClear12DB 70:B110
; WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallUnlimitedThenClear12DB:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    bmi @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original RestThenState4_12DD 71:C4F4
; WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 112 and goes to state 4.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
RestThenState4_12DD:
.a8
.i8
    lda OBJ_WORK_F,x
    bne @at0
    lda #$70
    sta OBJ_WORK_F,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_F,x
    rts

; @original WalkThenCheckNear12DD 71:C50B
; WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DD.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
WalkThenCheckNear12DD:
.a8
.i8
    CALL WalkByStateList12DD
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs @at1
@at0:
    bra RestThenState4_12DD
@at1:
    lda #$02
    sta OBJ_STATE,x
    rts

; @original RestThenState4_12DE 71:CB92
; WHAT IT DOES: With OBJ_WORK_F run out: reloads it with 160 and goes to state 4.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
RestThenState4_12DE:
.a8
.i8
    lda OBJ_WORK_F,x
    bne @at0
    lda #$A0
    sta OBJ_WORK_F,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at0:
    dec OBJ_WORK_F,x
    rts

; @original WalkThenCheckNear12DE 71:CBA9
; WHAT IT DOES: Walks; every fourth count faces the player and from 112 dots goes to state 2, else goes on into RestThenState4_12DE.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
WalkThenCheckNear12DE:
.a8
.i8
    CALL WalkByTable12DE
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs @at1
@at0:
    bra RestThenState4_12DE
@at1:
    lda #$02
    sta OBJ_STATE,x
    rts

; @original LoadAimFromAbove12DE 71:CEB6
; WHAT IT DOES: Loads, steps by slot $10's facing and aims 20 above the player.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc bytes LoadAimFromAbove12DESteps 71:CEEA 2
LoadAimFromAbove12DE:
.a8
.i8
    lda OBJ_STATE,x
    bne FallThenBurst12DE
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT+16
    phx
    txa
    asl a
    tax
    lda LoadAimFromAbove12DESteps,y
    sta OBJ_VX+1,x
    lda #$E0
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    rep #$20
    .a16
    stz <zTemp08
    lda #$0014
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
    pha
    rep #$20
    .a16
    lda #$0600
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    rts

; @original FallThenBurst12DE 71:CEEC
; WHAT IT DOES: Plays the list at $CF0D and moves; from Y $C0 starts the eight and is cleared.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
; @disc bytes Frames12DE_70D 71:CF0D 18
FallThenBurst12DE:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames12DE_70D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$C0
    bcc @at0
    CALL StartEightAtBE_12DE
    CALL VecClearObject
@at0:
    rts

; @original LoadRandomPiece161B 70:B741
; WHAT IT DOES: Loads a piece with its frame and a speed from the table.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 14
; @disc bytes LoadRandomPiece161BSpeeds 70:B773 32
LoadRandomPiece161B:
.a8
.i8
    lda OBJ_STATE,x
    bne FallUnlimitedThenClear161B
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$03
    clc
    adc #$13
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadRandomPiece161BSpeeds,y
    sta OBJ_VX,x
    lda LoadRandomPiece161BSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original FallUnlimitedThenClear161B 70:B793
; WHAT IT DOES: Cleared once below the screen; else falls without limit and moves.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallUnlimitedThenClear161B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    bmi @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original LoadLeapByDistance161C 70:BA19
; WHAT IT DOES: Loads, steps up and leaps with an X speed by the distance, towards the player.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadLeapByDistance161CSpeeds 70:BA54 16
LoadLeapByDistance161C:
.a8
.i8
    lda OBJ_STATE,x
    bne ListFall24_161C
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadLeapByDistance161CSpeeds,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original ListFall24_161C 70:BA64
; WHAT IT DOES: Plays the list at $B867, falls and moves.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames161C_067 70:B867 10
ListFall24_161C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames161C_067)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$0024
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocity

; @original LoadHopScatter161C 70:BDF2
; WHAT IT DOES: Loads, steps up and out by facing, then a random X speed and a hop.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadHopScatter161CSteps 70:BE2C 18
; @disc bytes LoadHopScatter161CSpeeds 70:BE2E 16
LoadHopScatter161C:
.a8
.i8
    lda OBJ_STATE,x
    bne ListFallMove161C
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    lda LoadHopScatter161CSteps,y
    sta OBJ_VX+1,x
    lda #$F0
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    CALL VecNextRandom
    and #$07
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadHopScatter161CSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    txa
    asl a
    tay
    lda #$FB
    sta OBJ_VY+1,y
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original ListFallMove161C 70:BE3E
; WHAT IT DOES: Plays the list at $BE5D, falls and moves.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames161C_65D 70:BE5D 18
ListFallMove161C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames161C_65D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda OBJ_VY,y
    adc #$001A
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocity

; @original LoadBySlot161D 71:C47B
; WHAT IT DOES: Loads and takes a heading by slot and facing, then HomeUntilCount161D.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadBySlot161DHeadings 71:C4A0 5
; @disc bytes LoadBySlot161DTurns 71:C4A3 2
LoadBySlot161D:
.a8
.i8
    lda OBJ_STATE,x
    bne HomeUntilCount161D
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$12
    tay
    lda LoadBySlot161DHeadings,y
    ldy OBJ_FACING_LEFT,x
    clc
    adc LoadBySlot161DTurns,y
    sta OBJ_WORK_D,x
    lda #$02
    sta OBJ_WORK_E,x
    lda #$F0
    sta OBJ_WORK_G,x
    rts

; @original HomeUntilCount161D 71:C4A5
; WHAT IT DOES: Flies on its heading, speeding up, turning to the player every other frame; becomes kind $9C after OBJ_WORK_G.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames161D_4FE 71:C4FE 10
HomeUntilCount161D:
.a8
.i8
    dec OBJ_WORK_G,x
    beq @at0
    rep #$20
    .a16
    lda #.loword(Frames161D_4FE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_F,x
    clc
    adc #$10
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc #$00
    sta OBJ_WORK_E,x
    lda OBJ_WORK_G,x
    and #$01
    bne @at1
    CALL VecAngleToPlayer
    sta <zTemp02
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
@at1:
    rts
@at0:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original LoadSoundByArg18DC 70:BE4B
; WHAT IT DOES: Loads with sound $4B and a delay by argument, then HoldThenFlicker18DC.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 16
; @disc bytes LoadSoundByArg18DCDelays 70:BE6C 2
LoadSoundByArg18DC:
.a8
.i8
    lda OBJ_STATE,x
    bne HoldThenFlicker18DC
    CALL VecLoadObjectRecord
    lda #$4B
    CALL VecSoundCommand
    lda #$41
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    ldy OBJ_START_ARG,x
    lda LoadSoundByArg18DCDelays,y
    sta OBJ_WORK_D,x
    rts

; @original HoldThenFlicker18DC 70:BE6E
; WHAT IT DOES: Waits OBJ_WORK_D, then plays the list at $BE8B and is cleared.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames18DC_68B 70:BE8B 24
HoldThenFlicker18DC:
.a8
.i8
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    rts
@at0:
    stz OBJ_SPRITE_ATTR,x
    rep #$20
    .a16
    lda #.loword(Frames18DC_68B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @original LoadAngleByArg18DC 70:BEA2
; WHAT IT DOES: Loads, steps by facing and takes a heading by facing and argument.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadAngleByArg18DCSteps 70:BED4 10
; @disc bytes LoadAngleByArg18DCHeadings 70:BED6 8
LoadAngleByArg18DC:
.a8
.i8
    lda OBJ_STATE,x
    bne ListMoveChannel18DC
    CALL VecLoadObjectRecord
    ldy OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    lda LoadAngleByArg18DCSteps,y
    sta OBJ_VX+1,x
    lda #$04
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda #$0700
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc OBJ_START_ARG,x
    tay
    lda LoadAngleByArg18DCHeadings,y
    CALL VecSetVelocityFromAngle
    rts

; @original ListMoveChannel18DC 70:BEDE
; WHAT IT DOES: Plays the list at $BEFF, moves and starts list channel 5 by its frame.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames18DC_6FF 70:BEFF 18
ListMoveChannel18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames18DC_6FF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_FRAME,x
    sec
    sbc #$6B
    lsr a
    lsr a
    clc
    adc #$88
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    rts

; @original LoadRandomUp18DC 70:BF94
; WHAT IT DOES: Loads, steps at random, then a random X speed by facing, falling fast.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes LoadRandomUp18DCSpeeds 70:BFD5 16
LoadRandomUp18DC:
.a8
.i8
    lda OBJ_STATE,x
    bne ListMoveSlowing18DC
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$3F
    sec
    sbc #$20
    phx
    txa
    asl a
    tax
    sta OBJ_VX+1,x
    lda #$E0
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    and #$03
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadRandomUp18DCSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$0C
    sta OBJ_VY+1,x
    plx
    rts

; @original ListMoveSlowing18DC 70:BFE5
; WHAT IT DOES: Plays the list at $C00A and is cleared at its end; moves, losing 1 of the Y speed a frame.
; HOW: The calls in turn. Converted: a word the original handles in two halves is one 16-bit access with the slot doubled in Y (or in X, saved) once, a half used alone a byte access to that byte; a pointer or speed pair in zero page one 16-bit store (A, N, Z not reproduced: no later instruction reads them); lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc bytes Frames18DD_00A 71:C00A 14
ListMoveSlowing18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames18DD_00A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    sec
    lda OBJ_VY,y
    sbc #$0100
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
