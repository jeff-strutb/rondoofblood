; Stage 08's carrier, platform and falling-block objects (the overlay's bank four) and the bank-four callers: asm/rondo/object/stage08_bank4_objects.s converted for the SA-1.
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head; macros: snes/game/huc.inc, snes/game/slot.inc.
; The original's OBJ_X_LO/_HI, OBJ_Y, OBJ_VX, OBJ_VY byte arrays are one word array each, two bytes a slot: 16-bit runs (rep #$20).
;
; Tables and frame lists are the file's own copies read from the disc (@disc lines at the end); a frame list's address in zTemp10-11
; is a native address in this file's bank (the lists are stepped by StepObjectFrames, which reads them in the caller's bank).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export CarrierByState0D52, CarrierStart0D52, LoadOwnRecord0D52, CarrierApproach0D52, CarrierWaitForRider0D52
.export CarrierPickUp0D52, CarrierWalkAway0D52, ForgetLostLoad0D52, CarrierPutDown0D52, CarrierFrames0D52
.export SetUpLiftRoom0D52, PlatformByState0D53, PlatformSpeedByState0D53, PlatformStart0D53, PlatformTravel0D53
.export PlatformSwing0D53, PlatformReturn0D53, PlatformCarryPlayer0D53, PlatformStepList0D53, SpawnPlatformLow0D53
.export SpawnPlatformHigh0D53, BlockByState0D53, BlockStart0D53, BlockWaitForEvent0D53, BlockFall0D53, BlockDone0D53
.export ActByState284InBank19_0D5A, RunBlockInBank4_0D5A, RunCarrierInBank4_0D5A, RunPlatformInBank4_0D5A
.export RunLiftRoomInBank4_0D5A

.segment "CODE"
.a8
.i8

LiftRoomX0D52 = LiftRoomRows-$10
LiftRoomY0D52 = LiftRoomRows
LiftRoomYHi0D52 = LiftRoomRows+$10
LiftRoomArg0D52 = LiftRoomRows+$20

; @original CarrierByState0D52 6C:8DF0
; WHAT IT DOES: A carrier's frame, by its state (reached from the stage's program through bank 4).
; HOW: A jump through the table at $8E02 by OBJ_STATE. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierByState0D52:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda CarrierByState0D52Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original CarrierStart0D52 6C:8E0E
; WHAT IT DOES: Loads the carrier's record and sets it moving right at 8.
; HOW: LoadOwnRecord0D52, a store.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register).
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierStart0D52:
    .a8
    .i8
    jsr LoadOwnRecord0D52
    txa
    asl a
    tay
    lda #$08
    sta OBJ_VX+1,y              ; the speed's high byte alone (byte data)
    rts

; @original LoadOwnRecord0D52 6C:8E17
; WHAT IT DOES: Loads the object's fields from this program's twelve-byte record for its kind and goes on a state.
; HOW: The record's address from the table at $AD92 by kind, each byte in turn; the fourth gives two nibbles. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: X object. Exit: as the last instruction, call or jump left them.
LoadOwnRecord0D52:
    .a8
    .i8
    lda OBJ_KIND,x
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda CarrierRecords0D52,y
    sta <zTemp10
    sep #$20
    .a8
    ldy #$00
    lda (<zTemp10),y
    sta OBJ_WORK_C,x
    iny
    lda (<zTemp10),y
    sta OBJ_WORK_B,x
    iny
    lda (<zTemp10),y
    sta OBJ_HEALTH,x
    iny
    lda (<zTemp10),y
    and #$0F
    sta OBJ_HITBOX_ON,x
    lda (<zTemp10),y
    lsr a
    lsr a
    lsr a
    lsr a
    sta OBJ_WORK_A,x
    iny
    lda (<zTemp10),y
    sta OBJ_HITBOX_HALF_W,x
    iny
    lda (<zTemp10),y
    sta OBJ_HITBOX_HALF_H,x
    iny
    lda (<zTemp10),y
    sta OBJ_SPRITE_SET,x
    iny
    lda (<zTemp10),y
    sta OBJ_FRAME,x
    iny
    lda (<zTemp10),y
    sta OBJ_LOOP_FLAGS,x
    iny
    lda (<zTemp10),y
    sta OBJ_PACE,x
    iny
    lda (<zTemp10),y
    sta OBJ_HIT_STATUS,x
    iny
    lda (<zTemp10),y
    sta OBJ_HIT_REACTION,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_DY,x
    inc OBJ_STATE,x
    rts

