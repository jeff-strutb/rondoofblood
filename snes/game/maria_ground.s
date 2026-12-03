; Maria crouched and sliding on the ground: asm/rondo/object/maria_ground.s converted for the SA-1 (18 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaStateWalk, MariaStateCrouch, MariaCrouchIdle, MariaCrouchFrame
.export MariaFaceByPad, MariaCrouchRise, MariaCrouchChecks, MariaCrouchAttack
.export MariaCrouchAttackFrame, MariaCrouchStart, MariaStandUp, MariaReplaceSlotsOneTwoKind5
.export MariaCheckBit3Under, MariaBit3Burst, MariaStart9AObjects, MariaSlideCheck
.export MariaReadAhead, MariaSlideStart

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaCrouchSteps 6D:A8A2 5
; @disc bytes MariaSlideAhead 6D:B095 2
; @disc bytes MariaSlideSpeeds 6D:B0FF 4


; @original MariaStateWalk 6D:A7EB
; WHAT IT DOES: State 1, walking: the columns under her and a floor (one row lower if not), else she falls; the jump,
; a landing, the item crash, the attack, a ledge, MariaUpHeld's crouch; then her animation ticks and, while the way she
; faces is held, she keeps the walking speed; let go, she stands.
; HOW: MariaReadColumns and MariaFloorCheck (twice, with INC of her Y between), MariaJumpPressed, MariaLandOnFloor,
; MariaTryItemCrash, MariaUseItem, MariaLedgeCheck, MariaUpHeld, each carry set ending in its JMP; MariaAnimationTick;
; BBR5 or BBR7 of zPadHeld by OBJ_FACING_LEFT; the tail JMPs to MariaSpeedWalk and MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaStateWalk:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcs MariaStateWalk_at0
    inc OBJ_Y
    CALL MariaReadColumns
    CALL MariaFloorCheck
    bcs MariaStateWalk_at0
    JUMP MariaToFall
MariaStateWalk_at0:
    CALL MariaJumpPressed
    bcc MariaStateWalk_at1
    JUMP MariaJump
MariaStateWalk_at1:
    CALL MariaLandOnFloor
    CALL MariaTryItemCrash
    bcc MariaStateWalk_at2
    JUMP MariaCrashOnGround
MariaStateWalk_at2:
    CALL MariaUseItem
    bcc MariaStateWalk_at3
    JUMP MariaAttack
MariaStateWalk_at3:
    CALL MariaLedgeCheck
    bcc MariaStateWalk_at4
    JUMP MariaClimbStart
MariaStateWalk_at4:
    CALL MariaUpHeld
    bcc MariaStateWalk_at5
    JUMP MariaCrouch
MariaStateWalk_at5:
    CALL MariaAnimationTick
    lda OBJ_FACING_LEFT
    bne MariaStateWalk_at6
    php
    pha
    lda <zPadHeld
    and #$20
    bne @skip44
    pla
    plp
    JUMP MariaStand
@skip44:
    pla
    plp
    JUMP MariaSpeedWalk
MariaStateWalk_at6:
    php
    pha
    lda <zPadHeld
    and #$80
    bne @skip47
    pla
    plp
    JUMP MariaStand
@skip47:
    pla
    plp
    JUMP MariaSpeedWalk

; @original MariaStateCrouch 6D:A89C
; WHAT IT DOES: State 2, crouching: the step's handler from MariaCrouchSteps (crouched, the attack, nothing, going
; down, standing up).
; HOW: MariaStepIndex, then the JMP (table,X).
; Entry: nothing. Exit: nothing its caller reads.
MariaStateCrouch:
.a8
.i8
    CALL MariaStepIndex
    jmp (MariaCrouchSteps,x)

; @original MariaCrouchIdle 6D:A8AC
; WHAT IT DOES: Step 2 of the crouch: nothing.
; HOW: RTS.
; Entry: nothing. Exit: all registers and flags kept.
MariaCrouchIdle:
.a8
.i8
    rts

; @original MariaCrouchFrame 6D:A8AD
; WHAT IT DOES: Step 0 of the crouch: the crouch's checks; with neither up nor a mark above her (MariaUpOrMarkedAbove
; clear), she starts to stand; a slide, she slides; else she faces the way the pad was pressed.
; HOW: MariaCrouchChecks, MariaUpOrMarkedAbove's carry, MariaSlideCheck's carry and the JMP to MariaSlideStart; zPadPressed
; on into MariaFaceByPad.
; Entry: nothing. Exit: nothing its callers read.
MariaCrouchFrame:
.a8
.i8
    jsr MariaCrouchChecks
    CALL MariaUpOrMarkedAbove
    bcc MariaCrouchRise
    jsr MariaSlideCheck
    bcc MariaCrouchFrame_at0
    jmp MariaSlideStart
