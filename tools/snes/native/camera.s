; camera.s -- set C (ANALYSIS-NATIVE.md: the camera), camera.s's routines (0047-0048) that run under several PC
; Engine bank states but read only game RAM: one native routine each for every state. Hand-ported to 65816 for the
; SA-1 from the decompilation's assembly; the same game RAM in the same order, the same exits. (PlayerWallRight,
; MovePlayerYIfMoving and MovePlayerRightOrWall reach the player overlay's vectors, another overlay's code under
; another state: they wait for the bank from their caller.)

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_PlayerDistanceSum, Native_SoundIfOnFirstScreen, Native_StopPlayerX, Native_MovePlayerY
.export Native_PlayerNextX, Native_CheckPlayerAtLevelEnd, Native_PlayerXFromNext, Native_MovePlayerRight
.export Native_PlayerAtRightEdge, Native_NextPastMiddle, Native_PlayerXPastMiddle, Native_NextPastMiddleAmount
.export Native_CompareScrollWithRightLimit, Native_PlayerXFromNextAlt, Native_MovePlayerLeft, Native_PlayerAtLeftEdge
.export Native_PlayerStopAtRightEdge, Native_PlayerStopAtLeftEdge, Native_PlayerYFromNextWord, Native_MovePlayerDown
.export Native_PlayerYPastMiddle, Native_CompareScrollWithBottomLimit, Native_PlayerAtTop, Native_PlayerYFromNext
.export Native_MovePlayerUp

.segment "GAME"
.a8
.i8

