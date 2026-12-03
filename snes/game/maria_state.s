; Maria's state dispatch: asm/rondo/object/maria_state.s converted for the SA-1 (7 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaVecFrame, MariaFrame, MariaStateFrame, MariaHitTaken
.export MariaHeldFrame, MariaStateDispatch, MariaOutOfHealth

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaStateHandlers 6D:A2E3 18 pick=AF3A:MariaStateClimbHigh
; @disc bytes MariaAnimationHitboxIndex 6E:C200 88
; @disc bytes MariaAnimationHitbox 6E:C258 36


; @original MariaVecFrame 6D:A000
; WHAT IT DOES: Her overlay's first vector: goes to MariaFrame.
; HOW: One jump.
; Entry, exit: as MariaFrame.
MariaVecFrame:
    .a8
    .i8
    jmp MariaFrame

; @original MariaFrame 6D:A050
; WHAT IT DOES: One frame of Maria: the pad, forced from OBJ_WORK_F while OBJ_WORK_E counts down, else read (with
; PlayerStartPose cleared); the forced presses ORed in; the pad's overrides cleared; the attack delay counted down; her
; pad sequence; the spike check while pushed; the state frame; the turn window; the item's hearts; the animation's
; sound when her animation changed; her hitbox from her tables by animation.
; HOW: OBJ_FRAME kept on the stack across the frame's calls; MariaAnimationHitboxIndex by animation, four bytes of
; MariaAnimationHitbox.
; Entry: nothing. Exit: nothing its callers read.
MariaFrame:
    .a8
    .i8
    lda OBJ_FLYER_WAIT
    beq MariaFrame_at0
    dec OBJ_FLYER_WAIT
    lda <zPadHeld
    sta <zPadPrevious
    lda OBJ_CHILD_ORDER
    sta <zPadHeld
    sta <zPadPressed
    bra MariaFrame_at1
MariaFrame_at0:
    stz PlayerStartPose
    CALL MariaReadPad
MariaFrame_at1:
    lda PadForcedPress
    ora <zPadPressed
    ora PadForcedPressB
    sta <zPadPressed
    lda OBJ_FRAME
    pha
    CALL MariaClearPadOverrides
    lda OBJ_EVENT_ID
    beq MariaFrame_at2
    dec OBJ_EVENT_ID
MariaFrame_at2:
    CALL MariaPadSequence
    CALL MariaHitWhilePushed
    jsr MariaStateFrame
    CALL MariaCheckTurnWindow
    CALL MariaCheckItemHearts
    pla
    eor OBJ_FRAME
    beq MariaFrame_at3
    CALL MariaAnimationSound
MariaFrame_at3:
    ldx OBJ_FRAME
    lda MariaAnimationHitboxIndex,x
    asl a
    asl a
    tax
    lda MariaAnimationHitbox,x
    sta OBJ_HITBOX_DX
    lda MariaAnimationHitbox+1,x
    sta OBJ_HITBOX_DY
    lda MariaAnimationHitbox+2,x
    sta OBJ_HITBOX_HALF_W
    lda MariaAnimationHitbox+3,x
    sta OBJ_HITBOX_HALF_H
    rts

