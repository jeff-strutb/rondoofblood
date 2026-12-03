; Maria's death: asm/rondo/object/maria_death.s converted for the SA-1 (4 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaVecDeathLeap, MariaVecClearObjectsBut, MariaDeathFrame, MariaDeathLeap

.segment "CODE"
.a8
.i8


; @original MariaVecDeathLeap 6D:A00C
; WHAT IT DOES: Her overlay's vector to MariaDeathLeap.
; HOW: One jump.
; Entry, exit: as MariaDeathLeap.
MariaVecDeathLeap:
.a8
.i8
    jmp MariaDeathLeap

; @original MariaVecClearObjectsBut 6D:A015
; WHAT IT DOES: Her overlay's vector to MariaClearObjectsBut.
; HOW: One jump.
; Entry, exit: as MariaClearObjectsBut.
MariaVecClearObjectsBut:
.a8
.i8
    JUMP MariaClearObjectsBut

; @original MariaDeathFrame 6E:C3A9
; WHAT IT DOES: A frame of her death. Step 0: the leap's timer, and at its end script 8 unless held; her animation and
; the knock's speed; falling, a floor her column stands on lifts her onto it, stops her, animation $25, step 1, and
; unless held script 2; else a bit-3 tile under column 0 starts the burst; gravity $0020 held at $07xx; off the bottom
; of the map (Y high 1), it is over (zField89 1). Step 1: the columns, the floor, a landing, and when her animation
; has stopped, the dissolve set up (OBJ_DISSOLVE_PHASE_K 0, OBJ_DISSOLVE_CLOCK_J $40) and step 2. Later steps,
; MariaStagePointFrame.
; HOW: OBJ_SUBSTATE; DEC of OBJ_ANIM_TIMER, TST of PlayerHeld, MariaStartHitScript; MariaAnimationTick, MariaKnockSpeedX;
; MariaReadColumns, MariaFloorCheck, MariaSolidUnderColumn, MariaLiftByColumn, MariaStopMoving, MariaSetAnimation;
; MariaBit3Burst; the Y speed's add of $0020 as one 16-bit add (OBJ_VY; the high byte the original's A is rebuilt by XBA for the sign test and the compare); MariaLandOnFloor, MariaAnimationRunning; the JMP to MariaStagePointFrame and a branch
; into its end.
; Entry: nothing. Exit: nothing its caller reads.
MariaDeathFrame:
.a8
.i8
    lda OBJ_SUBSTATE
    beq MariaDeathFrame_to1
    dec a
    bne @r46
    jmp MariaDeathFrame_at0
@r46:
    JUMP MariaStagePointFrame
MariaDeathFrame_to1:
    lda OBJ_ANIM_TIMER
    beq MariaDeathFrame_at1
    dec OBJ_ANIM_TIMER
    bne MariaDeathFrame_at1
    TST_KEEP $FF, PlayerHeld
    bne MariaDeathFrame_at1
    lda #$08
    CALL MariaStartHitScript
MariaDeathFrame_at1:
    CALL MariaAnimationTick
    CALL MariaKnockSpeedX
    lda OBJ_VY+1
    bmi MariaDeathFrame_at2
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcc MariaDeathFrame_at3
    CALL MariaSolidUnderColumn
    bne MariaDeathFrame_at3
    CALL MariaLiftByColumn
    CALL MariaStopMoving
    lda #$25
    CALL MariaSetAnimation
    inc OBJ_SUBSTATE
    TST_KEEP $FF, PlayerHeld
    bne MariaDeathFrame_at4
    lda #$02
    JUMP MariaStartHitScript
MariaDeathFrame_at4:
    rts
MariaDeathFrame_at3:
    TST_KEEP $08, RichterColumnHit
    beq MariaDeathFrame_at2
    CALL MariaBit3Burst
MariaDeathFrame_at2:
    rep #$20
.a16
    lda OBJ_VY
    clc
    adc #$0020
    sta OBJ_VY
    sep #$20
.a8
    xba
    bmi MariaDeathFrame_at5
    cmp #$07
    bcc MariaDeathFrame_at5
    stz OBJ_VY
MariaDeathFrame_at5:
    lda OBJ_Y+1
    cmp #$01
    beq MariaDeathFrame_at6
    rts
MariaDeathFrame_at6:
    JUMP MariaStagePointFrame_at0
MariaDeathFrame_at0:
    CALL MariaReadColumns
    CALL MariaFloorCheck
    CALL MariaLandOnFloor
    CALL MariaAnimationRunning
    beq MariaDeathFrame_at7
    rts
MariaDeathFrame_at7:
    stz OBJ_WORK_K
    lda #$40
    sta OBJ_WORK_J
    inc OBJ_SUBSTATE
    rts

; @original MariaDeathLeap 6E:C484
; WHAT IT DOES: The leap her death starts with: the side she is knocked to, lifted three rows, Y speed $FCC0,
; animation $1E (plus OBJ_KNOCK_FORWARD), the death's sound, state 3 step 0, timer 6, script $0B, and held, script 1.
; HOW: MariaHurtSide, MariaLiftThree, MariaSetAnimation, MariaDeathSound, MariaStartHitScript; the tail JMP to it when
; held. The Y speed $FCC0 is one 16-bit store.
; Entry: nothing. Exit: nothing its callers read.
MariaDeathLeap:
.a8
.i8
    CALL MariaHurtSide
    CALL MariaLiftThree
    rep #$20
.a16
    lda #$FCC0
    sta OBJ_VY
    sep #$20
.a8
    lda #$1E
    clc
    adc OBJ_KNOCK_FORWARD
    CALL MariaSetAnimation
    CALL MariaDeathSound
    stz OBJ_SUBSTATE
    lda #$03
    sta OBJ_STATE
    lda #$06
    sta OBJ_ANIM_TIMER
    lda #$0B
    CALL MariaStartHitScript
    TST_KEEP $FF, PlayerHeld
    beq MariaDeathLeap_at0
    lda #$01
    JUMP MariaStartHitScript
MariaDeathLeap_at0:
    rts
