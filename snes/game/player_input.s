; Richter's pad and animation helpers: asm/rondo/object/player_input.s converted for the SA-1.
;
; The conventions of every converted routine (snes/game/):
;   - 8-bit A, X and Y at entry and exit (M and X set); the direct page at $3000 (internal RAM, where the
;     original's zero page lives, snes/game/state.map); the data bank $00. A routine that widens a
;     register puts it back. B, the accumulator's high byte, has no counterpart in the original and is
;     not kept.
;   - State is reached through snes/game/state.map's names (build/snes/logic/gen/state.inc); a direct-page
;     name is written <name, its offset from $3000.
;   - Tables come from the disc at build time (tools/snes/logic/gamedata.py); pointers into them are the
;     SNES's own addresses.
;   - Each routine carries the original's name and its @run address, and lists what its proof compares
;     (tools/snes/logic/prove.py reads the @proof lines): by default every byte of state, and A, X, Y and
;     the N, V, Z and C flags at exit. "@proof pointer W LABEL": the word at W is compared through the
;     table's address translation (build/snes/logic/gen/pointers.json). "@proof free REG...": not compared,
;     with the reason given.
;   - A call to a routine not converted is a name from snes/game/pending.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RichterReadPad, RichterClearPadOverrides, RichterAnimationWait, RichterAnimationRunning
.export RichterAnimationTick, RichterSetAnimation, RichterAnimationPoint, RichterCheckTurnWindow
.export RichterFaceByPad, RichterNoteItemPress, RichterCheckItemHearts, RichterTryItemCrash
.export RichterUseItem, RichterUseItemPaid, RichterUseItemPaid_at0
.export RichterLatchButtons, RichterLatchBits, RichterUseItemOrUpPress, RichterUseThrownItem
.export RichterUseItemSix, RichterUseItemSeven, RichterFindItemOut, RichterUseItemEight
.export MariaReadPad, MariaPadSequence, MariaClearPadOverrides, MariaAnimationWait
.export MariaAnimationRunning, MariaAnimationTick, MariaSetAnimation, MariaNoteItemPress
.export MariaAnimationPoint, MariaCheckTurnWindow, MariaCheckItemHearts, MariaItemUseAll
.export MariaUseItem, MariaFindLiveObject, MariaTryItemCrash
.import VecClearObject, VecStartListChannelKind2, VecStartScriptSlotKind1
.import RichterAnimationLists, RichterTurnStates, RichterItemCosts, RichterItemCrashLists
.import RichterItemCrashScripts, RichterItemUseCosts

.export MariaUseItem_p1C
.segment "CODE"
.a8
.i8

; @original RichterReadPad 6D:B611
; WHAT IT DOES: Reads the pad for the frame: what is held, and what is newly pressed. Bit 0 counts as
; pressed only when held for three frames after being up, which steadies it.
; HOW: The last four frames of the pad are kept in PadHistory, moved on one place a frame (the two older
; places as one word); the pad is the byte the S-CPU hands over each frame (PadFromCpu, the original's
; BiosPadState).
; Entry: nothing. Exit: A the new presses, N and Z from them. X, Y, C and V kept. Clobbers zTemp00.
RichterReadPad:
.a8
.i8
    lda <zPadHeld
    sta <zPadPrevious
    rep #$20
.a16
    lda PadHistory+1            ; places 1 and 2 to 2 and 3
    sta PadHistory+2
    sep #$20
.a8
    lda PadHistory
    sta PadHistory+1
    lda PadFromCpu
    sta PadHistory
    sta <zPadHeld
    eor PadHistory+3
    and PadHistory+2
    and PadHistory+1
    and PadHistory
    and #$01
    sta <zTemp00
    lda <zPadHeld
    eor <zPadPrevious
    and <zPadHeld
    and #$FE
    ora <zTemp00
    sta <zPadPressed
    rts

; @original RichterClearPadOverrides 6D:B64C
; WHAT IT DOES: Clears the four bytes that force the pad.
; HOW: Two word stores, the flags kept by PHP and PLP.
; Entry: nothing. Exit: all registers and flags kept.
RichterClearPadOverrides:
.a8
.i8
    php
    rep #$20
.a16
    stz PadOverrides
    stz PadOverrides+2
    plp
.a8
    rts

; @original RichterAnimationWait 6D:B659
; WHAT IT DOES: Steps the animation and, unless it has ended, returns to its caller's caller, so the
; caller's own work waits for the end.
; HOW: RichterAnimationRunning; two pulls drop the caller's return address (its JSR's two bytes).
; Entry: nothing. Exit, ended: as RichterAnimationRunning. Otherwise the caller's return address is gone and
; its caller goes on at once.
; @proof pointer zTemp00 RichterAnimationData
; @proof free-dropped A N Z: the original leaves the high byte of the dropped return address in A, an
; address inside the caller; it is an address of the original's memory, which the port does not have.
RichterAnimationWait:
.a8
.i8
    jsr RichterAnimationRunning
    beq @ended
    pla
    pla
