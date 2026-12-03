; Maria's slide: asm/rondo/object/maria_slide.s converted for the SA-1 (6 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaStateSlideHeld, MariaSlideEnd, MariaToSlideAir, MariaSlideSlow
.export MariaStateSlide, MariaStateSlideAir

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaSlideFriction 6D:B1AB 4
; @disc bytes MariaSlideAirSpeeds 6D:B1B1 4
; @disc bytes MariaCrawlSpeeds 6D:B21E 4


; @original MariaStateSlideHeld 6D:B103
; WHAT IT DOES: State $0D, sliding with the direction held: with footing at her Y she slides on; with none there,
; footing one row lower takes her off the floor (MariaToSlideAir), and so does none one row higher either; footing
; one row higher keeps her sliding there. Then a landing, a ledge to take hold of; from the slide's fifth
; animation step on, while MariaUpHeld holds it, the slide slows and may slide again; else when her animation has
; run, she crouches.
; HOW: MariaReadColumns and MariaHasNoFooting at three heights (INC and DEC of her Y); MariaLandOnFloor,
; MariaLedgeCheck and the JMP to MariaClimbStart; OBJ_ANIMATION_AT compared with 5; MariaUpHeld, MariaSlideSlow,
; MariaSlideCheck and the JMP to MariaSlideStart; MariaAnimationWait, which ends the step while it runs; on into
; MariaSlideEnd.
; Entry: nothing. Exit: nothing its callers read.
MariaStateSlideHeld:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaStateSlideHeld_at0
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaToSlideAir
    dec OBJ_Y
    dec OBJ_Y
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs MariaToSlideAir
MariaStateSlideHeld_at0:
    CALL MariaLandOnFloor
    CALL MariaLedgeCheck
    bcc MariaStateSlideHeld_to1
    JUMP MariaClimbStart
MariaStateSlideHeld_to1:
    lda OBJ_ANIMATION_AT
    cmp #$05
    bcc MariaStateSlideHeld_to2
    CALL MariaUpHeld
    bcc MariaSlideEnd
    lda OBJ_ANIMATION_AT
    cmp #$05
    bcc MariaStateSlideHeld_to2
    jsr MariaSlideSlow
    CALL MariaSlideCheck
    bcc MariaStateSlideHeld_to2
    JUMP MariaSlideStart
MariaStateSlideHeld_to2:
    CALL MariaAnimationRunning
    beq @aw45
    rts
@aw45:  ; the original drops its return address and ends the caller

; @original MariaSlideEnd 6D:B150
; WHAT IT DOES: Ends her slide in the crouch: no speed, frame $1B, state 2, step 0.
; HOW: MariaStopMoving, the stores.
; Entry: nothing. Exit: nothing its callers read.
MariaSlideEnd:
.a8
.i8
    CALL MariaStopMoving
    lda #$1B
    sta OBJ_FRAME
    lda #$02
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original MariaToSlideAir 6D:B163
; WHAT IT DOES: Her slide goes off the floor: the X speed the way she faces (MariaSlideAirSpeeds), state $0E, step 0.
; HOW: The table by the facing doubled; the stores. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: MariaSlideAirSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its callers read.
MariaToSlideAir:
.a8
.i8
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda MariaSlideAirSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
    lda #$0E
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original MariaSlideSlow 6D:B17F
; WHAT IT DOES: Slows her slide: while she has X speed, the friction the way she faces is added (MariaSlideFriction);
; when the speed's sign turns over, she stops along X.
; HOW: Both tests and the add are 16-bit on the word OBJ_VX: the zero test (Z the same), the add (C, V, N the same), and the sign before
; and after: the old speed comes back as the sum less the friction, EORed with the sum and masked with $8000 (the original keeps
; the old high byte in zTemp00; this leaves zTemp00 alone). A and Z differ from the original and nothing reads them; MariaStopX. Also 16-bit: OBJ_VX, MariaSlideFriction handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its one caller reads (it goes on to MariaSlideCheck).
MariaSlideSlow:
.a8
.i8
    rep #$20
.a16
    lda OBJ_VX
    sep #$20
.a8
    beq MariaSlideSlow_to1
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX
    clc
    adc MariaSlideFriction,y
    sta OBJ_VX
    sec
    sbc MariaSlideFriction,y
    eor OBJ_VX
    and #$8000
    sep #$20
.a8
    beq MariaSlideSlow_to1
    CALL MariaStopX
MariaSlideSlow_to1:
    rts

