; @routine 0D52:5F0 CarrierByState0D52
; @run 6C:8DF0
; WHAT IT DOES: A carrier's frame, by its state (reached from the stage's program through bank 4).
; HOW: A jump through the table at $8E02 by OBJ_STATE.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierByState0D52Handlers = $8E02 ; a handler by state
CarrierByState0D52:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:CarrierByState0D52Handlers,y
    sta z:zTemp00
    lda a:CarrierByState0D52Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0D52:60E CarrierStart0D52
; @run 6C:8E0E
; WHAT IT DOES: Loads the carrier's record and sets it moving right at 8.
; HOW: LoadOwnRecord0D52, a store.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierStart0D52:
    jsr LoadOwnRecord0D52
    lda #$08
    sta a:OBJ_VX_HI,x
    rts

; @routine 0D52:617 LoadOwnRecord0D52
; @run 6C:8E17
; WHAT IT DOES: Loads the object's fields from this program's twelve-byte record for its kind and goes on a state.
; HOW: The record's address from the table at $AD92 by kind, each byte in turn; the fourth gives two nibbles.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierRecords0D52 = $AD92 ; a record's address by kind, from 1
LoadOwnRecord0D52:
    lda a:OBJ_KIND,x
    dec a
    asl a
    tay
    lda a:CarrierRecords0D52,y
    sta z:zTemp10
    lda a:CarrierRecords0D52+1,y
    sta z:zTemp11
    cly
    lda (zTemp10),y
    sta a:OBJ_WORK_C,x
    iny
    lda (zTemp10),y
    sta a:OBJ_WORK_B,x
    iny
    lda (zTemp10),y
    sta a:OBJ_HEALTH,x
    iny
    lda (zTemp10),y
    and #$0F
    sta a:OBJ_HITBOX_ON,x
    lda (zTemp10),y
    lsr a
    lsr a
    lsr a
    lsr a
    sta a:OBJ_WORK_A,x
    iny
    lda (zTemp10),y
    sta a:OBJ_HITBOX_HALF_W,x
    iny
    lda (zTemp10),y
    sta a:OBJ_HITBOX_HALF_H,x
    iny
    lda (zTemp10),y
    sta a:OBJ_SPRITE_SET,x
    iny
    lda (zTemp10),y
    sta a:OBJ_FRAME,x
    iny
    lda (zTemp10),y
    sta a:OBJ_LOOP_FLAGS,x
    iny
    lda (zTemp10),y
    sta a:OBJ_PACE,x
    iny
    lda (zTemp10),y
    sta a:OBJ_HIT_STATUS,x
    iny
    lda (zTemp10),y
    sta a:OBJ_HIT_REACTION,x
    stz a:OBJ_HITBOX_DX,x
    stz a:OBJ_HITBOX_DY,x
    inc a:OBJ_STATE,x
    rts

; @routine 0D52:684 CarrierApproach0D52
; @run 6C:8E84
; WHAT IT DOES: Steps the first frame list: at its end the next state; while it carries, moves along X.
; HOW: CarrierFrames0D52 with Y 0.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierApproach0D52:
    cly
    jsr CarrierFrames0D52
    beq CarrierWaitForRider0D52_at3
    bcc CarrierWaitForRider0D52_at4
    jmp VecApplyVelocityX

; @routine 0D52:68F CarrierWaitForRider0D52
; @run 6C:8E8F
; WHAT IT DOES: Waits for a platform (kind $C5, state 1) at X $AC high on the first screen; keeps its slot and goes on.
; HOW: A search of slots $10-$57.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierWaitForRider0D52:
    ldy #$10
CarrierWaitForRider0D52_at0:
    lda a:OBJ_KIND,y
    cmp #$C5
    bne CarrierWaitForRider0D52_at1
    lda a:OBJ_STATE,y
    cmp #$01
    bne CarrierWaitForRider0D52_at1
    lda a:OBJ_Y_LO,y
    clc
    adc a:ScrollYLo
    sta z:zTemp00
    lda a:OBJ_Y_HI,y
    adc a:ScrollYHiScreen
    bne CarrierWaitForRider0D52_at1
    lda a:OBJ_X_LO,y
    cmp #$AC
    bne CarrierWaitForRider0D52_at1
    lda z:zTemp00
    cmp #$62
    bcc CarrierWaitForRider0D52_at2
