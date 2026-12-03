; Maria's attack, item crash and item throw: asm/rondo/object/maria_attack.s converted for the SA-1. The tables are the disc's, read at
; build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaCrashInAir, MariaCrashOnGround, MariaSequenceMoveStart, MariaAttack
.export MariaAttackSlot, MariaAttackFromUse, MariaStandAttack, MariaAttackAndThrow
.export MariaThrowItem, MariaCrashFrame, MariaCrashEnd, MariaCrashRecover
.export MariaCrashTurn, MariaCrashPhase, MariaCrashWait, MariaCrashSignal
.export MariaCrashRise, MariaCrashFall, MariaCrashPhaseB, MariaCrashLand
.export MariaSetAnimationZero, MariaSpeedWalk, MariaJump, MariaJumpSpeed
.export MariaLiftThree, MariaClimbHold, MariaCrashOnGround_start, MariaCrashOnGround_at0
.export MariaAttackSlot_at2, MariaAttackSlot_end, MariaAttackSlot_at1, MariaAttackSlot_at0
.export MariaStandAttack_animate, MariaStandAttack_done, MariaCrashEnd_over, MariaCrashEnd_at0
.export MariaCrashRecover_done, MariaCrashWait_next, MariaCrashWait_at0, MariaCrashSignal_at1
.export MariaCrashSignal_at0, MariaSpeedWalk_done

.segment "CODE"
.a8
.i8

; @original MariaCrashInAir 6D:A366
; WHAT IT DOES: Starts her item crash in the air: step 5 of the state she is in, animation $2B, then as
; MariaCrashOnGround.
; HOW: The store, then a branch into MariaCrashOnGround's start.
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
MariaCrashInAir:
    .a8
    .i8
    lda #$05
    sta OBJ_SUBSTATE
    lda #$2B
    bra MariaCrashOnGround_start

; @original MariaCrashOnGround 6D:A36F
; WHAT IT DOES: Starts her item crash from the ground: state 0 step 2, animation $2A, then the crash's object, kind,
; sound and slowed time.
; HOW: The stores, then the crash's start (MariaSetAnimation, MariaStopMoving, ClearObject, SoundCommand when the
; crash has a sound, the tail JMP to MariaPadForcesOff).
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
; MariaCrashKinds: the item crash's object kind by item (zField93) (MariaCrashStart)
; @disc load scene 1
; @disc bytes MariaCrashKinds 6D:A3AD 9
; MariaCrashSounds: the sound an item crash starts with, by its kind less $0D; 0 none (MariaCrashStart)
; @disc load scene 1
; @disc bytes MariaCrashSounds 6D:A3B6 10
MariaCrashOnGround:
    .a8
    .i8
    lda #$00
    sta OBJ_STATE
    lda #$02
    sta OBJ_SUBSTATE
    lda #$2A
MariaCrashOnGround_start:
    CALL MariaSetAnimation
    CALL MariaStopMoving
    ldx #$05
    CALL VecClearObject
    ldx <zField93
    lda MariaCrashKinds,x
    sta OBJ_KIND+5
    sec
    sbc #$0D
    sta <zCrashKind
    tax
    lda MariaCrashSounds,x
    beq MariaCrashOnGround_at0
    CALL VecSoundCommand
MariaCrashOnGround_at0:
    stz <zCrashPhase
    stz <zFieldD2
    lda #$02
    sta TimeSlowMode
    lda #$FF
    sta OBJ_ANIM_TIMER
    JUMP MariaPadForcesOff

; @original MariaSequenceMoveStart 6D:A3C0
; WHAT IT DOES: Starts the move of her pad sequence: sound $6A, state $11 step 0, object slot 15 of kind $0A, animation
; $29, the pad's forced presses off, all speed gone.
; HOW: SoundCommand, ClearObject, MariaSetAnimation, MariaPadForcesOff, then the tail JMP to MariaStopMoving.
; Entry: nothing (SoundCommand only pushes the X and Y it is given and pulls them back: not game state). Exit: Z
; (the result) as MariaSetAnimation left it: MariaPadForcesOff and MariaStopMoving keep the flags, and MariaAttack's
; callers branch on it.
MariaSequenceMoveStart:
    .a8
    .i8
    lda #$6A
    CALL VecSoundCommand
    lda #$11
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    ldx #$0F
    CALL VecClearObject
    lda #$0A
    sta OBJ_KIND,x
    lda #$29
    CALL MariaSetAnimation
    CALL MariaPadForcesOff
    JUMP MariaStopMoving