; @original MariaStateSlide 6D:B1B5
; WHAT IT DOES: State $0F. Step 0, the slide let go: the mark under her feet noted, then as the held slide; if that
; crouched her with a mark under her feet, she crawls (animation $18, state $0F, step 1). Step 1, the crawl: footing
; at her Y or a row lower, else off the floor; the mark noted, her animation; off the mark the crawl ends in the
; crouch, on it she stops, and with right or left held crawls that way ($0080 or $FF80).
; HOW: MariaFeetMarked, MariaStateSlideHeld, PlayerFeetOnMark; MariaReadColumns and MariaHasNoFooting, MariaAnimationTick,.
; MariaStopX, TST of zPadHeld, MariaCrawlSpeeds; the JMPs to MariaToSlideAir and MariaSlideEnd. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last). Also 16-bit: MariaCrawlSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateSlide:
.a8
.i8
    lda OBJ_SUBSTATE
    bne MariaStateSlide_at0
    CALL MariaFeetMarked
    jsr MariaStateSlideHeld
    lda OBJ_STATE
    cmp #$02
    bne MariaStateSlide_at1
    lda PlayerFeetOnMark
    beq MariaStateSlide_to1
    lda #$18
    CALL MariaSetAnimation
    lda #$0F
    sta OBJ_STATE
    lda #$01
    sta OBJ_SUBSTATE
MariaStateSlide_at1:
    rts
MariaStateSlide_to1:
    rts
MariaStateSlide_at0:
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaStateSlide_at2
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcc MariaStateSlide_at2
    jmp MariaToSlideAir
MariaStateSlide_at2:
    CALL MariaFeetMarked
    CALL MariaAnimationTick
    lda PlayerFeetOnMark
    beq MariaStateSlide_at3
    CALL MariaStopX
    TST_KEEP $A0, <zPadHeld
    beq MariaStateSlide_to2
    ldy #$00
    TST_KEEP $20, <zPadHeld
    bne MariaStateSlide_to3
    iny
    iny
MariaStateSlide_to3:
    rep #$20
.a16
    lda MariaCrawlSpeeds,y
    sta OBJ_VX
    sep #$20
.a8
MariaStateSlide_to2:
    rts
MariaStateSlide_at3:
    jmp MariaSlideEnd

; @original MariaStateSlideAir 6D:B222
; WHAT IT DOES: State $0E, a slide gone off the floor: a floor her column stands on lands her, and slow enough, with
; button I and down held, she slides on from it (her Y up by the column's row); the marked-floor landings, the bit-3
; burst; gravity $0038, held at $07xx; the jump pressed is her second jump; her animation.
; HOW: MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn's Z; the JMPs to MariaSlideStart and MariaJumpLand;
; MariaOnMarkedFloor, MariaFeetOnMarkedFloor, MariaCheckBit3Under; the 16-bit add of $0038 to the word OBJ_VY (A, N, Z reproduced from the high
; byte by xba: the compare with 7 reads A, the branch reads N); MariaJumpPressed and the JMP to
; MariaSecondJump; the tail JMP to MariaAnimationTick. Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateSlideAir:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaStateSlideAir_at0
    CALL MariaSolidUnderColumn
    beq MariaStateSlideAir_at1
MariaStateSlideAir_at0:
    CALL MariaOnMarkedFloor
    bcc MariaStateSlideAir_to1
    JUMP MariaLandOnMarked
MariaStateSlideAir_to1:
    CALL MariaFeetOnMarkedFloor
    bcc MariaStateSlideAir_at2
    JUMP MariaLandOnMarkedFeet
MariaStateSlideAir_at2:
    CALL MariaCheckBit3Under
    rep #$20
.a16
    lda OBJ_VY
    clc
    adc #$0038
    sta OBJ_VY
    sep #$20
.a8
    xba
    bmi MariaStateSlideAir_at3
    cmp #$07
    bcc MariaStateSlideAir_at3
    stz OBJ_VY
MariaStateSlideAir_at3:
    CALL MariaJumpPressed
    bcc MariaStateSlideAir_to2
    JUMP MariaSecondJump
MariaStateSlideAir_to2:
    JUMP MariaAnimationTick
MariaStateSlideAir_at1:
    lda OBJ_VY+1
    cmp #$04
    bcs MariaStateSlideAir_to3
    TST_KEEP $01, <zPadHeld
    beq MariaStateSlideAir_to3
    TST_KEEP $40, <zPadHeld
    beq MariaStateSlideAir_to3
    lda OBJ_Y
    sec
    sbc RichterColumnRow,x
    sta OBJ_Y
    JUMP MariaSlideStart
MariaStateSlideAir_to3:
    JUMP MariaJumpLand