MariaCrouchFrame_at0:
    lda <zPadPressed

; @original MariaFaceByPad 6D:A8BF
; WHAT IT DOES: Faces her the way a pad byte holds right or left (bit 5 right, bit 7 left); neither or both, no change.
; HOW: AND #$A0 and two compares; STZ then INC of OBJ_FACING_LEFT.
; Entry: A the pad's bits. Exit: nothing its callers read (MariaSlideCheck goes on to MariaJumpPressed).
MariaFaceByPad:
.a8
.i8
    and #$A0
    beq MariaFaceByPad_at0
    cmp #$A0
    beq MariaFaceByPad_at0
    stz OBJ_FACING_LEFT
    cmp #$20
    beq MariaFaceByPad_at0
    inc OBJ_FACING_LEFT
MariaFaceByPad_at0:
    rts

; @original MariaCrouchRise 6D:A8D2
; WHAT IT DOES: Starts her standing up from the crouch: animation $0F, step 4.
; HOW: MariaSetAnimation, then the store.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrouchRise:
.a8
.i8
    lda #$0F
    CALL MariaSetAnimation
    lda #$04
    sta OBJ_SUBSTATE
    rts

; @original MariaCrouchChecks 6D:A8DD
; WHAT IT DOES: The checks a crouch's step makes first: the columns under her; no footing, she falls; a landing; then
; the item crash and the attack button. When one fires, the step ends there: its return address is pulled and the
; fall, the item crash or the crouching attack runs in its place.
; HOW: MariaReadColumns, MariaHasNoFooting, MariaLandOnFloor, MariaTryItemCrash, MariaUseItem; PLA, PLA and the JMP to
; MariaToFall, MariaCrashOnGround or MariaCrouchAttack.
; Entry: nothing. Exit: true when it dropped its caller's return (PLA PLA) and went on to her fall, crash or attack:
; the caller then ends at once. False: nothing its callers read (each makes its next call).
MariaCrouchChecks:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs MariaCrouchChecks_at0
    CALL MariaLandOnFloor
    CALL MariaTryItemCrash
    bcs MariaCrouchChecks_at1
MariaCrouchChecks_at3:
    CALL MariaUseItem
    bcs MariaCrouchChecks_at2
    rts
MariaCrouchChecks_at0:
    pla
    pla
    JUMP MariaToFall
MariaCrouchChecks_at1:
    pla
    pla
    JUMP MariaCrashOnGround
MariaCrouchChecks_at2:
    pla
    pla
    jmp MariaCrouchAttack

; @original MariaCrouchAttack 6D:A902
; WHAT IT DOES: Her attack from the crouch: what the attack button said (MariaAttack); if it started her attack's
; object, step 1 and animation $21.
; HOW: MariaAttack's Z; the tail JMP to MariaSetAnimation.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrouchAttack:
.a8
.i8
    CALL MariaAttack
    beq MariaCrouchAttack_at0
    rts
MariaCrouchAttack_at0:
    lda #$01
    sta OBJ_SUBSTATE
    lda #$21
    JUMP MariaSetAnimation

; @original MariaCrouchAttackFrame 6D:A912
; WHAT IT DOES: Step 1 of the crouch, the attack: while her animation runs, as step 0; when it has stopped, the attack
; button's outcome cleared and back to step 0.
; HOW: MariaAnimationRunning's Z; the JMP to MariaCrouchFrame.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrouchAttackFrame:
.a8
.i8
    CALL MariaAnimationRunning
    beq MariaCrouchAttackFrame_at0
    jmp MariaCrouchFrame
MariaCrouchAttackFrame_at0:
    stz PlayerAttackKind
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original MariaCrouchStart 6D:A923
; WHAT IT DOES: Step 3 of the crouch, going down: the pad's forced presses off, the crouch's checks, a slide; while her
; animation runs, nothing more; when it has stopped, step 0.
; HOW: MariaPadForcesOff, MariaCrouchChecks, MariaSlideCheck and the JMP to MariaSlideStart; MariaAnimationWait, which
; ends the step while the animation runs.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrouchStart:
.a8
.i8
    CALL MariaPadForcesOff
    jsr MariaCrouchChecks
    jsr MariaSlideCheck
    bcc MariaCrouchStart_at0
    jmp MariaSlideStart
MariaCrouchStart_at0:
    CALL MariaAnimationRunning
    beq @aw202
    rts
@aw202:  ; the original drops its return address and ends the caller
    lda #$00
    sta OBJ_SUBSTATE
    rts