; @original CarrierApproach0D52 6C:8E84
; WHAT IT DOES: Steps the first frame list: at its end the next state; while it carries, moves along X.
; HOW: CarrierFrames0D52 with Y 0.
; Converted: calls of other files' routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierApproach0D52:
    .a8
    .i8
    ldy #$00
    jsr CarrierFrames0D52
    beq CarrierWaitForRider0D52_at3
    bcc CarrierWaitForRider0D52_at4
    JUMP VecApplyVelocityX

; @original CarrierWaitForRider0D52 6C:8E8F
; WHAT IT DOES: Waits for a platform (kind $C5, state 1) at X $AC high on the first screen; keeps its slot and goes
; on.
; HOW: A search of slots $10-$57.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register).
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierWaitForRider0D52:
    .a8
    .i8
    ldy #$10
CarrierWaitForRider0D52_at0:
    lda OBJ_KIND,y
    cmp #$C5
    bne CarrierWaitForRider0D52_at1
    lda OBJ_STATE,y
    cmp #$01
    bne CarrierWaitForRider0D52_at1
    phx
    tya
    asl a
    tax
    lda OBJ_Y,x                 ; the halves of the platform's Y with the scroll's two byte arrays (byte chain)
    clc
    adc ScrollY
    sta <zTemp00
    lda OBJ_Y+1,x
    adc ScrollYHiScreen
    sta <zTemp01
    lda OBJ_X,x                 ; the position's low byte alone
    plx
    cmp #$AC
    bne CarrierWaitForRider0D52_at1
    lda <zTemp01
    bne CarrierWaitForRider0D52_at1
    lda <zTemp00
    cmp #$62
    bcc CarrierWaitForRider0D52_at2
CarrierWaitForRider0D52_at1:
    iny
    cpy #$58
    bne CarrierWaitForRider0D52_at0
    rts
CarrierWaitForRider0D52_at2:
    tya
    sta OBJ_WORK_D,x
CarrierWaitForRider0D52_at3:
    inc OBJ_STATE,x
CarrierWaitForRider0D52_at4:
    rts

; @original CarrierPickUp0D52 6C:8ECB
; WHAT IT DOES: Steps the second list: at frame $50 clears the platform it waited for and takes its kind $2E load; at
; the end turns back at -8.
; HOW: A search of slots for the load that names the same platform.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierPickUp0D52:
    .a8
    .i8
    ldy #$02
    jsr CarrierFrames0D52
    beq @at3
    bcc CarrierWaitForRider0D52_at4
    lda OBJ_FRAME,x
    cmp #$50
    bne CarrierWaitForRider0D52_at4
    ldy OBJ_WORK_D,x
    CALL VecClearObjectInY
    stz OBJ_WORK_E,x
    ldy #$10
@at0:
    lda OBJ_KIND,y
    cmp #$2E
    bne @at1
    lda OBJ_WORK_D,y
    cmp OBJ_WORK_D,x
    beq @at2
@at1:
    iny
    cpy #$58
    bne @at0
    rts
@at2:
    tya
    sta OBJ_WORK_E,x
    lda #$4B
    sta OBJ_WORK_D,y
    rts
@at3:
    txa
    asl a
    tay
    lda #$F8
    sta OBJ_VX+1,y              ; the speed's high byte alone (byte data)
    inc OBJ_STATE,x
    rts

