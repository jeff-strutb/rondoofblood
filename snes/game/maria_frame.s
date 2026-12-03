; Maria's frame, start and hit: asm/rondo/object/maria_frame.s converted for the SA-1 (24 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaVecStart, MariaVecAnimationSound, MariaVecSetAnimation, MariaVecAnimationTick
.export MariaVecObjectApplyVelocity, MariaVecApplyMoveAndPush, MariaHitWhilePushed, MariaSpikeBelow
.export MariaStart, MariaStartNew, MariaStartHealth, MariaStartClear
.export MariaStartStand, MariaAnimationSound, MariaDyingStep, MariaDie
.export MariaDeathSound, MariaHitReact, MariaStand, MariaCrouch
.export MariaStopMoving, MariaStopX, MariaToFall, MariaClearSlot5AsKind9

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc bytes MariaFootYByState 6D:A118 18
; @disc code MariaStartHandlers 6D:A131 4
; @disc bytes MariaHitTimers 6D:A35E 8
; @disc bytes MariaAnimationSounds 6E:C1A8 88


; @original MariaVecStart 6D:A003
; WHAT IT DOES: Her overlay's second vector: goes to MariaStart.
; HOW: One jump.
; Entry, exit: as MariaStart.
MariaVecStart:
    .a8
    .i8
    jmp MariaStart

; @original MariaVecAnimationSound 6D:A012
; WHAT IT DOES: Goes to MariaAnimationSound.
; HOW: One jump.
; Entry, exit: as MariaAnimationSound.
MariaVecAnimationSound:
    .a8
    .i8
    jmp MariaAnimationSound

