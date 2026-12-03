; The old-card program: asm/rondo/system/old_card.s converted for the SA-1. This is the program the boot program loads on a
; System Card below 3.0 (a title, then a short walking-and-whipping demo screen). Its logic (the player, the second
; character, the spawner and the world objects, the animation steps, the random numbers) is converted; its
; start-up, the sprite table writer, the CD track and the scroll write are hardware (snes/game/hw/old_card.txt).
; Conventions: snes/game/CONVENTIONS.md; house style snes/game/object_loop.s.
;
; The program's tables are not part of the disc image of the stages (tools/snes/assets/disc.py does not load the old
; card's sectors), so they are written here as bytes read from the disc: its sector $23 on (the boot program's read of
; 20 sectors to $4000): the title's three tables, the speed tables, the 12 animation lists (animation lists: pairs of a
; time and a frame, ended by a zero time) and the handlers' tables (written as the routines' own addresses).
; An object's place and speed are word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY), reached with the slot doubled: DBL doubles X
; on the stack (A lost), UNDBL puts it back; LDW reads one byte of such a word (byte data), X kept, N and Z from A. Where the
; original carries between the two bytes the routine works on the word (16-bit).

.p816
.include "state.inc"
.include "slot.inc"

.export OldCardStepObjectFrames, OldCardClearObject, OldCardClearObjectExceptPlace, OldCardApplyVelocity
.export OldCardApplyVelocityY, OldCardNextRandom, StepDemoFrame, StartObjectAnimation, ClampObjectLeft
.export ClampObjectRight, ScrollWithPlayer, SpawnTitleObjects, StepTitleTimer, InitPlayerObject, RunPlayerObject
.export PlayerStand, PlayerRestFromWalk, PlayerWalk, PlayerJump, PlayerHurtFromAttack, PlayerAttack, PlayerKnockedBack
.export InitObject1, RunObject1, Object1WaitForScroll, Object1WalkIn, Object1FacePlayer, Object1Wait, Object1Jump
.export Object1Hold, Object1StepLeft, Object1StepRight, WorldToScreen, ClearWorldObjects, RunWorldObjects
.export RunWorldObject, WorldObjectFallIn, WorldObjectWalk, WorldObjectStunned, WorldObjectFallAway, WorldObjectPiece
.export InitSpawner, RunSpawner, SpawnerStep, ApplyWorldVelocity, ApplyWorldVelocityX, CheckPlayerHits

.segment "CODE"
.a8
.i8

; X doubled for a word field, the slot on the stack (A lost; DBLA keeps it); UNDBL puts it back (N and Z from X).
.macro DBL
    phx
    txa
    asl a
    tax
.endmacro
.macro UNDBL
    plx
.endmacro

; As DBL with A kept.
.macro DBLA
    phx
    pha
    txa
    asl a
    tax
    pla
.endmacro

; A the byte `off` (0 low, 1 high) of the word `word` of the slot X; X, C and V kept; N and Z from A.
.macro LDW word, off
    DBL
    lda word+off,x
    UNDBL
    ora #$00
.endmacro

; Adds `amount` to the slot X's Y velocity word (gravity), one 16-bit add: C the add's, X kept, A lost.
.macro ADD_VY amount
    DBL
    rep #$20
.a16
    lda OBJ_VY,x
    clc
    adc #.loword(amount)
    sta OBJ_VY,x
    sep #$20
.a8
    UNDBL
.endmacro

; One axis of a world step: the velocity's fraction added to the position's fraction `frac`, then the position word `pos` (slot
; doubled in Y) plus the velocity's whole part sign extended plus that carry, one 16-bit add. A the position's high byte, N, Z, C
; and V from the add are made by the caller (xba).
.macro WORD_AXIS vel, frac, pos
    lda vel,y
    clc
    adc frac,x
    sta frac,x
    rep #$20
.a16
    lda vel,y
    xba                         ; N the sign of the whole part
    bmi :+
    and #$00FF
    bra :++
:   and #$00FF
    ora #$FF00
:   adc pos,y
    sta pos,y
    sep #$20
.a8
.endmacro

; The same on a position held as two byte arrays `lo` and `hi` (a word built with xba and stored back the same way); the
; sign extended whole part goes through zTemp10-11. A the position's high byte, N, Z, C and V: the add's.
.macro WORLD_AXIS2 vel, frac, lo, hi
    lda vel,y
    clc
    adc frac,x
    sta frac,x
    rep #$20
.a16
    lda vel,y
    xba
    bmi :+
    and #$00FF
    bra :++
:   and #$00FF
    ora #$FF00
:   sta <zTemp10
    sep #$20
.a8
    lda hi,x
    xba
    lda lo,x
    rep #$20
.a16
    adc <zTemp10
    sep #$20
.a8
    sta lo,x
    xba
    sta hi,x
.endmacro

; The tables of the program, read from the disc (sector $23 on, at $4000).
TitleFrames:
    .byte $00, $30, $31, $32, $00, $00, $35, $00, $00
TitleX:
    .byte $80, $D0, $20, $98, $60, $98, $60, $28, $C8
TitleY:
    .byte $80, $C0, $C8, $C0, $48, $38, $38, $20, $20
HurtSpeeds:
    .byte $FE, $01
WorldHurtSpeeds:
    .byte $01, $FF
WorldPieceSpeeds:
    .byte $03, $FD
PlayerHandlers:
    .addr PlayerStand, PlayerWalk, PlayerJump, PlayerAttack, PlayerKnockedBack
Object1Handlers:
    .addr Object1WaitForScroll, Object1WalkIn, Object1Wait, Object1Jump, Object1Hold, Object1StepLeft, Object1StepRight
WorldHandlers:
    .addr WorldObjectFallIn, WorldObjectWalk, WorldObjectStunned, WorldObjectFallAway, WorldObjectPiece
SpawnerHandlers:
    .addr SpawnerStep
OldCardAnimationLists:
    .addr OldCardList52F7, OldCardList52FA, OldCardList531E, OldCardList530B, OldCardList5331, OldCardList533C, OldCardList534D, OldCardList5356, OldCardList5365, OldCardList5376, OldCardList53D5, OldCardList53DA
OldCardList52F7:
    .byte $FF, $03, $00
OldCardList52FA:
    .byte $06, $04, $06, $05, $06, $04, $06, $03, $06, $02, $06, $01, $06, $02, $06, $03, $00
OldCardList530B:
    .byte $03, $06, $03, $07, $03, $08, $03, $09, $03, $0A, $06, $0B, $03, $0C, $03, $0D, $03, $03, $00
OldCardList531E:
    .byte $06, $0E, $06, $0F, $06, $10, $2E, $11, $08, $10, $08, $03, $08, $0F, $08, $0E, $08, $0F, $00
OldCardList5331:
    .byte $04, $12, $04, $13, $04, $14, $04, $13, $04, $12, $00
OldCardList533C:
    .byte $01, $16, $01, $17, $01, $18, $01, $19, $01, $18, $01, $17, $01, $16, $01, $15, $00