@ended:
    rts

; @original RichterAnimationRunning 6D:B660
; WHAT IT DOES: Steps the animation; a caller looks at whether it has ended.
; HOW: RichterAnimationTick, then the timer against $FF.
; Entry: nothing. Exit: A the timer, N, Z and C from comparing it with $FF. Y as the tick. X and V kept.
; Clobbers zTemp00-01.
; @proof pointer zTemp00 RichterAnimationData
RichterAnimationRunning:
.a8
.i8
    jsr RichterAnimationTick
    lda OBJ_HURT_TIMER
    cmp #$FF
    rts

; @original RichterAnimationTick 6D:B669
; WHAT IT DOES: Counts down the frame on show; at zero moves to the next step of the list. A timer of $FF
; means the animation has stopped.
; HOW: The timer in OBJ_HURT_TIMER, the step in OBJ_ANIMATION_AT, the frame shown in OBJ_FRAME (slot 0's).
; Entry: nothing. Exit: A the frame or $FF; Y twice the step, plus one with a frame; C and N, Z from what
; was read. X and V kept. Clobbers zTemp00-01.
; @proof pointer zTemp00 RichterAnimationData
RichterAnimationTick:
.a8
.i8
    lda OBJ_HURT_TIMER
    cmp #$FF
    bne @running
    rts
@running:
    dec OBJ_HURT_TIMER
    bne SetAnimationSameStep
    inc OBJ_ANIMATION_AT
    bra SetAnimationRead

; @original RichterSetAnimation 6D:B67B
; WHAT IT DOES: Starts an animation from its first step.
; HOW: The animation into OBJ_ANIMATION, step zero, and its first entry read: its time into OBJ_HURT_TIMER
; ($FF: stopped there; $FE: back to the first step) and its frame into OBJ_FRAME.
; Entry: A animation. Exit: as RichterAnimationTick. Clobbers zTemp00-01.
; @proof pointer zTemp00 RichterAnimationData
RichterSetAnimation:
.a8
.i8
    sta OBJ_ANIMATION
SetAnimationFirst:
    stz OBJ_ANIMATION_AT
SetAnimationRead:
    jsr RichterAnimationPoint
    lda (<zTemp00),y
    sta OBJ_HURT_TIMER
    cmp #$FF
    bne @not_end
    rts
@not_end:
    cmp #$FE
    beq SetAnimationFirst
    bra SetAnimationFrame
SetAnimationSameStep:
    jsr RichterAnimationPoint
SetAnimationFrame:
    iny
    lda (<zTemp00),y
    sta OBJ_FRAME
    rts

; @original RichterAnimationPoint 6D:B69C
; WHAT IT DOES: Points zTemp00-01 at the list of the animation in play and gives Y twice the step in play.
; HOW: OBJ_ANIMATION doubled indexes RichterAnimationLists (the lists' SNES addresses); the step in
; OBJ_ANIMATION_AT doubled.
; Entry: nothing. Exit: A and Y twice the step, N and Z from it, C the step's bit 7. X and V kept.
; @proof pointer zTemp00 RichterAnimationData
RichterAnimationPoint:
.a8
.i8
    lda OBJ_ANIMATION
    asl a
    tay
    rep #$20
.a16
    lda RichterAnimationLists,y
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_ANIMATION_AT
    asl a
    tay
    rts

; @original RichterCheckTurnWindow 6D:B704
; WHAT IT DOES: Says whether the state in play lets him turn at the screen's middle: a table by state, in
; the first step only, and only on the side of the middle he faces away from.
; HOW: PlayerDoorReady is the answer; the side is bit 7 of his X's low byte.
; Entry: nothing. Exit: A the last read, N and Z from it; X the state if it went that far. Y, C and V kept.
RichterCheckTurnWindow:
.a8
.i8
    stz PlayerDoorReady
    lda OBJ_SUBSTATE
    beq @first_step
    rts
@first_step:
    ldx OBJ_STATE
    lda RichterTurnStates,x
    sta PlayerDoorReady
    lda OBJ_FACING_LEFT
    bne @left
    lda OBJ_X                   ; the low byte of his X
    bmi @done
    stz PlayerDoorReady
    rts
@left:
    lda OBJ_X
    bpl @done
    stz PlayerDoorReady
@done:
    rts

; @original RichterFaceByPad 6D:B7CA
; WHAT IT DOES: Turns him to face the way the pad holds, left or right; with neither, as he is.
; HOW: Bits 7 and 5 of zPadHeld, and facing in OBJ_FACING_LEFT: 0 for right, 1 for left.
; Entry: nothing. Exit: A the bits looked at last; N and Z from them, or from the facing when it turns
; left. X, Y, C and V kept.
RichterFaceByPad:
.a8
.i8
    lda <zPadHeld
    and #$A0
    bne @held
    rts
@held:
    stz OBJ_FACING_LEFT
    and #$20
    beq @left
    rts
@left:
    inc OBJ_FACING_LEFT
    rts

; @original RichterNoteItemPress 6D:B7DD
; WHAT IT DOES: Notes that the item button was pressed this frame.
; HOW: Bit 2 of zPadPressed sets PadForcedPress to 4. The original's TST #$04 is BIT with 4 in A (Z from
; bit 2, N and V from bits 7 and 6); A is kept in B meanwhile and given back with the flags kept.
; Entry: nothing. Exit: V bit 6 of the presses, X, Y and C kept; pressed, A 4, N and Z from it (the
; original's comment says N is bit 7 of the presses: its LDA #$04 sets N from 4); not pressed, Z set, N bit
; 7 of the presses, A kept.
RichterNoteItemPress:
.a8
.i8
    xba
    lda #$04
    bit <zPadPressed
    bne @pressed
    php
    xba
    plp
    rts
@pressed:
    lda #$04                    ; as the original's LDA: N and Z from 4, V still bit 6
    sta PadForcedPress
    rts

; @original RichterCheckItemHearts 6D:B7E9
; WHAT IT DOES: Says whether he has the hearts the item in hand costs.
; HOW: zField94 (hearts, BCD) against RichterItemCosts by item (zField93); RichterItemReady is $0F if so,
; else 0.
; Entry: nothing. Exit: X the item; A the hearts, N, Z and C from the compare, or A $0F. Y and V kept.
RichterCheckItemHearts:
.a8
.i8
    stz RichterItemReady
    ldx <zField93
    lda <zField94
    cmp RichterItemCosts,x
    bcs @enough
    rts
@enough:
    lda #$0F
    sta RichterItemReady
    rts

; @original RichterTryItemCrash 6D:B7FC
; WHAT IT DOES: The item crash: on a press of the item button with no item of his out, clears the item
; slots and, if he has the hearts the crash costs, starts its sound and its script and pays the hearts.
; Says whether it started; when it does not, the forced press is dropped.
; HOW: Bit 2 of zPadPressed (the original's TST, as RichterNoteItemPress); OBJ_KIND of slots 3 to 15 all
; empty; RichterItemCosts in BCD, then RichterItemCrashLists and RichterItemCrashScripts by item, 0 for
; none, on channel and slot 6.
; Entry: nothing. Exit: V bit 6 of the presses. Started: C set, A the hearts left, N and Z from them, X the
; item, Y the script if one started. Not started, C clear and: no press, N bit 7 of the presses, Z set, A,
; X, Y kept; an item out, A its OBJ_KIND, N and Z from it, X its slot; too few hearts, A the hearts, N and Z
; from comparing them with the cost, X the item. Y kept.
RichterTryItemCrash:
.a8
.i8
    xba
    lda #$04
    bit <zPadPressed
    bne @pressed
    php
    xba
    plp
    bra @not_started
@pressed:
    ldx #$03
@scan:
    lda OBJ_KIND,x
    bne @not_started
    inx
    cpx #$10
    bne @scan
    dex
@clear:
    CALL VecClearObject
    dex
    cpx #$02
    bne @clear
    ldx <zField93
    lda <zField94
    cmp RichterItemCosts,x
    bcs @start
@not_started:
    stz PadForcedPress
    clc
    rts
@start:
    ldx <zField93
    lda RichterItemCrashLists,x
    beq @no_list
    ldx #$06
    CALL VecStartListChannelKind2
@no_list:
    stz PlayerItemFirstUse
    ldx <zField93
    lda RichterItemCrashScripts,x
    beq @no_script
    ldx #$06
    CALL VecStartScriptSlotKind1
@no_script:
    ldx <zField93
    lda <zField94
    sed
    sec
    sbc RichterItemCosts,x
    cld
    sta <zField94
    sec
    rts

; @original RichterUseItem 6D:B929
; WHAT IT DOES: Using the item in hand: on the use press with the use direction held and the hearts the
; item costs, goes to the item's own handler, which throws it or not. Says whether to attack, and with what
; in PlayerAttackKind: 0 the whip, or the item's attack.
; HOW: Bit 1 of zPadPressed (the original's BBS1, which changes no register or flag: A and the flags are
; kept in B and on the stack while it is tested), bit 4 of zPadHeld, then RichterUseItemPaid.
; Entry: nothing. Exit: no press, C clear and all else kept. Otherwise C set, V and Y kept except as a
; handler leaves Y, and: not held, A 0, N and Z from it; too few hearts, A the hearts, X the item, N and Z
; from comparing them; items 0 and 1, A and X twice the item, N and Z from it; as the handler otherwise.
RichterUseItem:
.a8
.i8
    php
    xba
    lda <zPadPressed
    and #$02
    bne @pressed
    xba
    plp
    clc
    rts
@pressed:
    pla                         ; the flags pushed above
    lda <zPadHeld
    and #$10
    beq RichterUseItemPaid_at0
    ; runs on into RichterUseItemPaid

; @original RichterUseItemPaid 6D:B934
; WHAT IT DOES: RichterUseItem from the hearts on: with the hearts the item costs, goes to the item's own
; handler, which throws it or not; too few, no attack.
; HOW: RichterItemUseCosts by item, then the jump through RichterItemUseHandlers: items 0 and 1 attack with
; the whip (RichterUseItemPaid_at0).
; Entry: nothing. Exit: as RichterUseItem past its presses.
RichterUseItemPaid:
.a8
.i8
    ldx <zField93
    lda <zField94
    cmp RichterItemUseCosts,x
    bcs UseItemPaidJump
RichterUseItemPaid_at0:
    stz PlayerAttackKind
    sec
    rts
UseItemPaidJump:
    lda <zField93
    asl a
    tax
    jmp (RichterItemUseHandlers,x)

; The item use handlers by item, as the disc's table at $B949 holds them (tools/snes/logic/gamedata.py
; checks the disc's words are these routines' addresses).
RichterItemUseHandlers:
    .addr RichterUseItemPaid_at0, RichterUseItemPaid_at0
    .addr NEAR_RichterUseThrownItem, NEAR_RichterUseThrownItem, NEAR_RichterUseThrownItem, NEAR_RichterUseThrownItem
    .addr NEAR_RichterUseItemSix, NEAR_RichterUseItemSeven, NEAR_RichterUseItemEight

; @original RichterLatchButtons 6D:B909
; WHAT IT DOES: Keeps the jump and attack presses until a state acts on them.
; HOW: Bits 1 and 0 of zPadPressed ORed into RichterButtonsLatched. Converted instruction for instruction.
; Entry: nothing. Exit: A what is latched, N and Z from it. X, Y, C and V kept.
RichterLatchButtons:
.a8
.i8
    lda <zPadPressed
    and #$02
    jsr RichterLatchBits
    lda <zPadPressed
    and #$01

; @original RichterLatchBits 6D:B913
; WHAT IT DOES: Adds the buttons in A to the ones latched in PadForcedPressB.
; HOW: ORA of the byte, STA back. Converted instruction for instruction.
; Entry: A the buttons. Exit: A the latched byte, N and Z from it. X, Y, C and V kept.
RichterLatchBits:
.a8
.i8
    ora PadForcedPressB
    sta PadForcedPressB
    rts

; @original RichterUseItemOrUpPress 6D:B91A
; WHAT IT DOES: The item's use as RichterUseItem makes it; or, with no new press of the use button, the use button held and
; up newly pressed use it all the same (RichterUseItemPaid).
; HOW: RichterUseItem; BBR of bit 1 of zPadHeld, TST of bit 4 of zPadPressed; the CLC and RTS where neither is
; RichterUseItem's own ($B92C); a branch to RichterUseItemPaid. RichterUseItem is the routine above; the original's branches
; to its CLC and RTS (RichterUseItem_at0) are to a CLC and RTS of this routine; the jump to RichterUseItemPaid is a JMP (the
; routine is far above).
; Entry: nothing. Exit: used, as RichterUseItem. Neither, C clear: held, Z set, N and V bits 7 and 6 of zPadPressed; the
; rest as RichterUseItem left them.
RichterUseItemOrUpPress:
.a8
.i8
    jsr RichterUseItem
    bcc @at0
    rts
@at0:
    BBR_KEEP 1, zPadHeld, RichterUseItemOrUpPressClear
    TST_KEEP $10, zPadPressed
    beq RichterUseItemOrUpPressClear
    jmp RichterUseItemPaid
RichterUseItemOrUpPressClear:
    clc
    rts

; @original RichterUseThrownItem 6D:B95B
; WHAT IT DOES: Items 2 to 5, which can be thrown up to three at a time: the first throw of a use starts the item's sound
; and script, unless one is out already; a second or third throw needs more hearts, and a fourth is refused. Then the item's
; attack, and its hearts paid.
; HOW: PlayerItemFirstUse marks the first throw. The items fly in slots 5, 8 and 11; with one out the hearts must reach
; RichterItemSecondCosts, with two RichterItemThirdCosts. Converted instruction for instruction. Routines of other files are
; CALLed.
; Entry: X twice the item. Exit: as RichterUseItem.
RichterUseThrownItem:
.a8
.i8
    lda PlayerItemFirstUse
    beq RichterUseThrownItem_at0
    jsr RichterFindItemOut
    bne RichterUseItemPaid_at0
    ldx <zField93
    lda RichterItemUseLists,x
    ldx #$06
    CALL VecStartListChannelKind2
    stz PlayerItemFirstUse
    ldx <zField93
    lda RichterItemUseScripts,x
    ldx #$06
    CALL VecStartScriptSlotKind1
RichterUseThrownItem_at0:
    ldx <zField93
    lda OBJ_KIND+5
    beq RichterUseThrownItem_at1
    ldx <zField93
    lda <zField94
    cmp RichterItemSecondCosts,x
    bcs @r40
    jmp RichterUseItemPaid_at0
@r40:
    lda OBJ_KIND+8
    beq RichterUseThrownItem_at1
    lda <zField94
    cmp RichterItemThirdCosts,x
    bcs @r30
    jmp RichterUseItemPaid_at0
@r30:
    lda OBJ_KIND+11
    beq @r20
    jmp RichterUseItemPaid_at0
@r20:
RichterUseThrownItem_at1:
    ldx <zField93
    lda RichterItemAttacks,x
    sta PlayerAttackKind
    lda <zField94
    sed
    sec
    sbc RichterItemUseCosts,x
    cld
    sta <zField94
    sec
    rts

; @original RichterUseItemSix 6D:B9B1
; WHAT IT DOES: Item 6: only with no item out; the first use starts sound list $54 and script 7. Then the item's attack, and
; its hearts paid.
; HOW: RichterFindItemOut; PlayerItemFirstUse marks the first use. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: X twice the item. Exit: as RichterUseItem.
RichterUseItemSix:
.a8
.i8
    jsr RichterFindItemOut
    beq @r10
    jmp RichterUseItemPaid_at0
@r10:
    lda PlayerItemFirstUse
    beq RichterUseItemSix_at0
    lda #$54
    ldx #$06
    CALL VecStartListChannelKind2
    lda #$07
    ldx #$06
    CALL VecStartScriptSlotKind1
    stz PlayerItemFirstUse
RichterUseItemSix_at0:
    bra RichterUseThrownItem_at1

; @original RichterUseItemSeven 6D:B9CD
; WHAT IT DOES: Item 7: used while one of slots 5, 8 and 11 is free; then the item's attack, and its hearts paid. With all
; three taken, the whip.
; HOW: OBJ_KIND of each slot in turn. Converted instruction for instruction.
; Entry: X twice the item. Exit: as RichterUseItem.
RichterUseItemSeven:
.a8
.i8
    lda OBJ_KIND+5
    beq RichterUseThrownItem_at1
    lda OBJ_KIND+8
    beq RichterUseThrownItem_at1
    lda OBJ_KIND+11
    beq RichterUseThrownItem_at1
    jmp RichterUseItemPaid_at0

; @original RichterFindItemOut 6D:B9DF
; WHAT IT DOES: Finds the first of slots 5 to 15 with an object in it.
; HOW: OBJ_KIND of each. Converted instruction for instruction.
; Entry: nothing. Exit: Y the slot, or $10; A its OBJ_KIND, or 0. Found: N and Z from A, C kept if it was slot 5, else
; clear. None: Z and C set, N clear. X and V kept.
RichterFindItemOut:
.a8
.i8
    ldy #$05
@at1:
    lda OBJ_KIND,y
    bne @at0
    iny
    cpy #$10
    bne @at1
@at0:
    rts

; @original RichterUseItemEight 6D:B9EC
; WHAT IT DOES: Item 8: only with no item out; the first use starts sound list $53 and script $15. Then the item's attack,
; and its hearts paid.
; HOW: RichterFindItemOut; PlayerItemFirstUse marks the first use. Converted instruction for instruction. Routines of other
; files are CALLed.
; Entry: X twice the item. Exit: as RichterUseItem.
RichterUseItemEight:
.a8
.i8
    jsr RichterFindItemOut
    beq @at0
    jmp RichterUseItemPaid_at0
@at0:
    lda PlayerItemFirstUse
    beq RichterUseItemSix_at0
    lda #$53
    ldx #$06
    CALL VecStartListChannelKind2
    lda #$15
    ldx #$06
    CALL VecStartScriptSlotKind1
    stz PlayerItemFirstUse
    bra RichterUseThrownItem_at1

; @original MariaReadPad 6D:B924
; WHAT IT DOES: Reads the pad for the frame: what is held, and what is newly pressed.
; HOW: The last frame's zPadHeld into zPadPrevious, BiosPadState into zPadHeld, the bits newly set into zPadPressed.
; Converted instruction for instruction.
; Entry: nothing. Exit: A the presses, N and Z from them. X, Y, C and V kept.
MariaReadPad:
.a8
.i8
    lda <zPadHeld
    sta <zPadPrevious
    lda BiosPadState
    sta <zPadHeld
    eor <zPadPrevious
    and <zPadHeld
    sta <zPadPressed
    rts

; @original MariaPadSequence 6D:B934
; WHAT IT DOES: Follows a sequence of directions on her pad: each must come within ten frames of the last, in the order her
; table at $B96B gives for the way she faces; the third sets the done flag.
; HOW: A timer, the step and the done flag, three bytes after PlayerHeldCount; the table by twice the step plus her facing;
; a timer run out clears the step and the flag. Converted instruction for instruction.
; Entry: nothing. Exit: timer out or a step made, A $0A, N and Z from it; no direction, A 0, Z set; a direction not the
; next, A the directions, N, Z and C from comparing them. X the table index unless the timer was out; C from the index's
; add, or from comparing the step with 3; V from the index's add. Y kept.
MariaPadSequence:
.a8
.i8
    lda PlayerHeldCount+3
    beq @at2
    dec PlayerHeldCount+3
    lda PlayerHeldCount+2
    asl a
    clc
    adc OBJ_FACING_LEFT
    tax
    lda <zPadHeld
    and #$F0
    beq @at0
    cmp MariaPadSequenceDirections,x
    bne @at0
    inc PlayerHeldCount+2
    lda PlayerHeldCount+2
    cmp #$03
    bne @at1
    inc PlayerHeldCount+4
    bra @at1
@at2:
    stz PlayerHeldCount+2
    stz PlayerHeldCount+4
@at1:
    lda #$0A
    sta PlayerHeldCount+3
@at0:
    rts

; @original MariaClearPadOverrides 6D:B973
; WHAT IT DOES: RichterClearPadOverrides in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterClearPadOverrides's body. Converted instruction for instruction.
; Entry, exit: as RichterClearPadOverrides.
MariaClearPadOverrides:
.a8
.i8
    stz PadOverrides
    stz PadOverrides+1
    stz PadOverrides+2
    stz PadOverrides+3
    rts

; @original MariaAnimationWait 6D:B980
; WHAT IT DOES: RichterAnimationWait in Maria's player overlay (01DD), the same instructions.
; HOW: RichterAnimationWait's body with her layout (MariaAnimationRunning at $B987). Converted instruction for instruction.
; Entry, exit: as RichterAnimationWait.
MariaAnimationWait:
.a8
.i8
    jsr MariaAnimationRunning
    beq @at0
    pla
    pla
@at0:
    rts

; @original MariaAnimationRunning 6D:B987
; WHAT IT DOES: RichterAnimationRunning in Maria's player overlay (01DD).
; HOW: The same instructions with her tick, MariaAnimationTick at $B990. Converted instruction for instruction.
; Entry, exit: as RichterAnimationRunning.
MariaAnimationRunning:
.a8
.i8
    jsr MariaAnimationTick
    lda OBJ_HURT_TIMER
    cmp #$FF
    rts

; @original MariaAnimationTick 6D:B990
; WHAT IT DOES: RichterAnimationTick in Maria's player overlay (01DD), the same bytes.
; HOW: RichterAnimationTick's body with her layout: its calls go to MariaAnimationPoint at $B9C3. Converted instruction for
; instruction.
; Entry, exit: as RichterAnimationTick.
MariaAnimationTick:
.a8
.i8
    lda OBJ_HURT_TIMER
    cmp #$FF
    bne @at0
    rts
@at0:
    dec OBJ_HURT_TIMER
    bne MariaSetAnimation_at3
    inc OBJ_SCROLL_BAND
    bra MariaSetAnimation_at2

; @original MariaSetAnimation 6D:B9A2
; WHAT IT DOES: RichterSetAnimation in Maria's player overlay (01DD), the same bytes.
; HOW: RichterSetAnimation's body with her layout: its calls go to MariaAnimationPoint at $B9C3. Converted instruction for
; instruction.
; Entry, exit: as RichterSetAnimation.
MariaSetAnimation:
.a8
.i8
    sta OBJ_WORK_A
MariaSetAnimation_at4:
    stz OBJ_SCROLL_BAND
MariaSetAnimation_at2:
    jsr MariaAnimationPoint
    lda (<zTemp00),y
    sta OBJ_HURT_TIMER
    cmp #$FF
    bne MariaSetAnimation_at0
    rts
MariaSetAnimation_at0:
    cmp #$FE
    beq MariaSetAnimation_at4
    bra MariaSetAnimation_at1
MariaSetAnimation_at3:
    jsr MariaAnimationPoint
MariaSetAnimation_at1:
    iny
    lda (<zTemp00),y
    sta OBJ_FRAME
    rts

; @original MariaNoteItemPress 6D:BB06
; WHAT IT DOES: RichterNoteItemPress in Maria's player overlay (01DD), the same instructions at her address.
; HOW: RichterNoteItemPress's body. Converted instruction for instruction.
; Entry, exit: as RichterNoteItemPress.
MariaNoteItemPress:
.a8
.i8
    TST_KEEP $04, zPadPressed
    bne @at0
    rts
@at0:
    lda #$04
    sta PadForcedPress
    rts

; @original MariaAnimationPoint 6D:B9C3
; WHAT IT DOES: RichterAnimationPoint in Maria's player overlay (01DD).
; HOW: The same instructions with her table of animation lists at $BF3D, $322 above his. Converted instruction for
; instruction.
; Entry, exit: as RichterAnimationPoint.
MariaAnimationPoint:
.a8
.i8
    lda OBJ_WORK_A
    asl a
    tay
    rep #$20
    .a16
    lda MariaAnimationLists,y
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_SCROLL_BAND
    asl a
    tay
    rts

; @original MariaCheckTurnWindow 6D:BA2B
; WHAT IT DOES: RichterCheckTurnWindow in Maria's player overlay (01DD).
; HOW: The same instructions with her table of turn states at $BA54, $327 above his. Converted instruction for instruction.
; Entry, exit: as RichterCheckTurnWindow.
MariaCheckTurnWindow:
.a8
.i8
    stz PlayerDoorReady
    lda OBJ_SUBSTATE
    beq @at0
    rts
@at0:
    ldx OBJ_STATE
    lda MariaTurnStates,x
    sta PlayerDoorReady
    lda OBJ_FACING_LEFT
    bne @at1
    lda OBJ_X
    bmi @at2
    stz PlayerDoorReady
    rts
@at1:
    lda OBJ_X
    bpl @at2
    stz PlayerDoorReady
@at2:
    rts

; @original MariaCheckItemHearts 6D:BB12
; WHAT IT DOES: RichterCheckItemHearts in Maria's player overlay (01DD).
; HOW: The same instructions with her table of item costs at $BD4A, $4FD above his. Converted instruction for instruction.
; Entry, exit: as RichterCheckItemHearts.
MariaCheckItemHearts:
.a8
.i8
    stz RichterItemReady
    ldx <zField93
    lda <zField94
    cmp MariaItemCosts,x
    bcs @at0
    rts
@at0:
    lda #$0F
    sta RichterItemReady
    rts

; @original MariaItemUseAll 6D:BC3A
; WHAT IT DOES: The end of MariaUseItem when her sequence is done: PlayerAttackKind $FF, then the item delay.
; HOW: A jump into MariaUseItem's end. Converted instruction for instruction.
; Entry: nothing. Exit: A $10, N and Z from it, C set. X, Y and V kept.
MariaItemUseAll:
.a8
.i8
    lda #$FF
    sta PlayerAttackKind
    jmp MariaUseItem_at8

; @original MariaUseItem 6D:BC42
; WHAT IT DOES: Her attack button: unless the delay in OBJ_EVENT_ID runs, on a press of button II says she attacks (C set)
; and starts the delay. With down held and the hearts her table at $BCDE asks, an item of 2 and up is thrown: its list and
; script start once (PlayerItemFirstUse) unless an object is alive in slots 5 to 14, it waits for slot 5, and slot 8 past
; the second cost at $BCD5, and the hearts are paid; PlayerAttackKind then says the item is in use. In states below 5 with
; her pad sequence done, PlayerAttackKind is $FF.
; HOW: Bit 1 of zPadPressed, bit 4 of zPadHeld, zField93 the item, zField94 the hearts in BCD; MariaFindLiveObject; the list
; on channel 6 and the script in slot 6. Converted instruction for instruction. Routines of other files are CALLed.
; one of her items or finished a sequence. Entry: nothing. Exit: the delay runs, A the delay, N and Z from it, C clear; no
; press, A 0, Z set, C clear; otherwise A $10, N and Z from it, C set, X the item once it was read, Y as the throw's last
; call left it. V kept.
MariaUseItem:
.a8
.i8
    lda OBJ_EVENT_ID
    bne MariaUseItem_at0
    BBS_KEEP 1, zPadPressed, MariaUseItem_at1
MariaUseItem_at0:
    clc
    rts
MariaUseItem_at1:
    lda OBJ_STATE
    cmp #$05
    bcs MariaUseItem_at2
    lda PlayerHeldCount+4
    bne MariaItemUseAll
MariaUseItem_at2:
    lda <zPadHeld
    and #$10
    beq MariaUseItem_at3
; @entry MariaUseItem_p1C 6D:BC5E
MariaUseItem_p1C:
.a8
.i8
    ldx <zField93
    lda <zField94
    cmp MariaItemThrowCosts,x
    bcs MariaUseItem_at4
MariaUseItem_at3:
    stz PlayerAttackKind
MariaUseItem_at8:
    lda #$10
    sta OBJ_EVENT_ID
    sec
    rts
MariaUseItem_at4:
    lda <zField93
    cmp #$02
    bcc MariaUseItem_at3
    lda PlayerItemFirstUse
    beq MariaUseItem_at5
    jsr MariaFindLiveObject
    bne MariaUseItem_at3
    ldx <zField93
    lda MariaItemThrowLists,x
    beq MariaUseItem_at6
    ldx #$06
    CALL VecStartListChannelKind2
MariaUseItem_at6:
    stz PlayerItemFirstUse
    ldx <zField93
    lda MariaItemThrowScripts,x
    beq MariaUseItem_at5
    ldx #$06
    CALL VecStartScriptSlotKind1
MariaUseItem_at5:
    ldx <zField93
    lda OBJ_KIND+5
    beq MariaUseItem_at7
    ldx <zField93
    lda <zField94
    cmp MariaItemSecondCosts,x
    bcc MariaUseItem_at3
    lda OBJ_KIND+8
    bne MariaUseItem_at3
MariaUseItem_at7:
    lda #$01
    sta PlayerAttackKind
    lda <zField94
    sed
    sec
    sbc MariaItemThrowCosts,x
    cld
    sta <zField94
    jmp MariaUseItem_at8

; @original MariaFindLiveObject 6D:BCC3
; WHAT IT DOES: Looks for an object alive in slots 5 to 14, other than one of kind $18.
; HOW: OBJ_KIND by Y. Converted instruction for instruction.
; Entry: nothing. Exit: found, Y the slot, A its kind, N, Z and C from comparing it with $18; else Y $0F, A the last kind
; read, Z and C set, N clear. X and V kept.
MariaFindLiveObject:
.a8
.i8
    ldy #$05
@at1:
    lda OBJ_KIND,y
    bne @at0
@at2:
    iny
    cpy #$0F
    bne @at1
    rts
@at0:
    cmp #$18
    beq @at2
    rts

; @original MariaTryItemCrash 6D:BCF9
; WHAT IT DOES: RichterTryItemCrash in Maria's player overlay (01DD): her item slots are 3 to 14, not 3 to 15.
; HOW: RichterTryItemCrash's body with her end of the scan and her tables of costs, lists and scripts at $BD4A, $BD53 and
; $BD5C, $4FD above his. Converted instruction for instruction. Routines of other files are CALLed.
; Entry, exit: as RichterTryItemCrash.
MariaTryItemCrash:
.a8
.i8
    TST_KEEP $04, zPadPressed
    beq @at5
    ldx #$03
@at0:
    lda OBJ_KIND,x
    bne @at5
    inx
    cpx #$0F
    bne @at0
    dex
@at1:
    CALL VecClearObject
    dex
    cpx #$02
    bne @at1
    ldx <zField93
    lda <zField94
    cmp MariaItemCosts,x
    bcs @at2
@at5:
    stz PadForcedPress
    clc
    rts
@at2:
    ldx <zField93
    lda MariaItemCrashLists,x
    beq @at3
    ldx #$06
    CALL VecStartListChannelKind2
@at3:
    stz PlayerItemFirstUse
    ldx <zField93
    lda MariaItemCrashScripts,x
    beq @at4
    ldx #$06
    CALL VecStartScriptSlotKind1
@at4:
    ldx <zField93
    lda <zField94
    sed
    sec
    sbc MariaItemCosts,x
    cld
    sta <zField94
    sec
    rts

; The tables the routines above read (gamegen reads them from the disc: each group is the memory after loading that stage and character).
; @disc load stage 0
; @disc bytes RichterItemThirdCosts 6D:BA0B 9
; @disc bytes RichterItemSecondCosts 6D:BA14 9
; @disc bytes RichterItemUseLists 6D:BA26 9
; @disc bytes RichterItemUseScripts 6D:BA2F 9
; @disc bytes RichterItemAttacks 6D:BA38 9
; Maria's player program is the character 1 load.
; @disc load stage 0 1
; @disc bytes MariaPadSequenceDirections 6D:B96B 8
; @disc bytes MariaTurnStates 6D:BA54 16
; @disc bytes MariaItemSecondCosts 6D:BCD5 9
; @disc bytes MariaItemThrowCosts 6D:BCDE 9
; @disc bytes MariaItemThrowLists 6D:BCE7 9
; @disc bytes MariaItemThrowScripts 6D:BCF0 9
; @disc bytes MariaItemCosts 6D:BD4A 9
; @disc bytes MariaItemCrashLists 6D:BD53 9
; @disc bytes MariaItemCrashScripts 6D:BD5C 9
; Her 48 animation lists: the table of their words, then the lists it points into (two tables, one at each side of the $C000 window, laid end to end).
; @disc ptrs MariaAnimationLists 6D:BF3D 48
; @disc bytes MariaAnimationData 6D:BF9D 99
; @disc bytes MariaAnimationDataC000 6E:C000 424