CarrierWaitForRider0D52_at1:
    iny
    cpy #$58
    bne CarrierWaitForRider0D52_at0
    rts
CarrierWaitForRider0D52_at2:
    tya
    sta a:OBJ_PIECE_NEXT,x
CarrierWaitForRider0D52_at3:
    inc a:OBJ_STATE,x
CarrierWaitForRider0D52_at4:
    rts

; @routine 0D52:6CB CarrierPickUp0D52
; @run 6C:8ECB
; WHAT IT DOES: Steps the second list: at frame $50 clears the platform it waited for and takes its kind $2E load; at the end turns back at -8.
; HOW: A search of slots for the load that names the same platform.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierPickUp0D52:
    ldy #$02
    jsr CarrierFrames0D52
    beq CarrierPickUp0D52_at3
    bcc CarrierWaitForRider0D52_at4
    lda a:OBJ_FRAME,x
    cmp #$50
    bne CarrierWaitForRider0D52_at4
    ldy a:OBJ_PIECE_NEXT,x
    jsr VecClearObjectInY
    stz a:OBJ_PIECE_PLACE,x
    ldy #$10
CarrierPickUp0D52_at0:
    lda a:OBJ_KIND,y
    cmp #$2E
    bne CarrierPickUp0D52_at1
    lda a:OBJ_PIECE_NEXT,y
    cmp a:OBJ_PIECE_NEXT,x
    beq CarrierPickUp0D52_at2
CarrierPickUp0D52_at1:
    iny
    cpy #$58
    bne CarrierPickUp0D52_at0
    rts
CarrierPickUp0D52_at2:
    tya
    sta a:OBJ_PIECE_PLACE,x
    lda #$4B
    sta a:OBJ_PIECE_NEXT,y
    rts
CarrierPickUp0D52_at3:
    lda #$F8
    sta a:OBJ_VX_HI,x
    inc a:OBJ_STATE,x
    rts

; @routine 0D52:70E CarrierWalkAway0D52
; @run 6C:8F0E
; WHAT IT DOES: Forgets a lost load, steps the third list: at its end the next state; while it carries, moves along X.
; HOW: ForgetLostLoad0D52, CarrierFrames0D52 with Y 4.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierWalkAway0D52:
    jsr ForgetLostLoad0D52
    ldy #$04
    jsr CarrierFrames0D52
    beq CarrierWaitForRider0D52_at3
    bcc CarrierWaitForRider0D52_at4
    jmp VecApplyVelocityX

; @routine 0D52:71D ForgetLostLoad0D52
; @run 6C:8F1D
; WHAT IT DOES: Forgets the load's slot when it no longer holds kind $2E.
; HOW: A compare.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
ForgetLostLoad0D52:
    ldy a:OBJ_PIECE_PLACE,x
    lda a:OBJ_KIND,y
    cmp #$2E
    beq CarrierWaitForRider0D52_at4
    stz a:OBJ_PIECE_PLACE,x
    rts

; @routine 0D52:72B CarrierPutDown0D52
; @run 6C:8F2B
; WHAT IT DOES: Steps the fourth list: at frame $4B clears the load and starts a platform high on the left; at the end state 1 moving right.
; HOW: CarrierFrames0D52 with Y 6, then SpawnPlatformHigh0D53.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierPutDown0D52:
    jsr ForgetLostLoad0D52
    ldy #$06
    jsr CarrierFrames0D52
    beq CarrierPutDown0D52_at1
    bcc CarrierWaitForRider0D52_at4
    lda a:OBJ_FRAME,x
    cmp #$4B
    bne CarrierWaitForRider0D52_at4
    ldy a:OBJ_PIECE_PLACE,x
    beq CarrierPutDown0D52_at0
    jsr VecClearObjectInY
CarrierPutDown0D52_at0:
    jmp SpawnPlatformHigh0D53
CarrierPutDown0D52_at1:
    lda #$01
    sta a:OBJ_STATE,x
    lda #$08
    sta a:OBJ_VX_HI,x
    rts

