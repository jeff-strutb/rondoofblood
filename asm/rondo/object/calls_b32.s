; @routine 072B:081 ThrownPiece072B
; @run 70:B081
; WHAT IT DOES: Placed at the slot OBJ_WORK_D names, thrown at random, then given a random course.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ThrownPiece072BDrifts = $B0E1 ; vx, four
ThrownPiece072BRises = $B0E9 ; vy, four
ThrownPiece072B:
    ldy a:OBJ_WORK_D,x
    jsr VecCopyObjectPlaceBack
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$10
    sta a:OBJ_VX_HI,x
    jsr VecNextRandom
    and #$1F
    sec
    sbc #$18
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr VecNextRandom
    and #$03
    inc a
    sta a:OBJ_WORK_E,x
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:ThrownPiece072BDrifts+1,y
    sta a:OBJ_VX_HI,x
    lda a:ThrownPiece072BDrifts,y
    sta a:OBJ_VX_LO,x
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:ThrownPiece072BRises+1,y
    sta a:OBJ_VY_HI,x
    lda a:ThrownPiece072BRises,y
    sta a:OBJ_VY_LO,x
    stz a:OBJ_ANIM_STEP,x
    stz a:OBJ_ANIM_TIMER,x
    lda a:OBJ_LOOP_FLAGS,x
    ora #$02
    sta a:OBJ_LOOP_FLAGS,x
    inc a:OBJ_STATE,x
    rts

; @routine 088C:3FB RiderOfSlot0_088C
; @run 70:BBFB
; WHAT IT DOES: Frame by the start argument; for 4 it rides slot 0, lit near the middle, until struck or the screen ends.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
RiderOfSlot0_088C:
    lda a:OBJ_STATE,x
    bne RiderOfSlot0_088C_at0
    jsr VecLoadObjectRecord
    lda a:OBJ_START_ARG,x
    sta a:OBJ_FRAME,x
RiderOfSlot0_088C_at0:
    lda a:OBJ_START_ARG,x
    cmp #$04
    bne RiderOfSlot0_088C_at1
    lda a:HitAttackFlags
    dec a
    beq RiderOfSlot0_088C_at2
    lda a:OBJ_Y_LO
    sta a:OBJ_Y_LO,x
    lda a:OBJ_X_LO
    sta a:OBJ_X_LO,x
    cmp #$90
    bcs RiderOfSlot0_088C_at3
    cmp #$70
    bcc RiderOfSlot0_088C_at3
    lda #$04
    sta a:OBJ_FRAME,x
    bra RiderOfSlot0_088C_at1
RiderOfSlot0_088C_at3:
    stz a:OBJ_FRAME,x
RiderOfSlot0_088C_at1:
    lda z:zField83
    beq RiderOfSlot0_088C_at4
RiderOfSlot0_088C_at2:
    jmp VecClearObject
RiderOfSlot0_088C_at4:
    rts

; @routine 0EBB:1EB LiftWhenRoute0EBB
; @run 70:B1EB
; WHAT IT DOES: Waits for the route to be set, then (sound $C8) sinks $20 counts and goes.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LiftWhenRoute0EBB:
    lda a:OBJ_STATE,x
    bne LiftWhenRoute0EBB_at0
    jsr VecLoadObjectRecord
    lda #$14
    sta a:StageVramBuffer+2
    lda #$20
    sta a:OBJ_WORK_D,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
    lda #$05
    sta a:OBJ_FRAME,x
    lda #$88
    sta a:OBJ_SPRITE_ATTR,x
LiftWhenRoute0EBB_at2:
    rts
LiftWhenRoute0EBB_at0:
    dec a
    bne LiftWhenRoute0EBB_at1
    lda z:zField8C
    beq LiftWhenRoute0EBB_at2
    lda #$C8
    jsr VecSoundCommand
    inc a:OBJ_STATE,x
    rts
