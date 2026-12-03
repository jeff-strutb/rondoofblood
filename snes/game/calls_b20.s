; calls_b20.s: asm/rondo/object/calls_b20.s converted for the SA-1 (snes/game/CONVENTIONS.md): 19 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export RainKind9D_09EC, ChargeThenBrake0B4C, FlyFromSlot10_0B4C, ExitByDoor0EBA
.export BoxBesidePrevious101B, LoadSegmentByArg101D, StartLeaderAndTrail101E, WrapToTop10CC
.export LandStartShield10CC, HoldThenDrop117F, ListThrow117F, SinkToB0_12DB
.export FallingBit12DE, BobUntilRandom161B, LoadWithPartner161C, BoxByPreviousFrame161C
.export ExitByDoor161F, ChooseByEdge18DC, DriftSpitting18DC

.segment "CODE"
.a8
.i8

; A single byte of a word field (the original's lone OBJ_VX_HI store and the like) is reached with the slot doubled: WORD_X / WORD_Y double
; X / Y (the old value kept on the stack; A and every flag kept), XKEEP / YKEEP (slot.inc) put it back, A and every flag kept.
; Every access of a whole word is one 16-bit access (rep #$20 ... sep #$20), the doubled slot in Y.
.macro WORD_X
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro


; @original RainKind9D_09EC 70:BF68
; WHAT IT DOES: Moves to a random X; every other count starts a kind $9D object (a quarter of them in the other slots).
; HOW: The calls in turn. OBJ_Y is set by one 16-bit store; OBJ_X's high byte alone stays a byte store.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; Entry: X object. Exit: as the last call, compare or load left them.
RainKind9D_09EC:
    .a8
    .i8
    inc OBJ_WORK_D,x
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$00
    sta OBJ_X+1,y
    rep #$20
    .a16
    lda #$00C0
    sta OBJ_Y,y
    sep #$20
    .a8
    rts
@at0:
    CALL VecNextRandom
    WORD_X
    sta OBJ_X,x
    XKEEP
    lda OBJ_WORK_D,x
    and #$01
    bne @at1
    CALL VecNextRandom
    and #$03
    beq @at2
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$9D
    JUMP VecStartObjectAtPlace
@at2:
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$9D
    JUMP VecStartObjectAtPlace
@at1:
    rts

; @disc load scene 5 0 43 45
; @disc bytes ChargeThenBrake0B4CRuns 70:BA38 2
; @disc bytes ChargeThenBrake0B4CBrakes 70:BA3A 2
; @disc bytes List0B4C_BA3C 70:BA3C 7
; @original ChargeThenBrake0B4C 70:B9F6
; WHAT IT DOES: Runs the list at $BA3C moving two steps a frame; at its end sound $B6, a slower speed, substate on.
; HOW: The calls in turn. OBJ_VX and OBJ_VY are set by 16-bit stores (the brake as the high byte, XBA).
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ChargeThenBrake0B4C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List0B4C_BA3C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    ldy OBJ_FACING_LEFT,x
    lda ChargeThenBrake0B4CRuns,y
    WORD_X
    sta OBJ_VX+1,x
    XKEEP
    CALL MoveXAndProbeWallBounce
    JUMP MoveXAndProbeWallBounce
@at0:
    lda #$B6
    CALL VecSoundCommand
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_F,x
    tay
    lda ChargeThenBrake0B4CBrakes,y
    pha
    txa
    asl a
    tay
    pla
    xba                         ; the brake as the high byte, the low byte 0
    lda #$00
    rep #$20
    .a16
    sta OBJ_VX,y
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$19
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @disc bytes FlyFromSlot10_0B4CSpeeds 70:BF4A 2
; @disc bytes FlyFromSlot10_0B4CBoxes 70:BF51 4
; @disc bytes List0B4C_BF4C 70:BF4C 5
; @original FlyFromSlot10_0B4C 70:BF0C
; WHAT IT DOES: Held a step ahead of slot $10 by the facing, its box sized by its frame.
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyFromSlot10_0B4C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    rep #$20
    .a16
    lda #.loword(List0B4C_BF4C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy #$10
    CALL VecCopyObjectPlaceBack
    ldy OBJ_FACING_LEFT,x
    lda FlyFromSlot10_0B4CSpeeds,y
    WORD_X
    sta OBJ_VX+1,x
    lda #$08
    sta OBJ_VY+1,x
    XKEEP
    CALL VecApplyVelocity
    lda OBJ_FRAME,x
    sec
    sbc #$01
    asl a
    tay
    lda FlyFromSlot10_0B4CBoxes,y
    sta OBJ_HITBOX_HALF_W,x
    lda FlyFromSlot10_0B4CBoxes+1,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original ExitByDoor0EBA 70:AFD5
; WHAT IT DOES: Waits for the player within $60, fades the CD music; 128 counts on asks the mode for what comes next (zFieldA3 9).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ExitByDoor0EBA:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$03
    sta OBJ_FRAME,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at2
    phx
    lda #$0C
    CALL BiosCdFade
    plx
    inc OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    dec OBJ_WORK_D,x
    bne @at2
    lda ExitDoorFlags26EF
    and #$FC
    sta ExitDoorFlags26EF
    SMB_KEEP 1, <zModeEvents
    lda #$09
    sta <zFieldA3
    rts

; @disc load stage 10
; @disc bytes BoxBesidePrevious101BOffsets 70:B1E8 32
; @original BoxBesidePrevious101B 70:B1A8
; WHAT IT DOES: In the previous slot's place; a box of $0C while that slot shows frames $06-$15.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
BoxBesidePrevious101B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_FRAME-1,x
    cmp #$06
    bcc @at1
    cmp #$16
    bcs @at1
    sec
    sbc #$06
    asl a
    tay
    lda BoxBesidePrevious101BOffsets,y
    sta OBJ_HITBOX_DX,x
    lda BoxBesidePrevious101BOffsets+1,y
    sta OBJ_HITBOX_DY,x
    lda #$0C
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    rts
@at1:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @disc bytes LoadSegmentByArg101DBoxes 71:C065 56
; @original LoadSegmentByArg101D 71:C025
; WHAT IT DOES: With the player on one side only: loads with its box and delay by the start argument.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadSegmentByArg101D:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_K,x
    lda #$A0
    sta OBJ_WORK_I,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    lda LoadSegmentByArg101DBoxes,y
    sta OBJ_HITBOX_DX,x
    lda LoadSegmentByArg101DBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda LoadSegmentByArg101DBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda LoadSegmentByArg101DBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    lda #$03
    sta OBJ_WORK_A+17
    rts

; @original StartLeaderAndTrail101E 71:C8B2
; WHAT IT DOES: Loads, fills the 128-byte trail with $40 and starts fifteen numbered kind $C2 pieces in the next slots.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartLeaderAndTrail101E:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    beq @at0
    lda #$80
    sta OBJ_SPRITE_FLIP,x
@at0:
    lda #$48
    sta OBJ_WORK_K,x
    lda #$40
    sta OBJ_WORK_D,x
    ldy #$00
@at1:
    sta OverlayRamC7FC,y
    iny
    cpy #$80
    bcc @at1
    txa
    tay
    iny
    lda #$0F
    sta <zTemp00
    stz <zTemp01
@at2:
    CALL VecClearObjectInY
    lda #$C2
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_D,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at2
    rts

; @disc load scene 5 0 67 69
; @disc bytes WrapToTop10CCPlaces 70:B90B 2
; @original WrapToTop10CC 70:B8C9
; WHAT IT DOES: Once above the screen before, comes back at the top at one of two places, state 5.
; HOW: The calls in turn. OBJ_X, OBJ_Y and OBJ_VY are set by 16-bit stores in one run; the byte compares of OBJ_Y's high byte stay bytes.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; Entry: X object. Exit: as the last call, compare or load left them.
WrapToTop10CC:
    .a8
    .i8
    CALL VecApplyVelocityY
    WORD_X
    lda OBJ_Y+1,x
    XKEEP
    cmp #$FE
    bne @at0
    lda #$80
    sta OBJ_SCROLL_BAND,x
    stz <zRasterStage
    lda ScrollXHiScreen
    lsr a
    lsr a
    and #$01
    tay
    lda WrapToTop10CCPlaces,y
    pha
    txa
    asl a
    tay
    pla
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y                 ; X from the table's byte (high byte 0), Y $FFC0, VY 0
    lda #$FFC0
    sta OBJ_Y,y
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$98
    sta OBJ_FRAME,x
    lda #$05
    sta OBJ_STATE,x
    stz <zRasterStage
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LandStartShield10CC 70:B9C0
; WHAT IT DOES: On landing: two kind $2D objects in slots $11-$12, hit-tested and armed, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LandStartShield10CC:
    .a8
    .i8
    CALL LandBelow90OrFall10CC
    bcc @at0
    ldy #$11
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    lda #$03
    sta OBJ_WORK_A,x
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$02
    sta OBJ_WORK_C,x
    lda #$16
    sta OBJ_WORK_B,x
    lda #$87
    sta OBJ_PACE,x
    stz OBJ_WORK_G,x
    lda #$80
    sta OBJ_WORK_F,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original HoldThenDrop117F 71:D3D8
; WHAT IT DOES: Holds the player (forced pad) for OBJ_WORK_D counts, then a list channel and a kind $34 object off the left.
; HOW: The calls in turn. OBJ_X of the new object is one 16-bit store.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; Entry: X object. Exit: as the last call, compare or load left them.
HoldThenDrop117F:
    .a8
    .i8
    lda #$10
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    stz HitAttackFlags
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$83
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    txa
    clc
    adc #$03
    tay
    CALL VecClearObjectInY
    lda #$34
    CALL VecStartObjectAtPlace
    tya
    asl a
    tay
    rep #$20
    .a16
    lda #$FFE0
    sta OBJ_X,y
    sep #$20
    .a8
    tya
    lsr a
    tay
    lda #$01
    sta OBJ_START_ARG,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 11
; @disc bytes List117F_D642 71:D642 27
; @original ListThrow117F 71:D600
; WHAT IT DOES: Throws kind $36 at frame $25, OBJ_WORK_K more times, then goes to $D65D.
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThrow117F:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List117F_D642)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$25
    bne @at1
    lda #$1B
    CALL VecSoundCommand
    lda #$E1
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$36
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at1:
    rts
@at0:
    lda OBJ_WORK_K,x
    bne @at2
    JUMP NextWaitToState3_117F
@at2:
    dec OBJ_WORK_K,x
    lda #$06
    sta OBJ_ANIM_STEP,x
    rts

; @disc load stage 12
; @disc bytes List12DB_B682 70:B682 5
; @original SinkToB0_12DB 70:B643
; WHAT IT DOES: Sinks faster each count; at Y $B0 stops, a wait of $20, substate on.
; HOW: The calls in turn. OBJ_VY is one 16-bit add (its Z is dead: an 8-bit load follows).
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
SinkToB0_12DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List12DB_B682)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    CALL RasterWhenLow12DB
    CALL DripWhenLow12DB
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
    WORD_X
    lda OBJ_Y+1,x
    XKEEP
    bne @at0
    WORD_X
    lda OBJ_Y,x
    XKEEP
    cmp #$B0
    bcc @at0
    lda #$B0
    WORD_X
    sta OBJ_Y,x
    XKEEP
    lda #$20
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FallingBit12DE 71:CF43
; WHAT IT DOES: Starts above the screen with one of two frames and falls until below the first screen.
; HOW: The calls in turn. OBJ_Y set and OBJ_VY added as 16-bit words.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; Entry: X object. Exit: as the last call, compare or load left them.
FallingBit12DE:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$00
    sta OBJ_X+1,y
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_Y,y
    sep #$20
    .a8
    CALL VecNextRandom
    and #$01
    clc
    adc #$8D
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
    WORD_X
    lda OBJ_Y+1,x
    XKEEP
    cmp #$01
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @disc load stage 14
; @disc bytes List161B_B298 70:B298 9
; @original BobUntilRandom161B 70:B255
; WHAT IT DOES: Bobs by the cosine of OBJ_WORK_D until a 1-in-256 chance: then a wait of 8-39, state on.
; HOW: The calls in turn. The scale zTemp00-01 is one 16-bit store and OBJ_VY takes zProduct1-2 in one 16-bit load and store.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
BobUntilRandom161B:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List161B_B298)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rep #$20
    .a16
    lda #$0100
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_D,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zProduct1              ; the product's middle and high bytes, adjacent: OBJ_VY in one load
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    CALL VecNextRandom
    bne @at0
    CALL VecNextRandom
    and #$1F
    clc
    adc #$08
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes LoadWithPartner161CHealth 70:BB8B 5
; @original LoadWithPartner161C 70:BB4B
; WHAT IT DOES: Loads with a kind $48 partner, health by the start argument; an odd one starts in state 4.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithPartner161C:
    .a8
    .i8
    CALL VecLoadObjectRecord
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$48
    CALL VecStartObjectAtPlace
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$50
    sta OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda LoadWithPartner161CHealth,y
    sta OBJ_HEALTH,x
    lda OBJ_START_ARG,x
    and #$01
    beq @at0
    lda #$01
    sta OBJ_WORK_K,x
    lda #$01
    sta OBJ_FRAME,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @disc bytes BoxByPreviousFrame161COffsets 70:BF6F 14