Native_PlayerDistanceSum:                   ; 0047:557 (as the original's bytes run)
    jsr R_VecDistanceXToPlayer__6A6B7071
    adc a:OBJ_ANIM_STEP+$10
    adc a:OBJ_ANIM_TIMER+$20
    adc a:OBJ_Y_LO+$11
    sbc a:OBJ_X_FRAC+$12
    sbc a:OBJ_Y_LO+$13
    adc a:OBJ_X_LO+$14
    adc a:OBJ_KIND+$15
    sbc a:OBJ_KIND+$16
    sbc a:OBJ_X_FRAC+$17
    adc a:OBJ_Y_LO+$30
    adc a:OBJ_KIND+$31
    sbc a:OBJ_X_LO+$32
    sbc a:OBJ_Y_LO+$33
    adc a:OBJ_WORK_A
    sec
    sbc a:OBJ_HURT_TIMER
    rts
Native_SoundIfOnFirstScreen:                ; 0047:589: sound A, when the object is on the first screen
    pha
    lda a:OBJ_X_HI,x
    ora a:OBJ_Y_HI,x
    bne :+
    pla
    jmp Native_VecSoundCommand
:   pla
    rts
Native_StopPlayerX:                         ; 0047:598
    stz a:OBJ_VX_LO
    stz a:OBJ_VX_HI
    rts
Native_MovePlayerY:                         ; 0047:5B3: the player's Y by his speed; not above the map's top
    lda a:OBJ_VY_LO                         ; unless he may leave it
    clc
    adc a:OBJ_Y_FRAC
    sta a:OBJ_Y_FRAC
    lda a:OBJ_VY_HI
    adc a:OBJ_Y_LO
    sta a:OBJ_Y_LO
    lda a:OBJ_VY_HI
    bmi :+
    lda #$00                    ; CLA (C kept for the ADC)
    bra :++
:   lda #$FF
:   adc a:OBJ_Y_HI
    sta a:OBJ_Y_HI
    bpl MPY_rts
    lda a:PlayerMayLeaveTop
    bne MPY_rts
    stz a:OBJ_Y_LO
    stz a:OBJ_Y_HI
    stz a:OBJ_Y_FRAC
MPY_rts:
    rts
Native_PlayerNextX:                         ; 0047:6EF: zTemp04-05 his X (fraction, low) after his speed
    lda a:OBJ_VX_LO
    clc
    adc a:OBJ_X_FRAC
    sta z:zTemp04
    lda a:OBJ_VX_HI
    adc a:OBJ_X_LO
    sta z:zTemp05
    rts
Native_CheckPlayerAtLevelEnd:               ; 0047:701
    lda a:ScrollXHiScreen
    cmp a:ScrollXMaxHi
    bne :+
    lda a:OBJ_X_LO
    cmp #$C0
    bcc :+
    lda a:OBJ_X_LO
    cmp #$EC
    bcs :+
    lda #$FF
    sta a:OBJ_WORK_E
    lda #$20
    sta a:OBJ_WORK_F
:   rts
Native_PlayerXFromNext:                     ; 0048:00C
    lda z:zTemp04
    sta a:OBJ_X_FRAC
    lda z:zTemp05
    sta a:OBJ_X_LO
    rts
Native_MovePlayerRight:                     ; 0048:017: right: the player, or the scroll past the middle, to the limit
    stz a:ScrollStepXLo
    stz a:ScrollStepXHi
    jsr Native_PlayerNextX
    cmp #$F0
    bcc :+
    jmp Native_PlayerAtRightEdge
:   jsr Native_NextPastMiddle
    bcc Native_PlayerXFromNext
    lda a:ScrollXLo
    sta z:zTemp03
    lda a:ScrollXHiScreen
    jsr Native_CompareScrollWithRightLimit
    beq Native_PlayerXFromNext
    jsr Native_NextPastMiddleAmount
    jsr Native_PlayerXPastMiddle
    bcc MPR_at1
    lda a:OBJ_VX_LO
    sta z:zTemp00
    clc
    adc a:ScrollXFrac
    sta z:zTemp02
    lda a:OBJ_VX_HI
    sta z:zTemp01
    adc a:ScrollXLo
    sta z:zTemp03
    lda #$00                    ; CLA
    adc a:ScrollXHiScreen
    jsr Native_CompareScrollWithRightLimit
    bcc MPR_at2
    bra MPR_at3
MPR_at1:
    lda z:zTemp00
    clc
    adc a:ScrollXFrac
    sta z:zTemp02
    lda z:zTemp01
    adc a:ScrollXLo
    sta z:zTemp03
    lda #$00                    ; CLA
    adc a:ScrollXHiScreen
    jsr Native_CompareScrollWithRightLimit
    bcc MPR_at4
MPR_at3:
    lda #$00                    ; CLA
    sec
    sbc a:ScrollXFrac
    sta a:ScrollStepXLo
    lda a:ScrollXMaxLo
    sbc a:ScrollXLo
    sta a:ScrollStepXHi
    lda z:zTemp04
    sec
    sbc a:ScrollStepXLo
    sta a:OBJ_X_FRAC
    lda z:zTemp05
    sbc a:ScrollStepXHi
    sta a:OBJ_X_LO
    rts
MPR_at4:
    lda #$80
    sta a:OBJ_X_LO
    stz a:OBJ_X_FRAC
MPR_at2:
    lda z:zTemp00
    sta a:ScrollStepXLo
    lda z:zTemp01
    sta a:ScrollStepXHi
    rts
Native_PlayerAtRightEdge:                   ; 0048:0AF
    lda #$F0
    sta a:OBJ_X_LO
    stz a:OBJ_X_FRAC
    rts
Native_NextPastMiddle:                      ; 0048:0B8: C (with Z) zTemp05 past $80 (its fraction too at $80)
    lda z:zTemp05
    cmp #$80
    bcs :+
    rts
:   beq PXPM_at0
    rts
Native_PlayerXPastMiddle:                   ; 0048:0C9: the same for his X
    lda a:OBJ_X_LO
    cmp #$80
    bcs :+
    rts
:   beq PXPM_at0
    rts
PXPM_at0:
    lda a:OBJ_X_FRAC
    bne :+
    rts
:   sec
    rts
Native_NextPastMiddleAmount:                ; 0048:0DC: zTemp00-01 the next X less $8000
    lda z:zTemp04
    sec
    sbc #$00
    sta z:zTemp00
    lda z:zTemp05
    sbc #$80
    sta z:zTemp01
    rts
Native_CompareScrollWithRightLimit:         ; 0048:0EA: A (the screen) and zTemp03 against the right limit
    cmp a:ScrollXMaxHi
    bne :+
    lda z:zTemp03
    cmp a:ScrollXMaxLo
:   rts
Native_PlayerXFromNextAlt:                  ; 0048:14F
    lda z:zTemp04
    sta a:OBJ_X_FRAC
    lda z:zTemp05
    sta a:OBJ_X_LO
    rts
Native_MovePlayerLeft:                      ; 0048:15A: left, as MovePlayerRight
    jsr Native_PlayerNextX
    cmp #$10
    bcs :+
    jmp Native_PlayerAtLeftEdge
:   bne :+
    jmp Native_PlayerAtLeftEdge
:   jsr Native_NextPastMiddle
    bcs Native_PlayerXFromNextAlt
    jsr Native_NextPastMiddleAmount
    lda a:ScrollXHiScreen
    cmp a:ScrollXMinHi
    bne MPL_at2
    lda a:ScrollXFrac
    ora a:ScrollXLo
    bne MPL_at3
    bra Native_PlayerXFromNextAlt
MPL_at2:
    jsr Native_PlayerXPastMiddle
    bcc MPL_at4
    bra MPL_at5
MPL_at3:
    jsr Native_PlayerXPastMiddle
    bcs MPL_at6
    lda a:OBJ_VX_LO
    clc
    adc a:ScrollXFrac
    sta z:zTemp02
    lda a:OBJ_VX_HI
    adc a:ScrollXLo
    sta z:zTemp03
    lda #$FF
    adc a:ScrollXHiScreen
    cmp a:ScrollXMinHi
    beq MPL_at4
    bra MPL_at7
MPL_at6:
    lda z:zTemp00
    clc
    adc a:ScrollXFrac
    sta z:zTemp02
    lda z:zTemp01
    adc a:ScrollXLo
    sta z:zTemp03
    lda #$FF
    adc a:ScrollXHiScreen
    cmp a:ScrollXMinHi
    beq MPL_at5
MPL_at7:
    lda #$00                    ; CLA
    sec
    sbc a:ScrollXFrac
    sta a:ScrollStepXLo
    lda #$00                    ; CLA (C kept for the SBC)
    sbc a:ScrollXLo
    sta a:ScrollStepXHi
    lda a:OBJ_X_FRAC
    clc
    adc z:zTemp02
    sta a:OBJ_X_FRAC
    lda a:OBJ_X_LO
    adc z:zTemp03
    sta a:OBJ_X_LO
    rts
MPL_at4:
    lda a:OBJ_VX_LO
    sta a:ScrollStepXLo
    lda a:OBJ_VX_HI
    sta a:ScrollStepXHi
    rts
MPL_at5:
    lda #$80
    sta a:OBJ_X_LO
    stz a:OBJ_X_FRAC
    lda z:zTemp00
    sta a:ScrollStepXLo
    lda z:zTemp01
    sta a:ScrollStepXHi
    rts
Native_PlayerAtLeftEdge:                    ; 0048:206
    lda #$10
    sta a:OBJ_X_LO
    stz a:OBJ_X_FRAC
    rts
Native_PlayerStopAtRightEdge:               ; 0048:23C
    lda #$F0
PSRE_at0:
    sta a:OBJ_X_LO
    stz a:OBJ_X_FRAC
    rts
Native_PlayerStopAtLeftEdge:                ; 0048:245
    lda #$10
    bra PSRE_at0
Native_PlayerYFromNextWord:                 ; 0048:288
    lda z:zTemp04
    sta a:OBJ_Y_FRAC
    lda z:zTemp05
    sta a:OBJ_Y_LO
    lda z:zTemp06
    sta a:OBJ_Y_HI
    rts
Native_MovePlayerDown:                      ; 0048:298: down, as MovePlayerRight
    stz a:ScrollStepYLo
    stz a:ScrollStepYHi
    lda a:OBJ_VY_LO
    clc
    adc a:OBJ_Y_FRAC
    sta z:zTemp04
    lda a:OBJ_VY_HI
    adc a:OBJ_Y_LO
    sta z:zTemp05
    lda #$00                    ; CLA
    adc a:OBJ_Y_HI
    sta z:zTemp06
    jsr Native_NextPastMiddle
    bcc Native_PlayerYFromNextWord
    lda a:ScrollYLo
    sta z:zTemp03
    lda a:ScrollYHiScreen
    jsr Native_CompareScrollWithBottomLimit
    beq Native_PlayerYFromNextWord
    jsr Native_NextPastMiddleAmount
    jsr Native_PlayerYPastMiddle
    bcc MPD_at0
    lda a:OBJ_VY_LO
    sta z:zTemp00
    clc
    adc a:ScrollYFrac
    sta z:zTemp02
    lda a:OBJ_VY_HI
    sta z:zTemp01
    adc a:ScrollYLo
    sta z:zTemp03
    lda #$00                    ; CLA
    adc a:ScrollYHiScreen
    jsr Native_CompareScrollWithBottomLimit
    bcc MPD_at1
    bra MPD_at2
MPD_at0:
    lda z:zTemp00
    clc
    adc a:ScrollYFrac
    sta z:zTemp02
    lda z:zTemp01
    adc a:ScrollYLo
    sta z:zTemp03
    lda #$00                    ; CLA
    adc a:ScrollYHiScreen
    jsr Native_CompareScrollWithBottomLimit
    bcc MPD_at3
MPD_at2:
    lda #$00                    ; CLA
    sec
    sbc a:ScrollYFrac
    sta a:ScrollStepYLo
    lda a:ScrollYMaxLo
    sbc a:ScrollYLo
    sta a:ScrollStepYHi
    lda z:zTemp04
    sec
    sbc a:ScrollStepYLo
    sta a:OBJ_Y_FRAC
    lda z:zTemp05
    sbc a:ScrollStepYHi
    sta a:OBJ_Y_LO
    rts
MPD_at3:
    lda #$80
    sta a:OBJ_Y_LO
    stz a:OBJ_Y_FRAC
MPD_at1:
    lda z:zTemp00
    sta a:ScrollStepYLo
    lda z:zTemp01
    sta a:ScrollStepYHi
    rts
Native_PlayerYPastMiddle:                   ; 0048:33D
    lda a:OBJ_Y_LO
    cmp #$80
    bcs :+
    rts
:   beq :+
    rts
:   lda a:OBJ_Y_FRAC
    bne :+
    rts
:   sec
    rts
Native_CompareScrollWithBottomLimit:        ; 0048:350
    cmp a:ScrollYMaxHi
    bne :+
    lda z:zTemp03
    cmp a:ScrollYMaxLo
:   rts
Native_PlayerAtTop:                         ; 0048:35B
    stz a:OBJ_Y_FRAC
    stz a:OBJ_Y_LO
    stz a:OBJ_Y_HI
    rts
Native_PlayerYFromNext:                     ; 0048:365
    lda z:zTemp04
    sta a:OBJ_Y_FRAC
    lda z:zTemp05
    sta a:OBJ_Y_LO
    rts
Native_MovePlayerUp:                        ; 0048:370: up, as MovePlayerLeft
    lda a:OBJ_VY_LO
    clc
    adc a:OBJ_Y_FRAC
    sta z:zTemp04
    lda a:OBJ_VY_HI
    adc a:OBJ_Y_LO
    sta z:zTemp05
    beq Native_PlayerAtTop
    bcc Native_PlayerAtTop
    jsr Native_NextPastMiddle
    bcs Native_PlayerYFromNext
    jsr Native_NextPastMiddleAmount
    lda a:ScrollYHiScreen
    cmp a:ScrollYMinHi
    bne MPU_at0
    lda a:ScrollYFrac
    ora a:ScrollYLo
    bne MPU_at1
    bra Native_PlayerYFromNext
MPU_at0:
    jsr Native_PlayerYPastMiddle
    bcc MPU_at2
    bra MPU_at3
MPU_at1:
    jsr Native_PlayerYPastMiddle
    bcs MPU_at4
    lda a:OBJ_VY_LO
    clc
    adc a:ScrollYFrac
    sta z:zTemp02
    lda a:OBJ_VY_HI
    adc a:ScrollYLo
    sta z:zTemp03
    lda #$FF
    adc a:ScrollYHiScreen
    cmp a:ScrollYMinHi
    beq MPU_at2
    bra MPU_at5
MPU_at4:
    lda z:zTemp00
    clc
    adc a:ScrollYFrac
    sta z:zTemp02
    lda z:zTemp01
    adc a:ScrollYLo
    sta z:zTemp03
    lda #$FF
    adc a:ScrollYHiScreen
    cmp a:ScrollYMinHi
    beq MPU_at3
MPU_at5:
    lda #$00                    ; CLA
    sec
    sbc a:ScrollYFrac
    sta a:ScrollStepYLo
    lda #$00                    ; CLA (C kept for the SBC)
    sbc a:ScrollYLo
    sta a:ScrollStepYHi
    lda a:OBJ_Y_FRAC
    clc
    adc a:ScrollStepYLo
    sta a:OBJ_Y_FRAC
    lda a:OBJ_Y_LO
    adc a:ScrollStepYHi
    sta a:OBJ_Y_LO
    rts
MPU_at2:
    lda a:OBJ_VY_LO
    sta a:ScrollStepYLo
    lda a:OBJ_VY_HI
    sta a:ScrollStepYHi
    rts
MPU_at3:
    lda #$80
    sta a:OBJ_Y_LO
    stz a:OBJ_Y_FRAC
    lda z:zTemp00
    sta a:ScrollStepYLo
    lda z:zTemp01
    sta a:ScrollStepYHi
    rts
