; @routine 088B:4A3 AimAtPoint088B
; @run 70:B4A3
; @stop B4DD
; WHAT IT DOES: Speed 8 towards screen point ($80, $20), frame 8, substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
AimAtPoint088B:
    jsr SetTimersOf12To15
    lda #$80
    sec
    sbc a:OBJ_X_LO,x
    sta z:zTemp00
    lda #$00
    sbc a:OBJ_X_HI,x
    sta z:zTemp01
    lda #$20
    sec
    sbc a:OBJ_Y_LO,x
    sta z:zTemp02
    lda #$00
    sbc a:OBJ_Y_HI,x
    sta z:zTemp03
    jsr VecAngleFromDelta
    pha
    lda #$08
    sta z:zTemp01
    lda #$00
    sta z:zTemp00
    pla
    jsr VecSetVelocityFromAngle
    lda #$08
    sta a:OBJ_FRAME,x
    inc a:OBJ_SUBSTATE,x
    rts

; @routine 0B4C:689 ThrowOnCounts0B4C
; @run 70:BE89
; @stop BEC3
; WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
ThrowOnCounts0B4CCounts = $BEC3 ; counts that throw
ThrowOnCounts0B4CSpeeds = $BED3 ; vx_hi, vy_hi by entry
ThrowOnCounts0B4C:
    cly
ThrowOnCounts0B4C_at1:
    lda a:OBJ_WORK_D,x
    cmp a:ThrowOnCounts0B4CCounts,y
    beq ThrowOnCounts0B4C_at0
    iny
    cpy #$10
    bcc ThrowOnCounts0B4C_at1
    rts
ThrowOnCounts0B4C_at0:
    stx z:zRichterObject
    sty z:zHitSlot
    jsr VecFindFreeSlotFrom30
    bcc ThrowOnCounts0B4C_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    lda #$18
    jsr VecSoundCommand
    lda z:zHitSlot
    asl a
    tax
    lda a:ThrowOnCounts0B4CSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:ThrowOnCounts0B4CSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zRichterObject
ThrowOnCounts0B4C_at2:
    rts

; @routine 0CAC:075 AimUntilInWindow0CAC
; @run 70:B875
; @stop B8AB
; WHAT IT DOES: Plays its list flying to point ($80, $20); once in the window, OBJ_WORK_E 192 and substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
AimUntilInWindow0CAC:
    lda #$AB
    sta z:zTemp10
    lda #$B8
    sta z:zTemp11
    jsr VecStepObjectFrames
    stz z:zTemp09
    lda #$80
    sta z:zTemp08
    stz z:zTemp0B
    lda #$20
    sta z:zTemp0A
    jsr VecAngleToPoint
    pha
    stz z:zTemp00
    lda #$01
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    jsr InWindow0CAC
    bcc AimUntilInWindow0CAC_at0
    lda #$C0
    sta a:OBJ_WORK_E,x
    inc a:OBJ_SUBSTATE,x
AimUntilInWindow0CAC_at0:
    rts

; @routine 0E0C:347 FallShedding0E0C
; @run 70:BB47
; @stop BB81
; WHAT IT DOES: Every fourth frame plays its list and falls; every eighth sheds a kind $9C piece; cleared after OBJ_WORK_E frames.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
FallShedding0E0C:
    dec a:OBJ_WORK_E,x
    bne FallShedding0E0C_at0
    jmp VecClearObject
FallShedding0E0C_at0:
    lda z:zWaveCounter
    and #$03
    bne FallShedding0E0C_at1
    lda #$72
    sta z:zTemp10
    lda #$B9
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr VecApplyGravity
    jsr VecApplyVelocityY
    lda z:zWaveCounter
    and #$07
    bne FallShedding0E0C_at1
    jsr VecFindFreeSlotFrom30
    bcc FallShedding0E0C_at1
    lda #$9C
    jsr VecStartObjectAtPlace
    lda #$F0
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocityY
    sxy
FallShedding0E0C_at1:
    rts

; @routine 0EBB:3CD FallToPushLine0EBB
; @run 70:B3CD
; @stop B3E4
; WHAT IT DOES: Falls; from Y $9A the debris and the state on; pushes the player it hits.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (the debris keeps it). Exit: no caller reads a register after it.
FallToPushLine0EBB:
    jsr FallUpToSpeed7_0EBB
    jsr VecApplyVelocityY
    lda a:OBJ_Y_LO,x
    cmp #$9A
    bcc FallToPushLine0EBB_at0
    jsr DebrisBelow0EBB
    inc a:OBJ_STATE,x
FallToPushLine0EBB_at0:
    jsr PushOnWhenHit0EBC
    rts