; @original BoxByPreviousFrame161C 70:BF32
; WHAT IT DOES: Hit-tested while the previous slot shows frames $10-$16, in its place and facing, with that frame's box offset.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
BoxByPreviousFrame161C:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_FRAME-1,x
    cmp #$10
    bcc @at1
    cmp #$17
    bcs @at1
    lda #$02
    sta OBJ_HITBOX_ON,x
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_FRAME-1,x
    sec
    sbc #$10
    asl a
    tay
    lda BoxByPreviousFrame161COffsets,y
    sta OBJ_HITBOX_DX,x
    lda BoxByPreviousFrame161COffsets+1,y
    sta OBJ_HITBOX_DY,x
    rts
@at1:
    stz OBJ_HITBOX_ON,x
    rts

; @original ExitByDoor161F 71:D675
; WHAT IT DOES: Waits for the player within $78, fades the CD music; 128 counts on asks the mode for what comes next (zFieldA3 8).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ExitByDoor161F:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$37
    sta OBJ_FRAME,x
@at2:
    rts
@at0:
    dec a
    bne @at1
    CALL VecDistanceXToPlayer
    cmp #$78
    bcs @at2
    phx
    lda #$0C
    CALL BiosCdFade
    plx
    inc OBJ_STATE,x
    rts