OldCardList534D:
    .byte $06, $1A, $06, $1B, $06, $1C, $06, $1D, $00
OldCardList5356:
    .byte $02, $1E, $02, $1F, $02, $20, $02, $21, $02, $22, $02, $23, $01, $00, $00
OldCardList5365:
    .byte $06, $26, $06, $27, $06, $28, $06, $27, $06, $26, $06, $25, $06, $24, $06, $25, $00
OldCardList5376:
    .byte $06, $26, $06, $29, $06, $2A, $06, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $01, $2B, $01, $2C, $01, $2B, $01, $2D, $06, $2B, $06, $2A, $06, $29, $06, $26, $00
OldCardList53D5:
    .byte $06, $33, $06, $34, $00
OldCardList53DA:
    .byte $06, $34, $06, $33, $00

; @original OldCardNextRandom 80:4692
; WHAT IT DOES: As NextRandom (0046:29A), whose bytes these are.
; HOW: The same instructions; the 32-bit increment of zRandom0-3 is two 16-bit INCs (N and Z of them are reset by the last LDA; C and V
; are the last add's, untouched). The three byte adds are carry chains between different bytes, not one word add: left as bytes. Also 16-bit: zRandom0, zRandom2 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry, exit: as NextRandom.
OldCardNextRandom:
.a8
.i8
    lda <zRandom3
    clc
    adc <zRandom2
    sta <zRandom3
    lda <zRandom2
    clc
    adc <zRandom1
    sta <zRandom2
    lda <zRandom3
    adc <zRandom1
    sta <zRandom3
    lda <zRandom1
    clc
    adc <zRandom0
    sta <zRandom1
    lda <zRandom2
    adc <zRandom0
    sta <zRandom2
    lda <zRandom3
    adc <zRandom0
    sta <zRandom3
    rep #$20
.a16
    inc <zRandom0               ; the 32-bit increment: the low word, and the high word when it wraps
    bne OldCardNextRandom_at0
    inc <zRandom2
OldCardNextRandom_at0:
    sep #$20
.a8
    lda <zRandom3
    rts

; @original OldCardStepObjectFrames 80:449E
; WHAT IT DOES: As StepObjectFrames (0047:18A), whose bytes these are.
; HOW: The same instructions; the list pointer in zTemp10-11 is an address of this file's bank.
; Entry, exit: as StepObjectFrames.
OldCardStepObjectFrames:
.a8
.i8
    lda OBJ_ANIM_TIMER,x
    bne OldCardStepObjectFrames_at0
    lda OBJ_ANIM_STEP,x
    asl a
    tay
    lda (<zTemp10),y
    bne OldCardStepObjectFrames_at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    clc
    lda #$00
    rts
OldCardStepObjectFrames_at1:
    sta OBJ_ANIM_TIMER,x
    iny
    lda (<zTemp10),y
    sta OBJ_FRAME,x
    inc OBJ_ANIM_STEP,x
    dec OBJ_ANIM_TIMER,x
    sec
    lda #$FF
    rts
OldCardStepObjectFrames_at0:
    dec OBJ_ANIM_TIMER,x
    clc
    lda #$FF
    rts

; @original OldCardClearObject 80:4584
; WHAT IT DOES: As ClearObject (0046:1ED), whose bytes these are: the place bytes cleared, then on into the next.
; HOW: The byte fields by the slot, then X doubled on the stack for the place words; every register and flag kept. 16-bit: OBJ_X and OBJ_Y cleared as words (rep/stz/stz; no flag read).
; Entry, exit: as ClearObject.
OldCardClearObject:
.a8
.i8
    stz OBJ_KIND,x
    stz OBJ_STATE,x
    stz OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    stz OBJ_X_FRAC,x
    stz OBJ_Y_FRAC,x
    php
    pha
    DBL
    rep #$20
.a16
    stz OBJ_X,x
    stz OBJ_Y,x
    sep #$20
.a8
    UNDBL
    pla
    plp

; @original OldCardClearObjectExceptPlace 80:45A2
; WHAT IT DOES: As ClearObjectExceptPlace (0046:20B), whose bytes these are.
; HOW: The same instructions; the speed words with X doubled on the stack, every register and flag kept. 16-bit: OBJ_VX and OBJ_VY cleared as words.
; Entry, exit: as ClearObjectExceptPlace.
OldCardClearObjectExceptPlace:
.a8
.i8
    stz OBJ_FACING_LEFT,x
    stz OBJ_SPRITE_ATTR,x
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_A,x
    stz OBJ_SCROLL_BAND,x
    stz OBJ_HURT_TIMER,x
    stz OBJ_SPRITE_FLIP,x
    stz OBJ_START_ARG,x
    stz OBJ_EVENT_ID,x
    stz OBJ_LOOP_FLAGS,x
    stz OBJ_PACE,x
    stz OBJ_HIT_STATUS,x
    stz OBJ_HIT_REACTION,x
    stz OBJ_HITBOX_ON,x
    stz OBJ_HEALTH,x
    stz OBJ_WORK_B,x
    stz OBJ_WORK_C,x
    stz OBJ_HIT_TAKEN,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    stz OBJ_WORK_G,x
    stz OBJ_WORK_H,x
    stz OBJ_WORK_I,x
    stz OBJ_WORK_J,x
    stz OBJ_WORK_K,x
    stz OBJ_WORK_L,x
    stz OBJ_WORK_M,x
    stz OBJ_WORK_N,x
    stz OBJ_WORK_O,x
    stz OBJ_WORK_P,x
    stz OBJ_HITBOX_DX,x
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_DY,x
    stz OBJ_HITBOX_HALF_H,x
    stz OBJ_INVULN_TIMER,x
    stz OBJ_SAVED_ATTR,x
    php
    pha
    DBL
    rep #$20
.a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    UNDBL
    pla
    plp
    rts

; @original OldCardApplyVelocity 80:4624
; WHAT IT DOES: As ApplyVelocity (0045:5D2), whose bytes these are: the X axis, then on into the Y.
; HOW: Y is the slot doubled for the words (SLOT2) and put back with every flag by YKEEP. 16-bit: WORD_AXIS: the fractions as bytes, then
; the position word plus the velocity's whole part sign extended (and #$00FF, ora #$FF00 when negative) plus the fraction's carry in
; one add; Z and A differ and are made the original's (A the high byte, N and Z from it) by xba on the Y axis; zTemp10 is no longer used.
; Entry, exit: as ApplyVelocity.
OldCardApplyVelocity:
.a8
.i8
    SLOT2
    WORD_AXIS OBJ_VX, OBJ_X_FRAC, OBJ_X
    bra OldCardApplyVelocityY_body

; @original OldCardApplyVelocityY 80:4648
; WHAT IT DOES: As ApplyVelocityY (0045:5F6), whose bytes these are.
; HOW: The same instructions, as OldCardApplyVelocity.
; Entry, exit: as ApplyVelocityY.
OldCardApplyVelocityY:
.a8
.i8
    SLOT2
OldCardApplyVelocityY_body:
    WORD_AXIS OBJ_VY, OBJ_Y_FRAC, OBJ_Y
    xba                         ; A the high byte, N and Z from it (C and V the add's)
    YKEEP
    rts

; @original StepDemoFrame 80:4228
; WHAT IT DOES: One frame of the player screen: counts down object $20's timer (its $34B8 byte, then its $3510 byte when
; that reaches zero) and clears its frame when both have; then runs the player, object 1, the spawner, the world objects,
; ScrollWithPlayer, WorldToScreen and CheckPlayerHits.
; HOW: Two decrements, then seven calls.
; Entry: nothing. Exit: as CheckPlayerHits leaves them, with what it keeps from the calls before.
StepDemoFrame:
.a8
.i8
    dec OBJ_WORK_D+32
    bne StepDemoFrame_at0
    dec OBJ_WORK_E+32
    bne StepDemoFrame_at0
    stz OBJ_FRAME+32
StepDemoFrame_at0:
    jsr RunPlayerObject
    jsr RunObject1
    jsr RunSpawner
    jsr RunWorldObjects
    jsr ScrollWithPlayer
    jsr WorldToScreen
    jsr CheckPlayerHits
    rts

; @original StartObjectAnimation 80:4276
; WHAT IT DOES: Steps an object's animation on the list whose number is in A: the list pointer from this program's table goes
; to zTemp10-11, then the step is the one StepObjectFrames makes.
; HOW: A doubled indexes the table (its bit 7 is dropped), the word goes to zTemp10 and zTemp11, and a jump to the.
; program's copy of StepObjectFrames. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: A the list, X the object. Exit: as StepObjectFrames, Y the doubled list number where it keeps Y.
StartObjectAnimation:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda OldCardAnimationLists,y
    sta <zTemp10
    sep #$20
.a8
    jmp OldCardStepObjectFrames

; @original ClampObjectLeft 80:4285
; WHAT IT DOES: Puts the player back at the left edge of the screen's walking room, X $28.
; HOW: One store; ScrollWithPlayer branches here.
; Entry: nothing. Exit: A $28, N and Z from it. X, Y, C and V kept.
ClampObjectLeft:
.a8
.i8
    lda #$28
    sta OBJ_X
    rts

; @original ClampObjectRight 80:428B
; WHAT IT DOES: Puts the player back at the right edge of the screen's walking room, X $D8.
; HOW: One store; ScrollWithPlayer branches here, and to its RTS.
; Entry: nothing. Exit: A $D8, N and Z from it. X, Y, C and V kept.
ClampObjectRight:
.a8
.i8
    lda #$D8
    sta OBJ_X
ClampObjectRight_at0:
    rts

; @original ScrollWithPlayer 80:4291
; WHAT IT DOES: Keeps the player between X $28 and $D8, and while the background is not at an end, scrolls it a pixel toward
; the player and puts the player back at the centre, X $80. The scroll runs from 0 to $301; reaching $301 sets the second
; byte of ScrollXFrac, which stops the scroll for good, and going below 0 holds it at 0.
; HOW: Compares of the player's X; the scroll (ScrollX, entry 0) as a word stepped up or down by one 16-bit INC or DEC and compared
; with $0301 (up) or tested for sign (down). N, Z and A of the steps are the word's, not a byte's, and are overwritten next. Also 16-bit: ScrollX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: as the arm's last load, store or compare left them. X and V kept.
ScrollWithPlayer:
.a8
.i8
    lda OBJ_X
    cmp #$28
    bcc ClampObjectLeft
    cmp #$D8
    bcs ClampObjectRight
    ldy ScrollXFrac+1
    bne ClampObjectRight_at0
    cmp #$80
    beq ClampObjectRight_at0
    bcc ScrollWithPlayer_at0
    rep #$20
.a16
    inc ScrollX                 ; the scroll's word, stepped up
    lda ScrollX
    cmp #$0301
    sep #$20
.a8
    bne ScrollWithPlayer_at2
    rep #$20
.a16
    lda #$0300
    sta ScrollX
    sep #$20
.a8
    inc ScrollXFrac+1
    rts
ScrollWithPlayer_at0:
    rep #$20
.a16
    dec ScrollX                 ; stepped down
    sep #$20
.a8
    bpl ScrollWithPlayer_at2
    rep #$20
.a16
    stz ScrollX
    sep #$20
.a8
    rts
ScrollWithPlayer_at2:
    lda #$80
    sta OBJ_X
    rts

; @original SpawnTitleObjects 80:44D0
; WHAT IT DOES: Empties objects 0 to 8 and gives each its first frame and place from the program's three tables (frames, X,
; Y); then zeroes the title timer, a word at zp $7A-$7B (zWaitTimer3 and 4 in the game's own use).
; HOW: A loop over the nine slots through OldCardClearObject, then three table reads; Y is the slot doubled for the words
; (SLOT2, YKEEP).
; Entry: nothing. Exit: A the last Y byte read (the table's ninth), X 9, N 0, Z 1, C 1 (the CPX). Y and V kept.
SpawnTitleObjects:
.a8
.i8
    ldx #$00
SpawnTitleObjects_at0:
    jsr OldCardClearObject
    SLOT2
    lda TitleFrames,x
    sta OBJ_FRAME,x
    lda TitleX,x
    sta OBJ_X,y
    lda TitleY,x
    sta OBJ_Y,y
    YKEEP
    inx
    cpx #$09
    bne SpawnTitleObjects_at0
    stz <zWaitTimer3
    stz <zWaitTimer4
    rts

; @original StepTitleTimer 80:450B
; WHAT IT DOES: One frame of the title: steps the animations of objects 4 (list $0A) and 5 (list $0B) and the title timer at
; zp $7A-$7B. At $1E0 it sets object 0's frame to $2F. When the timer's low seven bits reach $44 it clears the frames of
; objects 7 and 8, at $40 it gives object 8 (timer bit 7 set) or object 7 (clear) the frame $36; at either it hands the
; card at $E0E4 the arguments at $221F to $2225 ($DF and $57, $5B or $5D at $2220-$2221, $10 at $2222, 0 at $2225, 2 at
; $221F) and jumps to it (the colour command: hardware).
; HOW: Two calls of StartObjectAnimation, the word's increment (one 16-bit INC) and its compare with $01E0 (one 16-bit CMP; N, Z, C and A
; differ from the original's byte compares and are overwritten by the next LDA). Also 16-bit: zWaitTimer3 handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: returned: A the timer's low seven bits, N and Z from their compare with $40, C from it, X 5, Y as the
; second step left it. Card arm: as the card's routine leaves them. V kept.
StepTitleTimer:
.a8
.i8
    ldx #$04
    lda #$0A
    jsr StartObjectAnimation
    inx
    lda #$0B
    jsr StartObjectAnimation
    rep #$20
.a16
    inc <zWaitTimer3            ; the title timer is the word zWaitTimer3-4
    lda <zWaitTimer3
    cmp #$01E0
    sep #$20
.a8
    bne StepTitleTimer_at1
    lda #$2F
    sta OBJ_FRAME
StepTitleTimer_at1:
    lda <zWaitTimer3
    and #$7F
    cmp #$44
    beq StepTitleTimer_at2
    cmp #$40
    beq StepTitleTimer_at3
    rts
StepTitleTimer_at3:
    lda <zWaitTimer3
    bmi StepTitleTimer_at4
    bra StepTitleTimer_at5
StepTitleTimer_at2:
    stz OBJ_FRAME+7
    stz OBJ_FRAME+8
    lda #$DF
    sta CardArg2220
    lda #$57
    sta CardArg2221
StepTitleTimer_at6:
    lda #$10
    sta CardArg2222
    stz CardArg2225
    lda #$02
    sta CardArg221f
    JUMP BiosExColorcmd
StepTitleTimer_at4:
    lda #$36
    sta OBJ_FRAME+8
    lda #$DF
    sta CardArg2220
    lda #$5B
    sta CardArg2221
    bra StepTitleTimer_at6
StepTitleTimer_at5:
    lda #$36
    sta OBJ_FRAME+7
    lda #$DF
    sta CardArg2220
    lda #$5D
    sta CardArg2221
    bra StepTitleTimer_at6

; @original InitPlayerObject 80:46CA
; WHAT IT DOES: Empties object 0, the player, and puts it at X $40, Y $A0 with frame 3.
; HOW: The program's copy of ClearObject, then three stores (slot 0: the word's low byte is OBJ_X, OBJ_Y).
; Entry: nothing. Exit: A $40, X 0, N and Z from A. Y, C and V kept.
InitPlayerObject:
.a8
.i8
    ldx #$00
    jsr OldCardClearObject
    lda #$03
    sta OBJ_FRAME,x
    lda #$A0
    sta OBJ_Y
    lda #$40
    sta OBJ_X
    rts

; @original RunPlayerObject 80:46DF
; WHAT IT DOES: Runs the player object's handler for its state (the byte at $34B8): stand, walk, jump, attack, and knocked
; back.
; HOW: The state doubled indexes the table; the word goes to zTemp00-01 and an indirect jump takes it. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: nothing. Exit: X 0; the rest as the handler leaves them.
RunPlayerObject:
.a8
.i8
    ldx #$00
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda PlayerHandlers,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original PlayerStand 80:46FD
; WHAT IT DOES: The player standing: knocked back when hurt (OBJ_HITBOX_ON set); I jumps, II attacks, left or right walks
; (a first step at once); otherwise it stays standing. Then the animation steps on the state's list.
; HOW: The pad bytes the card keeps (BiosJoyTrigger shifted bit by bit, BiosPadState), and the arms that the walk and the
; jump share; the speed words with X doubled on the stack. 16-bit: the jump and hurt arms store OBJ_VX and OBJ_VY as words ($FB00 and 0; the table byte over $80 and $FC00); the pad's step of the whole part is a store of $0100 or $FF00 over the zero word. Also 16-bit: OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the arms'. X kept.
PlayerStand:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    bne PlayerStand_at0
    lda BiosJoyTrigger
    lsr a
    bcs PlayerStand_at1
    lsr a
    bcs PlayerStand_at2
    lda BiosPadState
    and #$A0
    beq PlayerStand_at3
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_WORK_D,x
    jmp PlayerWalk_at3
PlayerStand_at3:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_WORK_D,x
PlayerStand_at6:
    lda OBJ_WORK_D,x
    jmp StartObjectAnimation
PlayerStand_at1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    lda #$FB00
    sta OBJ_VY,y
    sep #$20
.a8
    lda BiosPadState
    and #$A0
    beq PlayerStand_at4
    asl a
    bcs PlayerStand_at5
    rep #$20
.a16
    lda #$0100                  ; the speed's whole part up by one
    sta OBJ_VX,y
    sep #$20
.a8
    bra PlayerStand_at4
PlayerStand_at5:
    rep #$20
.a16
    lda #$FF00                  ; down by one
    sta OBJ_VX,y
    sep #$20
.a8
PlayerStand_at4:
    lda #$02
    sta OBJ_WORK_D,x
    bra PlayerStand_at6
PlayerStand_at2:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_WORK_D,x
    bra PlayerStand_at6
PlayerStand_at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_HITBOX_ON,x
    lsr a
    tay
    phx
    txa
    asl a
    tax
    lda HurtSpeeds,y
    xba
    lda #$80
    rep #$20
.a16
    sta OBJ_VX,x                ; the table's byte over $80
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$04
    sta OBJ_WORK_D,x
    rts

; @original PlayerRestFromWalk 80:478F
; WHAT IT DOES: The walk's way back to standing.
; HOW: A jump to the arm of PlayerStand that stands (the original's PlayerStand+35).
; Entry: X the object. Exit: as the animated arm. X kept.
PlayerRestFromWalk:
.a8
.i8
    jmp PlayerStand_at3

; @original PlayerWalk 80:4792
; WHAT IT DOES: The player walking: hurt, I and II as standing; with neither left nor right held it stands again; otherwise a
; pixel toward the side held, turning to face it unless II is held.
; HOW: The same pad reads as PlayerStand; the step is at the label PlayerWalk_at3 (the original's PlayerWalk+21).
; Entry: X the object. Exit: as the arms'. X kept.
PlayerWalk:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    bne PlayerWalk_hurt
    lda BiosJoyTrigger
    lsr a
    bcs PlayerWalk_jump
    lsr a
    bcs PlayerWalk_attack
    lda BiosPadState
    and #$A0
    beq PlayerRestFromWalk
PlayerWalk_at3:
    lda BiosPadState
    asl a
    bcc PlayerWalk_at0
    lda BiosPadState
    and #$02
    bne PlayerWalk_at1
    lda #$01
    sta OBJ_FACING_LEFT,x
PlayerWalk_at1:
    DBL
    dec OBJ_X,x
    UNDBL
    jmp PlayerStand_at6
PlayerWalk_at0:
    lda BiosPadState
    and #$02
    bne PlayerWalk_at2
    stz OBJ_FACING_LEFT,x
PlayerWalk_at2:
    DBL
    inc OBJ_X,x
    UNDBL
    jmp PlayerStand_at6
PlayerWalk_hurt:
    jmp PlayerStand_at0
PlayerWalk_jump:
    jmp PlayerStand_at1
PlayerWalk_attack:
    jmp PlayerStand_at2

; @original PlayerJump 80:47CF
; WHAT IT DOES: The player in the air: hurt as standing; otherwise gravity ($20 a frame on the Y velocity), the move by the
; velocity, a landing at Y $A0 that stops the X speed, and the animation; when the jump's list has ended the velocity is
; zeroed and the player stands.
; HOW: The velocity word's add (ADD_VY), OldCardApplyVelocity, StartObjectAnimation, whose A the TAY tests. 16-bit: gravity is ADD_VY (one 16-bit add); OBJ_VX cleared as a word; OBJ_Y's low byte compared and stored as a byte (byte data). Also 16-bit: OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the arms'. X kept.
PlayerJump:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    beq PlayerJump_go
    jmp PlayerStand_at0
PlayerJump_go:
    ADD_VY $20
    jsr OldCardApplyVelocity
    LDW OBJ_Y, 0
    cmp #$A0
    bcc PlayerJump_at0
    DBL
    lda #$A0
    sta OBJ_Y,x
    rep #$20
.a16
    stz OBJ_VX,x
    sep #$20
.a8
    UNDBL
PlayerJump_at0:
    lda OBJ_WORK_D,x
    jsr StartObjectAnimation
    tay
    bne PlayerJump_at1
    DBL
    rep #$20
.a16
    stz OBJ_VX,x
    sep #$20
.a8
    stz OBJ_VY+1,x
    UNDBL
    jmp PlayerStand_at3
PlayerJump_at1:
    rts

; @original PlayerHurtFromAttack 80:480F
; WHAT IT DOES: The attack's way to the knock-back.
; HOW: A jump to the hurt arm of PlayerStand.
; Entry: X the object. Exit: as the hurt arm. X kept.
PlayerHurtFromAttack:
.a8
.i8
    jmp PlayerStand_at0

; @original PlayerAttack 80:4812
; WHAT IT DOES: The player attacking: knocked back when hurt; otherwise the attack's animation, and standing again when its
; list has ended.
; HOW: StartObjectAnimation on the state's list, its A tested through a TAY; the stand arm.
; Entry: X the object. Exit: as the arms'. X kept.
PlayerAttack:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    beq PlayerAttack_go
    jmp PlayerHurtFromAttack
PlayerAttack_go:
    lda OBJ_WORK_D,x
    jsr StartObjectAnimation
    tay
    bne PlayerAttack_at0
    jmp PlayerStand_at3
PlayerAttack_at0:
    rts

; @original PlayerKnockedBack 80:4824
; WHAT IT DOES: The player knocked back: gravity ($40 a frame on the Y velocity), the move, and the knock-back's animation
; (list 4) until it is back at the floor (Y $A0), where it stands.
; HOW: The velocity word's add, OldCardApplyVelocity, then the stand arm or StartObjectAnimation. 16-bit: gravity is ADD_VY (one 16-bit add $0040).
; Entry: X the object. Exit: as the animated arm. X kept.
PlayerKnockedBack:
.a8
.i8
    ADD_VY $40
    jsr OldCardApplyVelocity
    LDW OBJ_Y, 0
    cmp #$A0
    bcc PlayerKnockedBack_at0
    jmp PlayerStand_at3
PlayerKnockedBack_at0:
    lda #$04
    jmp StartObjectAnimation

; @original InitObject1 80:4846
; WHAT IT DOES: Empties object 1, the program's second character, and starts it off the right of the screen: X $140, Y $A0,
; facing left, X velocity $FF00.
; HOW: OldCardClearObject, then five stores; X is the constant 1, so the words are at the slot doubled, 2. 16-bit: X $0140 stored as one word. Also 16-bit: OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: A $FF, X 1, N and Z from A. Y, C and V kept.
InitObject1:
.a8
.i8
    ldx #$01
    jsr OldCardClearObject
    lda #$A0
    sta OBJ_Y+2
    lda #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
.a16
    lda #$0140
    sta OBJ_X+2
    sep #$20
.a8
    lda #$FF
    sta OBJ_VX+3
    rts

; @original RunObject1 80:4863
; WHAT IT DOES: Runs object 1's handler for its state: wait for the scroll's end, walk in, wait, jump, hold the thrown piece,
; step left, step right.
; HOW: The state doubled indexes the table; the word goes to zTemp00-01 and an indirect jump takes it. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: nothing. Exit: X 1; the rest as the handler leaves them.
RunObject1:
.a8
.i8
    ldx #$01
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda Object1Handlers,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original Object1WaitForScroll 80:4885
; WHAT IT DOES: Object 1's first state: waits until the scroll has reached its end (the second byte of ScrollXFrac set), then
; walks in.
; HOW: One test, then the state's increment.
; Entry: X the object. Exit: A that byte; N and Z from it, or from the state's increment. X, Y, C and V kept.
Object1WaitForScroll:
.a8
.i8
    lda ScrollXFrac+1
    beq Object1WaitForScroll_at0
    inc OBJ_WORK_D,x
Object1WaitForScroll_at0:
    rts

; @original Object1WalkIn 80:488E
; WHAT IT DOES: Object 1 walking in from the right: the walk's animation (list 8), the move by its velocity, and at X $C0 a
; wait (which the steps left and right end in too).
; HOW: StartObjectAnimation, OldCardApplyVelocity, a compare; then the wait's stores and OldCardNextRandom.
; Entry: X the object. Exit: as the exit. X kept.
Object1WalkIn:
.a8
.i8
    lda #$08
    jsr StartObjectAnimation
    jsr OldCardApplyVelocity
    LDW OBJ_X, 0
    cmp #$C0
    bne Object1WalkIn_at0
Object1WalkIn_at1:
    lda #$02
    sta OBJ_WORK_D,x
    DBL
    stz OBJ_VX+1,x
    UNDBL
    jsr OldCardNextRandom
    and #$3F
    ora #$40
    sta OBJ_WORK_E,x
Object1WalkIn_at0:
    rts

; @original Object1FacePlayer 80:48B0
; WHAT IT DOES: Where object 1 goes after a jump or a throw: a wait when the player is on the other half of the screen,
; otherwise a walk toward the screen's other side.
; HOW: The sign of the two X bytes' EOR; the animation's counters zeroed; the state from the X byte's sign.
; Entry: X the object. Exit: as the exit. X kept, and Y, C and V on the walk's arm.
Object1FacePlayer:
.a8
.i8
    LDW OBJ_X, 0
    eor OBJ_X
    bpl Object1FacePlayer_go
    jmp Object1WalkIn_at1
Object1FacePlayer_go:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    LDW OBJ_X, 0
    bpl Object1FacePlayer_at0
    lda #$05
    sta OBJ_WORK_D,x
    rts
Object1FacePlayer_at0:
    lda #$06
    sta OBJ_WORK_D,x
    rts

; @original Object1Wait 80:48CF
; WHAT IT DOES: Object 1 waiting: when the wait runs out, one time in four on the right half of the screen it throws a piece
; (object 2 at its place, frame $2E, state 4 for $80 frames); otherwise it jumps (Y velocity $FB00, state 3).
; HOW: The wait's decrement, OldCardNextRandom, a test of the X byte's sign; the piece's place is the next slot's words,
; two bytes on in the doubled slot. 16-bit: the jump's Y velocity $FB00 stored as a word; the piece's place is copied by low bytes (byte data). Also 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the exit. X kept.
Object1Wait:
.a8
.i8
    dec OBJ_WORK_E,x
    bne Object1Wait_at0
    jsr OldCardNextRandom
    and #$03
    bne Object1Wait_at1
    LDW OBJ_X, 0
    bpl Object1Wait_at1
    DBL
    lda OBJ_X,x
    sta OBJ_X+2,x
    lda OBJ_Y,x
    sta OBJ_Y+2,x
    UNDBL
    lda #$2E
    sta OBJ_FRAME+1,x
    lda #$04
    sta OBJ_WORK_D,x
    lda #$80
    sta OBJ_WORK_E,x
Object1Wait_at0:
    rts
Object1Wait_at1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    DBL
    rep #$20
.a16
    lda #$FB00
    sta OBJ_VY,x
    sep #$20
.a8
    UNDBL
    lda #$03
    sta OBJ_WORK_D,x
    rts

; @original Object1Jump 80:4910
; WHAT IT DOES: Object 1 in the air: gravity ($20 a frame), the move, a landing at Y $A0, the jump's animation (list 9); when
; its list has ended the velocity's high bytes are zeroed and it goes on as Object1FacePlayer.
; HOW: As PlayerJump, its A tested through a TAY. 16-bit: gravity is ADD_VY.
; Entry: X the object. Exit: as the exit, V that of the move. X kept.
Object1Jump:
.a8
.i8
    ADD_VY $20
    jsr OldCardApplyVelocity
    LDW OBJ_Y, 0
    cmp #$A0
    bcc Object1Jump_at0
    DBL
    lda #$A0
    sta OBJ_Y,x
    UNDBL
Object1Jump_at0:
    lda #$09
    jsr StartObjectAnimation
    tay
    bne Object1Jump_at1
    DBL
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    UNDBL
    jmp Object1FacePlayer
Object1Jump_at1:
    rts

; @original Object1Hold 80:4941
; WHAT IT DOES: Object 1 holding the thrown piece: when the hold runs out the piece (object 2) loses its frame and object 1
; goes on as Object1FacePlayer.
; HOW: The hold's decrement, one store.
; Entry: X the object. Exit: as the exit. X kept.
Object1Hold:
.a8
.i8
    dec OBJ_WORK_E,x
    bne Object1Hold_at0
    stz OBJ_FRAME+1,x
    jmp Object1FacePlayer
Object1Hold_at0:
    rts

; @original Object1StepLeft 80:494D
; WHAT IT DOES: Object 1 walking left a pixel a frame (list 8); at X $40 it faces right and waits.
; HOW: StartObjectAnimation, the X byte's decrement read back and compared; the wait.
; Entry: X the object. Exit: as the exit. X kept.
Object1StepLeft:
.a8
.i8
    lda #$08
    jsr StartObjectAnimation
    DBL
    dec OBJ_X,x
    lda OBJ_X,x
    UNDBL
    cmp #$40
    bne Object1StepLeft_at0
    stz OBJ_FACING_LEFT,x
    jmp Object1WalkIn_at1
Object1StepLeft_at0:
    rts

; @original Object1StepRight 80:4963
; WHAT IT DOES: Object 1 walking right a pixel a frame (list 8); at X $C0 it faces left and waits.
; HOW: As Object1StepLeft, the other way.
; Entry: X the object. Exit: as the exit. X kept.
Object1StepRight:
.a8
.i8
    lda #$08
    jsr StartObjectAnimation
    DBL
    inc OBJ_X,x
    lda OBJ_X,x
    UNDBL
    cmp #$C0
    bne Object1StepRight_at0
    lda #$01
    sta OBJ_FACING_LEFT,x
    jmp Object1WalkIn_at1
Object1StepRight_at0:
    rts

; @original WorldToScreen 80:497B
; WHAT IT DOES: Places objects 4 to $13 on the screen from their world places: X is the world X (WORK_F low, WORK_G high)
; less the scroll (ScrollX, entry 0), Y the world Y (WORK_I and WORK_J) as it is.
; HOW: A loop over the slots; the world X (WORK_G:WORK_F, put together with xba) less the scroll word in one 16-bit subtract (C, V the
; subtract's, kept to the exit), the world Y (WORK_J:WORK_I) copied as a word (A the high byte by xba); Y is the slot doubled for the words
; (SLOT2, YKEEP). Also 16-bit: ScrollX, OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: nothing. Exit: A the last Y high byte, X $14, N 0, Z 1, C 1 (the CPX), V from the last subtract. Y kept.
WorldToScreen:
.a8
.i8
    ldx #$04
WorldToScreen_at0:
    SLOT2
    lda OBJ_WORK_G,x
    xba
    lda OBJ_WORK_F,x            ; B:A the world X
    rep #$20
.a16
    sec
    sbc ScrollX
    sta OBJ_X,y
    sep #$20
.a8
    lda OBJ_WORK_J,x
    xba
    lda OBJ_WORK_I,x            ; B:A the world Y
    rep #$20
.a16
    sta OBJ_Y,y
    sep #$20
.a8
    xba                         ; A the world Y's high byte
    YKEEP
    inx
    cpx #$14
    bne WorldToScreen_at0
    rts

; @original ClearWorldObjects 80:49A2
; WHAT IT DOES: Empties objects 4 to $13.
; HOW: OldCardClearObject in a loop.
; Entry: nothing. Exit: X $14, N 0, Z 1, C 1 (the CPX). A, Y and V kept.
ClearWorldObjects:
.a8
.i8
    ldx #$04
ClearWorldObjects_at0:
    jsr OldCardClearObject
    inx
    cpx #$14
    bne ClearWorldObjects_at0
    rts

; @original RunWorldObjects 80:49AD
; WHAT IT DOES: Runs every odd world object from 5 to $13 that has a frame, through RunWorldObject.
; HOW: A loop over the slots two at a time.
; Entry: nothing. Exit: A the last frame byte read, or the last handler's A when the last slot ran; X $15, N 0, Z 1, C 1 (the
; CPX); Y and V as the last handler left them, kept when none ran.
RunWorldObjects:
.a8
.i8
    ldx #$05
RunWorldObjects_at1:
    lda OBJ_FRAME,x
    beq RunWorldObjects_at0
    jsr RunWorldObject
RunWorldObjects_at0:
    inx
    inx
    cpx #$15
    bne RunWorldObjects_at1
    rts

; @original RunWorldObject 80:49BE
; WHAT IT DOES: Runs a world object's handler for its state: fall in, walk, stunned, fall away, the thrown piece.
; HOW: The state doubled indexes the table; the word goes to zTemp00-01 and an indirect jump takes it. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them. X kept.
RunWorldObject:
.a8
.i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda WorldHandlers,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original WorldObjectFallIn 80:49DA
; WHAT IT DOES: A world object falling in ($20 a frame) until world Y $A0, where it lands and starts walking left (X velocity
; $FF80, state 1).
; HOW: The velocity word's add, ApplyWorldVelocity, a compare; the landing's stores. 16-bit: gravity is ADD_VY; the landing's velocities stored as words ($FF80 and 0). Also 16-bit: OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the exit. X kept.
WorldObjectFallIn:
.a8
.i8
    ADD_VY $20
    jsr ApplyWorldVelocity
    lda OBJ_WORK_I,x
    cmp #$A0
    bcs WorldObjectFallIn_at0
    rts
WorldObjectFallIn_at0:
    lda #$A0
    sta OBJ_WORK_I,x
    DBL
    rep #$20
.a16
    lda #$FF80
    sta OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    UNDBL
    lda #$01
    sta OBJ_WORK_D,x
    rts

; @original WorldObjectWalk 80:4A10
; WHAT IT DOES: A world object walking: hit by the whip (OBJ_HITBOX_ON set) it is knocked back; otherwise it moves, and once
; left of world X $28 it stops, stunned (frame $1A, state 2 for $40 frames); otherwise the walk's animation.
; HOW: ApplyWorldVelocity, tests of the world X's bytes; StartObjectAnimation on list 5. The original's references to the
; bytes before an array (StageSequenceToggle, StageBlendOn+1, StageBlendStep+1: the same bytes as OBJ_WORK_G, OBJ_WORK_I and
; OBJ_WORK_J less one) are those arrays less one, the piece's slot (X less one); the piece's speed words are at the doubled
; slot less one slot (two bytes). 16-bit: the knock-back's velocities stored as words (the table byte in the high byte; $FC00); the piece's are the previous slot's high bytes (byte data). Also 16-bit: OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: as the exit. X kept.
WorldObjectWalk:
.a8
.i8
    lda OBJ_HITBOX_ON,x
    bne WorldObjectWalk_at0
    jsr ApplyWorldVelocity
    lda OBJ_WORK_G,x
    bmi WorldObjectWalk_at1
    bne WorldObjectWalk_at2
    lda OBJ_WORK_F,x
    cmp #$28
    bcs WorldObjectWalk_at2
WorldObjectWalk_at1:
    inc OBJ_WORK_D,x
    lda #$1A
    sta OBJ_FRAME,x
    lda #$40
    sta OBJ_WORK_K,x
    rts
WorldObjectWalk_at2:
    lda #$05
    jmp StartObjectAnimation
WorldObjectWalk_at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_HITBOX_ON,x
    lsr a
    tay
    DBL
    lda WorldHurtSpeeds,y
    xba
    lda #$00
    rep #$20
.a16
    sta OBJ_VX,x                ; the table's byte in the high byte, 0 below
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
.a8
    UNDBL
    lda #$04
    sta OBJ_WORK_D,x
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F-1,x
    lda OBJ_WORK_G,x
    sta OBJ_WORK_G-1,x
    lda OBJ_WORK_I,x
    sec
    sbc #$10
    sta OBJ_WORK_I-1,x
    lda OBJ_WORK_J,x
    sta OBJ_WORK_J-1,x
    lda OBJ_HITBOX_ON,x
    lsr a
    tay
    lda WorldPieceSpeeds,y
    DBLA
    sta OBJ_VX-1,x
    lda #$FE
    sta OBJ_VY-1,x
    UNDBL
    lda #$1E
    sta OBJ_FRAME-1,x
    rts

; @original WorldObjectStunned 80:4A8F
; WHAT IT DOES: A world object stunned: when its count runs out it stops and falls away (Y velocity $FC00, the next state).
; HOW: The count's decrement; the velocity's and the animation's stores. 16-bit: OBJ_VX cleared and OBJ_VY set to $FC00 as words.
; Entry: X the object. Exit: as the exit. X kept.
WorldObjectStunned:
.a8
.i8
    dec OBJ_WORK_K,x
    bne WorldObjectStunned_at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    DBL
    rep #$20
.a16
    stz OBJ_VX,x
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
.a8
    UNDBL
    inc OBJ_WORK_D,x
WorldObjectStunned_at0:
    rts

; @original WorldObjectFallAway 80:4AAC
; WHAT IT DOES: A world object falling away ($40 a frame): emptied once its world Y's high byte is set (off the bottom),
; otherwise the fall's animation (list 6).
; HOW: The velocity word's add, ApplyWorldVelocity, a test; OldCardClearObject by a jump. 16-bit: gravity is ADD_VY.
; Entry: X the object. Exit: as the exit. X kept.
WorldObjectFallAway:
.a8
.i8
    ADD_VY $40
    jsr ApplyWorldVelocity
    lda OBJ_WORK_J,x
    bne WorldObjectFallAway_at0
    lda #$06
    jsr StartObjectAnimation
    rts
WorldObjectFallAway_at0:
    jmp OldCardClearObject

; @original WorldObjectPiece 80:4ACD
; WHAT IT DOES: A world object knocked back: while the piece before it has a frame, the piece's animation (list 7) and move;
; then its own fall ($40 a frame), emptied off the bottom, otherwise the fall's animation (list 6).
; HOW: The piece's routines with X one lower (DEX, then INX); the velocity word's add, ApplyWorldVelocity. 16-bit: gravity is ADD_VY.
; Entry: X the object. Exit: as the exit. X kept.
WorldObjectPiece:
.a8
.i8
    lda OBJ_FRAME-1,x
    beq WorldObjectPiece_at0
    dex
    lda #$07
    jsr StartObjectAnimation
    jsr ApplyWorldVelocity
    inx
WorldObjectPiece_at0:
    ADD_VY $40
    jsr ApplyWorldVelocity
    lda OBJ_WORK_J,x
    beq WorldObjectPiece_at1
    jmp OldCardClearObject
WorldObjectPiece_at1:
    lda #$06
    jmp StartObjectAnimation

; @original InitSpawner 80:4AFC
; WHAT IT DOES: Empties object 3, the spawner, and places it at world X $2E0 with a count of 1.
; HOW: OldCardClearObject, then three stores.
; Entry: nothing. Exit: A 2, X 3, N and Z from A. Y, C and V kept.
InitSpawner:
.a8
.i8
    ldx #$03
    jsr OldCardClearObject
    lda #$01
    sta OBJ_WORK_K,x
    lda #$E0
    sta OBJ_WORK_F,x
    lda #$02
    sta OBJ_WORK_G,x
    rts

; @original RunSpawner 80:4B11
; WHAT IT DOES: Runs the spawner's handler for its state (its table has one).
; HOW: The state doubled indexes the table; the word goes to zTemp00-01 and an indirect jump takes it. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: nothing. Exit: X 3 or as the handler leaves it; the rest as the handler leaves them.
RunSpawner:
.a8
.i8
    ldx #$03
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
.a16
    lda SpawnerHandlers,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original SpawnerStep 80:4B27
; WHAT IT DOES: The spawner: while the scroll is below $200, every other frame it counts down, and at zero it puts a new world
; object in the first free pair of slots from 4 (frame $15 in the odd one, at the spawner's world place); from $200 on it
; counts down to 1 and holds there.
; HOW: zFrameTick's bit 0 by an LSR; the slot loop with X pushed and pulled; OldCardClearObject twice.
; Entry: X the spawner. Exit: by arm: A, N, Z and C; X 3 on the loop's arms. Y and V kept.
SpawnerStep:
.a8
.i8
    lda ScrollX+1
    cmp #$02
    bcs SpawnerStep_at0
    lda <zFrameTick
    lsr a
    bcc SpawnerStep_at1
    dec OBJ_WORK_K,x
    bne SpawnerStep_at1
    phx
    ldx #$04
SpawnerStep_at3:
    lda OBJ_FRAME+1,x
    beq SpawnerStep_at2
    inx
    inx
    cpx #$14
    bne SpawnerStep_at3
SpawnerStep_at4:
    plx
SpawnerStep_at1:
    rts
SpawnerStep_at0:
    lda OBJ_WORK_K,x
    cmp #$01
    beq SpawnerStep_at1
    dec OBJ_WORK_K,x
    rts
SpawnerStep_at2:
    jsr OldCardClearObject
    inx
    jsr OldCardClearObject
    lda OBJ_WORK_F+3
    sta OBJ_WORK_F,x
    lda OBJ_WORK_G+3
    sta OBJ_WORK_G,x
    lda OBJ_WORK_I+3
    sta OBJ_WORK_I,x
    lda OBJ_WORK_J+3
    sta OBJ_WORK_J,x
    lda #$15
    sta OBJ_FRAME,x
    jmp SpawnerStep_at4

; @original ApplyWorldVelocity 80:4B7A
; WHAT IT DOES: Moves a world object by its velocity on both axes: X into WORK_E, WORK_F and WORK_G, Y into WORK_H, WORK_I and
; WORK_J.
; HOW: As ApplyVelocity (16-bit: the position word WORK_G:WORK_F put together with xba, the velocity's whole part sign extended and the
; fraction's carry added in one 16-bit add, stored back by byte, A the high byte left by the last xba), on the world columns; Y is the slot doubled
; for the speed words (SLOT2, YKEEP). Clobbers zTemp10-11.
; Entry: X object. Exit: A the Y position's high byte, N, Z, C and V from its add. X and Y kept. Clobbers zTemp10.
ApplyWorldVelocity:
.a8
.i8
    SLOT2
    WORLD_AXIS2 OBJ_VX, OBJ_WORK_E, OBJ_WORK_F, OBJ_WORK_G
    WORLD_AXIS2 OBJ_VY, OBJ_WORK_H, OBJ_WORK_I, OBJ_WORK_J
    YKEEP
    rts

; @original ApplyWorldVelocityX 80:4BC3
; WHAT IT DOES: Moves a world object along X by its X velocity.
; HOW: The head of ApplyWorldVelocity, as its own entry that returns.
; Entry: X object. Exit: A the X position's high byte, N, Z, C and V from its add. X and Y kept. Clobbers zTemp10-11.
ApplyWorldVelocityX:
.a8
.i8
    SLOT2
    WORLD_AXIS2 OBJ_VX, OBJ_WORK_E, OBJ_WORK_F, OBJ_WORK_G
    YKEEP
    rts

; @original CheckPlayerHits 80:4BE8
; WHAT IT DOES: The touches of the player with the walking world objects (odd slots 5 to $13, on screen, state 0 or 1): one
; within $20 in Y and $12 in X hurts the player (OBJ_HITBOX_ON of object 0: 1 from the right, 3 from the left). Then, when the
; player's frame is the whip's ($0B), the whip's point ($30 ahead of the player, $D0 behind when facing left, if it is on the
; screen) hits each such object within 8 in Y and $24 in X (OBJ_HITBOX_ON of the object: 1 when it is right of the player,
; 3 when left).
; HOW: The player's place in zTemp00-01, zTemp08 the side; two loops over the slots.
; Entry: nothing. Exit: by arm: A, N, Z, C; Y 2 and V where the arm set them; X $15 after a loop.
CheckPlayerHits:
.a8
.i8
    lda OBJ_X
    sta <zTemp00
    lda OBJ_Y
    sta <zTemp01
    stz OBJ_HITBOX_ON
    ldx #$05
CheckPlayerHits_at3:
    LDW OBJ_X, 1
    bne CheckPlayerHits_at0
    lda OBJ_WORK_D,x
    cmp #$02
    bcs CheckPlayerHits_at0
    LDW OBJ_Y, 0
    sec
    sbc <zTemp01
    bcs CheckPlayerHits_at1
    eor #$FF
    inc a
CheckPlayerHits_at1:
    cmp #$20
    bcs CheckPlayerHits_at0
    stz <zTemp08
    LDW OBJ_X, 0
    sec
    sbc <zTemp00
    bcs CheckPlayerHits_at2
    eor #$FF
    inc a
    ldy #$02
    sty <zTemp08
CheckPlayerHits_at2:
    cmp #$12
    bcs CheckPlayerHits_at0
    lda <zTemp08
    inc a
    sta OBJ_HITBOX_ON
CheckPlayerHits_at0:
    inx
    inx
    cpx #$15
    bne CheckPlayerHits_at3
    lda OBJ_FRAME
    cmp #$0B
    bne CheckPlayerHits_at4
    lda OBJ_FACING_LEFT
    beq CheckPlayerHits_at5
    lda #$D0
    clc
    adc <zTemp00
    sta <zTemp00
    bcs CheckPlayerHits_at6
CheckPlayerHits_at4:
    rts
CheckPlayerHits_at5:
    lda #$30
    clc
    adc <zTemp00
    sta <zTemp00
    bcs CheckPlayerHits_at4
CheckPlayerHits_at6:
    ldx #$05
CheckPlayerHits_at11:
    stz OBJ_HITBOX_ON,x
    LDW OBJ_X, 1
    bne CheckPlayerHits_at7
    lda OBJ_WORK_D,x
    cmp #$02
    bcs CheckPlayerHits_at7
    LDW OBJ_Y, 0
    sec
    sbc <zTemp01
    bcs CheckPlayerHits_at8
    eor #$FF
    inc a
CheckPlayerHits_at8:
    cmp #$08
    bcs CheckPlayerHits_at7
    LDW OBJ_X, 0
    sec
    sbc <zTemp00
    bcs CheckPlayerHits_at9
    eor #$FF
    inc a
CheckPlayerHits_at9:
    cmp #$24
    bcs CheckPlayerHits_at7
    stz <zTemp08
    LDW OBJ_X, 0
    sec
    sbc OBJ_X
    bcs CheckPlayerHits_at10
    ldy #$02
    sty <zTemp08
CheckPlayerHits_at10:
    lda <zTemp08
    inc a
    sta OBJ_HITBOX_ON,x
CheckPlayerHits_at7:
    inx
    inx
    cpx #$15
    bne CheckPlayerHits_at11
    rts