; @routine 0EBD:173 HitCheckThenByState0EBD
; @run 71:C173
; @stop C18B
; WHAT IT DOES: The hit check, then the state's handler.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
HitCheckThenByState0EBDStates = $C18B ; handler by state
HitCheckThenByState0EBD:
    jsr HitBecomesKind38_0EBD
    lda a:OBJ_STATE,x
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:HitCheckThenByState0EBDStates,y
    sta z:zTemp00
    lda a:HitCheckThenByState0EBDStates+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0EBE:087 ChooseActByDistance0EBE
; @run 71:C887
; @stop C8AD
; WHAT IT DOES: A weak hit chooses 2; else by the distance along X in steps of 16, the table's handler.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ChooseActByDistance0EBEActs = $C8AD ; act by distance
ChooseActByDistance0EBEHandlers = $C8BD ; handler by act
ChooseActByDistance0EBE:
    lda a:OBJ_HIT_TAKEN,x
    beq ChooseActByDistance0EBE_at0
    cmp #$05
    bcs ChooseActByDistance0EBE_at0
    jmp ChooseByDistanceAndFacing0EBE+$1D
ChooseActByDistance0EBE_at0:
    jsr VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda a:ChooseActByDistance0EBEActs,y
    asl a
    tay
    lda a:ChooseActByDistance0EBEHandlers,y
    sta z:zTemp00
    lda a:ChooseActByDistance0EBEHandlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0F6D:2F5 MoveFallLand0F6D
; @run 71:C2F5
; @stop C316
; WHAT IT DOES: Moves, speeds the fall by $20 and stops on a landing.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the caller holds it (the landing test takes it). Exit: C on landing, as StopOnLandingNoMove leaves it.
MoveFallLand0F6D:
    lda #$04
    sta z:zProduct1
    jsr VecApplyVelocity
    stz a:WorkByteA
    stz a:WorkByteB
    lda #$20
    clc
    adc a:OBJ_VY_LO,x
    sta a:OBJ_VY_LO,x
    lda #$00
    adc a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,x
    jmp VecStopOnLandingNoMove

; @routine 101B:5AB LandInTwoSteps101B
; @run 70:B5AB
; WHAT IT DOES: Lands with list row 10, then plays row 14 and restarts into state 2.
; HOW: The calls in turn; runs into StopOnLandingThenStep101B.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
LandInTwoSteps101B:
    lda a:OBJ_SUBSTATE,x
    bne PlayRow14ThenRestart101B
    ldy #$0A
    jsr ListByRowThenBox101C

; @routine 101B:5B5 StopOnLandingThenStep101B
; @run 70:B5B5
; WHAT IT DOES: Stops on landing; once landed counts OBJ_SUBSTATE on and restarts the list.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object; Y and C as the caller left them (the landing test takes them). Exit: as the landing test.
StopOnLandingThenStep101B:
    lda #$04
    jsr VecStopOnLanding
    bcc StopOnLandingThenStep101B_at0
    inc a:OBJ_SUBSTATE,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
StopOnLandingThenStep101B_at0:
    rts

; @routine 101B:5C6 PlayRow14ThenRestart101B
; @run 70:B5C6
; WHAT IT DOES: Plays list row 14; at its end restarts into state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
PlayRow14ThenRestart101B:
    ldy #$0E
    jsr ListByRowThenBox101C
    bne StopOnLandingThenStep101B_at0
    jmp RestartIntoStateTwo101B

; @routine 101B:7CC LandThenRestart101B
; @run 70:B7CC
; @stop B7D8
; WHAT IT DOES: Row 12 of the lists until it lands, then goes on into RestartIntoStateTwo101B.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the landing test or the restart.
LandThenRestart101B:
    ldy #$0C
    jsr ListByRowThenBox101C
    lda #$04
    jsr VecStopOnLanding
    bcc RestartIntoStateTwo101B+$14

; @routine 101D:37B SpillThenClear101D
; @run 71:C37B
; @stop C3B4
; WHAT IT DOES: Every 16 frames throws a kind $9C piece at random; cleared after OBJ_WORK_D frames.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
SpillThenClear101D:
    lda #$10
    sta a:OBJ_SPRITE_ATTR,x
    dec a:OBJ_WORK_D,x
    bne SpillThenClear101D_at0
    jmp VecClearObject
SpillThenClear101D_at0:
    lda z:zWaveCounter
    and #$0F
    bne SpillThenClear101D_at1
    jsr VecFindFreeSlotFrom30
    bcc SpillThenClear101D_at1
    lda #$9C
    jsr VecStartObjectAtPlace
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$08
    sta a:OBJ_VX_HI,y
    jsr VecNextRandom
    and #$0F
    sec
    sbc #$10
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
SpillThenClear101D_at1:
    rts