@at1:
    dec OBJ_WORK_D,x
    dec OBJ_WORK_D,x
    bne @at2
    lda ExitDoorFlags26EF
    and #$F8
    sta ExitDoorFlags26EF
    SMB_KEEP 1, <zModeEvents
    lda #$08
    sta <zFieldA3
    rts

; @disc load stage 16
; @disc bytes ChooseByEdge18DCCycle 70:B87A 8
; @original ChooseByEdge18DC 70:B839
; WHAT IT DOES: Faces the player; short of the edge picks the next substate, else state 6 with OBJ_WORK_F one less.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; Entry: X object. Exit: as the last call, compare or load left them.
ChooseByEdge18DC:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    WORD_X
    lda OBJ_X+1,x
    XKEEP
    bne @at0
    lda OBJ_FACING_LEFT,x
    bne @at1
    WORD_X
    lda OBJ_X,x
    XKEEP
    cmp #$30
    bcs @at0
    bra @at2
@at1:
    WORD_X
    lda OBJ_X,x
    XKEEP
    cmp #$D0
    bcs @at0
@at2:
    stz OBJ_WORK_I,x
    lda OBJ_WORK_H,x
    and #$07
    tay
    lda ChooseByEdge18DCCycle,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_H,x
    rts
@at0:
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    dec OBJ_WORK_F,x
    rts

; @disc bytes DriftSpitting18DCSteps 70:BB6F 4
; @disc bytes List18DC_BBB1 70:BBB1 17
; @original DriftSpitting18DC 70:BB73
; WHAT IT DOES: Drifts, speeding by the facing, leaving a kind $2A object every fourth count of OBJ_WORK_D.
; HOW: The calls in turn. OBJ_VX gets the step word by one 16-bit add (Z dead: an 8-bit load follows).
; OBJ_X/Y/VX/VY are words: runs of their accesses are bracketed by WORD_X/WORD_Y and XKEEP/YKEEP (the slot doubled, A and flags kept).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
DriftSpitting18DC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List18DC_BBB1)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,x
    clc
    adc DriftSpitting18DCSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2A
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
@at0:
    rts

