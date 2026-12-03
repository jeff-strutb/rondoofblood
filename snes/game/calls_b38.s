; Object calls, calls_b38: asm/rondo/object/calls_b38.s converted for the SA-1 (23 routines).
.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.export AimAtPoint088B, ThrowOnCounts0B4C, AimUntilInWindow0CAC, FallShedding0E0C, FallToPushLine0EBB, HitCheckThenByState0EBD
.export ChooseActByDistance0EBE, MoveFallLand0F6D, LandInTwoSteps101B, StopOnLandingThenStep101B, PlayRow14ThenRestart101B, LandThenRestart101B
.export SpillThenClear101D, BobWhileList101E, RearmWhenAllStarted101F, CopyRowsThenClear117B, ThrowOnCounts117D, DripThenAim12DB
.export ThrowOnCounts12DB, CarryThenByState12DD, MoveTurningToSlot0_13FD, ChecksThenByState161C, ListThenAimOnCount16CC

.segment "CODE"
.a8
.i8

; @original AimAtPoint088B 70:B4A3
; WHAT IT DOES: Speed 8 towards screen point ($80, $20), frame 8, substate on.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
AimAtPoint088B:
.a8
.i8
    CALL SetTimersOf12To15
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sec
    sbc OBJ_X,y
    sta <zTemp00
    lda #$0020
    sec
    sbc OBJ_Y,y
    sta <zTemp02
    sep #$20
    .a8
    CALL VecAngleFromDelta
    pha
    rep #$20
    .a16
    lda #$0800
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$08
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original ThrowOnCounts0B4C 70:BE89
; WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
; @disc load scene 5 0 43 45
; @disc bytes ThrowOnCounts0B4CCounts 70:BEC3 48
; @disc bytes ThrowOnCounts0B4CSpeeds 70:BED3 32
ThrowOnCounts0B4C:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_D,x
    cmp ThrowOnCounts0B4CCounts,y
    beq @at0
    iny
    cpy #$10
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
    lda ThrowOnCounts0B4CSpeeds,x
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    ply
    lda ThrowOnCounts0B4CSpeeds+1,x
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at2:
    rts

; @original AimUntilInWindow0CAC 70:B875
; WHAT IT DOES: Plays its list flying to point ($80, $20); once in the window, OBJ_WORK_E 192 and substate on.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 49 51
; @disc bytes Frames0CAC_0AB 70:B8AB 10
AimUntilInWindow0CAC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames0CAC_0AB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$0080
    sta <zTemp08
    lda #$0020
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    CALL InWindow0CAC
    bcc @at0
    lda #$C0
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FallShedding0E0C 70:BB47
; WHAT IT DOES: Every fourth frame plays its list and falls; every eighth sheds a kind $9C piece; cleared after OBJ_WORK_E frames.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes Frames0E0C_172 70:B972 22
FallShedding0E0C:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda <zWaveCounter
    and #$03
    bne @at1
    rep #$20
    .a16
    lda #.loword(Frames0E0C_172)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    lda <zWaveCounter
    and #$07
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$F0
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocityY
    SXY_KEEP
@at1:
    rts

; @original FallToPushLine0EBB 70:B3CD
; WHAT IT DOES: Falls; from Y $9A the debris and the state on; pushes the player it hits.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; routines of other files by CALL/JUMP.
; Entry: X object, Y as the dispatch left it (the debris keeps it). Exit: no caller reads a register after it.
FallToPushLine0EBB:
.a8
.i8
    CALL FallUpToSpeed7_0EBB
    CALL VecApplyVelocityY
    phx
    txa
    asl a
    tax
    lda OBJ_Y,x
    plx
    cmp #$9A
    bcc @at0
    CALL DebrisBelow0EBB
    inc OBJ_STATE,x
@at0:
    CALL PushOnWhenHit0EBC
    rts

; @original HitCheckThenByState0EBD 71:C173
; WHAT IT DOES: The hit check, then the state's handler.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: no caller reads a register after it.
HitCheckThenByState0EBD:
.a8
.i8
    CALL HitBecomesKind38_0EBD
    lda OBJ_STATE,x
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HitCheckThenByState0EBDStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @original ChooseActByDistance0EBE 71:C887
; WHAT IT DOES: A weak hit chooses 2; else by the distance along X in steps of 16, the table's handler.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes ChooseActByDistance0EBEActs 71:C8AD 22
ChooseActByDistance0EBE:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$05
    bcs @at0
    JUMP ChooseByDistanceAndFacing0EBE_01D
@at0:
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda ChooseActByDistance0EBEActs,y
    asl a
    tay
    rep #$20
    .a16
    lda ChooseActByDistance0EBEHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @original MoveFallLand0F6D 71:C2F5