; @original MariaVecSetAnimation 6D:A018
; WHAT IT DOES: Goes to MariaSetAnimation.
; HOW: One jump.
; Entry: A the animation. Exit: nothing its callers read (the stage's fall pose goes on to MariaVecAnimationSound).
MariaVecSetAnimation:
    .a8
    .i8
    JUMP MariaSetAnimation

; @original MariaVecAnimationTick 6D:A01B
; WHAT IT DOES: Goes to MariaAnimationTick.
; HOW: One jump.
; Entry: nothing. Exit: nothing its callers read (the stage's landings go on to MariaVecAnimationSound).
MariaVecAnimationTick:
    .a8
    .i8
    JUMP MariaAnimationTick

; @original MariaVecObjectApplyVelocity 6D:A01E
; WHAT IT DOES: Goes to MariaObjectApplyVelocity.
; HOW: One jump.
; Entry, exit: as MariaObjectApplyVelocity.
MariaVecObjectApplyVelocity:
    .a8
    .i8
    JUMP MariaObjectApplyVelocity

; @original MariaVecApplyMoveAndPush 6D:A027
; WHAT IT DOES: Goes to MariaApplyMoveAndPush.
; HOW: One jump.
; Entry, exit: as MariaApplyMoveAndPush.
MariaVecApplyMoveAndPush:
    .a8
    .i8
    JUMP MariaApplyMoveAndPush

; @original MariaHitWhilePushed 6D:A0BE
; WHAT IT DOES: While she is pushed (bit 0 of zPlayerPush), outside camera mode $18, with no hit timer and not
; above the map, a spike under her is a hit of kind 6 with timer $10; the state goes back to standing, and a state
; $10 is ended first by MariaClearSlot5AsKind9.
; HOW: MariaSpikeBelow, then the hit's fields.
; Entry: nothing. Exit: nothing its caller (MariaFrame) reads: MariaStateFrame, next, loads A first, and the X and Y
; it passes on only reach pushes that are pulled back.
MariaHitWhilePushed:
    .a8
    .i8
    lda CameraMode
    cmp #$18
    beq MariaHitWhilePushed_at0
    TST_KEEP $01, <zPlayerPush
    beq MariaHitWhilePushed_at0
    lda OBJ_ANIM_TIMER
    ora PlayerMayLeaveTop
    bne MariaHitWhilePushed_at0
    jsr MariaSpikeBelow
    beq MariaHitWhilePushed_at0
    lda #$06
    sta OBJ_HIT_TAKEN
    lda #$10
    sta OBJ_HEALTH
    lda OBJ_STATE
    cmp #$10
    bne MariaHitWhilePushed_at1
    jsr MariaClearSlot5AsKind9
MariaHitWhilePushed_at1:
    stz OBJ_STATE
MariaHitWhilePushed_at0:
    rts

; @original MariaSpikeBelow 6D:A0EF
; WHAT IT DOES: Probes three points at her feet for a tile with bit 1 set (a spike).
; HOW: Each point's X from MariaColumnOffset pulled one pixel in toward her, its Y from MariaFootYByState by state;
; the terrain from MariaReadAbove.
; Entry: nothing. Exit: Z clear (true) when a spike was found; its one caller (MariaHitWhilePushed) branches on Z
; and reads nothing else.
MariaSpikeBelow:
    .a8
    .i8
    CLX_KEEP
MariaSpikeBelow_at2:
    CALL MariaColumnOffset
    beq MariaSpikeBelow_at0
    bmi MariaSpikeBelow_at3
    dec a
    bra MariaSpikeBelow_at0
MariaSpikeBelow_at3:
    inc a
MariaSpikeBelow_at0:
    clc
    adc OBJ_X
    sta <zTemp00
    lda OBJ_Y
    ldy OBJ_STATE
    clc
    adc MariaFootYByState,y
    CALL MariaReadAbove
    and #$02
    bne MariaSpikeBelow_at1
    inx
    cpx #$03
    bne MariaSpikeBelow_at2
MariaSpikeBelow_at1:
    rts

; @original MariaStart 6D:A12A
; WHAT IT DOES: Starts Maria as zField8A says: a new run, the health, the stand or the clear; each goes on into the
; next, so all end standing with her animation's list started.
; HOW: zField8A doubled is the index into MariaStartHandlers; the JMP (table,X) reads the word there.
; Entry: nothing its routines read as a value (MariaClearWork's block move pushes A, X and Y and pulls them back:
; not game state). Exit: nothing its callers read. A word in the table that is not one of the four goes to the
; routine at it with A and X the index, N and Z from it, C bit 7 of zField8A.
MariaStart:
    .a8
    .i8
    lda <zField8A
    asl a
    tax
    jmp (MariaStartHandlers,x)

; @original MariaStartNew 6D:A139
; WHAT IT DOES: Starts a new run: clears zField93 and sets zField94 to $10, then as MariaStartHealth.
; HOW: Runs on into it.
; Entry: nothing. Exit: as MariaStartStand.
MariaStartNew:
    .a8
    .i8
    stz <zField93
    lda #$10
    sta <zField94

; @original MariaStartHealth 6D:A13F
; WHAT IT DOES: Fills her health ($5C), then as MariaStartClear.
; HOW: Runs on into it.
; Entry: nothing. Exit: as MariaStartStand.
MariaStartHealth:
    .a8
    .i8
    lda #$5C
    sta <zPlayerHealth

; @original MariaStartClear 6D:A143
; WHAT IT DOES: Clears the player's work and her object (keeping her place and facing), makes her hitbox live, sets
; OBJ_WORK_N and gives her a frame of the hit timer; then as MariaStartStand.
; HOW: MariaClearWork, MariaClearKeepPlace, three stores of 1, and on into MariaStartStand.
; Entry: nothing (MariaClearWork's block move pushes A, X and Y and pulls them back: not game state, so the C gives
; it 0). Exit: as MariaStartStand.
MariaStartClear:
    .a8
    .i8
    CALL MariaClearWork
    CALL MariaClearKeepPlace
    lda #$01
    sta OBJ_HITBOX_ON
    lda #$01
    sta OBJ_WORK_N
    lda #$01
    sta OBJ_ANIM_TIMER

; @original MariaStartStand 6D:A158
; WHAT IT DOES: Marks the item's first use to come, stands her, and runs on into MariaAnimationSound.
; HOW: MariaStand, then the sound's instructions.
; Entry: nothing. Exit: nothing its callers read.
MariaStartStand:
    .a8
    .i8
    lda #$01
    sta PlayerItemFirstUse
    jsr MariaStand

; @original MariaAnimationSound 6D:A160
; WHAT IT DOES: Starts the list that goes with her animation on the player's list channel.
; HOW: MariaAnimationSounds by OBJ_FRAME, then StartListChannelKind2 with X 7 (the tail JMP through the kernel's
; vector at $400F).
; Entry: nothing. Exit: nothing its callers read.
MariaAnimationSound:
    .a8
    .i8
    ldy OBJ_FRAME
    lda MariaAnimationSounds,y
    ldx #$07
    JUMP VecStartListChannelKind2

; @original MariaDyingStep 6D:A197
; WHAT IT DOES: The death's wait, from her state frame: holds her still at the top of the map (Y $00FF) with no
; animation; when PlayerDyingTimer runs out, clears the objects from slot 1 up, and if one is still out sets the
; timer back to one frame; with all of them gone, starts script 9 and ends the stage's step (zSubStep 5).
; HOW: OBJ_KIND not zero is an object out. Entered by the state frame's branch. 16-bit runs (rep #$20 / sep #$20): OBJ_Y.
; Entry: nothing. Exit: nothing its caller reads (it ends her state's frame).
MariaDyingStep:
    .a8
    .i8
    jsr MariaStopX
    rep #$20
    .a16
    lda #$00FF
    sta OBJ_Y
    sep #$20
    .a8
    stz OBJ_FRAME
    dec PlayerDyingTimer
    bne MariaDyingStep_at0
    ldx #$01
MariaDyingStep_at2:
    lda OBJ_KIND,x
    bne MariaDyingStep_at1
    CALL VecClearObject
    inx
    cpx #$10
    bne MariaDyingStep_at2
    lda #$09
    CALL MariaStartHitScript
    lda #$05
    sta <zSubStep
    stz PlayerDoorReady
    stz PlayerDying
MariaDyingStep_at0:
    rts
MariaDyingStep_at1:
    lda #$01
    sta PlayerDyingTimer
    rts

; @original MariaDie 6D:A1CF
; WHAT IT DOES: Starts her death: no health, PlayerDying counted up, its timer $40, the dying state (9), no X speed,
; then the death's sound.
; HOW: Entered by the state frame's branch when she has fallen off the bottom of the map; MariaStopX, then on into
; MariaDeathSound.
; Entry: nothing. Exit: as MariaDeathSound: nothing its caller reads (it ends her state's frame).
MariaDie:
    .a8
    .i8
    stz <zPlayerHealth
    inc PlayerDying
    lda #$40
    sta PlayerDyingTimer
    lda #$09
    sta OBJ_STATE
    jsr MariaStopX

; @original MariaDeathSound 6D:A1E1
; WHAT IT DOES: Fades the music out and plays the death's sound.
; HOW: FadeAndStopSound, then the tail JMP to SoundCommand $60 through the kernel's vector at $401B.
; Entry: nothing (FadeAndStopSound and SoundCommand only push the X and Y they are given and pull them back: not
; game state, so the C gives them 0). Exit: nothing its callers read.
MariaDeathSound:
    .a8
    .i8
    CALL VecFadeAndStopSound
    lda #$60
    JUMP VecSoundCommand

; @original MariaHitReact 6D:A334
; WHAT IT DOES: Her reaction to a hit: the pad's forced presses off, the hit timer by the hit's kind (MariaHitTimers),
; the state and step she was in kept in OBJ_WORK_G and OBJ_WORK_H, state 9 step 0, and the hit's script 8.
; HOW: The stores, then on into MariaStartHitScript.
; Entry: nothing. Exit: as MariaStartHitScript with 8; its one caller goes on into MariaHeldFrame, which loads A
; first and reads nothing it leaves.
MariaHitReact:
    .a8
    .i8
    CALL MariaPadForcesOff
    lda OBJ_HIT_TAKEN
    and #$07
    tax
    lda MariaHitTimers,x
    sta OBJ_ANIM_TIMER
    lda OBJ_STATE
    sta OBJ_WORK_G
    lda OBJ_SUBSTATE
    sta OBJ_WORK_H
    lda #$09
    sta OBJ_STATE
    stz OBJ_SUBSTATE
    lda #$08
    JUMP MariaStartHitScript  ; the original runs on into it

; @original MariaStand 6D:A840
; WHAT IT DOES: Stands her: may not leave the top, state 0, step 0, animation 1, all speed gone.
; HOW: MariaSetAnimation, then the tail JMP to MariaStopMoving.
; Entry: nothing. Exit: nothing its callers read (they end her state's frame, or go on to MariaAnimationSound).
MariaStand:
    .a8
    .i8
    stz PlayerMayLeaveTop
    lda #$00
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$01
    CALL MariaSetAnimation
    jmp MariaStopMoving

; @original MariaCrouch 6D:A855
; WHAT IT DOES: Crouches her: the pad's forced presses off, state 2, step 3, animation $0E, all speed gone.
; HOW: MariaPadForcesOff, MariaSetAnimation, and on into MariaStopMoving.
; Entry: nothing. Exit: nothing its callers read (they end her state's frame).
MariaCrouch:
    .a8
    .i8
    CALL MariaPadForcesOff
    lda #$02
    sta OBJ_STATE
    lda #$03
    sta OBJ_SUBSTATE
    lda #$0E
    CALL MariaSetAnimation

; @original MariaStopMoving 6D:A867
; WHAT IT DOES: Stops her along Y and X.
; HOW: Zeroes the Y speed and runs on into MariaStopX. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; Entry: nothing. Exit: all registers and flags kept.
MariaStopMoving:
    .a8
    .i8
    rep #$20
    .a16
    stz OBJ_VY
    sep #$20
    .a8

; @original MariaStopX 6D:A86D
; WHAT IT DOES: Stops her along X.
; HOW: Zeroes the X speed. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; Entry: nothing. Exit: all registers and flags kept.
MariaStopX:
    .a8
    .i8
    rep #$20
    .a16
    stz OBJ_VX
    sep #$20
    .a8
    rts

; @original MariaToFall 6D:A874
; WHAT IT DOES: Drops her: state 4, step 0, animation $0D, Y speed $0200 down, OBJ_WORK_D 4, no X speed, and the pad's
; forced presses off.
; HOW: MariaSetAnimation, the stores, MariaStopX, and on into MariaPadForcesOff. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; Entry: nothing. Exit: nothing its callers read.
MariaToFall:
    .a8
    .i8
    lda #$04
    sta OBJ_STATE
    lda #$00
    sta OBJ_SUBSTATE
    lda #$0D
    CALL MariaSetAnimation
    rep #$20
    .a16
    lda #$0200
    sta OBJ_VY
    sep #$20
    .a8
    lda #$04
    sta OBJ_WORK_D
    jsr MariaStopX
    JUMP MariaPadForcesOff  ; the original runs on into it

; @original MariaClearSlot5AsKind9 6D:B8B2
; WHAT IT DOES: Empties object slot 5 and gives it kind 9, marks the item's first use to come, and plays sound $19.
; HOW: ClearObject on slot 5, the stores, then the tail JMP to SoundCommand through the kernel's vector at $401B.
; Entry: nothing (SoundCommand only pushes the Y it is given and pulls it back: not game state, so the C gives it
; 0). Exit: nothing its callers read.
MariaClearSlot5AsKind9:
    .a8
    .i8
    ldx #$05
    CALL VecClearObject
    lda #$01
    sta PlayerItemFirstUse
    lda #$09
    sta OBJ_KIND,x
    lda #$19
    JUMP VecSoundCommand