; @original MariaAttack 6D:A3E4
; WHAT IT DOES: Does what the attack button said (PlayerAttackKind): her pad sequence's move ($FF), the item thrown
; (1), or her attack's object (0).
; HOW: The sign, then zero, of PlayerAttackKind; on into MariaAttackSlot.
; Entry: nothing. Exit: Z (the result): set when her attack's object started, or as the item's throw or the
; sequence's move left it. Its JSR callers (MariaClimbAttack, MariaCrouchAttack, MariaAttackFromUse) branch on it;
; the rest reach it by a tail JMP that ends her state's frame.
MariaAttack:
    .a8
    .i8
    lda PlayerAttackKind
    bmi MariaSequenceMoveStart
    bne MariaThrowItem

; @original MariaAttackSlot 6D:A3EB
; WHAT IT DOES: Starts her attack's object: the first of slots 3 and 4 that is empty becomes kind 1, with sound 4, and
; the pad's second forced press is cleared. With both out, nothing.
; HOW: OBJ_KIND not zero is out; ClearObject, then SoundCommand.
; Entry: nothing. Exit: Z (the result) set when it started her attack's object, and X the slot (in *slot); its
; callers branch on Z, and MariaThrowItem takes X.
MariaAttackSlot:
    .a8
    .i8
    ldx #$03
    lda OBJ_KIND,x
    bne MariaAttackSlot_at0
MariaAttackSlot_at2:
    CALL VecClearObject
    lda #$01
    sta OBJ_KIND,x
    lda #$04
    CALL VecSoundCommand
MariaAttackSlot_end:
    lda #$00
    sta PadForcedPressB
MariaAttackSlot_at1:
    rts
MariaAttackSlot_at0:
    inx
    lda OBJ_KIND,x
    bne MariaAttackSlot_at1
    bra MariaAttackSlot_at2

; @original MariaAttackFromUse 6D:A40D
; WHAT IT DOES: The attack button's press as MariaUseItem left it: her pad sequence's move; the standing attack with
; the item thrown; or the attack's object, and if it started, the standing attack.
; HOW: PlayerAttackKind read for its sign and again for zero; a BSR to MariaAttack, whose Z says the object started;
; on into MariaStandAttack.
; Entry: nothing. Exit: nothing its caller reads (MariaGroundChecks reaches it by a tail JMP that ends her state's
; frame).
MariaAttackFromUse:
    .a8
    .i8
    lda PlayerAttackKind
    bmi MariaSequenceMoveStart
    lda PlayerAttackKind
    bne MariaAttackAndThrow
    jsr MariaAttack
    bne MariaStandAttack_done

; @original MariaStandAttack 6D:A41B
; WHAT IT DOES: Puts her in the standing attack: state 0, step 1, animation $20.
; HOW: MariaSetAnimation between the stores.
; Entry: nothing. Exit: nothing its callers read (MariaAttackAndThrow goes on to MariaThrowItem, which loads A
; first).
MariaStandAttack:
    .a8
    .i8
    lda #$00
    sta OBJ_STATE
    lda #$20
MariaStandAttack_animate:
    CALL MariaSetAnimation
    lda #$01
    sta OBJ_SUBSTATE
MariaStandAttack_done:
    rts

; @original MariaAttackAndThrow 6D:A42B
; WHAT IT DOES: The standing attack, then the item thrown.
; HOW: A BSR to MariaStandAttack, then on into MariaThrowItem.
; Entry: nothing. Exit: nothing its caller reads (MariaAttackFromUse reaches it by a branch that ends the frame).
MariaAttackAndThrow:
    .a8
    .i8
    jsr MariaStandAttack

