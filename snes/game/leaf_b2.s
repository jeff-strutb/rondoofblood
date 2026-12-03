; Small leaf routines of the stage overlays (second group, continued): asm/rondo/object/leaf_b2.s converted for the SA-1. The tables
; are the disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words reached with the slot doubled in Y (or X); the registers and flags
; the original keeps are kept.

.p816
.include "state.inc"
.include "slot.inc"

.export SpeedByFacingAndStep0EBE, ScreenTileAddress0ECB, PlaceAtLevelWhenCount117B, SpeedXTowardTarget117B
.export HitBoxByFrameRow117F, HitStopToState6_12DC, SwingStep13FD, LaunchByFacing18DB

.segment "CODE"
.a8
.i8


; @original SpeedByFacingAndStep0EBE 71:C907
; WHAT IT DOES: Gives the object the speeds of its facing and OBJ_WORK_D from the tables at $C934, and counts its state on
; (Stage 09's overlay).
; HOW: Loads, adds and stores in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; SpeedByFacingAndStep0EBERows: the first row by facing
; @disc load scene 60
; @disc bytes SpeedByFacingAndStep0EBERows 71:C934 2
; SpeedByFacingAndStep0EBESpeeds: X then Y speed words, four bytes a row
; @disc load scene 60
; @disc bytes SpeedByFacingAndStep0EBESpeeds 71:C936 40
SpeedByFacingAndStep0EBE:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    lda SpeedByFacingAndStep0EBERows,y
    sta <zTemp00
    lda OBJ_WORK_D,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    SLOT2X
    rep #$20
.a16
    lda SpeedByFacingAndStep0EBESpeeds,y
    sta OBJ_VX,x
    lda SpeedByFacingAndStep0EBESpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    inc OBJ_STATE,x
    rts

; @original ScreenTileAddress0ECB 74:D558
; WHAT IT DOES: The tile map address (zTemp07 high, zTemp05 low) of the screen point zTemp00-01 along X, zTemp02-03 along Y, with
; the scroll added (Stage 09's overlay).
; HOW: Loads, adds and stores in turn.
; 16-bit: zTemp00, ScrollX, zTemp04, zTemp02, ScrollY, zTemp06 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: nothing. Exit: X and Y kept; no caller reads a register after it.
ScreenTileAddress0ECB:
.a8
.i8
    rep #$20
.a16
    lda <zTemp00
    clc
    adc ScrollX
    sta <zTemp04
    lsr a
    lsr a
    lsr a
    and #$003F
    sep #$20
.a8
    sta <zTemp05
    rep #$20
.a16
    lda <zTemp02
    clc
    adc ScrollY
    sta <zTemp06
    and #$01FF
    asl a
    asl a
    asl a
    sep #$20
.a8
    xba
    sta <zTemp07
    xba
    and #$C0
    clc
    adc <zTemp05
    sta <zTemp05
    rts

; @original PlaceAtLevelWhenCount117B 70:B14A
; WHAT IT DOES: With OBJ_WORK_F 0 and OBJ_WORK_G-H at the count the table at $B112 gives for its start argument, puts the object at
; the level X kept in OBJ_WORK_J-K (Stage 0B's overlay).
; HOW: Loads, adds and stores in turn.
; 16-bit: OBJ_X as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; PlaceAtLevelWhenCount117BCounts: OBJ_WORK_H then G by start argument
; @disc load scene 72
; @disc bytes PlaceAtLevelWhenCount117BCounts 70:B112 32
PlaceAtLevelWhenCount117B:
.a8
.i8
    lda OBJ_WORK_F,x
    bne @at0
    lda OBJ_START_ARG,x
    asl a
    tay
    lda OBJ_WORK_H,x
    cmp PlaceAtLevelWhenCount117BCounts,y
    bne @at0
    lda OBJ_WORK_G,x
    cmp PlaceAtLevelWhenCount117BCounts+1,y
    bne @at0
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
.a16
    pha
    sep #$20
.a8
    lda OBJ_WORK_J,x
    xba
    lda OBJ_WORK_K,x
    rep #$20
.a16
    sec
    sbc 1,s
    sta OBJ_X,y
    pla
    sep #$20
.a8
@at0:
    rts

; @original SpeedXTowardTarget117B 70:B26F
; WHAT IT DOES: Adds the step the table at $B1D0 gives for OBJ_WORK_F to the X speed until it is the target at $B1CC (Stage 0B's
; overlay).
; HOW: Loads, adds and stores in turn.
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; SpeedXTowardTarget117BTargets: the X speed to reach, a word each
; @disc load scene 72
; @disc bytes SpeedXTowardTarget117BTargets 70:B1CC 4
; SpeedXTowardTarget117BSteps: the step toward it, a word each
; @disc load scene 72
; @disc bytes SpeedXTowardTarget117BSteps 70:B1D0 4
SpeedXTowardTarget117B:
.a8
.i8
    lda OBJ_WORK_F,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda OBJ_VX,x
    cmp SpeedXTowardTarget117BTargets,y
    sep #$20
.a8
    XKEEP
    bne @at0
    rts
@at0:
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_VX,x
    adc SpeedXTowardTarget117BSteps,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    rts

; @original HitBoxByFrameRow117F 71:D2D4
; WHAT IT DOES: Gives the object the hit box of its frame's row, 8 wider (Stage 0B's overlay).
; HOW: Loads, adds and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; HitBoxByFrameRow117FRows: a box number by frame less 2
; @disc load scene 72
; @disc bytes HitBoxByFrameRow117FRows 71:D2FD 43
; HitBoxByFrameRow117FBoxes: X and Y offset, half width and half height
; @disc load scene 72
; @disc bytes HitBoxByFrameRow117FBoxes 71:D8A6 232
HitBoxByFrameRow117F:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$02
    tay
    lda HitBoxByFrameRow117FRows,y
    asl a
    asl a
    tay
    lda HitBoxByFrameRow117FBoxes,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrameRow117FBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrameRow117FBoxes+2,y
    clc
    adc #$08
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrameRow117FBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original HitStopToState6_12DC 70:BB5C
; WHAT IT DOES: Under state 6, once hit: stopped with no hit box, the animation restarted, state 6 (Stage 0C's overlay).
; HOW: Loads, adds and stores in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: X kept; no caller reads a register after it.
HitStopToState6_12DC:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_HITBOX_ON,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SwingStep13FD 71:C3F2
; WHAT IT DOES: Counts OBJ_WORK_F on by 4, gives zero page $9E the byte at $C41E its bit 7 picks, and adds half a step to
; OBJ_WORK_G-H up to $18 (secret stage 0C's overlay).
; HOW: Loads, adds and stores in turn.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; SwingStep13FDHalves: zero page $9E by the half of the swing
; @disc load scene 78
; @disc bytes SwingStep13FDHalves 71:C41E 2
SwingStep13FD:
.a8
.i8
    lda OBJ_WORK_F,x
    clc
    adc #$04
    sta OBJ_WORK_F,x
    rol a
    rol a
    and #$01
    tay
    lda SwingStep13FDHalves,y
    sta <zRasterStage
    lda OBJ_WORK_G,x
    cmp #$18
    bcs @at0
    lda OBJ_WORK_H,x
    clc
    adc #$80
    sta OBJ_WORK_H,x
    lda OBJ_WORK_G,x
    adc #$00
    sta OBJ_WORK_G,x
@at0:
    rts

; @original LaunchByFacing18DB 70:B483
; WHAT IT DOES: The hit box off, the animation restarted, frame $11, OBJ_WORK_E 32 and the X speed of its facing; the substate is
; counted on (Stage 10's overlay).
; HOW: Loads, adds and stores in turn.
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: X kept; no caller reads a register after it.
; LaunchByFacing18DBSpeeds: the X speed by facing, a word each
; @disc load scene 87
; @disc bytes LaunchByFacing18DBSpeeds 70:B4AB 4
LaunchByFacing18DB:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$11
    sta OBJ_FRAME,x
    lda #$20
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LaunchByFacing18DBSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    XKEEP
    inc OBJ_SUBSTATE,x
    rts

