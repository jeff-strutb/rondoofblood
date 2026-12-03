; asm/rondo/object/calls_b44.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export StopAndFlag05CB, SinkThrowThenFall05CB, AttrByWork05CB, CarryIfOffSides05CC, HideThenFall072C, NearElsePatrol088A
.export PatrolThenNextState088A, FarElsePatrol088B, CircleOrChoose088B, RiseAcross088B, FallWithRow6_088B, LeapThenLand088B
.export AimAtPlayerAcross088B, FlyRow16_088B, LandWithBurst088B, HopAtPlayer088B, DotsUntil37_088B, DotsUntilB7ThenHand088B
.export DotsRowByA088C, FourMaskedRows088C, ScatterBySlot09EC, FallThenClear09EC_170, ListThenState5_0B4C, SoundAndArmourFrom5_0B4C
.export DripShootAndWater0E0B, WaterLineAtFrame26_0E0B, CountThenRasterOff0E0B

.segment "CODE"
.a8
.i8


; @original StopAndFlag05CB 70:B6D0
; WHAT IT DOES: Sets $3E0F, stops the fall and the animation, substate on.
; HOW: The calls in turn.
; OBJ_VY is cleared by one 16-bit store; ScrollX+14 is the low byte of a Scroll word set alone, so it stays an 8-bit store.
; PORT: the words of a slot are 16-bit (the slot doubled in Y).
; Entry: X object. Exit: no caller reads a register after it.
StopAndFlag05CB:
.a8
.i8
    lda #$01
    sta ScrollX+14
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
.a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original SinkThrowThenFall05CB 70:B756
; WHAT IT DOES: Sinks, changing attributes and throwing, until Y $B8; then rises slowly with substate on.
; HOW: The calls in turn.
; OBJ_Y's low byte alone is compared with $B8 (8-bit); OBJ_VY = $0040 is one 16-bit store.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
SinkThrowThenFall05CB:
.a8
.i8
    CALL SinkToB8_05CB
    jsr AttrByWork05CB
    CALL ThrowOnCounts05CB
    lda OBJ_WORK_E,x
    beq @at0
    dec OBJ_WORK_E,x
@at0:
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$B8
    bcc @at1
    rep #$20
.a16
    lda #$0040
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$01
    sta OBJ_WORK_G,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original AttrByWork05CB 70:B77F
; WHAT IT DOES: At three counts of OBJ_WORK_E, changes the sprite attribute.
; HOW: The calls in turn.
; PORT: the tables it reads are read from the disc at build time (@disc), its lists by their native addresses; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 22 24
; @disc bytes AttrByWork05CBCounts 70:B795 6 at=AttrByWork05CBAttrs:3
AttrByWork05CB:
.a8
.i8
    lda OBJ_WORK_E,x
    CLY_KEEP
@at1:
    cmp AttrByWork05CBCounts,y
    beq @at0
    iny
    cpy #$03
    bcc @at1
    rts
@at0:
    lda AttrByWork05CBAttrs,y
    sta OBJ_SPRITE_ATTR,x
    rts

; @original CarryIfOffSides05CC 70:BB62
; WHAT IT DOES: Carry set when the object is off the first screen or within 16 dots of its sides.
; HOW: The calls in turn.
; OBJ_X is tested by its halves (high byte zero, low byte $10 to $EF): 8-bit reads by the slot doubled in Y.
; PORT: the words of a slot are 16-bit (the slot doubled in Y).
; Entry: X object. Exit: C set when off the sides.
CarryIfOffSides05CC:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at0
    lda OBJ_X,y
    cmp #$F0
    bcs @at0
    cmp #$10
    bcc @at0
    clc
    rts
@at0:
    sec
    rts

; @original HideThenFall072C 70:BEBF
; WHAT IT DOES: Hit box off, then FallAndGo072C.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
HideThenFall072C:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    JUMP FallAndGo072C

; @original NearElsePatrol088A 70:AF37
; WHAT IT DOES: Within 108 dots of the player state 5, else PatrolThenNextState088A.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
NearElsePatrol088A:
.a8
.i8
    CALL PushByAnswer088A
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_H,x
    CALL VecDistanceXToPlayer
    cmp #$6C
    bcc @at0
    jmp PatrolThenNextState088A