; @original CarrierWalkAway0D52 6C:8F0E
; WHAT IT DOES: Forgets a lost load, steps the third list: at its end the next state; while it carries, moves along X.
; HOW: ForgetLostLoad0D52, CarrierFrames0D52 with Y 4.
; Converted: calls of other files' routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierWalkAway0D52:
    .a8
    .i8
    jsr ForgetLostLoad0D52
    ldy #$04
    jsr CarrierFrames0D52
    beq CarrierWaitForRider0D52_at3
    bcc CarrierWaitForRider0D52_at4
    JUMP VecApplyVelocityX

; @original ForgetLostLoad0D52 6C:8F1D
; WHAT IT DOES: Forgets the load's slot when it no longer holds kind $2E.
; HOW: A compare.
; Entry: X object. Exit: as the last instruction, call or jump left them.
ForgetLostLoad0D52:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda OBJ_KIND,y
    cmp #$2E
    beq CarrierWaitForRider0D52_at4
    stz OBJ_WORK_E,x
    rts

; @original CarrierPutDown0D52 6C:8F2B
; WHAT IT DOES: Steps the fourth list: at frame $4B clears the load and starts a platform high on the left; at the end
; state 1 moving right.
; HOW: CarrierFrames0D52 with Y 6, then SpawnPlatformHigh0D53.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierPutDown0D52:
    .a8
    .i8
    jsr ForgetLostLoad0D52
    ldy #$06
    jsr CarrierFrames0D52
    beq @at1
    bcc CarrierWaitForRider0D52_at4
    lda OBJ_FRAME,x
    cmp #$4B
    beq @sk343
    jmp CarrierWaitForRider0D52_at4
@sk343:
    ldy OBJ_WORK_E,x
    beq @at0
    CALL VecClearObjectInY
@at0:
    jmp SpawnPlatformHigh0D53
@at1:
    lda #$01
    sta OBJ_STATE,x
    txa
    asl a
    tay
    lda #$08
    sta OBJ_VX+1,y              ; the speed's high byte alone (byte data)
    rts

; @original CarrierFrames0D52 6C:8F54
; WHAT IT DOES: Steps the carrier's list Y names and sets its hit box and two work bytes from the frame; the list's
; flags are kept.
; HOW: StepObjectFrames between PHP and PLP, three tables by the frame. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
CarrierFrames0D52:
    .a8
    .i8
    rep #$20
    .a16
    lda CarrierLists0D52,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    php
    lda OBJ_FRAME,x
    sec
    sbc #$43
    tay
    lda CarrierFrameClass0D52,y
    tay
    lda CarrierBoxDx0D52,y
    sta OBJ_HITBOX_DX,x
    lda CarrierBoxDy0D52,y
    sta OBJ_HITBOX_DY,x
    cpy #$01
    lda #$00
    rol a
    tay
    lda CarrierWorkC0D52,y
    sta OBJ_WORK_C,x
    lda CarrierWorkB0D52,y
    sta OBJ_WORK_B,x
    plp
    rts