; @routine 0D52:754 CarrierFrames0D52
; @run 6C:8F54
; WHAT IT DOES: Steps the carrier's list Y names and sets its hit box and two work bytes from the frame; the list's flags are kept.
; HOW: StepObjectFrames between PHP and PLP, three tables by the frame.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierWorkC0D52 = $8F8C ; work byte C by whether the frame class is zero
CarrierWorkB0D52 = $8F8E ; work byte B likewise
CarrierFrameClass0D52 = $8F90 ; a class by frame less $43
CarrierBoxDx0D52 = $8F9F ; hit box X by class
CarrierBoxDy0D52 = $8FA6 ; hit box Y by class
CarrierLists0D52 = $8FAD ; a frame list's address by Y
CarrierFrames0D52:
    lda a:CarrierLists0D52,y
    sta z:zTemp10
    lda a:CarrierLists0D52+1,y
    sta z:zTemp11
    jsr VecStepObjectFrames
    php
    lda a:OBJ_FRAME,x
    sec
    sbc #$43
    tay
    lda a:CarrierFrameClass0D52,y
    tay
    lda a:CarrierBoxDx0D52,y
    sta a:OBJ_HITBOX_DX,x
    lda a:CarrierBoxDy0D52,y
    sta a:OBJ_HITBOX_DY,x
    cpy #$01
    cla
    rol a
    tay
    lda a:CarrierWorkC0D52,y
    sta a:OBJ_WORK_C,x
    lda a:CarrierWorkB0D52,y
    sta a:OBJ_WORK_B,x
    plp
    rts

; @routine 0D52:7D7 SetUpLiftRoom0D52
; @run 6C:8FD7
; WHAT IT DOES: State 0 only: loads its record, places sixteen kind $C7 objects in slots $10-$1F and a kind $BF in slot $4B, starts four platform pairs and marks slots $30, $32, $34 and $36.
; HOW: Four tables by slot; the screen's scroll taken from each Y.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
LiftRoomX0D52 = $9040 ; X low by slot $10-$1F
LiftRoomY0D52 = $9050 ; Y low by slot
LiftRoomYHi0D52 = $9060 ; Y high by slot
LiftRoomArg0D52 = $9070 ; argument by slot
SetUpLiftRoom0D52:
    lda a:OBJ_STATE,x
    bne SetUpLiftRoom0D52_at1
    jsr LoadOwnRecord0D52
    phx
    ldx #$10
SetUpLiftRoom0D52_at0:
    jsr VecClearObject
    lda #$C7
    sta a:OBJ_KIND,x
    lda a:LiftRoomX0D52,x
    sta a:OBJ_X_LO,x
    lda a:LiftRoomY0D52,x
    sec
    sbc a:ScrollYLo
    sta a:OBJ_Y_LO,x
    lda a:LiftRoomYHi0D52,x
    sbc a:ScrollYHiScreen
    sta a:OBJ_Y_HI,x
    lda a:LiftRoomArg0D52,x
    sta a:OBJ_START_ARG,x
    inx
    cpx #$20
    bne SetUpLiftRoom0D52_at0
    ldx #$4B
    jsr VecClearObject
    lda #$BF
    sta a:OBJ_KIND,x
    lda #$70
    sta a:OBJ_X_LO,x
    lda #$50
    sec
    sbc a:ScrollYLo
    sta a:OBJ_Y_LO,x
    lda #$00
    sbc a:ScrollYHiScreen
    sta a:OBJ_Y_HI,x
    jsr SpawnPlatformLow0D53
    jsr SpawnPlatformLow0D53
    jsr SpawnPlatformLow0D53
    jsr SpawnPlatformLow0D53
    lda #$11
    sta a:OBJ_WORK_H+48
    lda #$13
    sta a:OBJ_WORK_H+50
    lda #$15
    sta a:OBJ_WORK_H+52
    lda #$76
    sta a:OBJ_X_LO+54
    plx
SetUpLiftRoom0D52_at1:
    rts

; @routine 0D53:090 PlatformByState0D53
; @run 6C:9090
; WHAT IT DOES: A platform's frame, by its state.
; HOW: A jump through the table at $90A2 by OBJ_STATE.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformByState0D53Handlers = $90A2 ; a handler by state
PlatformByState0D53:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:PlatformByState0D53Handlers,y
    sta z:zTemp00
    lda a:PlatformByState0D53Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0D53:0AA PlatformSpeedByState0D53
