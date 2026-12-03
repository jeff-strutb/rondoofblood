; calls_b23.s: asm/rondo/object/calls_b23.s converted for the SA-1 (snes/game/CONVENTIONS.md): 14 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export SparkFromSlot10_072D, SwitchPlatform0EC0, ReleaseOnStateChange0EC0, LeadOrLaunch101E
.export GateStates101E, DriftingBackground1020, SlideWithCosine10CC, LoadDelaysAtRandom10CD
.export BounceThenOpen117A, LoadLeapByKind117E, WalkByStateList12DD, BounceThenOpen161A
.export LoadColumnOfFour161E, DropThenScatter16CC

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 25 27
; @disc bytes List072D_C08E 71:C08E 17
; @original SparkFromSlot10_072D 71:C039
; WHAT IT DOES: A spark thrown from slot $10, falling until its list ends.
; HOW: The calls in turn. 16-bit: the list pointer; OBJ_VX and OBJ_VY set by word stores; OBJ_VY plus $0018 as one word add (the slot doubled in Y). The velocity high bytes set alone stay byte stores. Flags at exit: dead (the object loop ignores them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
SparkFromSlot10_072D:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_FLIP+16
    sta OBJ_SPRITE_FLIP,x
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y              ; the high bytes alone (byte data)
    lda #$E0
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    lda #$0200
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List072D_C08E)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    rts