; @original SetUpLiftRoom0D52 6C:8FD7
; WHAT IT DOES: State 0 only: loads its record, places sixteen kind $C7 objects in slots $10-$1F and a kind $BF in
; slot $4B, starts four platform pairs and marks slots $30, $32, $34 and $36.
; HOW: Four tables by slot; the screen's scroll taken from each Y. No 16-bit quantity in memory: each position's halves are set one at a time (the Y halves come from tables and the scroll's two byte arrays, ScrollY and ScrollYHiScreen; a byte chain), the slot doubled in Y.
; Entry: X object. Exit: as the last instruction, call or jump left them.
SetUpLiftRoom0D52:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @sk399
    jmp @at1
@sk399:
    jsr LoadOwnRecord0D52
    phx
    ldx #$10
@at0:
    CALL VecClearObject
    lda #$C7
    sta OBJ_KIND,x
    txa
    asl a
    tay
    lda LiftRoomX0D52,x
    sta OBJ_X,y                 ; the low byte alone (byte data)
    lda LiftRoomY0D52,x
    sec
    sbc ScrollY
    sta OBJ_Y,y
    lda LiftRoomYHi0D52,x
    sbc ScrollYHiScreen
    sta OBJ_Y+1,y
    lda LiftRoomArg0D52,x
    sta OBJ_START_ARG,x
    inx
    cpx #$20
    bne @at0
    ldx #$4B
    CALL VecClearObject
    lda #$BF
    sta OBJ_KIND,x
    txa
    asl a
    tay
    lda #$70
    sta OBJ_X,y
    lda #$50
    sec
    sbc ScrollY
    sta OBJ_Y,y
    lda #$00
    sbc ScrollYHiScreen
    sta OBJ_Y+1,y
    jsr SpawnPlatformLow0D53
    jsr SpawnPlatformLow0D53
    jsr SpawnPlatformLow0D53
    jsr SpawnPlatformLow0D53
    lda #$11
    sta OBJ_WORK_H+48
    lda #$13
    sta OBJ_WORK_H+50
    lda #$15
    sta OBJ_WORK_H+52
    lda #$76
    sta OBJ_X+108
    plx
@at1:
    rts

; @original PlatformByState0D53 6C:9090
; WHAT IT DOES: A platform's frame, by its state.
; HOW: A jump through the table at $90A2 by OBJ_STATE. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformByState0D53:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda PlatformByState0D53Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original PlatformSpeedByState0D53 6C:90AA
; WHAT IT DOES: Sets the platform's speeds for its state.
; HOW: Three tables. 16-bit: the Y speed (the low and high tables' bytes put together in A) is one word store; the X speed's low byte alone is a byte store (the slot doubled in X, X pushed and pulled).
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformSpeedByState0D53:
    .a8
    .i8
    ldy OBJ_STATE,x
    phx
    txa
    asl a
    tax
    lda PlatformVxLo0D53,y
    sta OBJ_VX,x                ; the X speed's low byte alone (byte data)
    lda PlatformVyHi0D53,y
    xba                         ; the Y speed's two table bytes as one word
    lda PlatformVyLo0D53,y
    rep #$20
    .a16
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original PlatformStart0D53 6C:90C9
; WHAT IT DOES: Loads the record, frame $39, and starts in the state its argument names.
; HOW: LoadOwnRecord0D52, then PlatformSpeedByState0D53.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformStart0D53:
    .a8
    .i8
    jsr LoadOwnRecord0D52
    lda #$39
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    sta OBJ_STATE,x
    jmp PlatformSpeedByState0D53

; @original PlatformTravel0D53 6C:90DA
; WHAT IT DOES: Moves, carrying the player. At whole Y on screen 3 line $B1 calls a waiting platform; at screen 0 line
; $4C goes on to the swing.
; HOW: The point on the level from the scroll (a byte chain: the halves come from the scroll's two byte arrays); a search for a platform not in state 1, whose X in $A0-$FF is one word range check (the slot doubled in X, X pushed and pulled). Calls of other files' routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformTravel0D53:
    .a8
    .i8
    CALL VecApplyVelocity
    jsr PlatformCarryPlayer0D53
    lda OBJ_Y_FRAC,x
    beq @sk503
    jmp PlatformTravel0D53_at4
@sk503:
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the halves of the Y with the scroll's two byte arrays (byte chain)
    clc
    adc ScrollY
    sta <zTemp00
    lda OBJ_Y+1,y
    adc ScrollYHiScreen
    beq PlatformTravel0D53_at3
    cmp #$03
    bne PlatformTravel0D53_at4
    lda <zTemp00
    cmp #$B1
    bne PlatformTravel0D53_at4
    ldy #$10
PlatformTravel0D53_at0:
    lda OBJ_KIND,y
    cmp #$C5
    bne PlatformTravel0D53_at1
    lda OBJ_STATE,y
    cmp #$01
    beq PlatformTravel0D53_at1
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    sec
    sbc #$00A0
    cmp #$0060                  ; the original: high byte 0 and low byte $A0 or more
    sep #$20
    .a8
    plx
    bcc PlatformTravel0D53_at2
PlatformTravel0D53_at1:
    iny
    cpy #$58
    bne PlatformTravel0D53_at0
    rts
PlatformTravel0D53_at2:
    txa
    sta OBJ_WORK_H,y
    lda #$01
    sta OBJ_STATE,y
    rts
PlatformTravel0D53_at3:
    lda <zTemp00
    cmp #$4C
    bne PlatformTravel0D53_at4
    inc OBJ_STATE,x
    lda #$D8
    sta OBJ_WORK_D,x
    jsr PlatformSpeedByState0D53
PlatformTravel0D53_at4:
    rts

; @original PlatformSwing0D53 6C:913E
; WHAT IT DOES: Swings up and down by a sine while moving; at X $D4 goes on and takes its list.
; HOW: ScaleBySine of $00C0 (one word store) by the counted angle; 16-bit: OBJ_VY from the product (one word copy, the slot doubled in Y); X $D4 is tested on the position's low byte alone.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformSwing0D53:
    .a8
    .i8
    rep #$20
    .a16
    lda #$00C0
    sta <zTemp00                ; the value $00C0, one word
    sep #$20
    .a8
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    CALL VecScaleBySine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y                ; the product's two bytes (SpriteFlipMask, zPlaneRowsLeft): one word
    sep #$20
    .a8
    CALL VecApplyVelocity
    jsr PlatformCarryPlayer0D53
    txa
    asl a
    tay
    lda OBJ_X,y                 ; the position's low byte alone
    cmp #$D4
    bne PlatformTravel0D53_at4
    stz OBJ_Y_FRAC,x
    inc OBJ_STATE,x
    inc OBJ_WORK_E,x
    jsr PlatformSpeedByState0D53
    rts

; @original PlatformReturn0D53 6C:9171
; WHAT IT DOES: Moves, carrying the player and stepping its list. On screen 3, odd slots once start a platform below
; line $6C; at screen 4 line $38 returns to state 1.
; HOW: Compares of the point on the level.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformReturn0D53:
    .a8
    .i8
    CALL VecApplyVelocity
    jsr PlatformCarryPlayer0D53
    jsr PlatformStepList0D53
    lda OBJ_Y_FRAC,x
    bne PlatformTravel0D53_at4
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the halves of the Y with the scroll's two byte arrays (byte chain)
    clc
    adc ScrollY
    sta <zTemp00
    lda OBJ_Y+1,y
    adc ScrollYHiScreen
    cmp #$04
    beq @at0
    cmp #$03
    beq @sk601
    jmp PlatformTravel0D53_at4
@sk601:
    lda OBJ_WORK_F,x
    beq @sk603
    jmp PlatformTravel0D53_at4
@sk603:
    lda <zTemp00
    cmp #$6C
    bcs @sk606
    jmp PlatformTravel0D53_at4
@sk606:
    txa
    lsr a
    bcs @sk609
    jmp PlatformTravel0D53_at4
@sk609:
    inc OBJ_WORK_F,x
    jmp SpawnPlatformLow0D53
@at0:
    lda <zTemp00
    cmp #$38
    beq @sk615
    jmp PlatformTravel0D53_at4
@sk615:
    lda #$AC
    sta OBJ_X,y                 ; the low byte alone (the slot doubled in Y above)
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    jsr PlatformSpeedByState0D53
    rts

; @original PlatformCarryPlayer0D53 6C:91C5
; WHAT IT DOES: A player standing on the platform ($18 by 8) is pushed by its speeds.
; HOW: ContactWithPlayer, then zPlayerPush and the push speeds. 16-bit: OBJ_VX and OBJ_VY are copied to zPushXLo-Hi and zPushYLo-Hi as words (the slot doubled in Y).
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformCarryPlayer0D53:
    .a8
    .i8
    lda #$18
    sta <zTemp08
    lda #$08
    sta <zTemp09
    CALL ContactWithPlayer
    bcc PlatformCarryPlayer0D53_at0
    lda <zPlayerPush
    ora #$31
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo               ; the push's two speeds: word copies
    lda OBJ_VY,y
    sta <zPushYLo
    sep #$20
    .a8
PlatformCarryPlayer0D53_at0:
    rts

; @original PlatformStepList0D53 6C:91ED
; WHAT IT DOES: While its flag is set, steps the list at $9203; at the end clears the flag.
; HOW: StepObjectFrames. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
PlatformStepList0D53:
    .a8
    .i8
    lda OBJ_WORK_E,x
    beq PlatformCarryPlayer0D53_at0
    rep #$20
    .a16
    lda #.loword(List_6C_9203)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne PlatformCarryPlayer0D53_at0
    stz OBJ_WORK_E,x
    rts

; @original SpawnPlatformLow0D53 6C:9214
; WHAT IT DOES: Starts a platform at screen 3 line $A0, left edge, argument $80, and a kind $2E object that names its
; slot.
; HOW: Two FindFreeSlotFrom30 and StartObjectAtPlace. 16-bit: the new platform's OBJ_X is cleared by one word store (its slot doubled in X, X pushed and pulled); the Y halves stay a byte chain with the scroll's two byte arrays.
; Entry: X object. Exit: as the last instruction, call or jump left them.
SpawnPlatformLow0D53:
    .a8
    .i8
    CALL VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$C5
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    lda #$A0
    sec
    sbc ScrollY
    sta OBJ_Y,x
    lda #$03
    sbc ScrollYHiScreen
    sta OBJ_Y+1,x               ; the Y halves: a byte chain with the scroll's two byte arrays
    rep #$20
    .a16
    stz OBJ_X,x                 ; X 0, one word
    sep #$20
    .a8
    plx
    lda #$80
    sta OBJ_START_ARG,y
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$2E
    phx
    ldx <zBurstCount
    CALL VecStartObjectAtPlace
    txa
    plx
    sta OBJ_WORK_D,y
    lda #$80
    sta OBJ_START_ARG,y
SpawnPlatformLow0D53_at0:
    rts

; @original SpawnPlatformHigh0D53 6C:9255
; WHAT IT DOES: Starts a platform at line $40, X $28, argument $81; when the caller's OBJ_PIECE_PLACE is set, a kind
; $2E object with it.
; HOW: As SpawnPlatformLow0D53 (16-bit: OBJ_X $0028 is one word store).
; Entry: X object. Exit: as the last instruction, call or jump left them.
SpawnPlatformHigh0D53:
    .a8
    .i8
    CALL VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$C5
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    lda #$40
    sec
    sbc ScrollY
    sta OBJ_Y,x
    lda #$00
    sbc ScrollYHiScreen
    sta OBJ_Y+1,x               ; the Y halves: a byte chain with the scroll's two byte arrays
    rep #$20
    .a16
    lda #$0028
    sta OBJ_X,x                 ; X $28, one word
    sep #$20
    .a8
    plx
    lda #$81
    sta OBJ_START_ARG,y
    sty <zBurstCount
    lda OBJ_WORK_E,x
    beq @at0
    CALL VecFindFreeSlotFrom30
    bcc SpawnPlatformLow0D53_at0
    lda #$2E
    phx
    ldx <zBurstCount
    CALL VecStartObjectAtPlace
    txa
    plx
    sta OBJ_WORK_D,y
    lda #$80
    sta OBJ_START_ARG,y
@at0:
    rts

; @original BlockByState0D53 6C:929C
; WHAT IT DOES: A falling block's frame, by its state.
; HOW: A jump through the table at $92AE by OBJ_STATE. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockByState0D53:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BlockByState0D53Handlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original BlockStart0D53 6C:92B6
; WHAT IT DOES: Loop flags 2, sprite set 6, frame $63, next state.
; HOW: Stores.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockStart0D53:
    .a8
    .i8
    lda #$02
    sta OBJ_LOOP_FLAGS,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$63
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    rts

; @original BlockWaitForEvent0D53 6C:92C9
; WHAT IT DOES: Once event $7B is recorded, sets slot 0's two work bytes and goes on.
; HOW: BitOfIndex and EventFlags.
; Converted: calls of other files' routines are CALL.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockWaitForEvent0D53:
    .a8
    .i8
    lda #$7B
    CALL VecBitOfIndex
    and EventFlags,y
    beq @at0
    lda #$10
    sta OBJ_WORK_F
    lda #$A0
    sta OBJ_WORK_E
    inc OBJ_STATE,x
@at0:
    rts

; @original BlockFall0D53 6C:92E1
; WHAT IT DOES: After its wait falls to the line its number names, there thuds, draws its tiles, steps the number down
; and rises for the next; below 0 records the event and clears.
; HOW: A table of lines and one of waits by the number. 16-bit: the position $FFF0 is one word store (the slot doubled in Y); the line test (the position's two halves against a byte table) stays byte accesses.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockFall0D53:
    .a8
    .i8
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    rts
@at0:
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda OBJ_Y+1,x               ; the halves tested one at a time against a byte line
    sta <zTemp00
    lda OBJ_Y,x
    plx
    cmp BlockLines0D53,y
    bcc @at1
    lda <zTemp00
    bne @at1
    lda BlockLines0D53,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y                 ; the low byte alone
    stz OBJ_Y_FRAC,x
    lda #$4A
    CALL VecSoundCommand
    CALL BlockDrawTiles0D53
    dec OBJ_START_ARG,x
    lda OBJ_START_ARG,x
    bmi @at2
    ldy OBJ_START_ARG,x
    lda BlockWaits0D53,y
    sta OBJ_WORK_D,x
    txa
    asl a
    tay
    lda #$F8
    sta OBJ_VX+1,y              ; the speed's high byte alone (byte data)
    CALL VecApplyVelocityX
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_Y,y                 ; the position $FFF0, one word
    sep #$20
    .a8
@at1:
    rts
@at2:
    lda #$08
    sta StageVramBuffer+52
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original BlockDone0D53 6C:9357
; WHAT IT DOES: State 3: nothing.
; HOW: One RTS.
; Entry: X object. Exit: as the last instruction, call or jump left them.
BlockDone0D53:
    .a8
    .i8
    rts

; @original ActByState284InBank19_0D5A 70:AC35
; WHAT IT DOES: Runs ActByState0D2D_284 with bank $19 at $C000.
; HOW: TAM of zRamBaseBank + $19 into MPR6, the call, on to the bank restore ($AC57).
; Converted: the routine's own inline TAM is the hardware half ActByState284InBank19_0D5AMapBank; the call and the
; jump on to the bank restore (MapBank9AtC000_0D5A, hardware) stay.
; Entry: X object. Exit: as the last instruction, call or jump left them.
ActByState284InBank19_0D5A:
    .a8
    .i8
    CALL ActByState284InBank19_0D5AMapBank      ; hardware: the TAM that maps bank $19 above zRamBaseBank at $C000
    CALL ActByState0D2D_284
    JUMP MapBank9AtC000_0D5A

; @original RunBlockInBank4_0D5A 70:AC41
; WHAT IT DOES: Runs BlockByState0D53 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; Converted: the routine's own inline TAM is the hardware half RunBlockInBank4_0D5AMapBank; the call stays, and the
; bank restore (RestoreBank3At8000_0D5A, hardware) is jumped to as the original falls or branches into it.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunBlockInBank4_0D5A:
    .a8
    .i8
    CALL RunBlockInBank4_0D5AMapBank      ; hardware: the TAM that maps the bank four above zRamBaseBank at $8000 (MPR4)
    jsr BlockByState0D53
    JUMP RestoreBank3At8000_0D5A

; @original RunCarrierInBank4_0D5A 70:AC78
; WHAT IT DOES: Runs CarrierByState0D52 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; Converted: the routine's own inline TAM is the hardware half RunCarrierInBank4_0D5AMapBank; the call stays, and the
; bank restore (RestoreBank3At8000_0D5A, hardware) is jumped to as the original falls or branches into it.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunCarrierInBank4_0D5A:
    .a8
    .i8
    CALL RunCarrierInBank4_0D5AMapBank      ; hardware: the TAM that maps the bank four above zRamBaseBank at $8000 (MPR4)
    jsr CarrierByState0D52
    JUMP RestoreBank3At8000_0D5A

; @original RunPlatformInBank4_0D5A 70:AC8A
; WHAT IT DOES: Runs PlatformByState0D53 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; Converted: the routine's own inline TAM is the hardware half RunPlatformInBank4_0D5AMapBank; the call stays, and the
; bank restore (RestoreBank3At8000_0D5A, hardware) is jumped to as the original falls or branches into it.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunPlatformInBank4_0D5A:
    .a8
    .i8
    CALL RunPlatformInBank4_0D5AMapBank      ; hardware: the TAM that maps the bank four above zRamBaseBank at $8000 (MPR4)
    jsr PlatformByState0D53
    JUMP RestoreBank3At8000_0D5A

; @original RunLiftRoomInBank4_0D5A 70:AC96
; WHAT IT DOES: Runs SetUpLiftRoom0D52 with the bank four above the base at $8000.
; HOW: TAM into MPR4, the call, then bank three back (RestoreBank3At8000_0D5A).
; Converted: the routine's own inline TAM is the hardware half RunLiftRoomInBank4_0D5AMapBank; the call stays, and the
; bank restore (RestoreBank3At8000_0D5A, hardware) is jumped to as the original falls or branches into it.
; Entry: X object. Exit: as the last instruction, call or jump left them.
RunLiftRoomInBank4_0D5A:
    .a8
    .i8
    CALL RunLiftRoomInBank4_0D5AMapBank      ; hardware: the TAM that maps the bank four above zRamBaseBank at $8000 (MPR4)
    jsr SetUpLiftRoom0D52
    JUMP RestoreBank3At8000_0D5A

; ---- the disc's tables and lists this file reads (made into this file's bank by the build) ----
; @disc load stage 8
; @disc bytes CarrierWorkC0D52 6C:8F8C 33 at=CarrierWorkB0D52:2,CarrierFrameClass0D52:4,CarrierBoxDx0D52:19,CarrierBoxDy0D52:26
; @disc bytes LiftRoomRows 6C:9050 64
; @disc bytes PlatformVxLo0D53 6C:90BF 10 at=PlatformVyLo0D53:3,PlatformVyHi0D53:6
; @disc bytes BlockLines0D53 6C:9340 23 at=BlockWaits0D53:11
; @disc bytes List_6C_8FB5 6C:8FB5 9
; @disc bytes List_6C_8FBE 6C:8FBE 5
; @disc bytes List_6C_8FC3 6C:8FC3 9
; @disc bytes List_6C_8FCC 6C:8FCC 11
; @disc bytes List_6C_9203 6C:9203 17
; @disc bytes Records_70_AA05 70:AA05 48
; @disc bytes Records_70_AE52 70:AE52 84
; @disc bytes Records_70_AEA7 70:AEA7 132
; @disc bytes Records_70_AF37 70:AF37 228
; @disc ptrs CarrierLists0D52 6C:8FAD 4
; @disc ptrs CarrierRecords0D52 70:AD92 96
; @disc code CarrierByState0D52Handlers 6C:8E02 6 map=4000:69 pick=8E0E:CarrierStart0D52,8E84:CarrierApproach0D52,8E8F:CarrierWaitForRider0D52,8ECB:CarrierPickUp0D52,8F0E:CarrierWalkAway0D52,8F2B:CarrierPutDown0D52
; @disc code PlatformByState0D53Handlers 6C:90A2 4 map=4000:69 pick=90C9:PlatformStart0D53,90DA:PlatformTravel0D53,913E:PlatformSwing0D53,9171:PlatformReturn0D53
; @disc code BlockByState0D53Handlers 6C:92AE 4 map=4000:69 pick=92B6:BlockStart0D53,92C9:BlockWaitForEvent0D53,92E1:BlockFall0D53,9357:BlockDone0D53
