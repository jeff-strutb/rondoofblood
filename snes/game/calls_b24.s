; calls_b24.s: asm/rondo/object/calls_b24.s converted for the SA-1 (snes/game/CONVENTIONS.md): 10 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export ScatterBit09EC, LoadShardByArg0E0C, FollowHolder0EBD, SpawnerPastStart101E
.export StrikeByFrame117E, ChargeCountHits12DC, DecideWhenNearOrHit13FB, PaceUntilHit161C
.export SwingBack16CB, SwingForth16CB


; Long forms of the branches (the expanded routines are farther apart than the original's): the opposite short branch over a JMP.
.macro jne target
    beq :+
    jmp target
:
.endmacro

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


; @disc load scene 5 0 37 39
; @disc bytes ScatterBit09ECSpeeds 70:BB99 64
; @original ScatterBit09EC 70:BB40
; WHAT IT DOES: A bit thrown at random from the foot of the screen, one of eight frames, cleared below.
; HOW: The calls in turn. OBJ_Y is one 16-bit store; OBJ_VX and OBJ_VY each take the table's word in one load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
ScatterBit09EC:
    .a8
    .i8
    lda OBJ_STATE,x
    jne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$1F
    sec
    sbc #$10
    WORD_X
    sta OBJ_VX+1,x
    XKEEP
    CALL VecApplyVelocityX
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$00C0
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$0F
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ScatterBit09ECSpeeds,y
    sta OBJ_VX,x
    lda ScatterBit09ECSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$07
    clc
    adc #$46
    sta OBJ_FRAME,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    WORD_X
    lda OBJ_Y+1,x
    XKEEP
    beq @at1
    JUMP VecClearObject
@at1:
    rts

; @disc load scene 5 0 55 57
; @disc bytes LoadShardByArg0E0CPlaces 70:BE2F 30
; @disc bytes LoadShardByArg0E0CSpeeds 70:BE4D 60
; @original LoadShardByArg0E0C 70:BDD8
; WHAT IT DOES: Loads a shard: placed by the start argument (mirrored by facing), then flying at its speeds.
; HOW: The calls in turn. OBJ_VX and OBJ_VY each take the table's word in one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadShardByArg0E0C:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_START_ARG,x
    clc
    adc #$4E
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    lda LoadShardByArg0E0CPlaces,y
    WORD_X
    sta OBJ_VX+1,x
    lda LoadShardByArg0E0CPlaces+1,y
    sta OBJ_VY+1,x
    XKEEP
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocity
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LoadShardByArg0E0CSpeeds,y
    sta OBJ_VX,x
    lda LoadShardByArg0E0CSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda OBJ_FACING_LEFT,x
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts

; @original FollowHolder0EBD 71:C0ED
; WHAT IT DOES: Held by the previous slot at an offset by its frame; gone when that slot is empty.
; HOW: The calls in turn. Both offsets are added (unsigned bytes, AND #$00FF) to the holder's OBJ_X and OBJ_Y words by one 16-bit add each.
; Entry: X object. Exit: as the last call, compare or load left them.
FollowHolder0EBD:
    .a8
    .i8
    lda OBJ_KIND-1,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_STATE,x
    bne @at1
    CALL VecLoadObjectRecord
@at1:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at2
    lda #$12
    CALL VecSoundCommand
@at2:
    lda OBJ_FRAME-1,x
    cmp #$13
    beq @at3
    lda #$16
    sta <zTemp00
    lda #$04
    sta <zTemp01
@at4:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00                ; the offset's byte, unsigned, added to the holder's word
    and #$00FF
    clc
    adc OBJ_X-2,y
    sta OBJ_X,y
    lda <zTemp01
    and #$00FF
    clc
    adc OBJ_Y-2,y
    sta OBJ_Y,y
    sep #$20
    .a8
    rts
@at3:
    lda #$24
    sta <zTemp00
    lda #$14
    sta <zTemp01
    bra @at4

; @original SpawnerPastStart101E 71:CE18
; WHAT IT DOES: Past the first $C0 of the level, starts kind $45 objects in slots $20-$22 at random intervals.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnerPastStart101E:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollXHiScreen
    bne @at1
    lda ScrollX
    cmp #$C0
    bcc @at2
@at1:
    lda OBJ_WORK_D,x
    ora OBJ_WORK_E,x
    beq @at3
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
@at2:
    rts
@at3:
    ldy #$20
@at5:
    lda OBJ_KIND,y
    beq @at4
    iny
    cpy #$23
    bcc @at5
    CALL VecNextRandom
    and #$3F
    clc
    adc #$40
    sta OBJ_WORK_E,x
    rts
@at4:
    lda #$45
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$3F
    sta OBJ_WORK_E,x
    lda #$01
    sta OBJ_WORK_D,x
    rts

; @disc load stage 11
; @disc bytes StrikeByFrame117ESpeeds 71:CD78 29
; @disc bytes List117E_CD80 71:CD80 21
; @original StrikeByFrame117E 71:CD21
; WHAT IT DOES: Lunges on frames $0C-$0D (sound at $0E) with the next slot's OBJ_WORK_C 3; at the list's end 2 and state 4.
; HOW: The calls in turn. OBJ_VX takes the table's word in one 16-bit load and store.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
StrikeByFrame117E:
    .a8
    .i8
    lda #$03
    sta OBJ_WORK_C+1,x
    rep #$20
    .a16
    lda #.loword(List117E_CD80)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$0E
    bne @at2
    lda #$1A
    CALL VecSoundCommand
@at2:
    lda OBJ_FRAME,x
    sec
    sbc #$0C
    cmp #$02
    bcs @at1
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StrikeByFrame117ESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL ProbeHeightCall117E_2E7
@at1:
    rts
@at0:
    lda #$02
    sta OBJ_WORK_C+1,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    rts

; @disc load stage 12
; @disc bytes ChargeCountHits12DCSpeeds 70:BF55 4
; @disc bytes List12DC_BF4E 70:BF4E 7
; @original ChargeCountHits12DC 70:BEF6
; WHAT IT DOES: Charges by the facing; at the list's end counts it, state 2, or state 4 substate 6 on the third.
; HOW: The calls in turn. OBJ_VX takes the table's word in one 16-bit load and store.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ChargeCountHits12DC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List12DC_BF4E)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ChargeCountHits12DCSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL MoveBounceOffWall12DC
    lda OBJ_WORK_D,x
    clc
    adc #$04
    sta OBJ_WORK_D,x
    rts
@at0:
    lda #$08
    sta OBJ_INVULN_TIMER,x
    lsr OBJ_WORK_K,x
    inc OBJ_WORK_P,x
    lda OBJ_WORK_P,x
    lda #$02
    sta OBJ_STATE,x
    lda OBJ_WORK_P,x
    cmp #$03
    bcc @at1
    lda #$04
    sta OBJ_STATE,x
    lda #$06
    sta OBJ_SUBSTATE,x
    lda #$20
    sta OBJ_WORK_K,x
    stz OBJ_WORK_P,x
@at1:
    rts

; @original DecideWhenNearOrHit13FB 70:B30F
; WHAT IT DOES: Hit, or the player near for $18 counts: halves OBJ_WORK_G and goes to state 3, OBJ_WORK_K 1 now and then at the right end.
; HOW: The calls in turn. OBJ_X plus the scroll (screen byte over ScrollX's low byte) is one 16-bit add; the original's two tests (high byte 3, low byte bit 7) are one compare of the sum under $FF80 with $0380; the sum's low byte is not left in zTemp00 (nothing reads it).
; Entry: X object. Exit: as the last call, compare or load left them.
DecideWhenNearOrHit13FB:
    .a8
    .i8
    lda OBJ_WORK_L,x
    beq @at0
    lda OBJ_HIT_TAKEN,x
    bne @at1
    CALL VecDistanceXToPlayer
    cmp #$50
    bcs @at0
    inc OBJ_WORK_F,x
    lda OBJ_WORK_F,x
    cmp #$18
    bcs @at1
    rts
@at1:
    lsr OBJ_WORK_G,x
    stz OBJ_WORK_K,x
    CALL VecNextRandom
    and #$01
    beq @at2
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; A the screen high byte over the scroll's low byte
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    and #$FF80                  ; the sum's high byte 3 and its low byte's bit 7 set
    cmp #$0380
    sep #$20
    .a8
    bne @at2
    lda #$01
    sta OBJ_WORK_K,x
@at2:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_F,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 14
; @disc bytes PaceUntilHit161CSpeeds 70:BBFE 2
; @disc bytes List161C_BBEF 70:BBEF 15
; @original PaceUntilHit161C 70:BB99
; WHAT IT DOES: Paces, turning at walls and at the screen's edges; a hard hit on an argument with bit 1 goes on.
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
PaceUntilHit161C:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda OBJ_START_ARG,x
    and #$02
    beq @at0
    lda #$01
    sta OBJ_WORK_K,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    rts
@at0:
    rep #$20
    .a16
    lda #.loword(List161C_BBEF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy OBJ_FACING_LEFT,x
    lda PaceUntilHit161CSpeeds,y
    WORD_X
    sta OBJ_VX+1,x
    XKEEP
    lda #$08
    sta <zProduct1
    CALL BounceAtWalls
    bcs @at1
    lda OBJ_WORK_J,x
    beq @at2
    dec OBJ_WORK_J,x
    rts
@at2:
    WORD_X
    lda OBJ_X+1,x
    XKEEP
    beq @at3
@at1:
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    lda #$10
    sta OBJ_WORK_J,x
@at3:
    rts

; @disc load scene 5 0 82 84
; @disc bytes List16CB_B36A 70:B36A 9
; @original SwingBack16CB 70:B315
; WHAT IT DOES: Swings by angle OBJ_WORK_E, falling to $E0; reaching Y $B6 the sound is cut and substate 7.
; HOW: The calls in turn. The speed zTemp00-01 is one 16-bit store.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingBack16CB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List16CB_B36A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    WORD_X
    lda OBJ_Y,x
    XKEEP
    cmp #$B6
    bcc @at0
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    lda #$72
    CALL VecSoundCommand
    lda #$07
    sta OBJ_SUBSTATE,x
    lda #$B6
    WORD_X
    sta OBJ_Y,x
    XKEEP
    lda #$20
    sta OBJ_WORK_D,x
    rts
@at0:
    rep #$20
    .a16
    lda #$0120
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    sec
    sbc #$02
    sta OBJ_WORK_E,x
    cmp #$E0
    bne @at1
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original SwingForth16CB 70:B373
; WHAT IT DOES: Swings by angle OBJ_WORK_E, rising to $A0; reaching Y $B6 the sound is cut and substate 7.
; HOW: The calls in turn. The speed zTemp00-01 is one 16-bit store.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingForth16CB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List16CB_B36A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    WORD_X
    lda OBJ_Y,x
    XKEEP
    cmp #$B6
    bcc @at0
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    lda #$72
    CALL VecSoundCommand
    lda #$07
    sta OBJ_SUBSTATE,x
    lda #$B6
    WORD_X
    sta OBJ_Y,x
    XKEEP
    lda #$20
    sta OBJ_WORK_D,x
    rts
@at0:
    rep #$20
    .a16
    lda #$0120
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_E,x
    clc
    adc #$02
    sta OBJ_WORK_E,x
    cmp #$A0
    bne @at1
    lda #$40
    sta OBJ_WORK_E,x
    dec OBJ_SUBSTATE,x
@at1:
    rts