@at0:
    lda #$05
    sta OBJ_STATE,x
    rts

; @original PatrolThenNextState088A 70:AF88
; WHAT IT DOES: Off the sides state 9; else after OBJ_WORK_D takes the next time and a state by health and chance.
; HOW: The calls in turn.
; OBJ_X is tested by its halves (high byte zero, low byte $0E to $F1): 8-bit reads by the slot doubled in Y.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc bytes PatrolThenNextState088AStates 70:AFDA 60 at=PatrolThenNextState088ATimes:8,PatrolThenNextState088AChoices:12
PatrolThenNextState088A:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at0
    lda OBJ_X,y
    cmp #$0E
    bcc @at0
    cmp #$F2
    bcc @at1
@at0:
    lda #$09
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at2:
    rts
@at1:
    dec OBJ_WORK_D,x
    bne @at2
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    inc OBJ_WORK_I,x
    lda OBJ_WORK_I,x
    and #$03
    tay
    lda PatrolThenNextState088ATimes,y
    sta OBJ_WORK_D,x
    lda OBJ_HEALTH,x
    lsr a
    and #$F0
    sta <zTemp00
    CALL VecNextRandom
    and #$0F
    clc
    adc <zTemp00
    tay
    lda PatrolThenNextState088AChoices,y
    tay
    lda PatrolThenNextState088AStates,y
    sta OBJ_STATE,x
    rts

; @original FarElsePatrol088B 70:B016
; WHAT IT DOES: From 176 dots of the player state 4, else PatrolThenNextState088A.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FarElsePatrol088B:
.a8
.i8
    CALL PushByAnswer088A
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_WORK_H,x
    CALL VecDistanceXToPlayer
    cmp #$B0
    bcs @at0
    jmp PatrolThenNextState088A
@at0:
    lda #$04
    sta OBJ_STATE,x
    rts

; @original CircleOrChoose088B 70:B179
; WHAT IT DOES: Kept on screen; every 16 counts rises across when low, else a state routine by chance.
; HOW: The calls in turn.
; The slot is doubled in Y once at the top (no call before @at5 changes it). OBJ_X and OBJ_Y are tested by halves (8-bit) and set by 16-bit stores ($0010, $00EE); the handler address is one table word copied to zTemp00-01 (16-bit; A, N, Z not read: JMP).
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc code CircleOrChoose088BHandlers 70:B203 5
; @disc load scene 5 0 31 33
; @disc bytes CircleOrChoose088BChoices 70:B20D 16
CircleOrChoose088B:
.a8
.i8
    txa
    asl a
    tay
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$10
    bcs @at1
@at0:
    rep #$20
.a16
    lda #$0010
    sta OBJ_Y,y
    sep #$20
.a8
    lda #$20
    sta OBJ_FRAME,x
    rts
@at1:
    lda OBJ_X+1,y
    cmp #$01
    beq @at2
    cmp #$FF
    beq @at3
    lda OBJ_X,y
    cmp #$10
    bcc @at3
    cmp #$F0
    bcs @at2
    dec OBJ_WORK_E,x
    beq @at4
    rts
@at2:
    lda #$1F
    sta OBJ_FRAME,x
    stz OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda #$00EE
    sta OBJ_X,y
    sep #$20
.a8
    rts
@at3:
    lda #$1F
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda #$0010
    sta OBJ_X,y
    sep #$20
.a8
    rts
@at4:
    lda #$10
    sta OBJ_WORK_E,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda OBJ_Y,y
    cmp #$88
    bcc @at5
    jmp RiseAcross088B
@at5:
    CALL VecNextRandom
    and #$0F
    tay
    lda CircleOrChoose088BChoices,y
    asl a
    tay
    rep #$20
.a16
    lda CircleOrChoose088BHandlers,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original RiseAcross088B 70:B238