; @routine 101E:2DB BobWhileList101E
; @run 71:CADB
; @stop CB01
; WHAT IT DOES: Plays the list at $CB01, bobbing from its step 11; at its end state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
BobWhileList101E:
    lda a:OBJ_ANIM_STEP,x
    cmp #$0B
    bcc BobWhileList101E_at0
    stz a:OBJ_WORK_M,x
    jsr SteerAndBob101E
BobWhileList101E_at0:
    lda #$01
    sta z:zTemp10
    lda #$CB
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne BobWhileList101E_at1
    stz a:OBJ_WORK_M,x
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
BobWhileList101E_at1:
    rts

; @routine 101F:6F7 RearmWhenAllStarted101F
; @run 71:D6F7
; @stop D721
; WHAT IT DOES: Every 192 frames, once it has none, starts pieces in the next three slots.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
RearmWhenAllStarted101F:
    lda a:OBJ_STATE,x
    bne RearmWhenAllStarted101F_at0
    jsr VecLoadObjectRecord
    lda #$C0
    sta a:OBJ_WORK_D,x
    rts
RearmWhenAllStarted101F_at0:
    lda a:OBJ_WORK_D,x
    bne RearmWhenAllStarted101F_at1
    stz z:zTemp00
    bsr StartInNextThree101F
    lda z:zTemp00
    beq RearmWhenAllStarted101F_at1
    lda #$C0
    sta a:OBJ_WORK_D,x
    rts
RearmWhenAllStarted101F_at1:
    lda a:OBJ_WORK_D,x
    beq RearmWhenAllStarted101F_at2
    dec a:OBJ_WORK_D,x
RearmWhenAllStarted101F_at2:
    rts

; @routine 117B:3C0 CopyRowsThenClear117B
; @run 70:B3C0
; @stop B3DC
; WHAT IT DOES: Copies $B3EC-$B4DB to $7D10 and is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
CopyRowsThenClear117BSource = $B3DC ; page copied from its byte 16
CopyRowsThenClear117B:
    lda #$00
    sta z:zTemp00
    lda #$7D
    sta z:zTemp01
    lda #$DC
    sta z:zTemp08
    lda #$B3
    sta z:zTemp09
    ldy #$10
CopyRowsThenClear117B_at0:
    lda (zTemp08),y
    sta (zTemp00),y
    iny
    bne CopyRowsThenClear117B_at0
    jmp VecClearObject

; @routine 117D:799 ThrowOnCounts117D
; @run 71:C799
; @stop C7D3
; WHAT IT DOES: When OBJ_WORK_D is one of a table's counts, throws a piece with that entry's speeds and sounds.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
ThrowOnCounts117DCounts = $C7D3 ; counts that throw
ThrowOnCounts117DSpeeds = $C7DB ; vx_hi, vy_hi by entry
ThrowOnCounts117D:
    cly
ThrowOnCounts117D_at1:
    lda a:OBJ_WORK_D,x
    cmp a:ThrowOnCounts117DCounts,y
    beq ThrowOnCounts117D_at0
    iny
    cpy #$08
    bcc ThrowOnCounts117D_at1
    rts
ThrowOnCounts117D_at0:
    stx z:zRichterObject
    sty z:zHitSlot
    jsr VecFindFreeSlotFrom30
    bcc ThrowOnCounts117D_at2
    lda #$9C
    jsr VecStartObjectAtPlace
    lda #$15
    jsr VecSoundCommand
    lda z:zHitSlot
    asl a
    tax
    lda a:ThrowOnCounts117DSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:ThrowOnCounts117DSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zRichterObject
ThrowOnCounts117D_at2:
    rts

; @routine 12DB:6D1 DripThenAim12DB
; @run 70:B6D1
; @stop B70B
; WHAT IT DOES: Plays the list at $B682, rasters and drips; on its count aims at point ($80, $70) and substate on.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
DripThenAim12DB:
    lda #$82
    sta z:zTemp10
    lda #$B6
    sta z:zTemp11
    jsr VecStepObjectFrames
    jsr RasterWhenLow12DB
    jsr DripWhenLow12DB
    dec a:OBJ_WORK_E,x
    bne DripThenAim12DB_at0
    lda #$00
    sta z:zTemp09
    lda #$80
    sta z:zTemp08
    lda #$00
    sta z:zTemp0B
    lda #$70
    sta z:zTemp0A
    jsr VecAngleToPoint
    pha
    lda #$80
    sta z:zTemp00
    lda #$02
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    inc a:OBJ_SUBSTATE,x
DripThenAim12DB_at0:
    rts

; @routine 12DB:7DF ThrowOnCounts12DB
; @run 70:B7DF
; @stop B816
; WHAT IT DOES: When OBJ_WORK_F's low six bits are one of a table's counts, throws a kind $9E piece with that entry's speeds.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: X the object; Y and C, which the caller's landing test takes.
ThrowOnCounts12DBCounts = $B816 ; counts that throw
ThrowOnCounts12DBSpeeds = $B81E ; vx_hi, vy_hi by entry
ThrowOnCounts12DB:
    cly
