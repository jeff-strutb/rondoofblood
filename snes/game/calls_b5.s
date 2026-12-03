; asm/rondo/object/calls_b5.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc and batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export SoundAtCount09EB, SoundA0AndSink09EB, FallThenClearOffScreen09EC, ListThenState5When0B4C, ListByWorkDThenSlot16_0CAD, ListChannelThenSlot80_0E0B
.export ListThenHover0E0C, LoadAndPop0E0C, LoadSetBoxAndList0EBD, ListCountThenNext0EBD, FrameByRiseThenLand0EBE, ListThenBurstOnRow0EC0
.export LoadAndWait101B, BurstThenClearPair101D, LoadAtRandomTop101E, StartInNextThree101F, StartCopyOfWorks1020_047, LandBelow90OrFall10CC
.export StartCopyOfWorks10CD_3D9, ListByWorkEThenState1_117B, SpeedByWorkEAndMove117E, ListThenProbe117F, NextOfCycle117F_4DA, SoundScriptEvery180_12DA
.export ListThenBox12DB, NextOfCycle12DD_552, DissolveThenWait12DE, LoadAboveAndScript13FB, SpawnAtStep18_13FB, KnockAwayWhenHit13FC
.export LoadAndToss13FD, SwingAndCountWord13FD, BreakIntoFive161B, DissolveThenBecome29_16CB, MoveThenStartFour18DB, StartKind2DAt48_18DC

.segment "CODE"
.a8
.i8