; @original MariaThrowItem 6D:A42D
; WHAT IT DOES: Throws the item in hand (zField93), with sound $69. Item 7 starts her attack and, with it, an object
; of kind 7 in the first empty slot of 5 to 14 that keeps the attack's slot in OBJ_WORK_D. Item 4 is a state of its
; own: state $10 with animation $26 standing or $27 walking (nothing in a state MariaItem4ByState gives 2), no speed,
; an object of kind 4 in slot 5 and, with $50 hearts or more, one of kind $0C in slot 9. Any other item is an object
; of the item's number in slot 5, or 8 when 5 is out, and the pad's second forced press is cleared.
; HOW: SoundCommand, then by item; MariaAttackSlot, ClearObject, MariaSetAnimation and MariaStopMoving.
; Entry: nothing (SoundCommand only pushes the X and Y it is given and pulls them back: not game state). Exit: Z
; (the result) as its last step left it, which MariaAttack's callers branch on.
; MariaItem4ByState: item 4's throw by state: 0 animation $26, 1 animation $27, 2 none (MariaThrowItem)
; @disc load scene 1
; @disc bytes MariaItem4ByState 6D:A4B2 18
MariaThrowItem:
    .a8
    .i8
    lda #$69
    CALL VecSoundCommand
    lda <zField93
    cmp #$07
    beq @at0
    cmp #$04
    beq @at1
    TST_KEEP $FF, OBJ_KIND+5
    bne @at2
    ldx #$05
@at3:
    CALL VecClearObject
    sta OBJ_KIND,x
    bra MariaAttackSlot_end
@at2:
    ldx #$08
    bra @at3
@at0:
    jsr MariaAttackSlot
    beq @at4
    rts
@at4:
    txa
    tay
    ldx #$05
@at6:
    lda OBJ_KIND,x
    beq @at5
    inx
    cpx #$0F
    bne @at6
    rts
@at5:
    CALL VecClearObject
    lda #$07
    sta OBJ_KIND,x
    tya
    sta OBJ_WORK_D,x
    rts
@at1:
    ldx OBJ_STATE
    lda MariaItem4ByState,x
    beq @to1
    cmp #$02
    beq @at7
    lda #$27
    bra @at8
@to1:
    lda #$26
@at8:
    CALL MariaSetAnimation
    stz OBJ_WORK_D
    lda #$10
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    ldx #$05
    CALL VecClearObject
    lda #$04
    sta OBJ_KIND,x
    CALL MariaStopMoving
    lda <zField94
    cmp #$50
    bcc @at7
    ldx #$09
    CALL VecClearObject
    lda #$0C
    sta OBJ_KIND,x
@at7:
    rts

; @original MariaCrashFrame 6D:A4E7
; WHAT IT DOES: A frame of her item crash (state 0 step 2): the columns under her, a landing when she has footing,
; then the crash's frame handler by its kind (MariaCrashHandlers).
; HOW: MariaReadColumns, MariaHasNoFooting's carry, MariaLandOnFloor; zCrashKind doubled, the JMP (table,X). 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: nothing its caller reads (it ends her state's frame).
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; MariaCrashHandlers: seven words by zCrashKind: the item crash's frame (MariaCrashFrame)
; @disc load scene 1
; @disc rets MariaCrashHandlers 6D:A4F9 7 pick=A507:MariaCrashEnd,A530:MariaCrashTurn,A54C:MariaCrashPhase,A5AD:MariaCrashFall,A5C0:MariaCrashPhaseB
MariaCrashFrame:
    .a8
    .i8
    CALL MariaReadColumns
    CALL MariaHasNoFooting
    bcs @at0
    CALL MariaLandOnFloor
@at0:
    lda <zCrashKind
    asl a
    tax
    rep #$20
.a16
    lda MariaCrashHandlers,x
    pha
    sep #$20
.a8
    rts

