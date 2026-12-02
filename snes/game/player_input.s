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

.export RichterReadPad, RichterClearPadOverrides, RichterAnimationWait, RichterAnimationRunning
.export RichterAnimationTick, RichterSetAnimation, RichterAnimationPoint, RichterCheckTurnWindow
.export RichterFaceByPad, RichterNoteItemPress, RichterCheckItemHearts, RichterTryItemCrash
.export RichterUseItem, RichterUseItemPaid, RichterUseItemPaid_at0
.import VecClearObject, VecStartListChannelKind2, VecStartScriptSlotKind1
.import RichterUseThrownItem, RichterUseItemSix, RichterUseItemSeven, RichterUseItemEight
.import RichterAnimationLists, RichterTurnStates, RichterItemCosts, RichterItemCrashLists
.import RichterItemCrashScripts, RichterItemUseCosts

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
    jsr VecClearObject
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
    jsr VecStartListChannelKind2
@no_list:
    stz PlayerItemFirstUse
    ldx <zField93
    lda RichterItemCrashScripts,x
    beq @no_script
    ldx #$06
    jsr VecStartScriptSlotKind1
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
    .addr RichterUseThrownItem, RichterUseThrownItem, RichterUseThrownItem, RichterUseThrownItem
    .addr RichterUseItemSix, RichterUseItemSeven, RichterUseItemEight