; WHAT IT DOES: Moves, speeds the fall by $20 and stops on a landing.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object, Y as the caller holds it (the landing test takes it). Exit: C on landing, as StopOnLandingNoMove leaves it.
MoveFallLand0F6D:
.a8
.i8
    lda #$04
    sta <zProduct1
    CALL VecApplyVelocity
    stz WorkByteA
    stz WorkByteB
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    clc
    lda #$0020
    adc OBJ_VY,x
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    JUMP VecStopOnLandingNoMove

; @original LandInTwoSteps101B 70:B5AB
; WHAT IT DOES: Lands with list row 10, then plays row 14 and restarts into state 2.
; HOW: The calls in turn; runs into StopOnLandingThenStep101B. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LandInTwoSteps101B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne PlayRow14ThenRestart101B
    ldy #$0A
    CALL ListByRowThenBox101C

; @original StopOnLandingThenStep101B 70:B5B5
; WHAT IT DOES: Stops on landing; once landed counts OBJ_SUBSTATE on and restarts the list.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object; Y and C as the caller left them (the landing test takes them). Exit: as the landing test.
StopOnLandingThenStep101B:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc StopOnLandingThenStep101B_at0
    inc OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
StopOnLandingThenStep101B_at0:
    rts

; @original PlayRow14ThenRestart101B 70:B5C6
; WHAT IT DOES: Plays list row 14; at its end restarts into state 2.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
PlayRow14ThenRestart101B:
.a8
.i8
    ldy #$0E
    CALL ListByRowThenBox101C
    bne StopOnLandingThenStep101B_at0
    JUMP RestartIntoStateTwo101B

; @original LandThenRestart101B 70:B7CC
; WHAT IT DOES: Row 12 of the lists until it lands, then goes on into RestartIntoStateTwo101B.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: as the landing test or the restart.
LandThenRestart101B:
.a8
.i8
    ldy #$0C
    CALL ListByRowThenBox101C
    lda #$04
    CALL VecStopOnLanding
    bcc @rts1
@rts1:
    rts

; @original SpillThenClear101D 71:C37B
; WHAT IT DOES: Every 16 frames throws a kind $9C piece at random; cleared after OBJ_WORK_D frames.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SpillThenClear101D:
.a8
.i8
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda <zWaveCounter
    and #$0F
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9C
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    ply
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$10
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
@at1:
    rts

; @original BobWhileList101E 71:CADB
; WHAT IT DOES: Plays the list at $CB01, bobbing from its step 11; at its end state 2.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 10
; @disc bytes Frames101E_301 71:CB01 32
BobWhileList101E:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$0B
    bcc @at0
    stz OBJ_WORK_M,x
    CALL SteerAndBob101E
@at0:
    rep #$20
    .a16
    lda #.loword(Frames101E_301)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    stz OBJ_WORK_M,x
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original RearmWhenAllStarted101F 71:D6F7
; WHAT IT DOES: Every 192 frames, once it has none, starts pieces in the next three slots.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
RearmWhenAllStarted101F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_WORK_D,x
    rts
@at0:
    lda OBJ_WORK_D,x
    bne @at1
    stz <zTemp00
    CALL StartInNextThree101F
    lda <zTemp00
    beq @at1
    lda #$C0
    sta OBJ_WORK_D,x
    rts
@at1:
    lda OBJ_WORK_D,x
    beq @at2
    dec OBJ_WORK_D,x
@at2:
    rts

; @original CopyRowsThenClear117B 70:B3C0
; WHAT IT DOES: Copies $B3EC-$B4DB to $7D10 and is cleared.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 11
; @disc bytes CopyRowsThenClear117BSource 70:B3DC 256
CopyRowsThenClear117B:
.a8
.i8
    phx                         ; the original copies through two zero-page pointers: the source is this file's table
    ldx #$10                    ; (from its byte 16) and the destination is the save work area in BW-RAM, beyond bank 0
@at0:
    lda CopyRowsThenClear117BSource,x
    sta f:SaveWorkArea,x        ; the original's $7D00 of bank $6A
    inx
    bne @at0
    plx
    JUMP VecClearObject

; @original ThrowOnCounts117D 71:C799
; WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
; @disc bytes ThrowOnCounts117DCounts 71:C7D3 24
; @disc bytes ThrowOnCounts117DSpeeds 71:C7DB 16
ThrowOnCounts117D:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_D,x
    cmp ThrowOnCounts117DCounts,y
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
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundCommand
    lda <zHitSlot
    asl a
    tax
    lda ThrowOnCounts117DSpeeds,x
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    ply
    lda ThrowOnCounts117DSpeeds+1,x
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at2:
    rts