; @original SwitchPlatform0EC0 71:DBCC
; WHAT IT DOES: Stood on: starts a kind $4A object with a count, goes down, holds the player, state on.
; HOW: The calls in turn. 16-bit: OBJ_VY set to $0140 by one word store (the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
SwitchPlatform0EC0:
    .a8
    .i8
    lda #$30
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at0
    ldy #$10
    CALL VecClearObjectInY
    lda #$4A
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_G,x
    sta OBJ_START_ARG,y
    cmp #$03
    bcs @at1
    inc OBJ_WORK_G,x
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0140
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$01
    sta OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_E,x
    lda #$C0
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda OBJ_LOOP_FLAGS,x
    ora #$01
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc load stage 9
; @disc bytes ReleaseOnStateChange0EC0Items 71:DDF0 4
; @disc bytes ReleaseOnStateChange0EC0Lasts 71:DDF4 2
; @original ReleaseOnStateChange0EC0 71:DD9F
; WHAT IT DOES: When $DC1D changes the state, throws the item for OBJ_WORK_G (by zField93 for the last).
; HOW: The calls in turn. 16-bit: OBJ_VX of the new slot set to $0180 by one word store (the slot doubled in X, X pushed and pulled; Y kept). The offsets added to the low bytes of OBJ_X and OBJ_Y and the vertical speed's high byte are byte data. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
ReleaseOnStateChange0EC0:
    .a8
    .i8
    lda OBJ_STATE,x
    pha
    CALL PointCallThenCount0EC0
    pla
    cmp OBJ_STATE,x
    beq @at0
    ldy OBJ_WORK_G,x
    lda ReleaseOnStateChange0EC0Items,y
    cmp #$FF
    bne @at1
    ldy #$00
    lda <zField93
    cmp #$07
    bne @at2
    iny
@at2:
    lda ReleaseOnStateChange0EC0Lasts,y
@at1:
    ldy #$11
    CALL VecClearObjectInY
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    lda #$E8
    clc
    adc OBJ_Y,x                 ; the low bytes alone, against 8-bit offsets (byte data)
    sta OBJ_Y,x
    lda #$F0
    clc
    adc OBJ_X,x
    sta OBJ_X,x
    lda #$FA
    sta OBJ_VY+1,x
    rep #$20
    .a16
    lda #$0180
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$50
    sta OBJ_INVULN_TIMER,y
@at0:
    rts

; @disc load stage 10
; @disc bytes LeadOrLaunch101ELags 71:CC1B 16
; @original LeadOrLaunch101E 71:CCA5
; WHAT IT DOES: While slot $10's OBJ_WORK_M is 1 follows the trail at its lag; else launches on its own angle, state on.
; HOW: The calls in turn. 16-bit: the speed word zTemp00-01 (low byte 0, high byte OBJ_WORK_I) is one word store; OBJ_VY halved by an arithmetic shift right of the word (cmp #$8000 / ror), the slot doubled in Y. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
LeadOrLaunch101E:
    .a8
    .i8
    CALL FollowPreviousWithSlot16_101E
    lda OBJ_WORK_M+16
    cmp #$01
    beq @at0
    stz OBJ_WORK_J,x
    rep #$20
    .a16
    lda OBJ_WORK_I,x
    and #$00FF
    xba
    sta <zTemp00                ; the speed word: low byte 0, high byte OBJ_WORK_I
    sep #$20
    .a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    cmp #$8000
    ror a
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    inc OBJ_STATE,x
    rts
@at0:
    ldy OBJ_WORK_D,x
    lda LeadOrLaunch101ELags,y
    tay
    rep #$20
    .a16
    lda OBJ_WORK_I,x
    and #$00FF
    xba
    sta <zTemp00                ; the speed word: low byte 0, high byte OBJ_WORK_I
    sep #$20
    .a8
    lda OverlayRamC7FC,y
    sta OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    cmp #$8000
    ror a
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    rts

; @original GateStates101E 71:CFF5
; WHAT IT DOES: In state 0 loads the gate and starts its marker (the code of StartMarkerLeft101F); other states go to $D027.
; HOW: The calls in turn. 16-bit: the marker slot's OBJ_X minus $50 as one word subtract (the slot doubled in X, X pushed and pulled; Y kept). Flags at exit: dead (the object loop ignores them).
; The original runs on into StartMarkerLeft101F from here: its instructions follow (labels @tail, @off).
; Entry: X object. Exit: as the last call, compare or load left them.
GateStates101E:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @skip1
    JUMP GateLaterStates101F
@skip1:
    CALL VecLoadObjectRecord
    lda #$12
    sta OBJ_FRAME,x
    lda OBJ_KIND-2,x
    cmp #$BB
@tail:
    beq @t0
    txa
    dec a
    dec a
    tay
    CALL VecClearObjectInY
    lda #$BB
    CALL VecStartObjectAtPlace
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X,x
    sec
    sbc #$0050
    sta OBJ_X,x
    sep #$20
    .a8
    plx
@t0:
    rts

; @disc bytes DriftingBackground1020Heights 71:D9E2 8
; @disc bytes DriftingBackground1020Speeds 71:DA5A 8
; @original DriftingBackground1020 71:D9EA
; WHAT IT DOES: A drifting piece by slot and speed, wrapped from the left edge to the right.
; HOW: The calls in turn. 16-bit: OBJ_VX loaded from the speed table by one word copy (the slot doubled in X, X pushed and pulled). The height's low byte and the position's halves, tested and set one at a time, stay byte accesses (the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
DriftingBackground1020:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    txa
    and #$03
    sta OBJ_WORK_D,x
    txa
    sec
    sbc #$48
    tay
    lda DriftingBackground1020Heights,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y                 ; the low byte alone (byte data)
    rts
@at0:
    lda OBJ_START_ARG,x
    bne @at1
    lda OBJ_WORK_D,x
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda DriftingBackground1020Speeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
@at1:
    CALL MoveWithScrollY1020
    txa
    asl a
    tay
    lda OBJ_X+1,y               ; the halves tested and set alone (byte data)
    cmp #$FF
    bne @at2
    lda OBJ_X,y
    bmi @at2
    lda #$01
    sta OBJ_X+1,y
@at2:
    rts

; @disc load scene 5 0 67 69
; @disc bytes SlideWithCosine10CCSpeeds 70:BB48 8
; @original SlideWithCosine10CC 70:BAF9
; WHAT IT DOES: Slides at the facing's speed, with a cosine sway while OBJ_WORK_N is 0, until it lands.
; HOW: The calls in turn. 16-bit: the value word zTemp00-01 for the cosine ($0050) is one word store; OBJ_VX is the sway product (zProduct1-2) plus the speed table word, one word add, or the table word alone (the slot doubled in X, X pushed and pulled). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
SlideWithCosine10CC:
    .a8
    .i8
    lda OBJ_WORK_N,x
    bne @at0
    rep #$20
    .a16
    lda #$0050
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    lda OBJ_WORK_G,x
    clc
    adc #$02
    sta OBJ_WORK_G,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda <zProduct1
    clc
    adc SlideWithCosine10CCSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$04
    CALL VecStopOnLanding
    rts
@at0:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda SlideWithCosine10CCSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$04
    CALL VecStopOnLanding
    rts

; @disc bytes LoadDelaysAtRandom10CDBases 71:C088 2
; @disc bytes LoadDelaysAtRandom10CDSideSpeeds 71:C08A 4
; @disc bytes LoadDelaysAtRandom10CDArgSpeeds 71:C08E 4
; @disc bytes LoadDelaysAtRandom10CDPairs 71:C092 8
; @original LoadDelaysAtRandom10CD 71:C035
; WHAT IT DOES: Loads random waits and speeds, by the start argument or the player's side.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadDelaysAtRandom10CD:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq @at0
    CALL VecNextRandom
    and #$3F
    clc
    adc #$A0
    sta OBJ_WORK_D,x
    CALL VecNextRandom
    and #$03
    tay
    lda LoadDelaysAtRandom10CDArgSpeeds,y
    sta OBJ_WORK_G,x
    bra @at1
@at0:
    CALL VecSideOfPlayer
    and #$01
    tay
    CALL VecNextRandom
    and #$7F
    clc
    adc LoadDelaysAtRandom10CDBases,y
    sta OBJ_WORK_D,x
    CALL VecNextRandom
    and #$03
    tay
    lda LoadDelaysAtRandom10CDSideSpeeds,y
    sta OBJ_WORK_G,x
@at1:
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda LoadDelaysAtRandom10CDPairs,y
    sta OBJ_WORK_F,x
    lda LoadDelaysAtRandom10CDPairs+1,y
    sta OBJ_WORK_E,x
    rts

; @disc load stage 11
; @disc bytes BounceThenOpen117ACounts 70:B072 8
; @disc bytes BounceThenOpen117AHolds 70:B077 64
; @disc bytes BounceThenOpen117ASpeeds 70:B078 64
; @original BounceThenOpen117A 70:A8BC
; WHAT IT DOES: A hit piece bounces a few times (sound $19), then notes itself broken in zField8F and becomes what it holds.
; HOW: The calls in turn. The speeds are set by their high bytes alone (the original stores only those): byte accesses, the slot doubled in X or Y. No 16-bit quantity. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
BounceThenOpen117A:
    .a8
    .i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen117ACounts,y
    bcs @at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    phx
    txa
    asl a
    tax
    lda BounceThenOpen117AHolds+1,y
    sta OBJ_VX+1,x              ; the high bytes alone (byte data)
    lda BounceThenOpen117ASpeeds+1,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    rts
@at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen117AHolds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y              ; the high bytes alone (byte data)
    sta OBJ_VY+1,y
    rts

; @disc bytes LoadLeapByKind117ESpeeds 71:C856 6
; @disc bytes LoadLeapByKind117EReaches 71:C85C 16
; @original LoadLeapByKind117E 71:C805
; WHAT IT DOES: Loads and leaps: by OBJ_WORK_E, or for 2 by the distance to the player; mirrored by facing.
; HOW: The calls in turn. 16-bit: OBJ_VX loaded from the speed or reach table by one word copy, OBJ_VY cleared by one word store (the slot doubled in X, X pushed and pulled); the lift's high byte alone stays a byte store. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadLeapByKind117E:
    .a8
    .i8
    CALL VecLoadObjectRecord
    CALL SpeedByWorkEAndMove117E
    lda #$38
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    cmp #$02
    beq @at0
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadLeapByKind117ESpeeds,y
    sta OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
@at2:
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
    lda #$01
    sta OBJ_WORK_D,x
@at1:
    rts
@at0:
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
    lda LoadLeapByKind117EReaches,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FB
    sta OBJ_VY+1,x              ; the high byte alone (byte data)
    plx
    bra @at2

; @disc load stage 12
; @disc bytes WalkByStateList12DDSpeeds 71:C4D2 4
; @disc ptrs WalkByStateList12DDLists 71:C4D6 2
; @disc bytes List12DD_C4DA 71:C4DA 13
; @disc bytes List12DD_C4E7 71:C4E7 13
; @original WalkByStateList12DD 71:C482
; WHAT IT DOES: On each new frame of the state's list walks at OBJ_WORK_E's speed, turning at walls.
; HOW: The calls in turn. 16-bit: the list pointer is one word copy from the table, OBJ_VX one word copy from the speed table (the slot doubled in X, X pushed and pulled). The speed's sign bit is read from its high byte alone (the slot doubled in Y). Flags at exit: dead (the object loop ignores them).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkByStateList12DD:
    .a8
    .i8
    lda OBJ_STATE,x
    sec
    sbc #$02
    asl a
    tay
    rep #$20
    .a16
    lda WalkByStateList12DDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WalkByStateList12DDSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    lda #$06
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y              ; the sign of the speed: its high byte alone (byte data)
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @at1
@at0:
    rts
@at1:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @disc load stage 14
; @disc bytes BounceThenOpen161ACounts 70:B0A2 8
; @disc bytes BounceThenOpen161AHolds 70:B0A7 64
; @disc bytes BounceThenOpen161ASpeeds 70:B0A8 64
; @original BounceThenOpen161A 70:A8BC
; WHAT IT DOES: A hit piece bounces a few times (sound $19), then notes itself broken in zField8F and becomes what it holds.
; HOW: The calls in turn. The speeds are set by their high bytes alone (the original stores only those): byte accesses, the slot doubled in X or Y. No 16-bit quantity. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
BounceThenOpen161A:
    .a8
    .i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen161ACounts,y
    bcs @at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    phx
    txa
    asl a
    tax
    lda BounceThenOpen161AHolds+1,y
    sta OBJ_VX+1,x              ; the high bytes alone (byte data)
    lda BounceThenOpen161ASpeeds+1,y
    sta OBJ_VY+1,x
    plx
    CALL VecApplyVelocity
    rts
@at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen161AHolds,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y              ; the high bytes alone (byte data)
    sta OBJ_VY+1,y
    rts

; @original LoadColumnOfFour161E 71:CB3B
; WHAT IT DOES: The first of four starts three more, $20 apart to the left; the fourth shows frame 4.
; HOW: The calls in turn. 16-bit: each new slot's OBJ_X is the previous slot's minus $20, one word subtract (the slot doubled in X, X pushed and pulled; Y the slot). Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadColumnOfFour161E:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_WORK_G,x
    and #$0F
    sta OBJ_START_ARG,x
    and #$03
    sta OBJ_WORK_D,x
    bne @at0
    lda #$03
    sta <zTemp00
    txa
    inc a
    tay
@at1:
    CALL VecClearObjectInY
    lda #$A1
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_G-1,y
    inc a
    sta OBJ_START_ARG,y
    sta OBJ_WORK_G,y
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_X-2,x
    sec
    sbc #$0020
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    iny
    dec <zTemp00
    bne @at1
@at0:
    lda OBJ_WORK_D,x
    cmp #$03
    bne @at2
    lda #$04
    sta OBJ_FRAME,x
@at2:
    rts

; @original DropThenScatter16CC 70:BCA5
; WHAT IT DOES: Falls to Y $B8 and breaks into six numbered kind $2C pieces.
; HOW: The calls in turn. 16-bit: OBJ_VY plus $0018 as one word add (the slot doubled in Y); the position's low byte alone is a byte access. Flags at exit: dead (the object loop ignores them).
; Entry: X object. Exit: as the last call, compare or load left them.
DropThenScatter16CC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$1F
    sta OBJ_FRAME,x
    rts
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y,y                 ; the position's low byte alone (byte data)
    cmp #$B8
    bcc @at1
    lda #$B8
    sta OBJ_Y,y
    stz <zTemp00
@at3:
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$2C
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    inc <zTemp00
    lda <zTemp00
    cmp #$06
    bcc @at3
@at2:
    JUMP VecClearObject
@at1:
    rts