LiftWhenRoute0EBB_at1:
    inc a:OBJ_Y_LO,x
    inc a:OBJ_Y_LO,x
    dec a:OBJ_WORK_D,x
    bpl LiftWhenRoute0EBB_at2
    jmp VecClearObject

; @routine 0EBC:5A9 NoteBellPositions0EBC
; @run 70:BDA9
; WHAT IT DOES: Notes (OBJ_WORK_K of slots $11 and $13) when it passes under the places they stand for.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
NoteBellPositions0EBCStepB22B = $B22B ; a routine of this overlay
NoteBellPositions0EBC:
    jsr NoteBellPositions0EBCStepB22B
    lda z:zGameSubMode
    cmp #$04
    beq NoteBellPositions0EBC-1
    lda a:OBJ_Y_LO
    dec a
    beq NoteBellPositions0EBC-1
    lda a:OBJ_Y_HI
    bne NoteBellPositions0EBC-1
    lda a:OBJ_WORK_K+$11
    bne NoteBellPositions0EBC_at0
    lda a:OBJ_X_HI,x
    ora a:OBJ_Y_HI,x
    bne NoteBellPositions0EBC_at0
    lda a:OBJ_X_LO,x
    cmp #$68
    bcc NoteBellPositions0EBC_at0
    cmp #$70
    bcs NoteBellPositions0EBC_at0
    inc a:OBJ_WORK_K+$11
NoteBellPositions0EBC_at0:
    lda a:OBJ_KIND+$13
    lda a:OBJ_WORK_K+$13
    bne NoteBellPositions0EBC_at1
    lda a:OBJ_X_HI,x
    ora a:OBJ_Y_HI,x
    bne NoteBellPositions0EBC_at1
    lda a:OBJ_X_HI+$13
    bne NoteBellPositions0EBC_at1
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO+$13
    clc
    adc #$08
    cmp #$10
    bcs NoteBellPositions0EBC_at1
    inc a:OBJ_WORK_K+$13
NoteBellPositions0EBC_at1:
    rts

; @routine 0F6D:4B6 ShardUpThenRest0F6D
; @run 71:C4B6
; WHAT IT DOES: A shard thrown up at one of four speeds; falling fast, becomes kind $83.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ShardUpThenRest0F6DRises = $C513 ; vy, four
ShardUpThenRest0F6DDrifts = $C51B ; vx, four
ShardUpThenRest0F6D:
    lda a:OBJ_STATE,x
    bne ShardUpThenRest0F6D_at0
    jsr VecLoadObjectRecord
    lda #$F0
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:ShardUpThenRest0F6DRises,y
    sta a:OBJ_VY_LO,x
    lda a:ShardUpThenRest0F6DRises+1,y
    sta a:OBJ_VY_HI,x
    lda a:ShardUpThenRest0F6DDrifts,y
    sta a:OBJ_VX_LO,x
    lda a:ShardUpThenRest0F6DDrifts+1,y
    sta a:OBJ_VX_HI,x
    lda #$04
    sta a:OBJ_FRAME,x
    rts
ShardUpThenRest0F6D_at0:
    jsr VecApplyVelocityX
    jsr VecApplyVelocityY
    jsr VecApplyGravity
    lda a:OBJ_VY_HI,x
    bmi ShardUpThenRest0F6D_at1
    beq ShardUpThenRest0F6D_at1
    lda #$83
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_LO,x
    stz a:OBJ_VY_HI,x
ShardUpThenRest0F6D_at1:
    rts

; @routine 101C:580 FlyUntilHit101C
; @run 70:BD80
; WHAT IT DOES: Flies; hit by the player, speeds off by the offset from slot 0 (state on) or, struck, falls back (state 3).
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyUntilHit101CSpeeds = $BD7C ; vx by facing
FlyUntilHit101C:
    jsr VecApplyVelocityX
    lda a:OBJ_HIT_STATUS,x
    and #$80
    bne FlyUntilHit101C_at0
    lda a:OBJ_HIT_TAKEN,x
    beq FlyUntilHit101C_at1
    lda a:OBJ_X_LO,x
    sec
    sbc a:OBJ_X_LO
    sta a:OBJ_VX_HI,x
    lda a:OBJ_Y_LO,x
    sec
    sbc a:OBJ_Y_LO
    sta a:OBJ_VY_HI,x
    stz a:OBJ_HITBOX_ON,x
    lda #$20
    sta a:OBJ_WORK_D,x
    lda a:OBJ_SPRITE_ATTR,x
    ora #$10
    sta a:OBJ_SPRITE_ATTR,x
    inc a:OBJ_STATE,x
    rts