; @original DripThenAim12DB 70:B6D1
; WHAT IT DOES: Plays the list at $B682, rasters and drips; on its count aims at point ($80, $70) and substate on.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 12
; @disc bytes Frames12DB_682 70:B682 6
DripThenAim12DB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames12DB_682)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL RasterWhenLow12DB
    CALL DripWhenLow12DB
    dec OBJ_WORK_E,x
    bne @at0
    rep #$20
    .a16
    lda #$0080
    sta <zTemp08
    lda #$0070
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    pha
    rep #$20
    .a16
    lda #$0280
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ThrowOnCounts12DB 70:B7DF
; WHAT IT DOES: When OBJ_WORK_F's low six bits are one of a table's counts, throws a kind $9E piece with that entry's speeds.
; HOW: The calls in turn. Converted: the velocity high bytes and OBJ_Y low the original uses alone are byte accesses by the doubled slot; lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
; @disc bytes ThrowOnCounts12DBCounts 70:B816 24
; @disc bytes ThrowOnCounts12DBSpeeds 70:B81E 16
ThrowOnCounts12DB:
.a8
.i8
    CLY_KEEP
@at1:
    lda OBJ_WORK_F,x
    and #$3F
    cmp ThrowOnCounts12DBCounts,y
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
    lda <zHitSlot
    asl a
    tax
    lda ThrowOnCounts12DBSpeeds,x
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    ply
    lda ThrowOnCounts12DBSpeeds+1,x
    pha
    phy
    tya
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zRichterObject
@at2:
    rts

; @original CarryThenByState12DD 71:C74C
; WHAT IT DOES: Carries the player, then the state's handler.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
CarryThenByState12DD:
.a8
.i8
    CALL PlatformCarry12DD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CarryThenByState12DDStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @original MoveTurningToSlot0_13FD 71:C39D
; WHAT IT DOES: Moves at its angle and turns it by up to 8 towards the point above slot 0.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
MoveTurningToSlot0_13FD:
.a8
.i8
    rep #$20
    .a16
    lda #$01C0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_J,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda OBJ_X
    sta <zTemp08
    lda #$0030
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPoint
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_J,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$F8
    sta OBJ_WORK_J,x
    rts

; @original ChecksThenByState161C 70:BF7D
; WHAT IT DOES: Counts, the hit checks, then the state's handler.
; HOW: The calls in turn. Converted: routines of other files by CALL/JUMP.
; 16-bit: the handler pointer is one 16-bit load/store; A, N, Z (the handler's high byte) are reproduced by lda zTemp01 before the jump.
; Entry: X object. Exit: no caller reads a register after it.
ChecksThenByState161C:
.a8
.i8
    inc OBJ_WORK_E,x
    CALL HitCheckByState161C
    CALL StartByPlayerSide161D
    CALL HitStopToState5_161D
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda ChecksThenByState161CStates,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01
    jmp (zTemp00)

; @original ListThenAimOnCount16CC 70:B984
; WHAT IT DOES: Plays the list at $B901; on its count aims 64 above the player and takes substate 1 or 2.
; HOW: The calls in turn. Converted: lists and tables read from the disc (@disc); routines of other files by CALL/JUMP.
; 16-bit: word quantities (zero-page pointers/points, slot and scroll words) are one 16-bit load/store/add in rep runs; flags the callers read are as the original left them (see the code).
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 82 84
; @disc bytes Frames16CC_101 70:B901 18
ListThenAimOnCount16CC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(Frames16CC_101)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at0
    rep #$20
    .a16
    stz <zTemp08
    lda #$0040
    sta <zTemp0A
    sep #$20
    .a8
    CALL VecAngleToPlayerOffset
    pha
    rep #$20
    .a16
    lda #$04C0
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$60
    sta OBJ_WORK_D,x
    lda OBJ_WORK_L+16
    and #$01
    inc a
    sta OBJ_SUBSTATE,x
@at0:
    rts

; Tables written from the disc (pointers to routines and lists of this file).
HitCheckThenByState0EBDStates:                    ; 71:C18B, 3 entries, written from the disc
    .addr NEAR_LoadSetBoxAndList0EBD
    .addr NEAR_ListThenWhenNear0EBD
    .addr NEAR_AmbushFromBehind0EBD
ChooseActByDistance0EBEHandlers:                    ; 71:C8BD, 3 entries, written from the disc
    .addr NEAR_ChooseByDistance0EBE
    .addr NEAR_ChooseByDistanceAndFacing0EBE
    .addr NEAR_ChooseActByDistance0EBEHandlerC901
CarryThenByState12DDStates:                    ; 71:C761, 4 entries, written from the disc
    .addr NEAR_LoadShotByArg12DD
    .addr NEAR_MoveSoundThenWait12DE
    .addr NEAR_CountThenSpeed12DE
    .addr NEAR_MoveX12DE_074
ChecksThenByState161CStates:                    ; 70:BF9B, 6 entries, written from the disc
    .addr NEAR_LoadThenSet161D_080
    .addr NEAR_WaitLevelWithPlayer161D
    .addr NEAR_CountDownThenState3_161D
    .addr NEAR_JumpByPhaseTable161D1DB
    .addr NEAR_JumpByPhaseTable161D366
    .addr NEAR_FallDroppingKind9C161D