; @run 6C:90AA
; WHAT IT DOES: Sets the platform's speeds for its state.
; HOW: Three tables.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformVxLo0D53 = $90BF ; X speed low by state
PlatformVyLo0D53 = $90C2 ; Y speed low by state
PlatformVyHi0D53 = $90C5 ; Y speed high by state
PlatformSpeedByState0D53:
    ldy a:OBJ_STATE,x
    lda a:PlatformVxLo0D53,y
    sta a:OBJ_VX_LO,x
    lda a:PlatformVyLo0D53,y
    sta a:OBJ_VY_LO,x
    lda a:PlatformVyHi0D53,y
    sta a:OBJ_VY_HI,x
    rts

; @routine 0D53:0C9 PlatformStart0D53
; @run 6C:90C9
; WHAT IT DOES: Loads the record, frame $39, and starts in the state its argument names.
; HOW: LoadOwnRecord0D52, then PlatformSpeedByState0D53.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformStart0D53:
    jsr LoadOwnRecord0D52
    lda #$39
    sta a:OBJ_FRAME,x
    lda a:OBJ_START_ARG,x
    sta a:OBJ_STATE,x
    jmp PlatformSpeedByState0D53

; @routine 0D53:0DA PlatformTravel0D53
; @run 6C:90DA
; WHAT IT DOES: Moves, carrying the player. At whole Y on screen 3 line $B1 calls a waiting platform; at screen 0 line $4C goes on to the swing.
; HOW: The point on the level from the scroll; a search for a platform not in state 1.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformTravel0D53:
    jsr VecApplyVelocity
    jsr PlatformCarryPlayer0D53
    lda a:OBJ_Y_FRAC,x
    bne PlatformTravel0D53_at4
    lda a:OBJ_Y_LO,x
    clc
    adc a:ScrollYLo
    sta z:zTemp00
    lda a:OBJ_Y_HI,x
    adc a:ScrollYHiScreen
    beq PlatformTravel0D53_at3
    cmp #$03
    bne PlatformTravel0D53_at4
    lda z:zTemp00
    cmp #$B1
    bne PlatformTravel0D53_at4
    ldy #$10
PlatformTravel0D53_at0:
    lda a:OBJ_KIND,y
    cmp #$C5
    bne PlatformTravel0D53_at1
    lda a:OBJ_STATE,y
    cmp #$01
    beq PlatformTravel0D53_at1
    lda a:OBJ_X_HI,y
    bne PlatformTravel0D53_at1
    lda a:OBJ_X_LO,y
    cmp #$A0
    bcs PlatformTravel0D53_at2
PlatformTravel0D53_at1:
    iny
    cpy #$58
    bne PlatformTravel0D53_at0
    rts
PlatformTravel0D53_at2:
    txa
    sta a:OBJ_FALL_LO,y
    lda #$01
    sta a:OBJ_STATE,y
    rts
PlatformTravel0D53_at3:
    lda z:zTemp00
    cmp #$4C
    bne PlatformTravel0D53_at4
    inc a:OBJ_STATE,x
    lda #$D8
    sta a:OBJ_PIECE_NEXT,x
    jsr PlatformSpeedByState0D53
PlatformTravel0D53_at4:
    rts

; @routine 0D53:13E PlatformSwing0D53
; @run 6C:913E
; WHAT IT DOES: Swings up and down by a sine while moving; at X $D4 goes on and takes its list.
; HOW: ScaleBySine of $00C0 by the counted angle.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformSwing0D53:
    lda #$C0
    sta z:zTemp00
    stz z:zTemp01
    inc a:OBJ_PIECE_NEXT,x
    lda a:OBJ_PIECE_NEXT,x
    jsr VecScaleBySine
    lda z:SpriteFlipMask
    sta a:OBJ_VY_LO,x
    lda z:zPlaneRowsLeft
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    jsr PlatformCarryPlayer0D53
    lda a:OBJ_X_LO,x
    cmp #$D4
    bne PlatformTravel0D53_at4
    stz a:OBJ_Y_FRAC,x
    inc a:OBJ_STATE,x
    inc a:OBJ_PIECE_PLACE,x
    jsr PlatformSpeedByState0D53
    rts