; @original MariaCrashEnd 6D:A507
; WHAT IT DOES: The crash frame of kinds 4 and 5: time back to normal; when her animation has stopped, the crash's end
; (MariaCrashRecover, then standing in state 0, or her ledge's hold).
; HOW: MariaAnimationRunning's Z; the tail JMPs to MariaStand and MariaClimbHold.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrashEnd:
    .a8
    .i8
    stz TimeSlowMode
    CALL MariaAnimationRunning
    bne MariaCrashRecover_done
MariaCrashEnd_over:
    jsr MariaCrashRecover
    lda OBJ_STATE
    bne MariaCrashEnd_at0
    stz PlayerMayLeaveTop
    JUMP MariaStand
MariaCrashEnd_at0:
    stz OBJ_SUBSTATE
    jmp MariaClimbHold

; @original MariaCrashRecover 6D:A522
; WHAT IT DOES: The end of a crash for her: the item's first use to come again, and no hit timer.
; HOW: PlayerItemFirstUse 1; OBJ_ANIM_TIMER $20, then 0.
; Entry: nothing. Exit: nothing its callers read (each loads A next).
MariaCrashRecover:
    .a8
    .i8
    lda #$01
    sta PlayerItemFirstUse
    lda #$20
    sta OBJ_ANIM_TIMER
    stz OBJ_ANIM_TIMER
MariaCrashRecover_done:
    rts

; @original MariaCrashTurn 6D:A530
; WHAT IT DOES: The crash frame of kind 6: in phase 0 her animation runs until frame $52, then turns to animation $2F
; and the phase goes on; after that, when the animation has stopped, the crash's end.
; HOW: MariaAnimationTick and the frame, MariaSetAnimation; MariaAnimationRunning's Z, then MariaCrashEnd's tail.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrashTurn:
    .a8
    .i8
    lda <zCrashPhase
    bne @at0
    CALL MariaAnimationTick
    lda OBJ_FRAME
    cmp #$52
    bne MariaCrashRecover_done
    lda #$2F
    CALL MariaSetAnimation
    bra MariaCrashWait_next
@at0:
    CALL MariaAnimationRunning
    bne MariaCrashRecover_done
    bra MariaCrashEnd_over

; @original MariaCrashPhase 6D:A54C
; WHAT IT DOES: The crash frame of kind 1: its phase's handler, from MariaCrashPhases (wait, signal, rise).
; HOW: zCrashPhase doubled; the JMP (table,X). 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: nothing its caller reads.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; MariaCrashPhases: three words by zCrashPhase (MariaCrashPhase)
; @disc load scene 1
; @disc rets MariaCrashPhases 6D:A553 3 pick=A559:MariaCrashWait,A56B:MariaCrashSignal,A58B:MariaCrashRise
MariaCrashPhase:
    .a8
    .i8
    lda <zCrashPhase
    asl a
    tax
    rep #$20
.a16
    lda MariaCrashPhases,x
    pha
    sep #$20
.a8
    rts

; @original MariaCrashWait 6D:A559
; WHAT IT DOES: A crash's first phase: her animation runs until frame $52, then script $1B starts and the phase goes
; on.
; HOW: MariaAnimationTick and the frame; MariaStartHitScript; INC zCrashPhase.
; Entry: nothing. Exit: nothing its callers read.
MariaCrashWait:
    .a8
    .i8
    CALL MariaAnimationTick
    lda OBJ_FRAME
    cmp #$52
    bne MariaCrashWait_at0
    lda #$1B
    CALL MariaStartHitScript
MariaCrashWait_next:
    inc <zCrashPhase
MariaCrashWait_at0:
    rts

; @original MariaCrashSignal 6D:A56B
; WHAT IT DOES: A crash's phase that waits on zFieldD2: once set, animation $2C, zFieldD2 2, her animation stopped,
; time back to normal, she may leave the top of the map with no push, and the phase goes on.
; HOW: The test, MariaSetAnimation, the stores, INC zCrashPhase.
; Entry: nothing. Exit: nothing its callers read (MariaCrashLand loads A next).
MariaCrashSignal:
    .a8
    .i8
    lda <zFieldD2
    bne MariaCrashSignal_at0
MariaCrashSignal_at1:
    rts
MariaCrashSignal_at0:
    lda #$2C
    CALL MariaSetAnimation
    lda #$02
    sta <zFieldD2
    lda #$FF
    sta OBJ_ANIM_TIMER
    stz TimeSlowMode
    lda #$01
    sta PlayerMayLeaveTop
    stz <zPlayerPush
    jmp MariaCrashWait_next

; @original MariaCrashRise 6D:A58B
; WHAT IT DOES: A crash's last phase: her animation runs and she may leave the top of the map; once zFieldD2 is set,
; the crash's end for her and a jump, from no higher than row 0.
; HOW: MariaAnimationTick; MariaCrashRecover; her Y below $10 is set to 0; the tail JMP to MariaJump.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrashRise:
    .a8
    .i8
    CALL MariaAnimationTick
    lda #$01
    sta PlayerMayLeaveTop
    stz <zPlayerPush
    lda <zFieldD2
    beq MariaCrashSignal_at1
    jsr MariaCrashRecover
    stz PlayerMayLeaveTop
    lda OBJ_Y
    clc
    adc #$F0
    bcs @at0
    stz OBJ_Y
@at0:
    jmp MariaJump

; @original MariaCrashFall 6D:A5AD
; WHAT IT DOES: The crash frame of kinds 2 and 3: phase 0 as MariaCrashWait; after it, when her animation has stopped,
; time back to normal and the crash's end.
; HOW: zCrashPhase; the tail JMP to MariaCrashWait; MariaAnimationRunning's Z, then MariaCrashEnd's tail.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrashFall:
    .a8
    .i8
    lda <zCrashPhase
    bne @to1
    jmp MariaCrashWait
@to1:
    CALL MariaAnimationRunning
    beq @at0
    rts
@at0:
    stz TimeSlowMode
    jmp MariaCrashEnd_over

; @original MariaCrashPhaseB 6D:A5C0
; WHAT IT DOES: The crash frame of kind 0: its phase's handler, from MariaCrashPhasesB (wait, land, rise).
; HOW: zCrashPhase doubled; the JMP (table,X). 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Entry: nothing. Exit: nothing its caller reads.
; PORT: the jump through zTemp00-01 is an RTS dispatch through the disc's table (each word less one); the handler's address is not
; left in zTemp00-01 and A is not its high byte. Y and the flags (C the doubled value's bit 7) are as the original has them.
; MariaCrashPhasesB: three words by zCrashPhase, for crash kind 0 (MariaCrashPhaseB)
; @disc load scene 1
; @disc rets MariaCrashPhasesB 6D:A5C7 3 pick=A559:MariaCrashWait,A58B:MariaCrashRise,A5CD:MariaCrashLand
MariaCrashPhaseB:
    .a8
    .i8
    lda <zCrashPhase
    asl a
    tax
    rep #$20
.a16
    lda MariaCrashPhasesB,x
    pha
    sep #$20
.a8
    rts

; @original MariaCrashLand 6D:A5CD
; WHAT IT DOES: Phase 1 of crash kind 0: MariaCrashSignal, and once that has moved the phase on, animation $2D.
; HOW: MariaCrashSignal, then zCrashPhase compared with 1; the tail JMP to MariaSetAnimation.
; Entry: nothing. Exit: nothing its caller reads.
MariaCrashLand:
    .a8
    .i8
    jsr MariaCrashSignal
    lda <zCrashPhase
    cmp #$01
    bne @at0
    rts
@at0:
    lda #$2D
    JUMP MariaSetAnimation

; @original MariaSetAnimationZero 6D:A6AD
; WHAT IT DOES: Sets her animation 0.
; HOW: The tail JMP to MariaSetAnimation.
; Entry: nothing. Exit: nothing its one caller (MariaClimbLowFrame) reads: it goes on to MariaSpeedWalk.
MariaSetAnimationZero:
    .a8
    .i8
    lda #$00
    JUMP MariaSetAnimation

; @original MariaSpeedWalk 6D:A6B2
; WHAT IT DOES: Gives her the walking speed the way she faces ($0160 right, $FEA0 left).
; HOW: MariaWalkSpeeds by OBJ_FACING_LEFT doubled; 16-bit: one word copy into OBJ_VX. The flags at exit are dead (no caller reads them).
; Entry: nothing. Exit: nothing its callers read (each loads A next, PLAs, or ends her state's frame).
; MariaWalkSpeeds: her X speed by facing, two words (MariaSpeedWalk)
; @disc load scene 1
; @disc bytes MariaWalkSpeeds 6D:A6C4 4
MariaSpeedWalk:
    .a8
    .i8
    lda OBJ_FACING_LEFT
    asl a
    tay
    rep #$20
    .a16
    lda MariaWalkSpeeds,y
    sta OBJ_VX                  ; her X speed, one word
    sep #$20
    .a8
MariaSpeedWalk_done:
    rts

; @original MariaJump 6D:A6C8
; WHAT IT DOES: Starts her jump (state 3, step 0): may not leave the top, the pad's second forced press and zFieldC6
; cleared, the rise begun. With right or left held, she faces that way for animation $0B and takes the walking speed;
; jumping the way she did not face, she keeps her facing and the animation is $0A, as for a jump straight up.
; HOW: A BSR to MariaJumpSpeed; BBS5 and BBS7 of zPadHeld (two reads) give Y 0 or 1 for the facing; MariaSetAnimation,
; MariaSpeedWalk; her old facing from the stack compared with the new.
; Entry: nothing. Exit: nothing its callers read (each reaches it by a tail JMP that ends her state's frame).
MariaJump:
    .a8
    .i8
    stz PlayerMayLeaveTop
    stz PadForcedPressB
    stz <zFieldC6
    lda #$03
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    jsr MariaJumpSpeed
    CLY_KEEP
    BBS_KEEP 5, <zPadHeld, @at0
    iny
    BBS_KEEP 7, <zPadHeld, @at0
    lda #$0A
    JUMP MariaSetAnimation
@at0:
    lda OBJ_FACING_LEFT
    pha
    sty OBJ_FACING_LEFT
    lda #$0B
    CALL MariaSetAnimation
    jsr MariaSpeedWalk
    pla
    cmp OBJ_FACING_LEFT
    bne @at1
    sta OBJ_FACING_LEFT
    rts
@at1:
    sta OBJ_FACING_LEFT
    lda #$0A
    JUMP MariaSetAnimation

; @original MariaJumpSpeed 6D:A70A
; WHAT IT DOES: Starts her jump's rise: keeps her Y on the map (PlayerJumpStartY), stops her, gives her Y speed $FC80
; (up), and lifts her three rows.
; HOW: Her Y plus ScrollYLo, the scroll's screen and the carry (a byte chain: the screen half is ScrollYHiScreen, a separate byte array, and the position's high byte is not added); MariaStopMoving; the speed $FC80 is one 16-bit store; on into MariaLiftThree.
; Entry: nothing. Exit: nothing its one caller (MariaJump) reads: it clears Y and tests the pad next.
MariaJumpSpeed:
    .a8
    .i8
    lda OBJ_Y
    clc
    adc ScrollY
    sta PlayerJumpStartY
    lda ScrollYHiScreen
    adc #$00
    sta PlayerJumpStartY+1
    CALL MariaStopMoving
    rep #$20
    .a16
    lda #$FC80
    sta OBJ_VY                  ; her Y speed, one word
    sep #$20
    .a8

; @original MariaLiftThree 6D:A729
; WHAT IT DOES: Moves her up three rows, no higher than the top of the map (Y $0000).
; HOW: A 16-bit subtract (one word SBC and store); the high byte (by XBA) tested for $FF and put back to zero as a word store. A, N, Z, C at exit are those of the high byte compare, as the original.
; Entry: nothing. Exit: nothing its callers read (each loads A next).
MariaLiftThree:
    .a8
    .i8
    rep #$20
    .a16
    lda OBJ_Y
    sec
    sbc #$0003
    sta OBJ_Y                   ; her Y less three, one word subtract
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original's last load
    cmp #$FF
    beq @at0
    rts
@at0:
    rep #$20
    .a16
    stz OBJ_Y
    sep #$20
    .a8
    rts

; @original MariaClimbHold 6D:AF07
; WHAT IT DOES: Puts her back in her ledge's hold (states 5 to 8): the attack button's outcome cleared, her frame and
; OBJ_WORK_A by low or high ledge, her animation stopped (OBJ_HURT_TIMER $FF), step 0.
; HOW: (state - 5) / 2 picks MariaClimbFrames and MariaClimbWork.
; Entry: nothing. Exit: nothing its callers read.
; MariaClimbFrames: her frame in a ledge's hold, by low or high ledge (MariaClimbHold)
; @disc load scene 1
; @disc bytes MariaClimbFrames 6D:AF2D 2
; MariaClimbWork: her OBJ_WORK_A in a ledge's hold, by low or high ledge (MariaClimbHold)
; @disc load scene 1
; @disc bytes MariaClimbWork 6D:AF2F 2
MariaClimbHold:
    .a8
    .i8
    stz PlayerAttackKind
    lda OBJ_STATE
    sec
    sbc #$05
    lsr a
    tay
    lda MariaClimbFrames,y
    sta OBJ_FRAME
    lda MariaClimbWork,y
    sta OBJ_WORK_A
    lda #$FF
    sta OBJ_HURT_TIMER
    stz OBJ_SUBSTATE
    rts

