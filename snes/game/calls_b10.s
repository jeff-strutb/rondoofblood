; calls_b10.s: asm/rondo/object/calls_b10.s converted for the SA-1 (snes/game/CONVENTIONS.md): 23 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"

.export SinkToB8_05CB, FallDissolvingThenBecome22_05CB, BobThenClear088C, ListThenJumpWhen0B4C
.export LoadOnCircle0CAC, ListFallCountThen0E0C, LoadAboveRightWithPartner0EBD, PickNextSubstate101C
.export LoadShotByArg101C, SegmentBySlot101D, FallCountThenShoot10CC, ListByAThenCheck117E
.export LoadWithArms117F, DripWhileEarly12DE, ListThenLeapByFacing13FB, AfterImage13FD
.export SoundAtStep9ThenState4_161C, LoadItemByArg161F, ListRiseFasterThenClear16CC, ListSinkToB8Then16CC
.export CountThenOutburst18DC, ListThenWalkByFacing18DC, PickNextSubstate101COff

.segment "CODE"
.a8
.i8


; @original SinkToB8_05CB 70:B706
; WHAT IT DOES: Every fourth count of OBJ_WORK_D sinks with growing speed to Y $B8 (secret stage 02's overlay).
; HOW: The calls in turn. OBJ_VY is 16-bit (the speed's add of $000E and its clear); OBJ_Y's low byte alone is compared and set, so
; that byte is 8-bit; the slot doubled once in Y (ApplyVelocityY keeps Y). No flag read after the add.
; Entry: X object. Exit: as the last call, compare or load left them.
SinkToB8_05CB:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$000E
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_Y,y
    cmp #$B8
    bcc @at0
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$B8
    sta OBJ_Y,y
@at0:
    rts

; @original FallDissolvingThenBecome22_05CB 70:B7EF
; WHAT IT DOES: Falls eroding patterns every fourth count; below a screen the slot becomes kind $22 (secret stage 02's overlay).
; HOW: The calls in turn. OBJ_Y's high byte is compared with 1 and then its low byte with $10 (a test by halves in the original,
; not a word compare), so they are read 8-bit by the slot doubled in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
FallDissolvingThenBecome22_05CB:
.a8
.i8
    CALL VecApplyVelocityY
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    lda OBJ_WORK_I,x
    clc
    adc #$13
    and #$3F
    sta OBJ_WORK_I,x
    CALL EachOfPatterns05CC_01E
@at0:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne @at1
    lda OBJ_Y,y
    cmp #$10
    bcc @at1
    CALL VecClearObject
    lda #$22
    sta OBJ_KIND,x
@at1:
    rts

; @original BobThenClear088C 70:B843
; WHAT IT DOES: A Y speed of the cosine of OBJ_WORK_E scaled by $2000, the angle stepped; cleared when OBJ_WORK_F counts out (secret stage 04's overlay).
; HOW: The calls in turn. The scale $2000 is one 16-bit store to zTemp00-01; the product's two upper bytes (zProduct1-2) are copied as one
; word to OBJ_VY. The 16-bit store leaves A, N and Z different; the next instruction loads A and nothing reads the flags.
; Entry: X object. Exit: as the last call, compare or load left them.
BobThenClear088C:
.a8
.i8
    rep #$20
.a16
    lda #$2000
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_E,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
.a16
    lda <zProduct1
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocityY
    lda OBJ_WORK_E,x
    clc
    adc #$20
    sta OBJ_WORK_E,x
    dec OBJ_WORK_F,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @disc load scene 5 0 43 45
; @disc bytes ListThenJumpWhen0B4CSpeeds 70:BDB9 2
; @disc bytes List0B4C_BDB2 70:BDB2 5
; @original ListThenJumpWhen0B4C 70:BD84
; WHAT IT DOES: Plays the list at $BDB2 while $BDBB and $B7CC run; when C is left set, jumps by facing (secret stage 06's overlay).
; HOW: The calls in turn. Only the high bytes of OBJ_VX and OBJ_VY are stored (the low bytes stay, as the original), 8-bit by the slot doubled in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenJumpWhen0B4C:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List0B4C_BDB2)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_H,x
    CALL MaybeSound19AndSpawnPiece
    CALL MoveXAndProbeWallBounce
    bcc @at0
    ldy OBJ_FACING_LEFT,x
    lda ListThenJumpWhen0B4CSpeeds,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda #$FA
    sta OBJ_VY+1,y
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load scene 5 0 49 51
; @disc bytes LoadOnCircle0CACAngles 71:C005 8
; @original LoadOnCircle0CAC 70:BFD6
; WHAT IT DOES: Loads on a circle of radius $50 around the screen's centre at the angle of OBJ_WORK_D (secret stage 07's overlay).
; HOW: The calls in turn. OBJ_X and OBJ_Y are set by 16-bit stores ($0080, $0070); the radius $50 is the high byte of one 16-bit store ($5000)
; to zTemp00-01. A is the original's $50 again after it (XBA: A = the high byte, N and Z from it).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadOnCircle0CAC:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0080
    sta OBJ_X,y
    lda #$0070
    sta OBJ_Y,y
    sep #$20
.a8
    ldy OBJ_WORK_D,x
    lda LoadOnCircle0CACAngles,y
    sta OBJ_WORK_E,x
    rep #$20
.a16
    lda #$5000
    sta <zTemp00
    sep #$20
.a8
    xba
    sta OBJ_WORK_G,x
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @disc load scene 5 0 55 57
; @disc bytes List0E0C_B972 70:B972 21
; @original ListFallCountThen0E0C 70:B943
; WHAT IT DOES: Falls playing the list at $B972 while OBJ_WORK_E counts; then the state on, or with a start argument sound $CF and state 5 (secret stage 08's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListFallCountThen0E0C:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List0E0C_B972)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    dec OBJ_WORK_E,x
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    beq @at0
    lda #$CF
    CALL VecSoundCommand
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original LoadAboveRightWithPartner0EBD 71:C5BB
; WHAT IT DOES: Loads above and right of the screen with a kind $B0 partner in the next slot (Stage 09's overlay).
; HOW: The calls in turn. OBJ_X and OBJ_Y are set by 16-bit stores ($0118, $FFE8) by the slot doubled in Y; Y is set again below
; for the partner and the flags are not read after the stores.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAboveRightWithPartner0EBD:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0118
    sta OBJ_X,y
    lda #$FFE8
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$50
    sta OBJ_WORK_P,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$B0
    sta OBJ_KIND,y
    lda OBJ_START_ARG,x
    sta OBJ_START_ARG,y
    rts

; @disc load stage 10
; @disc bytes PickNextSubstate101CCycle 70:BBCA 8
; @disc bytes PickNextSubstate101CCounts 70:BBD2 8
; @original PickNextSubstate101C 70:BB9B
; WHAT IT DOES: Off screen goes on at $BC87; else the next substate and count of a cycle once frame $74 shows (Stage 0A's overlay).
; HOW: The calls in turn. OBJ_X's high byte alone is tested for zero, so it is read 8-bit by the slot doubled in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
PickNextSubstate101C:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    lda OBJ_X+1,y
    beq @at0
    jmp PickNextSubstate101COff
@at0:
    lda OBJ_FRAME,x
    cmp #$74
    beq @at1
    inc OBJ_SUBSTATE,x
    rts
@at1:
    lda OBJ_WORK_H,x
    and #$07
    tay
    lda PickNextSubstate101CCycle,y
    sta OBJ_SUBSTATE,x
    lda PickNextSubstate101CCounts,y
    sta OBJ_WORK_F,x
    inc OBJ_WORK_H,x
    rts

; @original PickNextSubstate101COff 70:BC87
; WHAT IT DOES: Off screen: shows frame $74, state 1, substate 0 (Stage 0A's overlay; the code at 70:BC87, which the disassembly has no routine for).
; HOW: Decoded from the disc image: the instructions of the original, one for one.
; Entry: X object. Exit: as the last instruction left them.
PickNextSubstate101COff:
.a8
.i8
    lda #$74
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @disc bytes LoadShotByArg101CStepX 70:BD74 2
; @disc bytes LoadShotByArg101CStepY 70:BD76 2
; @disc bytes LoadShotByArg101CSpeeds 70:BD78 4
; @original LoadShotByArg101C 70:BD45
; WHAT IT DOES: Loads, steps once by facing and start argument, then takes its X speed (Stage 0A's overlay).
; HOW: The calls in turn. The two steps are stores of the speeds' high bytes alone (the low bytes stay), 8-bit by the slot doubled in Y; the
; X speed at the end is one word of the table copied by one 16-bit load and store, X doubled for the store (pushed and pulled back).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadShotByArg101C:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$F4
    sta OBJ_HITBOX_DX,x
    ldy OBJ_FACING_LEFT,x
    lda LoadShotByArg101CStepX,y
    pha
    ldy OBJ_START_ARG,x
    lda LoadShotByArg101CStepY,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y
    pla
    sta OBJ_VX+1,y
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
    lda LoadShotByArg101CSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    rts

; @original SegmentBySlot101D 71:C7A3
; WHAT IT DOES: A piece of a row from slot $20: waits eight frames a slot after $10, its frame by slot, then falls (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SegmentBySlot101D:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    sec
    sbc #$20
    pha
    asl a
    asl a
    asl a
    clc
    adc #$10
    sta OBJ_WORK_D,x
    pla
    clc
    adc #$29
    sta OBJ_FRAME,x
    rts
@at0:
    lda OBJ_WORK_D,x
    beq @at1
    dec OBJ_WORK_D,x
    rts
@at1:
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    rts

; @disc load scene 5 0 67 69
; @disc bytes FallCountThenShoot10CCSpeeds 70:BC27 4
; @original FallCountThenShoot10CC 70:BBFA
; WHAT IT DOES: Falls while OBJ_WORK_E counts; then sound $45 and a drop with the X speed of OBJ_WORK_O (secret stage 0A's overlay).
; HOW: The calls in turn. OBJ_VX is one table word copied by 16-bit load and store, OBJ_VY is set by one 16-bit store ($0200); X doubled
; for the stores (pushed and pulled back, Y the table index).
; Entry: X object. Exit: as the last call, compare or load left them.
FallCountThenShoot10CC:
.a8
.i8
    CALL VecApplyGravity
    CALL VecApplyVelocity
    dec OBJ_WORK_E,x
    bne @at0
    lda #$45
    CALL VecSoundCommand
    lda OBJ_WORK_O,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda FallCountThenShoot10CCSpeeds,y
    sta OBJ_VX,x
    lda #$0200
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 11
; @disc bytes ListByAThenCheck117ERows 71:CAA9 16 fmt=pw
; @disc bytes List117E_CAB9 71:CAB9 7
; @disc bytes List117E_CAC0 71:CAC0 5
; @disc bytes List117E_CAC5 71:CAC5 5
; @disc bytes List117E_CACA 71:CACA 5
; @original ListByAThenCheck117E 71:CA7C
; WHAT IT DOES: The list and X speed of A's row; on new frames $CACF and $CAE7, the speed reversed when OBJ_WORK_H (Stage 0B's overlay).
; HOW: The calls in turn. The list pointer (zTemp10-11) and the X speed (OBJ_VX) are each one word of the row, copied by 16-bit load and
; store, X doubled for OBJ_VX (pushed and pulled back). A, N and Z differ after them; the next call sets them and C is the call's.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListByAThenCheck117E:
.a8
.i8
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ListByAThenCheck117ERows,y
    sta <zTemp10
    lda ListByAThenCheck117ERows+2,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecStepObjectFrames
    bcc @at0
    CALL SlowToPlayer117E
    lda OBJ_WORK_H,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    CALL ProbeHeightCall117E_2E7
@at0:
    rts

; @original LoadWithArms117F 71:D379
; WHAT IT DOES: Loads with a kind $35 object in the slot before and a $37 in the slot after (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithArms117F:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    tay
    dey
    CALL VecClearObjectInY
    lda #$35
    CALL VecStartObjectAtPlace
    iny
    iny
    CALL VecClearObjectInY
    lda #$37
    CALL VecStartObjectAtPlace
    lda #$50
    sta OBJ_WORK_E,x
    CALL VecNextRandom
    sta OBJ_WORK_H,x
    lda OBJ_START_ARG,x
    bne @at0
    rts
@at0:
    inc OBJ_STATE,x
    rts

; @disc load stage 12
; @disc bytes DripWhileEarly12DEPlaces 71:CD96 16
; @original DripWhileEarly12DE 71:CD69
; WHAT IT DOES: In the first four animation steps, every fifth call a kind $39 object at the next of 16 X places (Stage 0C's overlay).
; HOW: The calls in turn. Only OBJ_X's low byte of the new object is set (the high byte stays as the place copy made it), so 8-bit by Y doubled.
; Entry: X object. Exit: as the last call, compare or load left them.
DripWhileEarly12DE:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$04
    bcs @at0
    dec OBJ_WORK_K,x
    bne @at0
    lda #$05
    sta OBJ_WORK_K,x
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$39
    CALL VecStartObjectAtPlace
    phx
    lda OBJ_WORK_J,x
    and #$0F
    tax
    lda DripWhileEarly12DEPlaces,x
    pha
    tya
    asl a
    tay
    pla
    sta OBJ_X,y
    plx
    inc OBJ_WORK_J,x
@at0:
    rts

; @disc load scene 5 0 76 78
; @disc bytes ListThenLeapByFacing13FBSpeeds 70:B5EB 4
; @disc bytes List13FB_B5DC 70:B5DC 15
; @original ListThenLeapByFacing13FB 70:B5AF
; WHAT IT DOES: Plays the list at $B5DC; then leaps by facing with no hit box, substate on (secret stage 0C's overlay).
; HOW: The calls in turn. OBJ_VX is one table word copied by 16-bit load and store, OBJ_VY one 16-bit store ($F700); X doubled for them
; (pushed and pulled back).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenLeapByFacing13FB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List13FB_B5DC)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_HITBOX_ON,x
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ListThenLeapByFacing13FBSpeeds,y
    sta OBJ_VX,x
    lda #$F700
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original AfterImage13FD 71:C289
; WHAT IT DOES: An after-image of slot $10: shown every fourth of 24 counts with its facing and frame, then cleared (secret stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
AfterImage13FD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$18
    sta OBJ_WORK_D,x
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    JUMP VecClearObject
@at1:
    stz OBJ_FRAME,x
    lda OBJ_WORK_D,x
    and #$03
    bne @at2
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda OBJ_FRAME+16
    sta OBJ_FRAME,x
@at2:
    rts

; @disc load stage 14
; @disc bytes List161C_BD09 70:BD09 41
; @original SoundAtStep9ThenState4_161C 70:BCDB
; WHAT IT DOES: Plays the list at $BD09 sounding $1A at step 9; then OBJ_WORK_D 64 and state 4 (Stage 0E's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundAtStep9ThenState4_161C:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$09
    bne @at0
    lda OBJ_ANIM_TIMER,x
    cmp #$03
    bne @at0
    lda #$1A
    CALL VecSoundIfOnFirstScreen
@at0:
    rep #$20
.a16
    lda #.loword(List161C_BD09)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at1
    lda #$40
    sta OBJ_WORK_D,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original LoadItemByArg161F 71:D1D4
; WHAT IT DOES: Loads, unpacks the start argument into OBJ_WORK_D to F and becomes kind $A5 (Stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadItemByArg161F:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$80
    clc
    adc OBJ_HITBOX_ON,x
    sta OBJ_HITBOX_ON,x
    lda OBJ_START_ARG,x
    tay
    and #$0F
    ora #$10
    sta OBJ_WORK_E,x
    tya
    rol a
    rol a
    rol a
    tay
    and #$03
    sta OBJ_WORK_F,x
    tya
    rol a
    rol a
    and #$03
    sta OBJ_WORK_D,x
    lda #$A5
    sta OBJ_KIND,x
    rts

; @disc load scene 5 0 82 84
; @disc bytes List16CC_B9EA 70:B9EA 17
; @original ListRiseFasterThenClear16CC 70:B9BD
; WHAT IT DOES: Rises ever faster playing the list at $B9EA, cleared once well off the screen (secret stage 0E's overlay).
; HOW: The calls in turn. OBJ_VY is 16-bit (a subtract of $0020 with the borrow); OBJ_Y's high byte is tested for zero and its low byte
; for its sign, so those are read 8-bit. Z, A and N after the subtract are not read (the high byte is loaded next).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListRiseFasterThenClear16CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List16CC_B9EA)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    sec
    lda OBJ_VY,y
    sbc #$0020
    sta OBJ_VY,y
    sep #$20
.a8
    lda OBJ_Y+1,y
    beq @at0
    lda OBJ_Y,y
    bmi @at0
    JUMP VecClearObject
@at0:
    rts

; @disc bytes List16CC_BBD7 70:BBD7 9
; @original ListSinkToB8Then16CC 70:BBA9
; WHAT IT DOES: Falls playing the list at $BBD7 to Y $B8; then attribute $10, no hit box, state on (secret stage 0E's overlay).
; HOW: The calls in turn. OBJ_Y's low byte alone is compared with $B8 and set, so it is read and written 8-bit by the slot doubled in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSinkToB8Then16CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List16CC_BBD7)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$B8
    bcc @at0
    lda #$B8
    sta OBJ_Y,y
    CALL VecNextRandom
    lda #$20
    sta OBJ_WORK_D,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    stz OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original CountThenOutburst18DC 70:BA1C
; WHAT IT DOES: Counts OBJ_WORK_E; then scripts, a list channel, slot $40's state on, frame $11 at Y $76 (Stage 10's overlay).
; HOW: The calls in turn. Only OBJ_Y's low byte is set (the high byte stays), so it is stored 8-bit by the slot doubled in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenOutburst18DC:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    phx
    lda #$86
    ldx #$05
    CALL VecStartScriptSlotKind1
    lda #$88
    ldx #$04
    CALL VecStartScriptSlotKind1
    lda #$8F
    ldx #$04
    CALL VecStartListChannelKind2
    plx
    inc OBJ_STATE+64
    lda #$11
    sta OBJ_FRAME,x
    lda #$76
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 16
; @disc bytes ListThenWalkByFacing18DCSpeeds 70:BB6B 4
; @disc bytes List18DC_BB3C 70:BB3C 47
; @original ListThenWalkByFacing18DC 70:BB0F
; WHAT IT DOES: Plays the list at $BB3C; then walks by facing, hit-tested, state on (Stage 10's overlay).
; HOW: The calls in turn. OBJ_VX is one table word copied by 16-bit load and store, OBJ_VY cleared by one 16-bit store; X doubled for them
; (pushed and pulled back).
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenWalkByFacing18DC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List18DC_BB3C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ListThenWalkByFacing18DCSpeeds,y
    sta OBJ_VX,x
    lda #$0000
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