; @original MariaStandUp 6D:A93A
; WHAT IT DOES: Step 4 of the crouch, standing up: the stand's ground checks; while her animation runs, nothing more;
; when it has stopped, she stands.
; HOW: MariaGroundChecks, MariaAnimationWait, then the tail JMP to MariaStand.
; Entry: nothing. Exit: nothing its caller reads.
MariaStandUp:
.a8
.i8
    jsr MariaGroundChecksCopy
    CALL MariaAnimationRunning
    beq @aw216
    rts
@aw216:  ; the original drops its return address and ends the caller
    JUMP MariaStand

; @original MariaReplaceSlotsOneTwoKind5 6D:AFDF
; WHAT IT DOES: As MariaReplaceSlotsOneTwo, with kind 5: slots 1 and 2 cleared as kind 5, each unless it holds kind 1
; or 2.
; HOW: Y 5, then a branch into MariaReplaceSlotsOneTwo past its LDY: OBJ_KIND compared with 1 and 2; a BSR to
; MariaClearSlotAsKind for slot 1, a run on into it for slot 2.
; Entry: nothing. Exit: nothing its callers read (each loads A next).
MariaReplaceSlotsOneTwoKind5:
.a8
.i8
    ldy #$05
    ldx #$01  ; the body of MariaReplaceSlotsOneTwo from its second instruction
    lda OBJ_KIND,x
    cmp #$01
    beq @two229
    cmp #$02
    beq @two229
    CALL MariaClearSlotAsKind
@two229:
    inx
    lda OBJ_KIND,x
    cmp #$01
    bne @c229
    JUMP StepScrollThenMoveOrFadeOut
@c229:
    cmp #$02
    bne @d229
    JUMP StepScrollThenMoveOrFadeOut
@d229:
    JUMP MariaClearSlotAsKind  ; the run on into it

; @original MariaCheckBit3Under 6D:AFE3
; WHAT IT DOES: Starts MariaBit3Burst when any of the three columns under her read bit 3.
; HOW: RichterColumnHit's first three ORed; a branch into MariaBit3Burst.
; Entry: nothing. Exit: nothing its callers read (each loads A or calls next).
MariaCheckBit3Under:
.a8
.i8
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    and #$08
    bne MariaBit3Burst
    rts

; @original MariaBit3Burst 6D:AFF1
; WHAT IT DOES: Sound $23; each of slots 2 and 1 that holds kind 1 is emptied and starts the hit's script 8; then six
; objects of type $9A start where she is, 16 rows below her (MariaStart9AObjects with 0), her Y put back after.
; HOW: SoundCommand; OBJ_KIND less one; ClearObject, MariaStartHitScript; her Y bytes on the stack around the 16-bit add.
; The slots are counted down in X, which MariaStartHitScript leaves 7: after a hit the count goes on from slot 6. Her Y is saved, raised by $10 and put back as one 16-bit word (the stack holds the word).
; Entry: nothing (SoundCommand and MariaStart9AObjects only push the X and Y they are given and pull them back: not
; game state). Exit: nothing its callers read (each loads A next, or ends a frame).
MariaBit3Burst:
.a8
.i8
    lda #$23
    CALL VecSoundCommand
    ldx #$02
MariaBit3Burst_at1:
    lda OBJ_KIND,x
    dec a
    bne MariaBit3Burst_at0
    CALL VecClearObject
    lda #$08
    CALL MariaStartHitScript
MariaBit3Burst_at0:
    dex
    bne MariaBit3Burst_at1
    rep #$20
    .a16
    lda OBJ_Y
    pha
    clc
    adc #$0010
    sta OBJ_Y
    sep #$20
    .a8
    CLA_KEEP
    jsr MariaStart9AObjects
    rep #$20
    .a16
    pla
    sta OBJ_Y
    sep #$20
    .a8
    rts

; @original MariaStart9AObjects 6D:B028
; WHAT IT DOES: Starts six objects of type $9A where object X is, in free slots from $30: each with OBJ_WORK_D the
; value given and OBJ_WORK_E its number, 0 to 5. With no free slot, stops there.
; HOW: zTemp00 the value, zBurstCount the count; FindFreeSlotFrom30, StartObjectAtPlace (both through the kernel's
; vectors). Y is kept on the stack.
; Entry: A the value for OBJ_WORK_D, X the object they start from (Y is pushed and pulled back: not game state).
; Exit: nothing its one caller (MariaBit3Burst) reads: it pulls A next.
MariaStart9AObjects:
.a8
.i8
    sta <zTemp00
    phy
    CLY_KEEP
MariaStart9AObjects_at1:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc MariaStart9AObjects_at0
    lda <zTemp00
    sta OBJ_WORK_D,y
    lda #$9A
    CALL VecStartObjectAtPlace
    lda <zBurstCount
    sta OBJ_WORK_E,y
    ldy <zBurstCount
    iny
    cpy #$06
    bcc MariaStart9AObjects_at1
MariaStart9AObjects_at0:
    ply
    rts