; @routine 0D53:171 PlatformReturn0D53
; @run 6C:9171
; WHAT IT DOES: Moves, carrying the player and stepping its list. On screen 3, odd slots once start a platform below line $6C; at screen 4 line $38 returns to state 1.
; HOW: Compares of the point on the level.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformReturn0D53:
    jsr VecApplyVelocity
    jsr PlatformCarryPlayer0D53
    jsr PlatformStepList0D53
    lda a:OBJ_Y_FRAC,x
    bne PlatformTravel0D53_at4
    lda a:OBJ_Y_LO,x
    clc
    adc a:ScrollYLo
    sta z:zTemp00
    lda a:OBJ_Y_HI,x
    adc a:ScrollYHiScreen
    cmp #$04
    beq PlatformReturn0D53_at0
    cmp #$03
    bne PlatformTravel0D53_at4
    lda a:OBJ_SWOOP_SPEED_LO,x
    bne PlatformTravel0D53_at4
    lda z:zTemp00
    cmp #$6C
    bcc PlatformTravel0D53_at4
    txa
    lsr a
    bcc PlatformTravel0D53_at4
    inc a:OBJ_SWOOP_SPEED_LO,x
    jmp SpawnPlatformLow0D53
PlatformReturn0D53_at0:
    lda z:zTemp00
    cmp #$38
    bne PlatformTravel0D53_at4
    lda #$AC
    sta a:OBJ_X_LO,x
    lda #$01
    sta a:OBJ_STATE,x
    stz a:OBJ_PIECE_PLACE,x
    stz a:OBJ_SWOOP_SPEED_LO,x
    jsr PlatformSpeedByState0D53
    rts

; @routine 0D53:1C5 PlatformCarryPlayer0D53
; @run 6C:91C5
; WHAT IT DOES: A player standing on the platform ($18 by 8) is pushed by its speeds.
; HOW: ContactWithPlayer, then zPlayerPush and the push speeds.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformCarryPlayer0D53:
    lda #$18
    sta z:zTemp08
    lda #$08
    sta z:zTemp09
    jsr ContactWithPlayer
    bcc PlatformCarryPlayer0D53_at0
    lda z:zPlayerPush
    ora #$31
    sta z:zPlayerPush
    lda a:OBJ_VX_HI,x
    sta z:zPushXHi
    lda a:OBJ_VX_LO,x
    sta z:zPushXLo
    lda a:OBJ_VY_HI,x
    sta z:zPushYHi
    lda a:OBJ_VY_LO,x
    sta z:zPushYLo
PlatformCarryPlayer0D53_at0:
    rts

; @routine 0D53:1ED PlatformStepList0D53
; @run 6C:91ED
; WHAT IT DOES: While its flag is set, steps the list at $9203; at the end clears the flag.
; HOW: StepObjectFrames.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformList0D53 = $9203 ; a frame list
PlatformStepList0D53:
    lda a:OBJ_PIECE_PLACE,x
    beq PlatformCarryPlayer0D53_at0
    lda #$03
    sta z:zTemp10
    lda #$92
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne PlatformCarryPlayer0D53_at0
    stz a:OBJ_PIECE_PLACE,x
    rts

; @routine 0D53:214 SpawnPlatformLow0D53
; @run 6C:9214
; WHAT IT DOES: Starts a platform at screen 3 line $A0, left edge, argument $80, and a kind $2E object that names its slot.
; HOW: Two FindFreeSlotFrom30 and StartObjectAtPlace.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
SpawnPlatformLow0D53:
    jsr VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$C5
    jsr VecStartObjectAtPlace
    lda #$A0
    sec
    sbc a:ScrollYLo
    sta a:OBJ_Y_LO,y
    lda #$03
    sbc a:ScrollYHiScreen
    sta a:OBJ_Y_HI,y
    cla
    sta a:OBJ_X_LO,y
    sta a:OBJ_X_HI,y
    lda #$80
    sta a:OBJ_START_ARG,y
    sty z:zBurstCount
    jsr VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$2E
    phx
    ldx z:zBurstCount
    jsr VecStartObjectAtPlace
    txa
    plx
    sta a:OBJ_PIECE_NEXT,y
    lda #$80
    sta a:OBJ_START_ARG,y