; WHAT IT DOES: Starts a rise, then SpeedBySideOfScreen.
; HOW: The calls in turn.
; OBJ_VY = $F800 is one 16-bit store; C (read by SpeedBySideOfScreen's first ROL) is kept with PHP/PLP.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object, C (it reaches SpeedBySideOfScreen). Exit: no caller reads a register after it.
RiseAcross088B:
.a8
.i8
    php
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$F800
    sta OBJ_VY,y
    sep #$20
.a8
    plp
    JUMP SpeedBySideOfScreen        ; falls on into the next routine of the overlay

; @original FallWithRow6_088B 70:B2AF
; WHAT IT DOES: Falls on list row 6; on the floor stops with its sounds, state 3.
; HOW: The calls in turn.
; OBJ_VX and OBJ_VY are cleared by 16-bit stores.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallWithRow6_088B:
.a8
.i8
    ldy #$06
    CALL StepListByIndex088A
    CALL VecApplyVelocity
    lda #$04
    sta <zProduct1
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at0
    lda #$54
    CALL VecSoundCommand
    CALL PlaySoundTwo
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    JUMP LeaveWhenOff088B

; @original LeapThenLand088B 70:B37A
; WHAT IT DOES: Leaps with a speed from a random row; then LandWithRow4_088B's landing.
; HOW: The calls in turn.
; Only OBJ_VY's high byte is set (the low byte stays), so it is an 8-bit store by Y doubled.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object, Y (the landing probe column). Exit: no caller reads a register after it.
LeapThenLand088B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq @at0
    JUMP LandWithRow4_088B_at5
@at0:
    CALL SetTimersOf12To15
    CALL SpeedFromRandomRow
    txa
    asl a
    tay
    lda #$F6
    sta OBJ_VY+1,y
    lda #$08
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original AimAtPlayerAcross088B 70:B3F2
; WHAT IT DOES: On list row 14's end aims above the player and takes off, then FlyRow16_088B.
; HOW: The calls in turn.
; The X and Y differences (zTemp00-01, zTemp02-03) are 16-bit subtracts from the player's words (slot 0), the Y one less $0024; the speed $0700 is one 16-bit store. A, Z differ and the calls after set them.
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
AimAtPlayerAcross088B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq @at0
    jmp FlyRow16_088B
@at0:
    ldy #$0E
    CALL StepListByIndex088A
    beq :+
    jmp @at1
:
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X
    sec
    sbc OBJ_X,y
    sta <zTemp00
    lda OBJ_Y
    sec
    sbc OBJ_Y,y
    sec
    sbc #$0024
    sta <zTemp02
    sep #$20
.a8
    CALL VecAngleFromDelta
    CALL ClampAngle088B
    pha
    rep #$20
.a16
    lda #$0700
    sta <zTemp00
    sep #$20
.a8
    pla
    CALL VecSetVelocityFromAngle
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$2D
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original FlyRow16_088B 70:B477
; WHAT IT DOES: Flies on list row 16 until off the screen.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FlyRow16_088B:
.a8
.i8
    ldy #$10
    CALL StepListByIndex088A
    CALL VecApplyVelocity
    JUMP LeaveWhenOff088B

; @original LandWithBurst088B 70:B50F
; WHAT IT DOES: On landing bursts two rows with sound $30.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object, Y (the landing probe column). Exit: no caller reads a register after it.
LandWithBurst088B:
.a8
.i8
    lda #$0A
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_WORK_F,x
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    CALL StartRow088B_543
    CALL StartRow088B_55B
    CALL ClearStageTimers
    lda #$30
    CALL VecSoundCommand
    lda #$28
    sta OBJ_WORK_F,x
    lda #$0B
    sta OBJ_FRAME,x
    lda #$12
    sta OBJ_WORK_B,x
    inc OBJ_SUBSTATE,x
@at0:
    JUMP LeaveWhenOff088B

; @original HopAtPlayer088B 70:B584
; WHAT IT DOES: Hops toward the player, then LandWithRow4_088B's landing.
; HOW: The calls in turn.
; OBJ_VX is one table word copied by 16-bit load and store and OBJ_VY = $FE00 is one 16-bit store (X doubled for them, pushed and pulled back).
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object, Y (it reaches the sound and the landing probe). Exit: no caller reads a register after it.
; @disc load scene 5 0 31 33
; @disc bytes HopAtPlayer088BSpeeds 70:B5B5 4
HopAtPlayer088B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    beq @at0
    JUMP LandWithRow4_088B_at5
@at0:
    lda #$9B
    CALL VecSoundCommand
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
    lda HopAtPlayer088BSpeeds,y
    sta OBJ_VX,x
    lda #$FE00
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$07
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original DotsUntil37_088B 70:B60F
; WHAT IT DOES: Every other count raises dots to row $37, then substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
DotsUntil37_088B:
.a8
.i8
    lda OBJ_WORK_J,x
    and #$01
    bne @at0
    lda OBJ_WORK_K,x
    jsr DotsRowByA088C
    inc OBJ_WORK_K,x
    lda OBJ_WORK_K,x
    cmp #$37
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original DotsUntilB7ThenHand088B 70:B640
; WHAT IT DOES: Every other count raises dots to row $B7, then hands over to a kind $2D in slot $16.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
DotsUntilB7ThenHand088B:
.a8
.i8
    lda OBJ_WORK_J,x
    and #$01
    bne @at0
    lda OBJ_WORK_K,x
    jsr DotsRowByA088C
    inc OBJ_WORK_K,x
    lda OBJ_WORK_K,x
    cmp #$B7
    bne @at0
    ldy #$16
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    JUMP VecClearObject
@at0:
    rts

; @original DotsRowByA088C 70:BC72
; WHAT IT DOES: Masks eight rows of VRAM tiles below row A with a random mask.
; HOW: The calls in turn.
; The table pointer zBiosBl-Bh is one 16-bit add of the byte to the table's address (C, V, N as the original; Z, A differ and are not read: the loop after loads A).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: A the row, X (kept). Exit: X kept; no caller reads more.
; @disc load scene 5 0 31 33
; @disc bytes DotsRowByA088CColumns 70:BD0B 48
DotsRowByA088C:
.a8
.i8
    phx
    clc
    adc #$09
    sta <zBiosAl
    lsr a
    lsr a
    lsr a
    and #$10
    rep #$20
.a16
    and #$00FF
    clc
    adc #.loword(DotsRowByA088CColumns)    ; the original's $BD0B: the address table's native address
    sta <zBiosBl
    sep #$20
.a8
    ldx #$07
@at0:
    CALL VecNextRandom
    ora <zRandom2
    sta StageMaskBuffer,x
    dex
    bne @at0
    stz StageMaskBuffer
    ldx #$07
@at1:
    txa
    clc
    adc <zBiosAl
    sta <zBiosDl
    lsr a
    lsr a
    and #$1C
    tay
    jsr FourMaskedRows088C
    iny
    jsr FourMaskedRows088C
    dex
    bpl @at1
    plx
DotsRowByA088C_at2:
    rts

; @original FourMaskedRows088C 70:BCB0
; WHAT IT DOES: Masks the four planes of one pixel row of a column's sprite cell with the mask StageMaskBuffer holds at X; nothing when
; the address table's entry at Y has no cell (the original: its high byte is 0).
; HOW: The original read the entry's two bytes through zBiosBl-Bh and ANDed four VRAM words $10 apart (AndVramWithMask088C). The entry's
; word number k = (zBiosBl-Bh + Y - DotsRowByA088CColumns) / 2 names the cell by the build's SprT_DotsRowByA088C ($FF where the high byte
; was 0); the entry's low byte is a cell's own offset (the table's are $00, $40, $80, $C0), so the pixel row is zBiosDl AND $F; the mask
; (StageMaskBuffer,x, both bytes) goes in zTemp00-01 and SprAnd4Mask (snes/native/sprites.s) does the four planes.
; Entry: X the mask index, Y the column. Exit: Y the column + 1; X kept; zTemp00-01 the mask.
FourMaskedRows088C:
.a8
.i8
    phy
    phx
    rep #$20
.a16
    tya                             ; Y (8-bit index) zero-extended
    clc
    adc <zBiosBl
    sec
    sbc #.loword(DotsRowByA088CColumns)
    lsr a
    tax                             ; k, the table word's number
    sep #$20
.a8
    lda f:SprT_DotsRowByA088C,x
    cmp #$FF
    beq @none                       ; the high byte 0: no cell
    pha                             ; the slot
    lda $02,s                       ; the mask index
    tax
    lda StageMaskBuffer,x
    sta <zTemp00
    sta <zTemp01
    lda <zBiosDl
    and #$0F
    tax                             ; the pixel row
    pla
    CALL SprAnd4Mask
@none:
    plx
    ply
    iny
    rts

; @original ScatterBySlot09EC 70:B925
; WHAT IT DOES: Takes a speed by its slot, hit box off, substate on.
; HOW: The calls in turn.
; OBJ_VX and OBJ_VY are each one table word copied by 16-bit load and store (X doubled, pushed and pulled back).
; PORT: the words of a slot are 16-bit (the slot doubled in Y); the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 37 39
; @disc bytes ScatterBySlot09ECSpeeds 70:B950 32
ScatterBySlot09EC:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne FallThenClear09EC_170
    txa
    sec
    sbc #$12
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ScatterBySlot09ECSpeeds,y
    sta OBJ_VX,x
    lda ScatterBySlot09ECSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    stz OBJ_HITBOX_ON,x
    inc OBJ_SUBSTATE,x
    rts

; @original FallThenClear09EC_170 70:B970
; WHAT IT DOES: Falls; cleared below the screen.
; HOW: The calls in turn.
; OBJ_VY += $0018 is one 16-bit add (the call after reads no flag); OBJ_Y's high byte alone is tested for zero (8-bit).
; PORT: the words of a slot are 16-bit (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
FallThenClear09EC_170:
.a8
.i8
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

; @original ListThenState5_0B4C 70:BCA2
; WHAT IT DOES: Plays the list at $BCC3; at its end state 5.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 43 45
; @disc bytes List_0B4C_BCC3 70:BCC3 9
ListThenState5_0B4C:
.a8
.i8
    lda #$04
    sta OBJ_WORK_A,x
    jsr SoundAndArmourFrom5_0B4C
    rep #$20
.a16
    lda #.loword(List_0B4C_BCC3)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original SoundAndArmourFrom5_0B4C 70:BCCC
; WHAT IT DOES: From a hit of 5: sound $11 and OBJ_INVULN_TIMER 6.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object, A a count, Y (it reaches the sound). Exit: no caller reads a register after it.
SoundAndArmourFrom5_0B4C:
.a8
.i8
    cmp #$05
    bcc @at0
    lda #$11
    CALL VecSoundCommand
    lda #$06
    sta OBJ_INVULN_TIMER,x
@at0:
    rts

; @original DripShootAndWater0E0B 70:B605
; WHAT IT DOES: Drips and moves the water while its list plays; at step 4 shoots a kind $25; at the end state 5.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes List_0E0B_B640 70:B640 33
DripShootAndWater0E0B:
.a8
.i8
    CALL DripAtFrame26_0E0B
    jsr WaterLineAtFrame26_0E0B
    rep #$20
.a16
    lda #.loword(List_0E0B_B640)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$04
    bne @at1                    ; the original's ListShootAtFrame3B_0E0B+$29: an rts
    ldy #$50
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    rts
@at0:
    stz LevelYHi
    stz RasterWaterWanted
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original WaterLineAtFrame26_0E0B 70:B69B
; WHAT IT DOES: At frame $26 moves the water line by OBJ_WORK_F, else clears it.
; HOW: The calls in turn.
; PORT: the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load scene 5 0 55 57
; @disc bytes WaterLineAtFrame26_0E0BLines 70:B6BD 16
WaterLineAtFrame26_0E0B:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$26
    bne @at0
    lda OBJ_WORK_F,x
    and #$07
    asl a
    tay
    lda WaterLineAtFrame26_0E0BLines,y
    sta RasterWaterWanted
    lda WaterLineAtFrame26_0E0BLines+1,y
    sta LevelYHi
    rts
@at0:
    stz LevelYHi
    stz RasterWaterWanted
    rts

; @original CountThenRasterOff0E0B 70:B7B4
; WHAT IT DOES: After OBJ_WORK_D turns the raster effect off, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
CountThenRasterOff0E0B:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    stz <zRasterArg
    stz <zRasterEffect
    lda #$B0
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