; @original MariaSlideCheck 6D:B04B
; WHAT IT DOES: Whether she slides from the crouch: she faces the way the pad holds (MariaFaceByPad); with the jump
; pressed, short of the screen's edge that way ($10 left, $F0 right) and with no bit 1 ahead of her (7 across), C
; set. Else C clear and her facing put back.
; HOW: The facing on the stack; MariaFaceByPad with zPadHeld, MariaJumpPressed, the edge, MariaSlideAhead by the
; facing and a BSR to MariaReadAhead.
; Entry: nothing. Exit: C (the result) set when she may slide (her facing set by the pad); clear, her facing put
; back. Its callers branch on C and read nothing else.
MariaSlideCheck:
.a8
.i8
    lda OBJ_FACING_LEFT
    pha
    lda <zPadHeld
    jsr MariaFaceByPad
    CALL MariaJumpPressed
    bcc MariaSlideCheck_to1
    lda OBJ_FACING_LEFT
    beq MariaSlideCheck_at0
    lda OBJ_X
    cmp #$10
    bcc MariaSlideCheck_to1
    beq MariaSlideCheck_to1
    bra MariaSlideCheck_at1
MariaSlideCheck_at0:
    lda OBJ_X
    cmp #$F0
    bcs MariaSlideCheck_to1
MariaSlideCheck_at1:
    ldy OBJ_FACING_LEFT
    lda MariaSlideAhead,y
    jsr MariaReadAhead
    bne MariaSlideCheck_to1
    pla
    sec
    rts
MariaSlideCheck_to1:
    pla
    sta OBJ_FACING_LEFT
    clc
    rts

; @original MariaReadAhead 6D:B083
; WHAT IT DOES: Reads the terrain a given distance across from her and 16 rows below, for bit 1.
; HOW: The distance plus her X to zTemp00, her Y plus $10 and its carry, MariaReadBelow; AND #2.
; Entry: A the distance across. Exit: A the read's bit 1 (the result), Z from it; its one caller branches on Z.
MariaReadAhead:
.a8
.i8
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$10
    CALL MariaReadBelow
    and #$02
    rts

; @original MariaSlideStart 6D:B097
; WHAT IT DOES: Starts her slide: a tile of bit 3 under her (16 rows below, or else 8) starts MariaBit3Burst,
; otherwise slots 1 and 2 are replaced as kind 4; she stops, takes the slide's speed the way she faces, and is in
; state $0D (animation $16) with left or right still held, else state $0F (animation $17), step 0.
; HOW: MariaReadBelow twice at her X; MariaBit3Burst or MariaReplaceSlotsOneTwo; MariaStopMoving; MariaSlideSpeeds by
; the facing doubled; TST of zPadHeld; the tail JMP to MariaSetAnimation. The slide's speed is one 16-bit copy into OBJ_VX.
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
MariaSlideStart:
.a8
.i8
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$10
    CALL MariaReadBelow
    and #$08
    beq MariaSlideStart_to1
    jsr MariaBit3Burst
    bra MariaSlideStart_at0
MariaSlideStart_to1:
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    clc
    adc #$08
    CALL MariaReadBelow
    and #$08
    beq MariaSlideStart_at1
    jsr MariaBit3Burst
    bra MariaSlideStart_at0
MariaSlideStart_at1:
    CALL MariaReplaceSlotsOneTwo
MariaSlideStart_at0:
    CALL MariaStopMoving
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda MariaSlideSpeeds,y
    sta OBJ_VX
    sep #$20
    .a8
    TST_KEEP $A0, <zPadHeld
    beq MariaSlideStart_to2
    lda #$0D
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$16
    JUMP MariaSetAnimation
MariaSlideStart_to2:
    lda #$0F
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$17
    JUMP MariaSetAnimation

; MariaGroundChecks (maria_stand.s) again here: it drops its caller's return address (PLA PLA), which a CALL from another file cannot do,
; so the one caller in this file runs this copy.
MariaGroundChecksCopy:
.a8
.i8
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs MariaGroundChecksCopy_at0
    CALL MariaJumpPressed
    bcs MariaGroundChecksCopy_at1
    CALL MariaLandOnFloor
    CALL MariaTryItemCrash
    bcs MariaGroundChecksCopy_at2
    CALL MariaUseItem
    bcs MariaGroundChecksCopy_at3
    rts
MariaGroundChecksCopy_at0:
    pla
    pla
    JUMP MariaToFall
MariaGroundChecksCopy_at1:
    pla
    pla
    JUMP MariaJump
MariaGroundChecksCopy_at2:
    pla
    pla
    JUMP MariaCrashOnGround
MariaGroundChecksCopy_at3:
    pla
    pla
    JUMP MariaAttackFromUse