ThrowOnCounts12DB_at1:
    lda a:OBJ_WORK_F,x
    and #$3F
    cmp a:ThrowOnCounts12DBCounts,y
    beq ThrowOnCounts12DB_at0
    iny
    cpy #$08
    bcc ThrowOnCounts12DB_at1
    rts
ThrowOnCounts12DB_at0:
    stx z:zRichterObject
    sty z:zHitSlot
    jsr VecFindFreeSlotFrom30
    bcc ThrowOnCounts12DB_at2
    lda #$9E
    jsr VecStartObjectAtPlace
    lda z:zHitSlot
    asl a
    tax
    lda a:ThrowOnCounts12DBSpeeds,x
    sta a:OBJ_VX_HI,y
    lda a:ThrowOnCounts12DBSpeeds+1,x
    sta a:OBJ_VY_HI,y
    sxy
    jsr VecApplyVelocity
    sxy
    ldx z:zRichterObject
ThrowOnCounts12DB_at2:
    rts

; @routine 12DD:74C CarryThenByState12DD
; @run 71:C74C
; @stop C761
; WHAT IT DOES: Carries the player, then the state's handler.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
CarryThenByState12DDStates = $C761 ; handler by state
CarryThenByState12DD:
    jsr PlatformCarry12DD
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:CarryThenByState12DDStates,y
    sta z:zTemp00
    lda a:CarryThenByState12DDStates+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 13FD:39D MoveTurningToSlot0_13FD
; @run 71:C39D
; @stop C3D5
; WHAT IT DOES: Moves at its angle and turns it by up to 8 towards the point above slot 0.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
MoveTurningToSlot0_13FD:
    lda #$C0
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    lda a:OBJ_WORK_J,x
    jsr VecSetVelocityFromAngle
    jsr VecApplyVelocity
    lda a:OBJ_X_LO
    sta z:zTemp08
    lda a:OBJ_X_HI
    sta z:zTemp09
    lda #$30
    sta z:zTemp0A
    stz z:zTemp0B
    jsr VecAngleToPoint
    sta z:zTemp02
    lda #$08
    sta z:zTemp00
    lda a:OBJ_WORK_J,x
    sta z:zTemp01
    jsr VecTurnAngleToward
    and #$F8
    sta a:OBJ_WORK_J,x
    rts

; @routine 161C:77D ChecksThenByState161C
; @run 70:BF7D
; @stop BF9B
; WHAT IT DOES: Counts, the hit checks, then the state's handler.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ChecksThenByState161CStates = $BF9B ; handler by state
ChecksThenByState161C:
    inc a:OBJ_WORK_E,x
    jsr HitCheckByState161C
    jsr StartByPlayerSide161D
    jsr HitStopToState5_161D
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:ChecksThenByState161CStates,y
    sta z:zTemp00
    lda a:ChecksThenByState161CStates+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 161E:53C FillFourColumns161E
; @run 71:CD3C
; @stop CD5A
; WHAT IT DOES: Four rows of four cells of tile word $0110 at the address by its argument.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
FillFourColumns161E:
    lda #$04
    sta z:zTemp00
    stz z:zTemp08
FillFourColumns161E_at1:
    jsr VramWriteByArg161E
    ldy #$04
FillFourColumns161E_at0:
    st1 #$10
    st2 #$01
    dey
    bne FillFourColumns161E_at0
    lda z:zTemp08
    clc
    adc #$40
    sta z:zTemp08
    dec z:zTemp00
    bne FillFourColumns161E_at1
    rts

; @routine 16CC:184 ListThenAimOnCount16CC
; @run 70:B984
; @stop B9BD
; WHAT IT DOES: Plays the list at $B901; on its count aims 64 above the player and takes substate 1 or 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ListThenAimOnCount16CC:
    lda #$01
    sta z:zTemp10
    lda #$B9
    sta z:zTemp11
    jsr VecStepObjectFrames
    dec a:OBJ_WORK_D,x
    bne ListThenAimOnCount16CC_at0
    stz z:zTemp08
    stz z:zTemp09
    lda #$40
    sta z:zTemp0A
    stz z:zTemp0B
    jsr VecAngleToPlayerOffset
    pha
    lda #$C0
    sta z:zTemp00
    lda #$04
    sta z:zTemp01
    pla
    jsr VecSetVelocityFromAngle
    lda #$60
    sta a:OBJ_WORK_D,x
    lda a:OBJ_WORK_L+16
    and #$01
    inc a
    sta a:OBJ_SUBSTATE,x
ListThenAimOnCount16CC_at0:
    rts