FlyUntilHit101C_at0:
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:FlyUntilHit101CSpeeds+1,y
    sta a:OBJ_VX_HI,x
    lda a:FlyUntilHit101CSpeeds,y
    sta a:OBJ_VX_LO,x
    stz a:OBJ_HITBOX_ON,x
    stz a:OBJ_VY_HI,x
    stz a:OBJ_VY_LO,x
    lda a:OBJ_SPRITE_ATTR,x
    ora #$10
    sta a:OBJ_SPRITE_ATTR,x
    lda #$03
    sta a:OBJ_STATE,x
FlyUntilHit101C_at1:
    rts

; @routine 12DA:66E SpewAndSettle12DA
; @run 70:AE6E
; WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SpewAndSettle12DASteps = $AECE ; vx and vy, eight of two
SpewAndSettle12DA:
    lda a:OBJ_STATE,x
    bne SpewAndSettle12DA_at0
    jsr VecLoadObjectRecord
    rts
SpewAndSettle12DA_at0:
    lda a:OBJ_WORK_D,x
    and #$07
    asl a
    tay
    lda a:SpewAndSettle12DASteps,y
    sta a:OBJ_VX_HI,x
    lda a:SpewAndSettle12DASteps+1,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    inc a:OBJ_WORK_D,x
    jsr VecFindFreeSlotFrom30
    bcc SpewAndSettle12DA_at1
    lda #$9A
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_WORK_D,y
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_E,y
    bra SpewAndSettle12DA_at0
SpewAndSettle12DA_at1:
    lda #$88
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    lda #$0C
    sec
    sbc a:ScrollXLo
    sta a:OBJ_X_LO,x
    lda #$02
    sbc a:ScrollXHiScreen
    sta a:OBJ_X_HI,x
    lda #$A8
    sta a:OBJ_Y_LO,x
    rts

; @routine 161B:5A7 DripSpawner161B
; @run 70:B5A7
; WHAT IT DOES: On screen, drips kind $32 objects into slots $1C-$1F at random intervals.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DripSpawner161B:
    lda a:OBJ_STATE,x
    bne DripSpawner161B_at0
    jsr VecLoadObjectRecord
    jsr VecNextRandom
    and #$3F
    clc
    adc #$40
    sta a:OBJ_WORK_E,x
    rts
DripSpawner161B_at0:
    lda a:OBJ_Y_HI,x
    bne DripSpawner161B_at1
    lda a:OBJ_WORK_D,x
    ora a:OBJ_WORK_E,x
    beq DripSpawner161B_at2
    lda a:OBJ_WORK_E,x
    sec
    sbc #$01
    sta a:OBJ_WORK_E,x
    lda a:OBJ_WORK_D,x
    sbc #$00
    sta a:OBJ_WORK_D,x
    rts
DripSpawner161B_at2:
    ldy #$1C
DripSpawner161B_at4:
    lda a:OBJ_KIND,y
    beq DripSpawner161B_at3
    iny
    cpy #$20
    bcc DripSpawner161B_at4
    jsr VecNextRandom
    and #$3F
    clc
    adc #$40
    sta a:OBJ_WORK_E,x
    rts
DripSpawner161B_at3:
    lda #$32
    jsr VecStartObjectAtPlace
    jsr VecNextRandom
    and #$3F
    sta a:OBJ_WORK_E,x
    lda #$01
    sta a:OBJ_WORK_D,x
DripSpawner161B_at1:
    rts