; @original MariaStateFrame 6D:A1E9
; WHAT IT DOES: A frame of her state. Dying, the death's wait. Off the bottom of the map (Y high 1, or Y low $FF on
; the screen above), she dies. Then the invincibility; while the hit timer runs no hit is taken, and when it ends with
; no hold or slowing, script 9; a hit: of kind 5 with her not above the map, or of kind 3 or more in the item crash
; or item 4's state, it is dropped; else its damage is half again more, paid from her health: none left, out of
; health; else MariaHitTaken. Then the hold and the state's handler.
; HOW: PlayerDying, her Y; MariaInvincibleTick; OBJ_ANIM_TIMER, PlayerHeld, PlayerSlowTimer; OBJ_HIT_TAKEN's kind, The sign of OBJ_Y is a 16-bit load (N); PlayerHeld OR PlayerSlowTimer (a word) is one 16-bit OR (Z, the only flag read). The high-byte and low-byte compares of OBJ_Y stay byte tests.
; OBJ_ANIMATION and OBJ_STATE; OBJ_HEALTH (the hit's damage) with LSR and ADC; zPlayerHealth's SBC; branches and JMPs to
; MariaDyingStep, MariaDie, MariaOutOfHealth, MariaHitTaken, MariaHeldFrame and MariaStateDispatch.
; Entry: nothing. Exit: nothing its one caller (MariaFrame) reads: MariaCheckTurnWindow, next, loads A first.
MariaStateFrame:
    .a8
    .i8
    lda PlayerDying
    beq @sk83
    JUMP MariaDyingStep
@sk83:
    rep #$20
    .a16
    lda OBJ_Y
    sep #$20
    .a8
    bmi MariaStateFrame_at0     ; N the word's sign
    lda OBJ_Y+1
    dec a
    bne @sk87
    JUMP MariaDie
@sk87:
    lda OBJ_Y
    cmp #$FF
    bcc @sk90
    JUMP MariaDie
@sk90:
MariaStateFrame_at0:
    CALL MariaInvincibleTick
    lda OBJ_ANIM_TIMER
    beq MariaStateFrame_at1
    stz OBJ_HIT_TAKEN
    dec OBJ_ANIM_TIMER
    beq MariaStateFrame_to1
    jmp MariaHeldFrame
MariaStateFrame_to1:
    lda PlayerHeld              ; the held byte over a zero low byte, ORed with the slow timer's word: Z when all three bytes are zero
    xba
    lda #$00
    rep #$20
    .a16
    ora PlayerSlowTimer
    sep #$20
    .a8
    bne MariaStateFrame_at1
    lda #$09
    CALL MariaStartHitScript
MariaStateFrame_at1:
    lda OBJ_HIT_TAKEN
    beq MariaHeldFrame
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$05
    bne MariaStateFrame_at2
    lda PlayerMayLeaveTop
    bne MariaStateFrame_at2
    stz OBJ_HIT_TAKEN
    jmp MariaStateDispatch
MariaStateFrame_at2:
    lda OBJ_WORK_A
    cmp #$2A
    beq MariaStateFrame_at3
    cmp #$2B
    beq MariaStateFrame_at3
    lda OBJ_STATE
    cmp #$10
    bne MariaStateFrame_at4
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$03
    bcs MariaHitTaken_react
MariaStateFrame_at5:
    stz OBJ_HIT_TAKEN
    jmp MariaStateDispatch
MariaStateFrame_at3:
    lda OBJ_HIT_TAKEN
    and #$07
    cmp #$03
    bcs MariaStateFrame_at4
    bra MariaStateFrame_at5
MariaStateFrame_at4:
    lda OBJ_HEALTH
    lsr a
    clc
    adc OBJ_HEALTH
    sta OBJ_HEALTH
    lda <zPlayerHealth
    sec
    sbc OBJ_HEALTH
    sta <zPlayerHealth
    bcs MariaStateFrame_at6
    jmp MariaOutOfHealth
MariaStateFrame_at6:
    bne MariaHitTaken
    jmp MariaOutOfHealth

; @original MariaHitTaken 6D:A282
; WHAT IT DOES: A hit paid for in health: the hit timer $30; held, the held hit's script 1 and the hit cleared; else
; her hit reaction. Then as MariaHeldFrame.
; HOW: PlayerHeld; MariaStartHitScript or MariaHitReact; a branch, or a run on, into MariaHeldFrame.
; Entry: nothing. Exit: nothing its callers read.
MariaHitTaken:
    .a8
    .i8
    lda #$30
    sta OBJ_ANIM_TIMER
    lda PlayerHeld
    beq MariaHitTaken_at0
    lda #$01
    CALL MariaStartHitScript
    stz OBJ_HIT_TAKEN
    bra MariaHeldFrame
MariaHitTaken_at0:
MariaHitTaken_react:
    CALL MariaHitReact

; @original MariaHeldFrame 6D:A299
; WHAT IT DOES: The hold on her (PlayerHeld), outside the hit's state: its first frame starts script 0 and counts
; PlayerHeldCount to 1; each frame a button is newly pressed counts it on, and at 8 the hold ends (script 9) and the
; state's handler runs; else the frame ends here. Not held, the state's handler.
; HOW: PlayerHeld, OBJ_STATE, PlayerHeldCount, zPadPressed; MariaStartHitScript; on into MariaStateDispatch.
; Entry: nothing. Exit: nothing its callers read.
MariaHeldFrame:
    .a8
    .i8
    lda PlayerHeld
    beq MariaStateDispatch
    lda OBJ_STATE
    cmp #$09
    beq MariaStateDispatch
    lda PlayerHeldCount
    bne MariaHeldFrame_at0
    CLA_KEEP
    CALL MariaStartHitScript
    inc PlayerHeldCount
MariaHeldFrame_at0:
    lda <zPadPressed
    beq MariaHeldFrame_at1
    inc PlayerHeldCount
    lda PlayerHeldCount
    cmp #$08
    beq MariaHeldFrame_at2
MariaHeldFrame_at1:
    rts
MariaHeldFrame_at2:
    stz PlayerHeld
    lda #$09
    CALL MariaStartHitScript

; @original MariaStateDispatch 6D:A2C8
; WHAT IT DOES: Runs her state's handler (MariaStateHandlers); below the map (Y high $FF) the pad's buttons are kept
; and its directions dropped first.
; HOW: The pad bytes ANDed with $F0; OBJ_STATE doubled, the JMP (table,X).
; Entry: nothing. Exit: nothing its callers read. A word in the table that is none of her states' goes to the routine
; at it with A and X the state doubled, N and Z from it, C bit 7 of the state.
MariaStateDispatch:
    .a8
    .i8
    lda OBJ_Y+1
    cmp #$FF
    bne MariaStateDispatch_at0
    lda <zPadHeld
    and #$F0
    sta <zPadHeld
    lda <zPadPressed
    and #$F0
    sta <zPadPressed
MariaStateDispatch_at0:
    lda OBJ_STATE
    asl a
    tax
    jmp (MariaStateHandlers,x)

; @original MariaOutOfHealth 6D:A307
; WHAT IT DOES: No health left: with PlayerKeepsLastPoint 1 she keeps one point and the hit is paid as
; MariaHitTaken; else, held by a hit of bit 5 PlayerHeld is set, and the life is lost: zSubStep 4, the door's gate and
; the top cleared, her hitbox off, sound $68.
; HOW: The stores; the JMP to MariaHitTaken; the tail JMP to SoundCommand.
; Entry: nothing. Exit: nothing its caller reads (the SoundCommand it ends in only pushes the X and Y it is given and
; pulls them back: not game state).
MariaOutOfHealth:
    .a8
    .i8
    stz <zPlayerHealth
    lda PlayerKeepsLastPoint
    cmp #$01
    bne MariaOutOfHealth_at0
    inc <zPlayerHealth
    jmp MariaHitTaken
MariaOutOfHealth_at0:
    TST_KEEP $20, OBJ_HIT_TAKEN
    beq MariaOutOfHealth_at1
    lda #$01
    sta PlayerHeld
MariaOutOfHealth_at1:
    stz <zPlayerHealth
    lda #$04
    sta <zSubStep
    stz PlayerDoorReady
    stz PlayerMayLeaveTop
    stz OBJ_HITBOX_ON
    lda #$68
    JUMP VecSoundCommand