; @original SoundAtCount09EB 70:B3D6
; WHAT IT DOES: Sound $A3 each time OBJ_WORK_I reaches OBJ_WORK_L, which then moves on by $40 (secret stage 05's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundAtCount09EB:
.a8
.i8
    lda OBJ_WORK_L,x
    beq @at0
    lda OBJ_WORK_I,x
    cmp OBJ_WORK_L,x
    bcc @at0
    lda #$A3
    CALL VecSoundCommand
    lda OBJ_WORK_L,x
    clc
    adc #$40
    sta OBJ_WORK_L,x
@at0:
    rts

; @original SoundA0AndSink09EB 70:B449
; WHAT IT DOES: Sound $A0, the hit box off, sinking half a dot, raster effect $0B from line $C0, substate on (secret stage 05's overlay).
; HOW: The calls in turn. OBJ_VY = $0080 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundA0AndSink09EB:
.a8
.i8
    lda #$A0
    CALL VecSoundCommand
    stz OBJ_HITBOX_ON,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$0B
    sta <zRasterEffect
    lda #$C0
    sta <zRasterArg
    inc OBJ_SUBSTATE,x
    rts

; @original FallThenClearOffScreen09EC 70:BA5F
; WHAT IT DOES: Gravity of $18, a move, cleared once off the first screen along Y (secret stage 05's overlay).
; HOW: The calls in turn. OBJ_VY gets $18 added as one 16-bit add (the CALL after loses N Z); OBJ_Y's high byte alone is tested (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
FallThenClearOffScreen09EC:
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

; @original ListThenState5When0B4C 70:BAE1
; WHAT IT DOES: Plays the list at $BAFD; when $B77C leaves C set, the animation restarted and state 5 (secret stage 06's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 43 45
; @disc bytes List_0B4C_BAFD 70:BAFD 7
ListThenState5When0B4C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0B4C_BAFD)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL FallToGroundAt98
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original ListByWorkDThenSlot16_0CAD 71:C00D
; WHAT IT DOES: Plays the list for OBJ_WORK_D; once slot $10 is in substate 4 the state counts on (secret stage 07's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit copy from the table.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 49 51
; @disc ptrs ListByWorkDThenSlot16_0CADLists 71:C02A 8
; @disc bytes ListByWorkDThenSlot16_0CADListsData 70:BF76 72
ListByWorkDThenSlot16_0CAD:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda ListByWorkDThenSlot16_0CADLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_SUBSTATE+16
    cmp #$04
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original ListChannelThenSlot80_0E0B 70:B718
; WHAT IT DOES: List channel $84; substate 3 while slot $50 is taken, else sound $CF and substate on (secret stage 08's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
ListChannelThenSlot80_0E0B:
.a8
.i8
    phx
    lda #$84
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    lda OBJ_KIND+80
    beq @at0
    lda #$03
    sta OBJ_SUBSTATE,x
    rts
@at0:
    lda #$CF
    CALL VecSoundCommand
    inc OBJ_SUBSTATE,x
    rts

; @original ListThenHover0E0C 70:BAE0
; WHAT IT DOES: Plays the list at $BAFC; when it ends, OBJ_WORK_E 23, no Y speed, state on (secret stage 08's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store; OBJ_VY is zeroed as one 16-bit store (the inc after sets the flags).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 55 57
; @disc bytes List_0E0C_BAFC 70:BAFC 49
ListThenHover0E0C:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0E0C_BAFC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$17
    sta OBJ_WORK_E,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    inc OBJ_STATE,x
@at0:
    rts

; @original LoadAndPop0E0C 70:BCC5
; WHAT IT DOES: Loads the record, moves up 40 dots at once, then rises at -6 with OBJ_WORK_E 40 (secret stage 08's overlay).
; HOW: The calls in turn. OBJ_VY's high byte alone is set first (byte data), then OBJ_VY = $FA00 as one 16-bit store; A = 0 and its N Z are reloaded after it, as the original leaves them.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndPop0E0C:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$D8
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    lda #$28
    sta OBJ_WORK_E,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FA00
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$00
    rts

; @original LoadSetBoxAndList0EBD 71:C191
; WHAT IT DOES: Loads the record, sprite set 4, a narrow hit box, and plays the list at $C223 (Stage 09's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes List_0EBD_C223 71:C223 37
LoadSetBoxAndList0EBD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$04
    sta OBJ_SPRITE_SET,x
    lda #$04
    sta OBJ_HITBOX_HALF_W,x
    lda #$0F
    sta OBJ_HITBOX_HALF_H,x
    rep #$20
    .a16
    lda #.loword(List_0EBD_C223)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original ListCountThenNext0EBD 71:C619
; WHAT IT DOES: Plays the list at $C56E while OBJ_WORK_D counts; at zero this state, and with a start argument the next slot's, count on (Stage 09's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes List_0EBD_C56E 71:C56E 9
ListCountThenNext0EBD:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0EBD_C56E)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_D,x
    bne @at0
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    beq @at0
    inc OBJ_STATE+1,x
@at0:
    rts

; @original FrameByRiseThenLand0EBE 71:C95E
; WHAT IT DOES: A rising or falling frame; on landing state 3 (Stage 09's overlay).
; HOW: The calls in turn. OBJ_VY's high byte alone is rotated for its sign (byte data).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes FrameByRiseThenLand0EBEFrames 71:C97C 2
FrameByRiseThenLand0EBE:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    rol a
    rol a
    and #$01
    tay
    lda FrameByRiseThenLand0EBEFrames,y
    sta OBJ_FRAME,x
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenBurstOnRow0EC0 71:DB86
; WHAT IT DOES: Plays the list at $DB5D, runs $D7B5 on the $Dx row, falls and moves (Stage 09's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store; OBJ_Y's low byte alone is tested (byte data).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes List_0EC0_DB5D 71:DB5D 9
ListThenBurstOnRow0EC0:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0EC0_DB5D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda OBJ_Y,y
    and #$F0
    cmp #$D0
    bne @at0
    CALL Sound23ThenDebris0EBF
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original LoadAndWait101B 70:B4D4
; WHAT IT DOES: Loads the record, facing left, no hit box, bit 6 of OBJ_LOOP_FLAGS off, state 4 (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndWait101B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    and #$BF
    sta OBJ_LOOP_FLAGS,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original BurstThenClearPair101D 71:C6D6
; WHAT IT DOES: Counts OBJ_WORK_G; then kind $BF objects in slots $20 to $31 and this object and the next cleared (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
BurstThenClearPair101D:
.a8
.i8
    dec OBJ_WORK_G,x
    bne @at0
    ldy #$20
@at1:
    CALL VecClearObjectInY
    lda #$BF
    CALL VecStartObjectAtPlace
    iny
    cpy #$32
    bcc @at1
    CALL VecClearObject
    inx
    CALL VecClearObject
    dex
@at0:
    rts

; @original LoadAtRandomTop101E 71:CEB4
; WHAT IT DOES: Loads the record and puts the object above the screen at a random X (Stage 0A's overlay).
; HOW: The calls in turn. OBJ_X (the byte zero-extended by and #$00FF) and OBJ_Y = $FFF0 are one 16-bit store each; A = $F0 and its N Z are the same as the original leaves.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAtRandomTop101E:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$7F
    clc
    adc #$C0
    xba
    txa
    asl a
    tay
    xba
    rep #$20
    .a16
    and #$00FF
    sta OBJ_X,y
    lda #$FFF0
    sta OBJ_Y,y
    sep #$20
    .a8
    rts

; @original StartInNextThree101F 71:D721
; WHAT IT DOES: Starts a kind $B7 object in the first empty of the next three slots; zTemp00 counted (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartInNextThree101F:
.a8
.i8
    txa
    tay
    iny
    lda #$03
    sta <zTemp01
@at1:
    lda OBJ_KIND,y
    beq @at0
    iny
    dec <zTemp01
    bne @at1
    rts
@at0:
    CALL VecClearObjectInY
    lda #$B7
    CALL VecStartObjectAtPlace
    inc <zTemp00
    rts

; @original StartCopyOfWorks1020_047 71:D847
; WHAT IT DOES: Starts a kind $B3 object in a free slot with this object's work_f and work_e; zTemp00 counted.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartCopyOfWorks1020_047:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc @at0
    CALL VecClearObjectInY
    lda #$B3
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_F,x
    sta OBJ_WORK_G,y
    lda OBJ_WORK_E,x
    sta OBJ_WORK_H,y
    inc <zTemp00
@at0:
    rts

; @original LandBelow90OrFall10CC 70:BA02
; WHAT IT DOES: Low on the first screen lands with height 4; else falls and moves, C clear (secret stage 0A's overlay).
; HOW: The calls in turn. The halves of OBJ_Y are tested one at a time (byte data).
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LandBelow90OrFall10CC:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne @at0
    lda OBJ_Y,y
    cmp #$90
    bcc @at0
    lda #$04
    CALL VecStopOnLanding
    rts
@at0:
    CALL VecApplyGravity
    CALL VecApplyVelocity
    clc
    rts

; @original StartCopyOfWorks10CD_3D9 71:C3D9
; WHAT IT DOES: Starts a kind $A4 object in a free slot with this object's work_f and start_arg; zTemp00 counted.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartCopyOfWorks10CD_3D9:
.a8
.i8
    CALL VecFindFreeSlotFrom30
    bcc @at0
    CALL VecClearObjectInY
    lda #$A4
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_F,x
    sta OBJ_WORK_G,y
    lda OBJ_START_ARG,x
    sta OBJ_FACING_LEFT,y
    inc <zTemp00
@at0:
    rts

; @original ListByWorkEThenState1_117B 70:B34A
; WHAT IT DOES: Plays the list the table gives for OBJ_WORK_E; when it ends, state 1 (Stage 0B's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit copy from the table.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc ptrs ListByWorkEThenState1_117BLists 70:B364 2
; @disc bytes ListByWorkEThenState1_117BListsData 70:B368 66
ListByWorkEThenState1_117B:
.a8
.i8
    lda OBJ_WORK_E,x
    asl a
    tay
    rep #$20
    .a16
    lda ListByWorkEThenState1_117BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original SpeedByWorkEAndMove117E 71:C86C
; WHAT IT DOES: The speeds the table gives for OBJ_WORK_E, X reversed when facing left, then a move (Stage 0B's overlay).
; HOW: The calls in turn. The high bytes of OBJ_VX and OBJ_VY alone are set (byte data); X holds the doubled slot for the two stores and is restored.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes SpeedByWorkEAndMove117ESpeeds 71:C888 6
SpeedByWorkEAndMove117E:
.a8
.i8
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    lda SpeedByWorkEAndMove117ESpeeds,y
    sta OBJ_VX+1,x
    lda SpeedByWorkEAndMove117ESpeeds+1,y
    sta OBJ_VY+1,x
    plx
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    JUMP VecApplyVelocity

; @original ListThenProbe117F 71:D459
; WHAT IT DOES: Plays the list at $D479; on a new frame, the X speed by OBJ_WORK_F, running on into ProbeHeightCall117F_46F (Stage 0B's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store; OBJ_VX's high byte alone is set (byte data).
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes ListThenProbe117FSpeeds 71:D477 2
; @disc load stage 11
; @disc bytes List_117F_D479 71:D479 13
ListThenProbe117F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_117F_D479)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @ret                    ; the original's ProbeHeightCall117F_46F+7: an rts
    ldy OBJ_WORK_F,x
    lda ListThenProbe117FSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    JUMP ProbeHeightCall117F_46F    ; falls on into the next routine of the overlay
@ret:
    rts

; @original NextOfCycle117F_4DA 71:D4DA
; WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_H), the animation restarted.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes NextOfCycle117F_4DACycle 71:D4F8 8
NextOfCycle117F_4DA:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecNextRandom
    and #$03
    sta OBJ_WORK_K,x
    lda OBJ_WORK_H,x
    and #$07
    tay
    lda NextOfCycle117F_4DACycle,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_H,x
    rts

; @original SoundScriptEvery180_12DA 70:AFBC
; WHAT IT DOES: Counts OBJ_WORK_D; at zero sound $47, script $87, the count 180 and the state on (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundScriptEvery180_12DA:
.a8
.i8
    dec OBJ_WORK_D,x
    bne @at0
    lda #$47
    CALL VecSoundCommand
    phx
    lda #$87
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    lda #$B4
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ListThenBox12DB 70:B746
; WHAT IT DOES: Plays the list at $B763; when it ends, a wide low hit box and state 2 (Stage 0C's overlay).
; HOW: The calls in turn. The list pointer is one 16-bit store.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DB_B763 70:B763 15
ListThenBox12DB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_12DB_B763)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$1C
    sta OBJ_HITBOX_HALF_W,x
    lda #$10
    sta OBJ_HITBOX_HALF_H,x
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original NextOfCycle12DD_552 71:C552
; WHAT IT DOES: The next substate of a cycle of eight (OBJ_WORK_H), the animation restarted.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes NextOfCycle12DD_552Cycle 71:C570 8
NextOfCycle12DD_552:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_WORK_H,x
    and #$07
    tay
    lda NextOfCycle12DD_552Cycle,y
    sta OBJ_SUBSTATE,x
    inc OBJ_WORK_H,x
    rts

; @original DissolveThenWait12DE 71:CE2A
; WHAT IT DOES: Dissolves patterns 0 to 3 while OBJ_WORK_G counts; then the count 128, substate on (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveThenWait12DE:
.a8
.i8
    lda #$00
    sta WorkByteA
    lda #$04
    sta WorkByteB
    CALL DissolveStep12DE65E
    dec OBJ_WORK_G,x
    bne @at0
    lda #$80
    sta OBJ_WORK_G,x
    stz OBJ_WORK_L,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadAboveAndScript13FB 70:B384
; WHAT IT DOES: Loads the record above the screen, OBJ_WORK_G $80, script $90 (secret stage 0C's overlay).
; HOW: The calls in turn. OBJ_Y = $FFC0 is one 16-bit store.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAboveAndScript13FB:
.a8
.i8
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFC0
    sta OBJ_Y,y
    sep #$20
    .a8
    lda #$80
    sta OBJ_WORK_G,x
    phx
    lda #$90
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original SpawnAtStep18_13FB 70:B48C
; WHAT IT DOES: At animation step $12 runs on into SpawnOddFramesAnswer13FB, else leaves C clear (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnAtStep18_13FB:
.a8
.i8
    lda OBJ_ANIM_STEP,x
    cmp #$12
    bne @clear                  ; the original's SpawnOddFramesAnswer13FB+18: clc, rts
    JUMP SpawnOddFramesAnswer13FB   ; falls on into the next routine of the overlay
@clear:
    clc
    rts

; @original KnockAwayWhenHit13FC 70:BCFA
; WHAT IT DOES: A hit of 5 or more: OBJ_WORK_D the angle away from the player, OBJ_WORK_E 2, OBJ_WORK_F $80 (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
KnockAwayWhenHit13FC:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    CALL VecAngleToPlayer
    clc
    adc #$80
    sta OBJ_WORK_D,x
    lda #$02
    sta OBJ_WORK_E,x
    lda #$80
    sta OBJ_WORK_F,x
@at0:
    rts

; @original LoadAndToss13FD 71:C144
; WHAT IT DOES: Loads the record, jumps 12 dots right and rises at -1.5 (secret stage 0C's overlay).
; HOW: The calls in turn. OBJ_VX's high byte alone is set first (byte data), then OBJ_VY = $FE80 as one 16-bit store (A = $80 and its N Z are the same as the original leaves).
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndToss13FD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_START_ARG,x
    txa
    asl a
    tay
    lda #$0C
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FE80
    sta OBJ_VY,y
    sep #$20
    .a8
    rts

; @original SwingAndCountWord13FD 71:C3D5
; WHAT IT DOES: Swings (the routine at $C3F2) and counts the word OBJ_WORK_D-E down; at zero the state on (secret stage 0C's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingAndCountWord13FD:
.a8
.i8
    CALL SwingStep13FD
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original BreakIntoFive161B 70:B71E
; WHAT IT DOES: Starts up to five kind $34 objects numbered 5 down at this place, then clears itself (Stage 0E's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
BreakIntoFive161B:
.a8
.i8
    lda #$05
    sta <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$34
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    dec <zTemp00
    bne @at1
@at0:
    JUMP VecClearObject

; @original DissolveThenBecome29_16CB 70:B686
; WHAT IT DOES: Dissolves patterns 0 to 9 while OBJ_WORK_D counts; then the slot becomes kind $29 (secret stage 0E's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveThenBecome29_16CB:
.a8
.i8
    lda #$00
    sta WorkByteA
    lda #$0A
    sta WorkByteB
    CALL DissolveStep16CB6A4
    dec OBJ_WORK_D,x
    bne @at0
    CALL VecClearObject
    lda #$29
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original MoveThenStartFour18DB 70:B4AF
; WHAT IT DOES: Moves while OBJ_WORK_E counts; then starts kind $2F objects in slots $11 to $14 (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveThenStartFour18DB:
.a8
.i8
    CALL VecApplyVelocityX
    dec OBJ_WORK_E,x
    bne @at0
    ldy #$11
@at1:
    CALL VecClearObjectInY
    lda #$2F
    CALL VecStartObjectAtPlace
    iny
    cpy #$15
    bcc @at1
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartKind2DAt48_18DC 70:B972
; WHAT IT DOES: Once slot $33 is empty, a kind $2D object in slot $30, OBJ_WORK_E 56, substate on (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartKind2DAt48_18DC:
.a8
.i8
    lda OBJ_KIND+51
    bne @at0
    ldy #$30
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda #$38
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