SpawnPlatformLow0D53_at0:
    rts

; @routine 0D53:255 SpawnPlatformHigh0D53
; @run 6C:9255
; WHAT IT DOES: Starts a platform at line $40, X $28, argument $81; when the caller's OBJ_PIECE_PLACE is set, a kind $2E object with it.
; HOW: As SpawnPlatformLow0D53.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
SpawnPlatformHigh0D53:
    jsr VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$C5
    jsr VecStartObjectAtPlace
    lda #$40
    sec
    sbc a:ScrollYLo
    sta a:OBJ_Y_LO,y
    cla
    sbc a:ScrollYHiScreen
    sta a:OBJ_Y_HI,y
    lda #$28
    sta a:OBJ_X_LO,y
    cla
    sta a:OBJ_X_HI,y
    lda #$81
    sta a:OBJ_START_ARG,y
    sty z:zBurstCount
    lda a:OBJ_PIECE_PLACE,x
    beq SpawnPlatformHigh0D53_at0
    jsr VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$2E
    phx
    ldx z:zBurstCount
    jsr VecStartObjectAtPlace
    txa
    plx
    sta a:OBJ_PIECE_NEXT,y
    lda #$80
    sta a:OBJ_START_ARG,y
SpawnPlatformHigh0D53_at0:
    rts

; @routine 0D53:29C BlockByState0D53
; @run 6C:929C
; WHAT IT DOES: A falling block's frame, by its state.
; HOW: A jump through the table at $92AE by OBJ_STATE.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockByState0D53Handlers = $92AE ; a handler by state
BlockByState0D53:
    lda a:OBJ_STATE,x
    asl a
    tay
    lda a:BlockByState0D53Handlers,y
    sta z:zTemp00
    lda a:BlockByState0D53Handlers+1,y
    sta z:zTemp01
    jmp (ZeroPage)

; @routine 0D53:2B6 BlockStart0D53
; @run 6C:92B6
; WHAT IT DOES: Loop flags 2, sprite set 6, frame $63, next state.
; HOW: Stores.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockStart0D53:
    lda #$02
    sta a:OBJ_LOOP_FLAGS,x
    lda #$06
    sta a:OBJ_SPRITE_SET,x
    lda #$63
    sta a:OBJ_FRAME,x
    inc a:OBJ_STATE,x
    rts

; @routine 0D53:2C9 BlockWaitForEvent0D53
; @run 6C:92C9
; WHAT IT DOES: Once event $7B is recorded, sets slot 0's two work bytes and goes on.
; HOW: BitOfIndex and EventFlags.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockWaitForEvent0D53:
    lda #$7B
    jsr VecBitOfIndex
    and a:EventFlags,y
    beq BlockWaitForEvent0D53_at0
    lda #$10
    sta a:OBJ_SWOOP_SPEED_LO
    lda #$A0
    sta a:OBJ_PIECE_PLACE
    inc a:OBJ_STATE,x
BlockWaitForEvent0D53_at0:
    rts

; @routine 0D53:2E1 BlockFall0D53
; @run 6C:92E1
; WHAT IT DOES: After its wait falls to the line its number names, there thuds, draws its tiles, steps the number down and rises for the next; below 0 records the event and clears.
; HOW: A table of lines and one of waits by the number.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockLines0D53 = $9340 ; Y by number
BlockWaits0D53 = $934B ; wait by number
BlockFall0D53:
    lda a:OBJ_PIECE_NEXT,x
    beq BlockFall0D53_at0
    dec a:OBJ_PIECE_NEXT,x
    rts
BlockFall0D53_at0:
    jsr VecApplyVelocityY
    jsr VecApplyGravity
    ldy a:OBJ_START_ARG,x
    lda a:OBJ_Y_HI,x
    bne BlockFall0D53_at1
    lda a:OBJ_Y_LO,x
    cmp a:BlockLines0D53,y
    bcc BlockFall0D53_at1
    lda a:BlockLines0D53,y
    sta a:OBJ_Y_LO,x
    stz a:OBJ_Y_FRAC,x
    lda #$4A
    jsr VecSoundCommand
    jsr BlockDrawTiles0D53
    dec a:OBJ_START_ARG,x
    lda a:OBJ_START_ARG,x
    bmi BlockFall0D53_at2
    ldy a:OBJ_START_ARG,x
    lda a:BlockWaits0D53,y
    sta a:OBJ_PIECE_NEXT,x
    lda #$F8
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
    lda #$F0
    sta a:OBJ_Y_LO,x
    lda #$FF
    sta a:OBJ_Y_HI,x
