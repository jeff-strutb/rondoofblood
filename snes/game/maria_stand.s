; Maria standing: asm/rondo/object/maria_stand.s converted for the SA-1 (5 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaStandAttackFrame, MariaStateStand, MariaGroundChecks, MariaStandFrame
.export MariaClimbStart

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaStandSteps 6D:A5E7 3


; @original MariaStandAttackFrame 6D:A4C4
; WHAT IT DOES: Step 1 of standing, the attack: while her animation runs, as standing still (MariaStandFrame), and
; with OBJ_WORK_A $20 (the attack's animation) still set that is all; when it has stopped, or OBJ_WORK_A has changed,
; the columns under her, a landing with footing, and back to standing in state 0.
; HOW: MariaAnimationRunning's Z; MariaStandFrame; OBJ_WORK_A compared with $20; MariaReadColumns, MariaHasNoFooting,
; MariaLandOnFloor; the tail JMP to MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaStandAttackFrame:
.a8
.i8
    CALL MariaAnimationRunning
    beq MariaStandAttackFrame_at0
    jsr MariaStandFrame
    lda OBJ_WORK_A
    cmp #$20
    bne MariaStandAttackFrame_at0
MariaStandAttackFrame_at2:
    rts
MariaStandAttackFrame_at0:
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs MariaStandAttackFrame_at1
    CALL MariaLandOnFloor
MariaStandAttackFrame_at1:
    lda OBJ_STATE
    bne MariaStandAttackFrame_at2
    JUMP MariaStand

; @original MariaStateStand 6D:A5E2
; WHAT IT DOES: State 0: the step's handler, from MariaStandSteps (still, the attack, the item crash).
; HOW: A BSR to MariaStepIndex, then the JMP (table,X).
; Entry: nothing. Exit: nothing its caller reads.
MariaStateStand:
.a8
.i8
    CALL MariaStepIndex
    jmp (MariaStandSteps,x)

; @original MariaGroundChecks 6D:A5ED
; WHAT IT DOES: The checks a step on the ground makes first: the columns under her; no footing, she falls; the jump
; pressed, she jumps; a landing; then the item crash and the attack button. When one of them fires, the step ends
; there: its return address is pulled and the fall, the jump, the item crash or the attack runs in its place.
; HOW: MariaReadColumns, MariaHasNoFooting, MariaJumpPressed, MariaLandOnFloor, MariaTryItemCrash and MariaUseItem,
; each carry set firing; PLA, PLA, then the JMP to MariaToFall, MariaJump, MariaCrashOnGround or MariaAttackFromUse.
; Entry: nothing. Exit: true when it dropped its caller's return (PLA PLA) and went on to her fall, jump, crash or
; item: the caller then ends at once. False: nothing its callers read (each makes its next call).
MariaGroundChecks:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs MariaGroundChecks_at0
    CALL MariaJumpPressed
    bcs MariaGroundChecks_at1
    CALL MariaLandOnFloor
    CALL MariaTryItemCrash
    bcs MariaGroundChecks_at2
    CALL MariaUseItem
    bcs MariaGroundChecks_at3
    rts
MariaGroundChecks_at0:
    pla
    pla
    JUMP MariaToFall
MariaGroundChecks_at1:
    pla
    pla
    JUMP MariaJump
MariaGroundChecks_at2:
    pla
    pla
    JUMP MariaCrashOnGround
MariaGroundChecks_at3:
    pla
    pla
    JUMP MariaAttackFromUse

; @original MariaStandFrame 6D:A61C
; WHAT IT DOES: Step 0 of standing (and of the standing attack, which calls it): the ground checks; a ledge, she takes
; hold of it; MariaUpHeld, she crouches. In step 0: up pressed, she looks up (animation 7, its step 9, timer $20, one
; tick); outside state 0, while PlayerStartPose is set, frame 1; else when her animation has stopped, with no push on
; the floor and all three columns under her solid, the next idle animation (OBJ_WORK_A plus one), otherwise animation
; 7. Then, right or left held, she faces that way and, unless button I is held, walks (state 1, animation 0).
; HOW: MariaGroundChecks, MariaLedgeCheck and MariaClimbStart, MariaUpHeld and MariaCrouch; TST of zPadPressed and
; zPadHeld; MariaSetAnimation, MariaAnimationTick, MariaAnimationRunning; the pad's forced presses off before facing.
; The walk runs on into MariaSetAnimationZero.
; Entry: nothing. Exit: nothing its callers read.
MariaStandFrame:
.a8
.i8
    jsr MariaGroundChecks
    CALL MariaLedgeCheck
    bcc MariaStandFrame_at0
    jmp MariaClimbStart
MariaStandFrame_at0:
    CALL MariaUpHeld
    bcc MariaStandFrame_to1
    JUMP MariaCrouch
MariaStandFrame_to1:
    lda OBJ_SUBSTATE
    cmp #$01
    beq MariaStandFrame_at1
    TST_KEEP $10, <zPadPressed
    beq MariaStandFrame_at2
    lda #$07
    sta OBJ_WORK_A
    CALL MariaSetAnimation
    lda #$09
    sta OBJ_SCROLL_BAND
    lda #$20
    sta OBJ_HURT_TIMER
    CALL MariaAnimationTick
    bra MariaStandFrame_at1
MariaStandFrame_at2:
    lda OBJ_STATE
    beq MariaStandFrame_at3
    lda PlayerStartPose
    beq MariaStandFrame_at3
    lda #$01
    sta OBJ_FRAME
    bra MariaStandFrame_at1
MariaStandFrame_at3:
    CALL MariaAnimationRunning
    bne MariaStandFrame_at1
    lda <zPlayerPush
    and #$01
    bne MariaStandFrame_at4
    lda RichterColumnHit
    and RichterColumnHit+1
    and RichterColumnHit+2
    and #$01
    beq MariaStandFrame_at4
    inc OBJ_WORK_A
    lda OBJ_WORK_A
    CALL MariaSetAnimation
MariaStandFrame_at1:
    ldy #$00
    TST_KEEP $20, <zPadHeld
    bne MariaStandFrame_at5
    iny
    TST_KEEP $80, <zPadHeld
    bne MariaStandFrame_at5
    rts
MariaStandFrame_at4:
    lda #$07
    CALL MariaSetAnimation
    bra MariaStandFrame_at1
MariaStandFrame_at5:
    CALL MariaPadForcesOff
    sty OBJ_FACING_LEFT
    TST_KEEP $01, <zPadHeld
    beq @r163
    jmp MariaStandRts
@r163:
    lda #$01
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    JUMP MariaSetAnimationZero  ; the original runs on into it

; @original MariaClimbStart 6D:A746
; WHAT IT DOES: Takes hold of the ledge MariaLedgeCheck found, to climb it: the low ledge (zTemp01 0) or the high one,
; each in one of two holds by whether the point past the ledge's edge reads bit 2: states 5 and 6 low, 7 and 8 high.
; PlayerClimbReach is how far she has to go across to the edge; on the high ledge she faces the way the reach points.
; She stops, and the state's step is 2.
; HOW: The column's offset (MariaColumnOffset) and 8 more past it, read $0A below her for the low ledge, $1E for the
; high (MariaReadBelow); the reach from the offset less zTemp00 for the low, less the column's RichterColumnX for the
; high. Animation 0 unless she was walking. The pad's forced presses go off first.
; Entry: X the column (MariaLedgeCheck leaves it; MariaColumnOffset and RichterColumnX are read by it). Exit:
; nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
MariaClimbStart:
.a8
.i8
    CALL MariaPadForcesOff
    stz <zFieldC4
    lda #$01
    sta PlayerMayLeaveTop
    lda <zTemp01
    bne MariaClimbStart_at0
    lda <zTemp00
    pha
    CALL MariaColumnOffset
    clc
    adc OBJ_X
    clc
    adc #$08
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$0A
    CALL MariaReadBelow
    and #$04
    beq MariaClimbStart_at1
    pla
    sta <zTemp00
    CALL MariaColumnOffset
    sec
    sbc <zTemp00
    sec
    sbc #$08
    ldx #$05
MariaClimbStart_at3:
    sta PlayerClimbReach
    lda OBJ_STATE
    cmp #$01
    beq MariaClimbStart_at2
    lda #$00
    CALL MariaSetAnimation
MariaClimbStart_at2:
    lda #$02
    sta OBJ_SUBSTATE
    stx OBJ_STATE
    JUMP MariaStopMoving
MariaClimbStart_at1:
    pla
    sta <zTemp00
    CALL MariaColumnOffset
    sec
    sbc <zTemp00
    clc
    adc #$07
    clc
    adc #$08
    ldx #$06
    bra MariaClimbStart_at3
MariaClimbStart_at0:
    CALL MariaColumnOffset
    clc
    adc OBJ_X
    clc
    adc #$08
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$1E
    CALL MariaReadBelow
    and #$04
    beq MariaClimbStart_at4
    CALL MariaColumnOffset
    sec
    sbc RichterColumnX,x
    clc
    adc #$07
    ldx #$07
MariaClimbStart_at6:
    tay
    bpl MariaClimbStart_at5
    stz OBJ_FACING_LEFT
    inc OBJ_FACING_LEFT
    bra MariaClimbStart_at3
MariaClimbStart_at5:
    stz OBJ_FACING_LEFT
    bra MariaClimbStart_at3
MariaClimbStart_at4:
    CALL MariaColumnOffset
    sec
    sbc RichterColumnX,x
    ldx #$08
    bra MariaClimbStart_at6

; the two instructions the original branches to in another file (MariaSpeedWalk_done there)
MariaStandRts:
    rts