BlockFall0D53_at1:
    rts
BlockFall0D53_at2:
    lda #$08
    sta a:StageVramBuffer+52
    jsr VecRecordObjectEvent
    jmp VecClearObject

; @routine 0D53:357 BlockDone0D53
; @run 6C:9357
; WHAT IT DOES: State 3: nothing.
; HOW: One RTS.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockDone0D53:
    rts

; @routine 0D53:358 BlockDrawTiles0D53
; @run 6C:9358
; WHAT IT DOES: Writes two words, $01CF and $017E, to the tile map at the address the number names.
; HOW: The address from the table at $938F; VDC set for writing.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockTileAddresses0D53 = $938F ; a tile map address by number
BlockDrawTiles0D53:
    lda a:OBJ_START_ARG,x
    asl a
    tay
    lda a:BlockTileAddresses0D53,y
    sta z:zTemp10
    lda a:BlockTileAddresses0D53+1,y
    sta z:zTemp11
    jsr VecClearVdcControlHigh
    jsr VecSelectVramWriteAddress
    lda z:zTemp10
    sta a:VDC_DATA_LO
    lda z:zTemp11
    sta a:VDC_DATA_HI
    jsr VecSelectVramData
    lda #$CF
    sta a:VDC_DATA_LO
    lda #$01
    sta a:VDC_DATA_HI
    lda #$7E
    sta a:VDC_DATA_LO
    lda #$01
    sta a:VDC_DATA_HI
    rts

; @routine 0D5A:435 ActByState284InBank19_0D5A
; @run 70:AC35
; WHAT IT DOES: Runs ActByState0D2D_284 with bank $19 at $C000.
; HOW: TAM of zRamBaseBank + $19 into MPR6, the call, on to the bank restore ($AC57).
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
ActByState284InBank19_0D5A:
    lda #$19
    clc
    adc z:zRamBaseBank
    tam #$40
    jsr ActByState0D2D_284
    bra MapBank9AtC000_0D5A

; @routine 0D5A:441 RunBlockInBank4_0D5A
; @run 70:AC41
; WHAT IT DOES: Runs BlockByState0D53 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunBlockInBank4_0D5A:
    lda #$04
    clc
    adc z:zRamBaseBank
    tam #$10
    jsr BlockByState0D53
    bra RestoreBank3At8000_0D5A

; @routine 0D5A:478 RunCarrierInBank4_0D5A
; @run 70:AC78
; WHAT IT DOES: Runs CarrierByState0D52 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunCarrierInBank4_0D5A:
    lda #$04
    clc
    adc z:zRamBaseBank
    tam #$10
    jsr CarrierByState0D52

; @routine 0D5A:482 RestoreBank3At8000_0D5A
; @run 70:AC82
; WHAT IT DOES: Puts the bank three above the base back at $8000.
; HOW: TAM into MPR4.
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RestoreBank3At8000_0D5A:
    lda #$03
    clc
    adc z:zRamBaseBank
    tam #$10
    rts

; @routine 0D5A:48A RunPlatformInBank4_0D5A
; @run 70:AC8A
; WHAT IT DOES: Runs PlatformByState0D53 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunPlatformInBank4_0D5A:
    lda #$04
    clc
    adc z:zRamBaseBank
    tam #$10
    jsr PlatformByState0D53
    bra RestoreBank3At8000_0D5A

; @routine 0D5A:496 RunLiftRoomInBank4_0D5A
; @run 70:AC96
; WHAT IT DOES: Runs SetUpLiftRoom0D52 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; WAITS: no.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunLiftRoomInBank4_0D5A:
    lda #$04
    clc
    adc z:zRamBaseBank
    tam #$10
    jsr SetUpLiftRoom0D52
    bra RestoreBank3At8000_0D5A
