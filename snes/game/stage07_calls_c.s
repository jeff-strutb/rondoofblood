; Stage 07's object routines of the overlay's banks $70 and $71 (the first part): asm/rondo/object/stage07_calls_c.s converted for the SA-1.
; Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head; macros: snes/game/huc.inc, snes/game/slot.inc.
; The original's OBJ_X_LO/_HI, OBJ_Y, OBJ_VX, OBJ_VY byte arrays are one word array each, two bytes a slot: 16-bit runs (rep #$20).
;
; Tables and frame lists are the file's own copies read from the disc (@disc lines at the end); a frame list's address in zTemp10-11
; is a native address in this file's bank (the lists are stepped by StepObjectFrames, which reads them in the caller's bank).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export DrawTilesThenClear0BFA, StartSinkingTop0BFB, SinkUnderPlayer0BFB, RiseBackAndKick0BFB, ShoveToEdgeWhenHit0BFB
.export ShoveToEdgeWhenHit0BFB_at0, CarryPlayerSprite0BFB, LoadRecordBoxDown08_0BFB, BreakWithNextSlot0BFB
.export BreakWithNextSlot0BFB_at0, LoadRecordBoxDown4B_0BFB, SoundAndGuardOnHit0BFB, FallThenClearLow0BFB
.export SwingSlotsBySine0BFB, FlaggedThenByState0BFB, WobbleThenLeap0BFB, AnimateUntilLanded0BFB
.export DebrisAboveAndBelow0BFB, RiseToListEnd0BFB, StartObjectsFromList0BFB, SteerTowardPlayer0BFB
.export BackAwayFromPlayer0BFB, DefeatSoundsAndRecord0BFB, PieceOnCount0BFB, FrameByAngleUntilHit0BFB
.export FallDroppingPieces0BFC, StartAngleByArg0BFC, OrbitSlot4C0BFC, FallFromRest0BFC, StartKind34OnTimer0BFC
.export PiecesBoxThenByState0BFC, WalkUntilProbeBit1_0BFC, HitThenByState0BFC, State6WhenHit0BFC
.export FacePlayerPlayList0BFC, LandThenSubstate0BFC, BurstSixPieces0BFC, LeapAtPlayer0BFC, ArcWithGravity24_0BFC
.export HopThenBecome9B_0BFC, FrameChecksThenByState0BFC, StandOnBox14By20_0BFC, State4WhenHit0BFC
.export SkipFrameWhenSlowed0BFC, FallProbedBelow0BFC, SideStepByArg0BFD, OffsetUpByArg0BFD, RandomWaitDE0BFD
.export RandomSpeedFG0BFD, ListByWorkHThenState1_0BFD, PickThrow0BFD, ThrowKindByPick0BFD, ListByPickAndJ0BFD
.export Stand5COr5F_0BFD, NumberKind3CThenClear0BFD, LaunchWithKind3F0BFD, WaitThenBoxOn0BFD, FollowOwnerY0BFD
.export FlyByListWorkD0BFD, StartWithKind3FAtOne0BFD, AnimateBoxedTimed0BFD, TimedListFollowOwner0BFD
.export State4SoundWhenHit0BFD, StartNineLinks0BFD, AngleFromNinthToPlayer0BFD, ScaleByLinkRow0BFD
.export NextStateOnTimer0BFD, DragChainAndMove0BFD, StartKindC2ThenState1_0BFD, TurnToZeroBy2_0BFE
.export TurnTowardWorkH0BFE, TurnToZeroThenState1_0BFE, PieceOnCount0BFE, AimLinkFromBuffer0BFE
.export EaseThenBySubstate0BFE, AimThenBySubstate0BFE, TurnToTargetByK0BFE, TurnTowardHThenState1_0BFE
.export LandOrClearLow0BFE, FlickerThenBecomeL0BFE, LoadRecordWorkF8E9_0BFE, StepDownOwnerChain0BFE, ShotFromOwner0BFE
.export FlyUntilOutside0BFE, FacePlayerInStates0BFE, State6SoundWhenHit0BFE, StartKind47Next0BFE
.export LandThenNearPlayer0BFE, ListThenBoxOn0BFE, StepWhileLanded0BFE, SlideByFacing0BFE, SlideAndSlow0BFE
.export JumpAtPlayer0BFE, FrameBySignLand0BFE, ListThenState3_0BFE, HopAtPlayer0BFE, LandFrontColumn0BFE
.export LandListThenWakeNext0BFE, TurnDownTimed0BFE, TurnUpTimed0BFE, FollowPrevBoxByFrame0BFF
.export LoadRecordDrawTiles09_0BFF, BreakWallOnHit0BFF, TileSwapOnHit0BFF, FlipPlayerByScroll0BFF
.export GrabAndSinkPlayer0BFF, StartKindA0AtPlayer0BFF, JustReturn0BFF_22E, SinkWithPlayer0BFF, LoadOrPlayList0BFF
.export ClearCarry0BFF, StandOnUnlessSide2_0BFF, OpenWhenPartnerReady0BFF, JustReturn0BFF_342, DropToRow7E0BFF
.export SetRow7EAndDraw0BFF, DrawTiles0D0BFF, RedrawIfTileChanged0BFF, AwaitHitThenList0BFF, CheckTileAndPartner0BFF
.export LoadRecordScreenY0BFF, LoadRecordScreenY0BFF_LD481, SecretWallOnHit0BFF, LoadRecordFlagPartner0BFF

.segment "CODE"
.a8
.i8

; @original DrawTilesThenClear0BFA 70:ABDE
; WHAT IT DOES: Draws item $0B of tile script group 0 and removes the object (Stage 07's overlay).
; HOW: DrawTileScript, then ClearObject.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
DrawTilesThenClear0BFA:
    .a8
    .i8
    lda #$0B
    ldy #$00
    CALL VecDrawTileScript
    CALL VecClearObject
    rts

; @original StartSinkingTop0BFB 70:B10D
; WHAT IT DOES: In state 0 loads the object's record and sets OBJ_WORK_D, the height of the top the player stands
; on, from a table by OBJ_START_ARG; in later states goes on to the contact test at $B127 (Stage 07's overlay).
; HOW: A test of the state; LoadObjectRecord and a table read.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartSinkingTop0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    bne SinkUnderPlayer0BFB
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartSinkingTop0BFBHeights,y
    sta OBJ_WORK_D,x
    rts

; @original SinkUnderPlayer0BFB 70:B127
; WHAT IT DOES: Unless the player's Y high byte is 1 or his Y low $FA or more, tests his contact with the object
; (width by OBJ_START_ARG, height OBJ_WORK_D); standing on it sets OBJ_WORK_E and zPlayerPush bit 4, pushes him
; back by his own X speed, and lowers OBJ_WORK_D by a step for each of its first 8 frames (OBJ_WORK_F), then by 1
; on even zWaveCounter with the push halved; off it, goes on at $B1A0 (Stage 07's overlay).
; HOW: Compares of the position, ContactWithPlayer, then the push. 16-bit: the push's X speed is his X speed negated (0 less the word) and, every other frame past step 8, halved by an arithmetic shift right of the word (zPushXLo-Hi).
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SinkUnderPlayer0BFB:
    .a8
    .i8
    lda OBJ_Y+1
    cmp #$01
    beq @at0
    lda OBJ_Y+0
    cmp #$FA
    bcs @at0
    ldy OBJ_START_ARG,x
    lda SinkUnderPlayer0BFBWidths,y
    sta <zTemp08
    lda OBJ_WORK_D,x
    sta <zTemp09
    beq @at0
    CALL ContactWithPlayer
    php
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
    plp
    bcc RiseBackAndKick0BFB
    lda #$01
    sta OBJ_WORK_E,x
    lda <zPlayerPush
    ora #$10
    sta <zPlayerPush
    rep #$20
    .a16
    lda #$0000
    sec
    sbc OBJ_VX
    sta <zPushXLo               ; the push's X speed: his X speed negated, one word (zPushXLo-Hi)
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    cmp #$08
    bcc @at1
    lda <zWaveCounter
    and #$01
    bne @at0
    rep #$20
    .a16
    lda <zPushXLo
    cmp #$8000                  ; C the sign: an arithmetic shift right of the word
    ror a
    sta <zPushXLo
    sep #$20
    .a8
    dec OBJ_WORK_D,x
@at0:
    rts
@at1:
    ldy OBJ_WORK_F,x
    lda OBJ_WORK_D,x
    sec
    sbc SinkUnderPlayer0BFBDrops,y
    sta OBJ_WORK_D,x
    inc OBJ_WORK_F,x
    rts

; @original RiseBackAndKick0BFB 70:B1A0
; WHAT IT DOES: Raises OBJ_WORK_D by 1 while it is below its full height; if the player had stood on it
; (OBJ_WORK_E) and now moves up or down, unless zGameSubMode is 4, halves his X speed and gives him Y speed -$340;
; then clears OBJ_WORK_E and OBJ_WORK_F (Stage 07's overlay).
; HOW: A compare with the table by OBJ_START_ARG; stores to slot 0's speeds. 16-bit: his X speed halved by one arithmetic shift right of the word (cmp #$8000 / ror) and his Y speed set by one word store; the high byte of the Y speed is tested alone.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RiseBackAndKick0BFB:
    .a8
    .i8
    ldy OBJ_START_ARG,x
    lda OBJ_WORK_D,x
    cmp RiseBackAndKick0BFBHeights,y
    bcs @at0
    inc OBJ_WORK_D,x
@at0:
    lda OBJ_WORK_E,x
    beq @at1
    lda OBJ_VY+1
    beq @at1
    lda <zGameSubMode
    cmp #$04
    beq @at1
    rep #$20
    .a16
    lda OBJ_VX
    cmp #$8000                  ; C the sign: an arithmetic shift right of the word
    ror a
    sta OBJ_VX
    lda #$FCC0
    sta OBJ_VY
    sep #$20
    .a8
@at1:
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    rts

; @original ShoveToEdgeWhenHit0BFB 70:B1F1
; WHAT IT DOES: Tests the player's contact (width $0E, height $26); on a hit below 5 moves the object by an X speed
; chosen by the side of the player, and when its screen X reaches $1FC sounds $3A, records its event, starts kind
; $A7 in slot $41 at the player's place and steps the state on (Stage 07's overlay).
; HOW: ContactWithPlayer; a word table by SideOfPlayer's bit 0; a 16-bit screen X from the scroll.
; Converted: the speed words as word stores by the slot doubled; the 16-bit screen X adds the position word through Y
; doubled; calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShoveToEdgeWhenHit0BFB:
    .a8
    .i8
    lda #$0E
    sta <zTemp08
    lda #$26
    sta <zTemp09
    CALL ContactWithPlayer
    lda OBJ_HIT_TAKEN,x
    beq ShoveToEdgeWhenHit0BFB_at0
    cmp #$05
    bcs ShoveToEdgeWhenHit0BFB_at0
    CALL VecSideOfPlayer
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ShoveToEdgeWhenHit0BFBSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocityX
    txa
    asl a
    tay                         ; Y the slot doubled (nothing in Y is wanted any more)
    lda ScrollX                 ; ScrollXLo
    clc
    adc OBJ_X,y                 ; OBJ_X_LO,x
    sta <zTemp00
    lda ScrollXHiScreen
    adc OBJ_X+1,y               ; OBJ_X_HI,x
    cmp #$01
    bne ShoveToEdgeWhenHit0BFB_at0
    lda <zTemp00
    cmp #$FC
    bne ShoveToEdgeWhenHit0BFB_at0
    lda #$3A
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
    ldy #$41
    phx
    ldx #$00
    lda #$A7
    CALL VecStartObjectAtPlace
    plx
    inc OBJ_STATE,x
; @entry ShoveToEdgeWhenHit0BFB_at0 70:B24A
ShoveToEdgeWhenHit0BFB_at0:
    .a8
    .i8
    rts

; @original CarryPlayerSprite0BFB 70:B24F
; WHAT IT DOES: In state 0 loads the record, takes the player's hit box off, sets sprite flip $80, OBJ_WORK_D $B8
; and Y speed low $40; then counts OBJ_WORK_D down, moving down and wearing the player's sprite set, frame and
; facing (his own frame cleared, OBJ_WORK_E $10, PlayerStartPose 2); at 0 sets zField83 $0B, zField87 1 and
; zSubStep 2 (Stage 07's overlay).
; HOW: Two arms by the state; DEC, ApplyVelocityY and copies from slot 0.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
CarryPlayerSprite0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    stz OBJ_HITBOX_ON
    lda #$80
    sta OBJ_SPRITE_FLIP,x
    lda #$B8
    sta OBJ_WORK_D,x
    phy
    txa
    asl a
    tay
    lda #$40
    sta OBJ_VY,y
    ply
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at1
    lda #$0B
    sta <zField83
    lda #$01
    sta <zField87
    lda #$02
    sta <zSubStep
    stz OBJ_FRAME
    rts
@at1:
    CALL VecApplyVelocityY
    lda #$10
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda OBJ_SPRITE_SET
    sta OBJ_SPRITE_SET,x
    lda OBJ_FRAME
    sta OBJ_FRAME,x
    lda OBJ_FACING_LEFT
    sta OBJ_FACING_LEFT,x
    stz OBJ_FRAME
    rts

; @original LoadRecordBoxDown08_0BFB 70:B2BD
; WHAT IT DOES: Loads the object's record and sets its hit box Y offset to 8 (Stage 07's overlay).
; HOW: LoadObjectRecord and a store.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordBoxDown08_0BFB:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$08
    sta OBJ_HITBOX_DY,x
    rts

; @original BreakWithNextSlot0BFB 70:B2C6
; WHAT IT DOES: On a hit of 5 or more sounds $12, records the event of the slot after the object, stops that slot's
; fall and steps its state and the object's on; with OBJ_START_ARG not 0 also records event $11 (Stage 07's
; overlay).
; HOW: A compare of OBJ_HIT_TAKEN; INX and DEX around the stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakWithNextSlot0BFB:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc BreakWithNextSlot0BFB_at0
    lda #$12
    CALL VecSoundCommand
    inx
    CALL VecRecordObjectEvent
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    inc OBJ_STATE,x
    dex
    inc OBJ_STATE,x
    lda OBJ_START_ARG,x
    beq BreakWithNextSlot0BFB_at0
    lda #$11
    CALL VecRecordEvent
; @entry BreakWithNextSlot0BFB_at0 70:B2ED
BreakWithNextSlot0BFB_at0:
    .a8
    .i8
    rts

; @original LoadRecordBoxDown4B_0BFB 70:B306
; WHAT IT DOES: Loads the object's record and sets its hit box Y offset to $4B (Stage 07's overlay).
; HOW: LoadObjectRecord and a store.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordBoxDown4B_0BFB:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$4B
    sta OBJ_HITBOX_DY,x
    rts

; @original SoundAndGuardOnHit0BFB 70:B30F
; WHAT IT DOES: On a hit of 5 or more sounds $12 and makes the object untouchable for 5 frames (OBJ_INVULN_TIMER)
; (Stage 07's overlay).
; HOW: A compare, SoundCommand, a store.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SoundAndGuardOnHit0BFB:
    .a8
    .i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lda #$12
    CALL VecSoundCommand
    lda #$05
    sta OBJ_INVULN_TIMER,x
@at0:
    rts

; @original FallThenClearLow0BFB 70:B321
; WHAT IT DOES: Falls and moves; once its Y reaches $180 or more (high byte 1, low $80 up) sounds $4E when the slot
; before it has an OBJ_START_ARG, and removes itself (Stage 07's overlay).
; HOW: ApplyGravityUnlimited, ApplyVelocity, then the position tested (high byte 1, low byte under $80: one word AND and compare), the sound and ClearObject. The slot doubled in Y, Y kept, with the flags (SLOT2F / YKEEP).
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FallThenClearLow0BFB:
    .a8
    .i8
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    SLOT2F
    rep #$20
    .a16
    lda OBJ_Y,y
    and #$FF80
    cmp #$0100                  ; the original: high byte 1 and the low byte's bit 7 clear
    sep #$20
    .a8
    YKEEP
    bne @at0
    lda OBJ_START_ARG-1,x
    beq @at1
    lda #$4E
    CALL VecSoundCommand
@at1:
    CALL VecClearObject
@at0:
    rts

; @original SwingSlotsBySine0BFB 70:B341
; WHAT IT DOES: In state 0 loads the record; then steps OBJ_WORK_F (frame $0A or $0B by its bit 4), and moves the
; slot two before it, and the slot just before it while that is below state 2, up or down by the sine of OBJ_WORK_D
; scaled by the phase OBJ_WORK_E's size; OBJ_WORK_D advances by the phase's step, and wrapping past $FF sets the
; phase back to 0 (Stage 07's overlay).
; HOW: Tables by OBJ_WORK_E; ScaleBySine, NegateVelocityY and ApplyVelocityY on slots X-2 and X-1. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SwingSlotsBySine0BFB:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    ldy OBJ_WORK_E,x
    lda OBJ_WORK_F,x
    clc
    adc SwingSlotsBySine0BFBFrameSteps,y
    sta OBJ_WORK_F,x
    lsr a
    lsr a
    lsr a
    lsr a
    and #$01
    clc
    adc #$0A
    sta OBJ_FRAME,x
    lda OBJ_WORK_E,x
    asl a
    tay
    stz <zTemp00
    lda SwingSlotsBySine0BFBPhases+1,y
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecScaleBySine
    phx
    dex
    dex
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    CALL VecNegateVelocityY
    CALL VecApplyVelocityY
    inx
    lda OBJ_STATE,x
    cmp #$02
    bcs @at1
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    CALL VecNegateVelocityY
    CALL VecApplyVelocityY
@at1:
    plx
    lda OBJ_WORK_E,x
    asl a
    tay
    lda OBJ_WORK_D,x
    clc
    adc SwingSlotsBySine0BFBPhases,y
    sta OBJ_WORK_D,x
    bcc @at2
    lda #$00
    sta OBJ_WORK_E,x
@at2:
    rts

; @original FlaggedThenByState0BFB 70:B3BD
; WHAT IT DOES: Puts a flagged object in state 4 (EnterState4IfFlagged), then runs the handler of its state (Stage
; 07's overlay).
; HOW: A call, then a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original; calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlaggedThenByState0BFB:
    .a8
    .i8
    CALL EnterState4IfFlagged
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FlaggedThenByState0BFBHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original WobbleThenLeap0BFB 70:B3FF
; WHAT IT DOES: Moves by an X speed from an eight-step table by OBJ_WORK_D while counting it down; at 0 leaps at
; the player: X speed by his distance in steps of 32 pixels, Y speed high $FA, state on, turned to face him (Stage
; 07's overlay).
; HOW: Tables by OBJ_WORK_D's low three bits and by DistanceXToPlayer over 32; NegateVelocityX when facing left. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
WobbleThenLeap0BFB:
    .a8
    .i8
    lda OBJ_WORK_D,x
    and #$07
    tay
    phx
    txa
    asl a
    tax
    lda WobbleThenLeap0BFBSteps,y
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
    dec OBJ_WORK_D,x
    bne @at0
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda WobbleThenLeap0BFBSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FA
    sta OBJ_VY+1,x
    plx
    inc OBJ_STATE,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original AnimateUntilLanded0BFB 70:B457
; WHAT IT DOES: Plays the frame list at $B47F and falls (height 8); on landing sounds $4A, restarts the animation
; and goes to state 1 with frame $27 (Stage 07's overlay).
; HOW: StepObjectFrames, StopOnLanding, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
AnimateUntilLanded0BFB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_70_B47F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$08
    CALL VecStopOnLanding
    bcc @at0
    lda #$4A
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$27
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original DebrisAboveAndBelow0BFB 70:B48A
; WHAT IT DOES: Starts a debris burst (timer 1) 16 pixels above the object and another 16 below, moves back up and
; removes the object (Stage 07's overlay).
; HOW: ApplyVelocityY by $F0, $20 and $F0 around two StartDebrisBurst calls; ClearObject.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
DebrisAboveAndBelow0BFB:
    .a8
    .i8
    phy
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    lda #$01
    CALL StartDebrisBurst
    phy
    txa
    asl a
    tay
    lda #$20
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    lda #$01
    CALL StartDebrisBurst
    phy
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    JUMP VecClearObject

; @original RiseToListEnd0BFB 70:B58D
; WHAT IT DOES: Moves by its Y speed and plays the frame list at $B5BE; when the list ends sets Y speed -$100,
; sprite set 4, frame 0 and Y low $4C, restarts the animation and steps the state on (Stage 07's overlay).
; HOW: ApplyVelocityY, StepObjectFrames, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RiseToListEnd0BFB:
    .a8
    .i8
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(List_70_B5BE)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    lda #$04
    sta OBJ_SPRITE_SET,x
    stz OBJ_FRAME,x
    phy
    txa
    asl a
    tay
    lda #$4C
    sta OBJ_Y,y
    ply
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StartObjectsFromList0BFB 70:B601
; WHAT IT DOES: Starts the objects of a list at the object's place: for each record, clears the slot it names,
; starts the kind it names there and gives it its OBJ_START_ARG, until the $FF end (Stage 07's overlay).
; HOW: A loop over four-byte records; ClearObjectInY and StartObjectAtPlace.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartObjectsFromList0BFB:
    .a8
    .i8
    ldy #$00
@at1:
    lda StartObjectsFromList0BFBRecords,y
    cmp #$FF
    bne @at0
    rts
@at0:
    sta <zTemp00
    lda StartObjectsFromList0BFBRecords+1,y
    sta <zTemp01
    lda StartObjectsFromList0BFBRecords+2,y
    sta <zTemp02
    tya
    clc
    adc #$04
    pha
    ldy <zTemp00
    CALL VecClearObjectInY
    lda <zTemp01
    CALL VecStartObjectAtPlace
    lda <zTemp02
    sta OBJ_START_ARG,y
    ply
    bra @at1

; @original SteerTowardPlayer0BFB 70:B646
; WHAT IT DOES: Plays the frame list at $B6A6, turns its angle OBJ_WORK_E by 1 toward the point $20 above the
; player, raises its speed OBJ_WORK_F:OBJ_WORK_G by 2 while the low byte is below $80, and moves at that angle and
; speed (Stage 07's overlay).
; HOW: AngleToPlayerOffset, TurnAngleToward, SetVelocityFromAngle, ApplyVelocity. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
SteerTowardPlayer0BFB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_70_B6A6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    stz <zTemp08
    stz <zTemp09
    lda #$E0
    sta <zTemp0A
    lda #$FF
    sta <zTemp0B
    CALL VecAngleToPlayerOffset
    pha
    lda #$01
    sta <zTemp00
    lda OBJ_WORK_E,x
    sta <zTemp01
    pla
    sta <zTemp02
    CALL VecTurnAngleToward
    sta OBJ_WORK_E,x
    lda OBJ_WORK_F,x
    cmp #$00
    bcc @at0
    lda OBJ_WORK_G,x
    cmp #$80
    bcs @at1
@at0:
    lda OBJ_WORK_G,x
    clc
    adc #$02
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc #$00
    sta OBJ_WORK_F,x
@at1:
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original BackAwayFromPlayer0BFB 70:B6B7
; WHAT IT DOES: In substate 0 aims directly away from the player at speed $0080 for $14 frames (OBJ_WORK_H); then
; moves at that angle and, when the count runs out, goes to state 4 with its speed cleared (Stage 07's overlay).
; HOW: AngleToPlayer plus $80; SetVelocityFromAngle and ApplyVelocity; DEC.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
BackAwayFromPlayer0BFB:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL VecAngleToPlayer
    clc
    adc #$80
    sta OBJ_WORK_E,x
    lda #$00
    sta OBJ_WORK_F,x
    lda #$80
    sta OBJ_WORK_G,x
    lda #$14
    sta OBJ_WORK_H,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_E,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    dec OBJ_WORK_H,x
    bne @at1
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_WORK_F,x
    stz OBJ_WORK_G,x
@at1:
    rts

; @original DefeatSoundsAndRecord0BFB 70:B714
; WHAT IT DOES: Sends sounds $FF and $B2, records the object's event, clears OBJ_PACE bits 3 to 6, sets OBJ_WORK_H
; $40 and steps the substate on (Stage 07's overlay).
; HOW: The calls in turn, then stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
DefeatSoundsAndRecord0BFB:
    .a8
    .i8
    lda #$FF
    CALL VecSoundCommand
    lda #$B2
    CALL VecSoundCommand
    CALL VecRecordObjectEvent
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    lda #$40
    sta OBJ_WORK_H,x
    inc OBJ_SUBSTATE,x
    rts

; @original PieceOnCount0BFB 70:B76A
; WHAT IT DOES: When OBJ_WORK_H's low six bits match one of eight counts, starts kind $9E in a free slot from $30,
; sounds $18 and gives it the X and Y speed of that count, moving it once (Stage 07's overlay).
; HOW: A search of the counts; FindFreeSlotFrom30, StartObjectAtPlace; a two-byte record by the match.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PieceOnCount0BFB:
    .a8
    .i8
    ldy #$00
@at1:
    lda OBJ_WORK_H,x
    and #$3F
    cmp PieceOnCount0BFBCounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9E
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zBurstCount
    asl a
    tax
    phy
    tya
    asl a
    tay
    lda PieceOnCount0BFBSpeeds,x
    sta OBJ_VX+1,y
    lda PieceOnCount0BFBSpeeds+1,x
    sta OBJ_VY+1,y
    ply
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
@at2:
    rts

; @original FrameByAngleUntilHit0BFB 70:B7D6
; WHAT IT DOES: Shows frame $0E plus a sixteenth of its angle to the player; once hit (OBJ_HIT_STATUS bit 7) sounds
; $B1, stops its fall, sets OBJ_WORK_D $40 and steps the state on (Stage 07's overlay).
; HOW: AngleToPlayer shifted down 4; a test of bit 7; stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FrameByAngleUntilHit0BFB:
    .a8
    .i8
    CALL VecAngleToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    clc
    adc #$0E
    sta OBJ_FRAME,x
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$B1
    CALL VecSoundCommand
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at0:
    rts

; @original FallDroppingPieces0BFC 70:B804
; WHAT IT DOES: Falls and counts OBJ_WORK_D down, removing itself at 0; at eight of the counts starts kind $9C in a
; free slot from $30 with sound $18 (Stage 07's overlay).
; HOW: ApplyGravityUnlimited, ApplyVelocityY, DEC; a search of the counts.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FallDroppingPieces0BFC:
    .a8
    .i8
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocityY
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    ldy #$00
@at2:
    lda OBJ_WORK_D,x
    cmp FallDroppingPieces0BFCCounts,y
    beq @at1
    iny
    cpy #$08
    bcc @at2
    rts
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at3
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
@at3:
    rts

; @original StartAngleByArg0BFC 70:B851
; WHAT IT DOES: Loads the object's record and sets OBJ_WORK_D, its angle, from a table by OBJ_START_ARG (Stage 07's
; overlay).
; HOW: LoadObjectRecord and a table read.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartAngleByArg0BFC:
    .a8
    .i8
    CALL VecLoadObjectRecord
    ldy OBJ_START_ARG,x
    lda StartAngleByArg0BFCAngles,y
    sta OBJ_WORK_D,x
    rts

; @original OrbitSlot4C0BFC 70:B861
; WHAT IT DOES: Plays the frame list at $B8AA and circles slot $4C: takes its place, then moves at angle OBJ_WORK_D
; (stepped by 2) at a speed of $24 plus a sine of OBJ_WORK_E scaled by $20; the hit box is on (2) only while that
; speed is $30 or more (Stage 07's overlay).
; HOW: CopyObjectPlaceBack, ScaleBySine, SetVelocityFromAngle, ApplyVelocity. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
OrbitSlot4C0BFC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_70_B8AA)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy #$4C
    CALL VecCopyObjectPlaceBack
    stz <zTemp00
    lda #$20
    sta <zTemp01
    lda OBJ_WORK_E,x
    CALL VecScaleBySine
    inc OBJ_WORK_E,x
    lda <SpriteFlipMask
    sta <zTemp00
    lda <zPlaneRowsLeft
    clc
    adc #$24
    sta <zTemp01
    stz OBJ_HITBOX_ON,x
    cmp #$30
    bcc @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
@at0:
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    clc
    adc #$02
    sta OBJ_WORK_D,x
    rts

; @original FallFromRest0BFC 70:B8B5
; WHAT IT DOES: In substate 0 stops its fall, takes the hit box off and clears OBJ_LOOP_FLAGS bit 1; then falls
; (Stage 07's overlay).
; HOW: Two arms by the substate; ApplyGravityUnlimited and ApplyVelocityY. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FallFromRest0BFC:
    .a8
    .i8
    lda OBJ_SUBSTATE,x
    bne @at0
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    stz OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    and #$FD
    sta OBJ_LOOP_FLAGS,x
    inc OBJ_SUBSTATE,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocityY

; @original StartKind34OnTimer0BFC 70:B8D5
; WHAT IT DOES: In state 0 loads the record; then, unless slot $54 shows frame 4 or the scroll stands at exactly
; $300, counts the 16-bit OBJ_WORK_D:OBJ_WORK_E down and at 0 starts kind $34 in a free slot from $30 and reloads
; the count from a table by OBJ_START_ARG (Stage 07's overlay).
; HOW: A 16-bit subtract; FindFreeSlotFrom30, StartObjectAtPlace; a word table.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
StartKind34OnTimer0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_FRAME+$54
    cmp #$04
    beq @at1
    lda ScrollXHiScreen
    cmp #$03
    bne @at2
    lda ScrollX
    bne @at2
    rts
@at2:
    lda OBJ_WORK_E,x
    ora OBJ_WORK_D,x
    beq @at3
    lda OBJ_WORK_E,x
    sec
    sbc #$01
    sta OBJ_WORK_E,x
    lda OBJ_WORK_D,x
    sbc #$00
    sta OBJ_WORK_D,x
    rts
@at3:
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$34
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    asl a
    tay
    lda StartKind34OnTimer0BFCWaits+1,y
    sta OBJ_WORK_D,x
    lda StartKind34OnTimer0BFCWaits,y
    sta OBJ_WORK_E,x
@at1:
    rts

; @original PiecesBoxThenByState0BFC 70:BA5A
; WHAT IT DOES: Spawns the object's pieces when it is hit (SpawnPiecesWhenFlaggedHit), sizes its hit box by frame,
; then runs the handler of its state (Stage 07's overlay).
; HOW: Two calls, then a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original; calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PiecesBoxThenByState0BFC:
    .a8
    .i8
    CALL SpawnPiecesWhenFlaggedHit
    CALL SetHitboxSizeFromFrame
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda PiecesBoxThenByState0BFCHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original WalkUntilProbeBit1_0BFC 70:BB58
; WHAT IT DOES: Plays the frame list at $BB88 and moves by its X speed; when the terrain probe ($22, 4) reports bit
; 1, clears OBJ_WORK_B, OBJ_WORK_C, the animation and the substate and goes to state 3 (Stage 07's overlay).
; HOW: StepObjectFrames, ApplyVelocityX, ProbeTerrain, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WalkUntilProbeBit1_0BFC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_70_BB88)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityX
    lda #$04
    sta <SpriteFlipMask
    lda #$22
    CALL VecProbeTerrain
    and #$02
    beq @at0
    stz OBJ_WORK_C,x
    stz OBJ_WORK_B,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original HitThenByState0BFC 70:BC44
; WHAT IT DOES: Sends a hit object to state 6 ($BC67), then runs the handler of its state (Stage 07's overlay).
; HOW: A call, then a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HitThenByState0BFC:
    .a8
    .i8
    jsr State6WhenHit0BFC
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda HitThenByState0BFCHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original State6WhenHit0BFC 70:BC67
; WHAT IT DOES: Puts the object in state 6 once it is hit (OBJ_HIT_STATUS bit 7) (Stage 07's overlay).
; HOW: A test of bit 7, a store.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
State6WhenHit0BFC:
    .a8
    .i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original FacePlayerPlayList0BFC 70:BCCE
; WHAT IT DOES: Turns the object to face the player and plays the frame list Y picks (Stage 07's overlay).
; HOW: SideOfPlayer; a word table by Y; StepObjectFrames.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y the frame list's word offset. Exit: A, X, Y and the flags as its last instruction or call
; left them.
FacePlayerPlayList0BFC:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    rep #$20
    .a16
    lda FacePlayerPlayList0BFCLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original LandThenSubstate0BFC 70:BE19
; WHAT IT DOES: Falls and lands with height 6, stepping the substate on when it lands (Stage 07's overlay).
; HOW: StopOnLanding, then INC on carry.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenSubstate0BFC:
    .a8
    .i8
    lda #$06
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original BurstSixPieces0BFC 70:BE3A
; WHAT IT DOES: Starts six kind $3A pieces at the object's place in free slots from $30, each with its facing, and
; its own OBJ_WORK_D, OBJ_WORK_E and 16-bit X and Y speeds; stops at the first search with no slot, then removes
; the object (Stage 07's overlay).
; HOW: A loop over eight-byte records; FindFreeSlotFrom30, StartObjectAtPlace, ClearObject. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BurstSixPieces0BFC:
    .a8
    .i8
    ldy #$00
@at1:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$3A
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    asl a
    tax
    lda BurstSixPieces0BFCPieces,x
    sta OBJ_WORK_D,y
    lda BurstSixPieces0BFCPieces+1,x
    sta OBJ_WORK_E,y
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda BurstSixPieces0BFCPieces+2,x
    xba                         ; the table's pair is high byte first
    sta OBJ_VX,y
    lda BurstSixPieces0BFCPieces+4,x
    xba                         ; the table's pair is high byte first
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$06
    bcc @at1
@at0:
    JUMP VecClearObject

; @original LeapAtPlayer0BFC 70:BEB5
; WHAT IT DOES: In state 0 loads the record, moves up 16 pixels and leaps at the player: X speed by his distance in
; steps of 32 pixels, Y speed -$480, turned toward him; in later states flies on ($BF00) (Stage 07's overlay).
; HOW: A word table by DistanceXToPlayer over 32; NegateVelocityX by SideOfPlayer.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LeapAtPlayer0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne ArcWithGravity24_0BFC
    CALL VecLoadObjectRecord
    phy
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LeapAtPlayer0BFCSpeeds,y
    sta OBJ_VX,x
    lda #$FB80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original ArcWithGravity24_0BFC 70:BF00
; WHAT IT DOES: Plays the frame list at $BCFF, adds $24 to its Y speed and moves (Stage 07's overlay).
; HOW: StepObjectFrames, a 16-bit add, ApplyVelocity.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ArcWithGravity24_0BFC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_70_BCFF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0024
    sta OBJ_VY,y                ; one word add
    sep #$20
    .a8
    YKEEP
    JUMP VecApplyVelocity

; @original HopThenBecome9B_0BFC 70:BF1F
; WHAT IT DOES: In state 0 loads the record and turns its X speed toward the player; then counts OBJ_WORK_E down,
; playing the frame list OBJ_WORK_D picks and falling, and at 0 becomes kind $9B in state 0 (Stage 07's overlay).
; HOW: A word table by OBJ_WORK_D; StepObjectFrames, ApplyGravityUnlimited, ApplyVelocity.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
HopThenBecome9B_0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecNegateVelocityX
@at1:
    rts
@at0:
    dec OBJ_WORK_E,x
    bne @at2
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts
@at2:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda HopThenBecome9B_0BFCLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyGravityUnlimited
    JUMP VecApplyVelocity

; @original FrameChecksThenByState0BFC 70:BF60
; WHAT IT DOES: Tests the player's contact, the hit, and the time-slowing skip, returning when the frame is
; skipped; then falls with its probe, sets the hit box X by frame and runs the handler of its state (Stage 07's
; overlay).
; HOW: The calls in turn, then a jump table by the state. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original; calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FrameChecksThenByState0BFC:
    .a8
    .i8
    jsr StandOnBox14By20_0BFC
    jsr State4WhenHit0BFC
    jsr SkipFrameWhenSlowed0BFC
    bcc @at0
    rts
@at0:
    jsr FallProbedBelow0BFC
    CALL HitBoxXByFrame0BFD
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda FrameChecksThenByState0BFCHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original StandOnBox14By20_0BFC 70:BF8E
; WHAT IT DOES: Tests the player's contact with the object with width $14 and height $20 (Stage 07's overlay).
; HOW: zTemp08 and zTemp09, then ContactWithPlayer.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: C set when the player stands on it.
StandOnBox14By20_0BFC:
    .a8
    .i8
    lda #$14
    sta <zTemp08
    lda #$20
    sta <zTemp09
    JUMP ContactWithPlayer

; @original State4WhenHit0BFC 70:BF99
; WHAT IT DOES: Unless the object is in state 4, once it is hit (OBJ_HIT_STATUS bit 7) restarts its animation in
; state 4 (Stage 07's overlay).
; HOW: A compare, a test of bit 7, stores.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
State4WhenHit0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original SkipFrameWhenSlowed0BFC 70:BFB3
; WHAT IT DOES: In states other than 0 and 4 with TimeSlowMode on, decides whether this frame is skipped from the
; pattern byte for zWaveCounter's low three bits, row $18 of one table in mode 2 and of the other otherwise (Stage
; 07's overlay).
; HOW: Compares of the state and the mode; a table read by $18 plus the count.
; Entry: X the object; D as the caller left it. Exit: C set when the frame is skipped, clear when the object runs.
SkipFrameWhenSlowed0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    beq @at0
    cmp #$04
    beq @at0
    lda TimeSlowMode
    beq @at0
    cmp #$02
    bne @at1
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda SkipFrameWhenSlowed0BFCMode2,y
    beq @at0
@at2:
    sec
    rts
@at1:
    lda <zWaveCounter
    and #$07
    clc
    adc #$18
    tay
    lda SkipFrameWhenSlowed0BFCMode1,y
    bne @at2
@at0:
    clc
    rts

; @original FallProbedBelow0BFC 70:BFE3
; WHAT IT DOES: In a state other than 0 with its Y high byte 0, moves down, falls and probes the floor ($09, $0A)
; at a point OBJ_START_ARG times 16 pixels below its place, stopping its fall on floor (Stage 07's overlay).
; HOW: Y raised by 16 times OBJ_START_ARG and lowered back around ApplyVelocityY, ApplyGravity and ProbeTerrain. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it; D as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
FallProbedBelow0BFC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @sk1389
    jmp @at0
@sk1389:
    SLOT2F
    lda OBJ_Y+1,y                ; the high byte alone (byte data)
    YKEEP
    beq @sk1391
    jmp @at0
@sk1391:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    SLOT2
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    clc
    adc OBJ_Y,y
    sta OBJ_Y,y                ; the position plus the byte: one word add
    sep #$20
    .a8
    YKEEP
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    lda #$0A
    sta <SpriteFlipMask
    lda #$09
    CALL VecProbeTerrain
    and #$01
    beq @at1
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
@at1:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    SLOT2
    rep #$20
    .a16
    lda <zTemp00
    and #$00FF
    eor #$FFFF
    sec
    adc OBJ_Y,y
    sta OBJ_Y,y                ; the position less the byte: one word subtract
    sep #$20
    .a8
    YKEEP
@at0:
    rts

; @original SideStepByArg0BFD 71:C0B1
; WHAT IT DOES: Sets the object's X speed by bit 0 of OBJ_START_ARG and goes on to its one-frame offset ($C0BD)
; (Stage 07's overlay).
; HOW: A table read, then the fall into $C0BD.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register).
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SideStepByArg0BFD:
    .a8
    .i8
    lda OBJ_START_ARG,x
    and #$01
    tay
    phx
    txa
    asl a
    tax
    lda SideStepByArg0BFDSpeeds,y
    sta OBJ_VX+1,x
    plx

; @original OffsetUpByArg0BFD 71:C0BD
; WHAT IT DOES: Moves the object once by its X speed and up by 16 times OBJ_START_ARG, then clears both speeds'
; high bytes (Stage 07's overlay).
; HOW: A negated shift into the Y speed; ApplyVelocity; two stores.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
OffsetUpByArg0BFD:
    .a8
    .i8
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    eor #$FF
    inc a
    phy
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VY+1,y              ; the speed's high byte alone (byte data)
    YKEEP
    CALL VecApplyVelocity
    phy
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    lda #$00
    sta OBJ_VY+1,y
    ply
    rts

; @original RandomWaitDE0BFD 71:C0D6
; WHAT IT DOES: Sets OBJ_WORK_D:OBJ_WORK_E to one of four values chosen at random (Stage 07's overlay).
; HOW: NextRandom's low two bits index a word table.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RandomWaitDE0BFD:
    .a8
    .i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda RandomWaitDE0BFDValues,y
    sta OBJ_WORK_E,x
    lda RandomWaitDE0BFDValues+1,y
    sta OBJ_WORK_D,x
    rts

; @original RandomSpeedFG0BFD 71:C0F2
; WHAT IT DOES: Sets OBJ_WORK_F:OBJ_WORK_G to one of four values chosen at random (Stage 07's overlay).
; HOW: NextRandom's low two bits index a word table.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
RandomSpeedFG0BFD:
    .a8
    .i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda RandomSpeedFG0BFDValues,y
    sta OBJ_WORK_G,x
    lda RandomSpeedFG0BFDValues+1,y
    sta OBJ_WORK_F,x
    rts

; @original ListByWorkHThenState1_0BFD 71:C16F
; WHAT IT DOES: Plays the frame list chosen by OBJ_WORK_H's bit 0; when it ends steps OBJ_WORK_H on and goes to
; state 1 (Stage 07's overlay).
; HOW: A word table; StepObjectFrames; stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ListByWorkHThenState1_0BFD:
    .a8
    .i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda ListByWorkHThenState1_0BFDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_WORK_H,x
    lda #$01
    sta OBJ_STATE,x
@at0:
    rts

; @original PickThrow0BFD 71:C1BE
; WHAT IT DOES: Goes to state 1 when the player is not on the side the object faces (OBJ_WORK_H's bit 0 flips it);
; otherwise picks OBJ_WORK_I at random from 16, OBJ_WORK_K at random from four for that pick, OBJ_WORK_J by
; OBJ_WORK_H's bit 0, and steps the substate on (Stage 07's overlay).
; HOW: SideOfPlayer compared with the facing; NextRandom twice; three tables.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
PickThrow0BFD:
    .a8
    .i8
    lda OBJ_FACING_LEFT,x
    eor OBJ_WORK_H,x
    and #$01
    sta <zTemp08
    CALL VecSideOfPlayer
    and #$01
    cmp <zTemp08
    beq @at0
    lda #$01
    sta OBJ_STATE,x
    rts
@at0:
    CALL VecNextRandom
    and #$0F
    tay
    lda PickThrow0BFDPicks,y
    sta OBJ_WORK_I,x
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    and #$03
    clc
    adc <zTemp00
    tay
    lda PickThrow0BFDCounts,y
    sta OBJ_WORK_K,x
    lda OBJ_WORK_H,x
    and #$01
    tay
    lda PickThrow0BFDWorkJ,y
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
    rts

; @original ThrowKindByPick0BFD 71:C224
; WHAT IT DOES: Starts the kind OBJ_WORK_I picks in a free slot from $30 at the object's place, with OBJ_WORK_D the
; pick, the object's facing, the object's slot in OBJ_WORK_F and X speed high $F8, or $EE with its facing turned
; when OBJ_WORK_J is set, and steps the substate on; with no free slot goes back to state 1 ($C2B6) (Stage 07's
; overlay).
; HOW: FindFreeSlotFrom30; a table by OBJ_WORK_I; StartObjectAtPlace; stores to slot Y.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ThrowKindByPick0BFD:
    .a8
    .i8
    CALL VecFindFreeSlotFrom30
    bcs @at0
    jmp Stand5COr5F_0BFD
@at0:
    sty <zBurstCount
    ldy OBJ_WORK_I,x
    lda ThrowKindByPick0BFDKinds,y
    ldy <zBurstCount
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_I,x
    sta OBJ_WORK_D,y
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    txa
    sta OBJ_WORK_F,y
    lda OBJ_WORK_J,x
    bne @at1
    phx
    tya
    asl a
    tax
    lda #$F8
    sta OBJ_VX+1,x
    plx
    bra @at2
@at1:
    phx
    tya
    asl a
    tax
    lda #$EE
    sta OBJ_VX+1,x
    plx
    lda OBJ_FACING_LEFT,y
    eor #$01
    sta OBJ_FACING_LEFT,y
@at2:
    inc OBJ_SUBSTATE,x
    rts

; @original ListByPickAndJ0BFD 71:C269
; WHAT IT DOES: Plays the frame list picked by twice OBJ_WORK_I plus OBJ_WORK_J, stepping the substate on when it
; ends (Stage 07's overlay).
; HOW: A table read by the sum; StepObjectFrames. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
ListByPickAndJ0BFD:
    .a8
    .i8
    lda OBJ_WORK_I,x
    asl a
    clc
    adc OBJ_WORK_J,x
    tay
    rep #$20
    .a16
    lda ListByPickAndJ0BFDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original Stand5COr5F_0BFD 71:C2B6
; WHAT IT DOES: Puts the object in state 1 with frame $5C, or $5F when OBJ_WORK_J is set (Stage 07's overlay).
; HOW: Stores.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
Stand5COr5F_0BFD:
    .a8
    .i8
    lda #$01
    sta OBJ_STATE,x
    lda #$5C
    sta OBJ_FRAME,x
    lda OBJ_WORK_J,x
    beq @at0
    lda #$5F
    sta OBJ_FRAME,x
@at0:
    rts

; @original NumberKind3CThenClear0BFD 71:C2CB
; WHAT IT DOES: Plays the frame list chosen by OBJ_WORK_H's bit 0; when it ends numbers each kind $3C below state 4
; in slots OBJ_WORK_M to OBJ_WORK_N (OBJ_START_ARG 0 up, OBJ_WORK_M the first of them) and removes itself (Stage
; 07's overlay).
; HOW: A word table; StepObjectFrames; a loop over the slots; ClearObject.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
NumberKind3CThenClear0BFD:
    .a8
    .i8
    lda OBJ_WORK_H,x
    and #$01
    asl a
    tay
    rep #$20
    .a16
    lda NumberKind3CThenClear0BFDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy OBJ_WORK_M,x
    stz <zTemp00
    lda OBJ_WORK_N,x
    sta <zTemp01
    inc <zTemp01
@at3:
    lda OBJ_KIND,y
    cmp #$3C
    bne @at1
    lda OBJ_STATE,y
    cmp #$04
    bcs @at1
    lda <zTemp00
    bne @at2
    sty <zTemp03
@at2:
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda <zTemp03
    sta OBJ_WORK_M,y
    inc <zTemp00
@at1:
    iny
    cpy <zTemp01
    bcc @at3
    CALL VecClearObject
@at0:
    rts

; @original LaunchWithKind3F0BFD 71:C348
; WHAT IT DOES: Loads the record, sets OBJ_WORK_E $28, moves once by its X speed (turned by facing), takes X and Y
; speeds from a record by OBJ_WORK_D and facing, and starts kind $3F in a free slot from $50 with its OBJ_WORK_F
; (Stage 07's overlay).
; HOW: A four-byte record at eight times OBJ_WORK_D plus four times the facing; FindFreeSlotFrom50,
; StartObjectAtPlace. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
LaunchWithKind3F0BFD:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$28
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocityX
    lda OBJ_WORK_D,x
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_FACING_LEFT,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LaunchWithKind3F0BFDSpeeds,y
    sta OBJ_VX,x
    lda LaunchWithKind3F0BFDSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$3F
    CALL VecStartObjectAtPlace
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    rts

; @original WaitThenBoxOn0BFD 71:C3A5
; WHAT IT DOES: Counts OBJ_WORK_E down; at 0 sounds $25, turns the hit box on (2), restarts the animation and steps
; the state on; then follows its owner ($C3C0) (Stage 07's overlay).
; HOW: DEC, stores, then the call.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
WaitThenBoxOn0BFD:
    .a8
    .i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$25
    CALL VecSoundCommand
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    jmp FollowOwnerY0BFD

; @original FollowOwnerY0BFD 71:C3C0
; WHAT IT DOES: Takes the Y low byte of the slot in OBJ_WORK_F, and removes itself once that slot is in state 4
; (Stage 07's overlay).
; HOW: A copy, a compare, ClearObject.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FollowOwnerY0BFD:
    .a8
    .i8
    ldy OBJ_WORK_F,x
    phx
    tya
    asl a
    tax
    lda OBJ_Y,x                 ; the owner's low byte alone (byte data)
    plx
    phy
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_Y,y
    YKEEP
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original FlyByListWorkD0BFD 71:C3D4
; WHAT IT DOES: Plays the frame list OBJ_WORK_D picks and moves; with OBJ_WORK_D 1 its Y speed grows by $18 a frame
; (Stage 07's overlay).
; HOW: A word table; StepObjectFrames, ApplyVelocity, a 16-bit add.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FlyByListWorkD0BFD:
    .a8
    .i8
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda FlyByListWorkD0BFDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    lda OBJ_WORK_D,x
    cmp #$01
    bne @at0
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0018
    sta OBJ_VY,y                ; one word add
    sep #$20
    .a8
    YKEEP
@at0:
    rts

; @original StartWithKind3FAtOne0BFD 71:C42E
; WHAT IT DOES: Loads the record, sets OBJ_WORK_E $40, moves once by its X speed (turned by facing), starts kind
; $3F in a free slot from $50 with OBJ_WORK_D 1 and its OBJ_WORK_F, then moves again by an X speed by its facing
; (Stage 07's overlay).
; HOW: NegateVelocityX, ApplyVelocityX, FindFreeSlotFrom50, StartObjectAtPlace; a table by the facing.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StartWithKind3FAtOne0BFD:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$40
    sta OBJ_WORK_E,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    CALL VecApplyVelocityX
    CALL VecFindFreeSlotFrom50
    bcc @at1
    lda #$3F
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_WORK_D,y
    lda OBJ_WORK_F,x
    sta OBJ_WORK_F,y
@at1:
    ldy OBJ_FACING_LEFT,x
    phx
    txa
    asl a
    tax
    lda StartWithKind3FAtOne0BFDSpeeds,y
    sta OBJ_VX+1,x
    plx
    CALL VecApplyVelocityX
    rts

; @original AnimateBoxedTimed0BFD 71:C47D
; WHAT IT DOES: Plays the frame list at $C494 with the hit box of each frame, and removes itself when OBJ_WORK_E
; counts down to 0 (Stage 07's overlay).
; HOW: StepObjectFrames, HitBoxByFrame0BFD, DEC, ClearObject. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AnimateBoxedTimed0BFD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_71_C494)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL HitBoxByFrame0BFD
    dec OBJ_WORK_E,x
    bne @at0
    JUMP VecClearObject
@at0:
    rts

; @original TimedListFollowOwner0BFD 71:C4F5
; WHAT IT DOES: In state 0 loads the record, sets sprite set OBJ_WORK_D plus 3 and OBJ_WORK_E $28; then plays the
; frame list OBJ_WORK_D picks, removes itself when OBJ_WORK_E runs out, and otherwise follows its owner ($C3C0)
; (Stage 07's overlay).
; HOW: Two arms by the state; a word table; StepObjectFrames; DEC.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TimedListFollowOwner0BFD:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    clc
    adc #$03
    sta OBJ_SPRITE_SET,x
    lda #$28
    sta OBJ_WORK_E,x
    rts
@at0:
    lda OBJ_WORK_D,x
    asl a
    tay
    rep #$20
    .a16
    lda TimedListFollowOwner0BFDLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at1
    JUMP VecClearObject
@at1:
    jmp FollowOwnerY0BFD

; @original State4SoundWhenHit0BFD 71:C561
; WHAT IT DOES: Once the object is hit (OBJ_HIT_STATUS bit 7) in a state below 4, sounds $B0 and puts it in state
; 4, substate 0 (Stage 07's overlay).
; HOW: A test of bit 7, a compare, SoundCommand, stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
State4SoundWhenHit0BFD:
    .a8
    .i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda #$B0
    CALL VecSoundCommand
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original StartNineLinks0BFD 71:C5C6
; WHAT IT DOES: Loads the record, sets OBJ_WORK_O $80, fills the overlay's 128-byte buffer with $80, and starts
; kind $41 in the nine slots after the object, numbered 0 to 8 in OBJ_WORK_K (Stage 07's overlay).
; HOW: A fill loop; a loop of ClearObjectInY and StartObjectAtPlace.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartNineLinks0BFD:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$80
    sta OBJ_WORK_O,x
    ldy #$00
@at0:
    lda #$80
    sta Stage07AngleTrail+1,y
    iny
    cpy #$80
    bcc @at0
    txa
    tay
    iny
    lda #$09
    sta <zTemp00
    stz <zTemp01
@at1:
    CALL VecClearObjectInY
    lda #$41
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_K,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at1
    rts

; @original AngleFromNinthToPlayer0BFD 71:C6CC
; WHAT IT DOES: Gives the angle to the player from the slot nine after the object (Stage 07's overlay).
; HOW: X plus 9, AngleToPlayer, X back.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A the angle; X the object.
AngleFromNinthToPlayer0BFD:
    .a8
    .i8
    stx <zClimbStepBefore
    txa
    clc
    adc #$09
    tax
    CALL VecAngleToPlayer
    ldx <zClimbStepBefore
    rts

; @original ScaleByLinkRow0BFD 71:C6D9
; WHAT IT DOES: Scales the cosine of OBJ_WORK_K by the size in the row OBJ_WORK_M picks, and leaves that row's
; other word in zMultiplier (Stage 07's overlay).
; HOW: A four-byte row at four times OBJ_WORK_M; ScaleByCosine.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: zProduct the scaled cosine; zMultiplierLo/Hi the row's first word; Y and zHitSlot the
; row's offset.
ScaleByLinkRow0BFD:
    .a8
    .i8
    lda OBJ_WORK_M,x
    asl a
    asl a
    tay
    sty <zBurstCount
    lda ScaleByLinkRow0BFDRows+2,y
    sta <zTemp00
    lda ScaleByLinkRow0BFDRows+3,y
    sta <zTemp01
    lda OBJ_WORK_K,x
    CALL VecScaleByCosine
    ldy <zBurstCount
    lda ScaleByLinkRow0BFDRows,y
    sta <zSetUpColumnsLeft
    lda ScaleByLinkRow0BFDRows+1,y
    sta <zTransposeRowsLeft
    rts

; @original NextStateOnTimer0BFD 71:C6FE
; WHAT IT DOES: Counts OBJ_WORK_O down; when it runs out reloads it with one of four waits at random, and takes the
; next state of a sixteen-step pattern by OBJ_WORK_N, substate 0, stepping OBJ_WORK_N on (Stage 07's overlay).
; HOW: NextRandom; a table by OBJ_WORK_N's low four bits indexes the states.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
NextStateOnTimer0BFD:
    .a8
    .i8
    lda OBJ_WORK_O,x
    beq @at0
    dec OBJ_WORK_O,x
    rts
@at0:
    CALL VecNextRandom
    and #$03
    tay
    lda NextStateOnTimer0BFDWaits,y
    sta OBJ_WORK_O,x
    lda OBJ_WORK_N,x
    and #$0F
    tay
    lda NextStateOnTimer0BFDSteps,y
    tay
    lda NextStateOnTimer0BFDStates,y
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    inc OBJ_WORK_N,x
    rts

; @original DragChainAndMove0BFD 71:C741
; WHAT IT DOES: Moves the chain of the eight slots after the object: each takes the place of the slot after it and
; moves by its speed; then the object takes the next slot's place, moves left by X speed high $F8, and moves at
; angle OBJ_WORK_D plus $80 at speed OBJ_WORK_F:OBJ_WORK_G (Stage 07's overlay).
; HOW: A loop down the slots of CopyObjectPlaceBack and ApplyVelocity; SetVelocityFromAngle.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
DragChainAndMove0BFD:
    .a8
    .i8
    stx <zClimbStepBefore
    txa
    clc
    adc #$08
    tax
@at0:
    txa
    tay
    iny
    CALL VecCopyObjectPlaceBack
    CALL VecApplyVelocity
    dex
    cpx <zClimbStepBefore
    bne @at0
    txa
    tay
    iny
    CALL VecCopyObjectPlaceBack
    phy
    txa
    asl a
    tay
    lda #$F8
    sta OBJ_VX+1,y
    ply
    CALL VecApplyVelocityX
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    clc
    adc #$80
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    rts

; @original StartKindC2ThenState1_0BFD 71:C7DA
; WHAT IT DOES: Starts kind $C2 in a free slot from $30 at the object's place with the object's slot in its
; OBJ_WORK_D, and puts the object in state 1 (Stage 07's overlay).
; HOW: FindFreeSlotFrom30, StartObjectAtPlace, stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StartKindC2ThenState1_0BFD:
    .a8
    .i8
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$C2
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_WORK_D,y
@at0:
    lda #$01
    sta OBJ_STATE,x
    rts

; @original TurnToZeroBy2_0BFE 71:C843
; WHAT IT DOES: Counts OBJ_WORK_I down and turns the angle OBJ_WORK_D toward 0 by 2, kept even; steps the substate
; on when it is there (Stage 07's overlay).
; HOW: DEC; TurnAngleToward; AND #$FE and a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TurnToZeroBy2_0BFE:
    .a8
    .i8
    dec OBJ_WORK_I,x
    stz <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    cmp <zTemp02
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnTowardWorkH0BFE 71:C8A5
; WHAT IT DOES: Turns the angle OBJ_WORK_D by 8 toward OBJ_WORK_H less $80, and steps the substate on when
; OBJ_WORK_I counts down to 0 (Stage 07's overlay).
; HOW: TurnAngleToward; DEC.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnTowardWorkH0BFE:
    .a8
    .i8
    lda OBJ_WORK_H,x
    sec
    sbc #$80
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    dec OBJ_WORK_I,x
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnToZeroThenState1_0BFE 71:C8C5
; WHAT IT DOES: Turns the angle OBJ_WORK_D toward 0 by 8; once there goes to state 1, substate 0, with OBJ_WORK_E,
; OBJ_WORK_K and OBJ_WORK_L cleared (Stage 07's overlay).
; HOW: TurnAngleToward, a compare, stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TurnToZeroThenState1_0BFE:
    .a8
    .i8
    stz <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    cmp <zTemp02
    bne @at0
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_E,x
    stz OBJ_WORK_K,x
    stz OBJ_WORK_L,x
@at0:
    rts

; @original PieceOnCount0BFE 71:C940
; WHAT IT DOES: When OBJ_WORK_O's low five bits match one of eight counts, starts kind $9C in a free slot from $30
; with sound $15 (Stage 07's overlay).
; HOW: A search of the counts; FindFreeSlotFrom30, StartObjectAtPlace, SoundCommand.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
PieceOnCount0BFE:
    .a8
    .i8
    ldy #$00
@at1:
    lda OBJ_WORK_O,x
    and #$1F
    cmp PieceOnCount0BFECounts,y
    beq @at0
    iny
    cpy #$08
    bcc @at1
    rts
@at0:
    CALL VecFindFreeSlotFrom30
    bcc @at2
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$15
    CALL VecSoundCommand
@at2:
    rts

; @original AimLinkFromBuffer0BFE 71:C983
; WHAT IT DOES: Unless OBJ_WORK_K is 8, takes its angle OBJ_WORK_D from the overlay's buffer at the entry for its
; number OBJ_WORK_K, eases its speed toward the target (EaseWorkFToTarget0BFD) and sets its velocity from that
; angle and speed (Stage 07's overlay).
; HOW: Two table reads; the call; SetVelocityFromAngle.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AimLinkFromBuffer0BFE:
    .a8
    .i8
    lda OBJ_WORK_K,x
    cmp #$08
    beq @at0
    tay
    lda AimLinkFromBuffer0BFEOffsets,y
    tay
    lda Stage07AngleTrail+1,y
    sta OBJ_WORK_D,x
    CALL EaseWorkFToTarget0BFD
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
@at0:
    rts

; @original EaseThenBySubstate0BFE 71:C9B9
; WHAT IT DOES: Eases the speed OBJ_WORK_F:OBJ_WORK_G toward its target, then goes on to aim and run by the
; substate ($C9C6) (Stage 07's overlay).
; HOW: EaseWorkFToTarget0BFD, two loads, then the fall into $C9C6.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
EaseThenBySubstate0BFE:
    .a8
    .i8
    CALL EaseWorkFToTarget0BFD
    lda OBJ_WORK_G,x
    sta <zTemp00
    lda OBJ_WORK_F,x
    sta <zTemp01

; @original AimThenBySubstate0BFE 71:C9C6
; WHAT IT DOES: Sets the velocity from the angle OBJ_WORK_D at the speed in zTemp00/01, then runs the handler of
; its substate (Stage 07's overlay).
; HOW: SetVelocityFromAngle, then a jump table by the substate. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the handler address goes to zTemp00-01 and is jumped through, as the original; calls of other files'
; routines are CALL.
; Entry: X the object; zTemp00/01 the speed. Exit: A, X, Y and the flags as its last instruction or call left them.
AimThenBySubstate0BFE:
    .a8
    .i8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda AimThenBySubstate0BFEHandlers,y
    sta <zTemp00
    sep #$20
    .a8
    lda <zTemp01                ; A the high byte, N and Z from it, as the original
    jmp (ZeroPage)

; @original TurnToTargetByK0BFE 71:C9FC
; WHAT IT DOES: Counts OBJ_WORK_I down and turns the angle OBJ_WORK_D by 2, kept even, toward the target OBJ_WORK_K
; picks; steps the substate on when it is there (Stage 07's overlay).
; HOW: A table read; TurnAngleToward; AND #$FE and a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TurnToTargetByK0BFE:
    .a8
    .i8
    dec OBJ_WORK_I,x
    ldy OBJ_WORK_K,x
    lda TurnToTargetByK0BFETargets,y
    sta <zTemp02
    lda #$02
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    and #$FE
    sta OBJ_WORK_D,x
    cmp <zTemp02
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnTowardHThenState1_0BFE 71:CA3C
; WHAT IT DOES: Turns the angle OBJ_WORK_D by 8 toward OBJ_WORK_H; when OBJ_WORK_I counts down to 0 clears
; OBJ_WORK_J and OBJ_WORK_G and goes to state 1, substate 0 (Stage 07's overlay).
; HOW: TurnAngleToward; DEC; stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
TurnTowardHThenState1_0BFE:
    .a8
    .i8
    lda OBJ_WORK_H,x
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    dec OBJ_WORK_I,x
    bne @at0
    stz OBJ_WORK_J,x
    stz OBJ_WORK_G,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original LandOrClearLow0BFE 71:CACD
; WHAT IT DOES: Removes the object when its Y high byte is not 0; otherwise falls and lands with height 0, and on
; landing sets OBJ_WORK_M $20 and steps the substate on (Stage 07's overlay).
; HOW: A test of Y high; ClearObject or StopOnLanding.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandOrClearLow0BFE:
    .a8
    .i8
    SLOT2F
    lda OBJ_Y+1,y                ; the high byte alone (byte data)
    YKEEP
    beq @at0
    JUMP VecClearObject
@at0:
    lda #$00
    CALL VecStopOnLanding
    bcc @at1
    lda #$20
    sta OBJ_WORK_M,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original FlickerThenBecomeL0BFE 71:CAE5
; WHAT IT DOES: Counts OBJ_WORK_M down, showing one of two frames by its bit 0; at 0 moves up 4 pixels, sets Y
; speed -1 and becomes the kind in OBJ_WORK_L, state 0 (Stage 07's overlay).
; HOW: DEC; a table read; ApplyVelocityY; stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlickerThenBecomeL0BFE:
    .a8
    .i8
    dec OBJ_WORK_M,x
    beq @at0
    lda OBJ_WORK_M,x
    and #$01
    tay
    lda FlickerThenBecomeL0BFEFrames,y
    sta OBJ_FRAME,x
    rts
@at0:
    phy
    txa
    asl a
    tay
    lda #$FC
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    SLOT2
    rep #$20
    .a16
    lda #$FFFF
    sta OBJ_VY,y
    sep #$20
    .a8
    YKEEP
    lda OBJ_WORK_L,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original LoadRecordWorkF8E9_0BFE 71:CB2D
; WHAT IT DOES: Loads the object's record and sets OBJ_WORK_F 8 and OBJ_WORK_E 9 (Stage 07's overlay).
; HOW: LoadObjectRecord and two stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordWorkF8E9_0BFE:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$08
    sta OBJ_WORK_F,x
    lda #$09
    sta OBJ_WORK_E,x
    rts

; @original StepDownOwnerChain0BFE 71:CB3B
; WHAT IT DOES: Removes itself once the slot in OBJ_WORK_D is in state 4; otherwise takes the place of the slot
; OBJ_WORK_E after that one, stepping OBJ_WORK_E down every 8 frames (OBJ_WORK_F) and the state on when it reaches
; 0 (Stage 07's overlay).
; HOW: A compare; CopyObjectPlaceBack; two counters.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StepDownOwnerChain0BFE:
    .a8
    .i8
    ldy OBJ_WORK_D,x
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_D,x
    clc
    adc OBJ_WORK_E,x
    tay
    CALL VecCopyObjectPlaceBack
    dec OBJ_WORK_F,x
    bne @at1
    lda #$08
    sta OBJ_WORK_F,x
    dec OBJ_WORK_E,x
    bne @at1
    inc OBJ_STATE,x
@at1:
    rts

; @original ShotFromOwner0BFE 71:CB66
; WHAT IT DOES: Plays the frame list at $CBBC and sits at its owner's place (OBJ_WORK_D), removing itself if the
; owner is in state 4; it plays the list at $CBC3 on the owner, and when that ends fires at the player at speed
; $3C0 with its hit box on (2) and its state on, or removes itself unless the angle is $40 to $BF (Stage 07's
; overlay).
; HOW: StepObjectFrames on both slots; CopyObjectPlaceBack; AngleToPlayer, two compares, SetVelocityFromAngle. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ShotFromOwner0BFE:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_71_CBBC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    ldy OBJ_WORK_D,x
    lda OBJ_STATE,y
    cmp #$04
    bne @at0
    JUMP VecClearObject
@at0:
    CALL VecCopyObjectPlaceBack
    stx <zClimbStepBefore
    SXY_KEEP
    rep #$20
    .a16
    lda #.loword(List_71_CBC3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    php
    ldx <zClimbStepBefore
    plp
    bne @at1
    CALL VecAngleToPlayer
    cmp #$40
    bcs @at2
    JUMP VecClearObject
@at2:
    cmp #$C0
    bcc @at3
    JUMP VecClearObject
@at3:
    pha
    lda #$C0
    sta <zTemp00
    lda #$03
    sta <zTemp01
    pla
    CALL VecSetVelocityFromAngle
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at1:
    rts

; @original FlyUntilOutside0BFE 71:CBF2
; WHAT IT DOES: Removes the object when its X or Y high byte is 2 or $FE; otherwise plays the frame list at $CBBC
; and moves (Stage 07's overlay).
; HOW: Four compares, StepObjectFrames, ApplyVelocity. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlyUntilOutside0BFE:
    .a8
    .i8
    SLOT2F
    lda OBJ_X+1,y                ; the high byte alone (byte data)
    YKEEP
    cmp #$02
    bne @at0
    JUMP VecClearObject
@at0:
    cmp #$FE
    bne @at1
    JUMP VecClearObject
@at1:
    SLOT2F
    lda OBJ_Y+1,y                ; the high byte alone (byte data)
    YKEEP
    cmp #$02
    bne @at2
    JUMP VecClearObject
@at2:
    cmp #$FE
    bne @at3
    JUMP VecClearObject
@at3:
    rep #$20
    .a16
    lda #.loword(List_71_CBBC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    JUMP VecApplyVelocity

; @original FacePlayerInStates0BFE 71:CC4B
; WHAT IT DOES: In the states a table marks, turns the object to face the player (Stage 07's overlay).
; HOW: A table read by the state; SideOfPlayer.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FacePlayerInStates0BFE:
    .a8
    .i8
    ldy OBJ_STATE,x
    lda FacePlayerInStates0BFEStates,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original State6SoundWhenHit0BFE 71:CC64
; WHAT IT DOES: Once the object is hit (OBJ_HIT_STATUS bit 7) in a state below 6, sounds $13 and restarts its
; animation in state 6, substate 0 (Stage 07's overlay).
; HOW: A test of bit 7, a compare, SoundCommand, stores.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
State6SoundWhenHit0BFE:
    .a8
    .i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$06
    bcs @at0
    lda #$13
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original StartKind47Next0BFE 71:CC86
; WHAT IT DOES: Loads the record, starts kind $47 in the slot after the object (cleared first) and sets OBJ_WORK_H
; $20 (Stage 07's overlay).
; HOW: LoadObjectRecord, ClearObjectInY, StartObjectAtPlace, a store.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
StartKind47Next0BFE:
    .a8
    .i8
    CALL VecLoadObjectRecord
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$47
    CALL VecStartObjectAtPlace
    lda #$20
    sta OBJ_WORK_H,x
    rts

; @original LandThenNearPlayer0BFE 71:CC9A
; WHAT IT DOES: Falls and lands with height $0C, and steps the state on once the player is less than $60 away in X
; (Stage 07's overlay).
; HOW: StopOnLanding, DistanceXToPlayer, a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandThenNearPlayer0BFE:
    .a8
    .i8
    lda #$0C
    CALL VecStopOnLanding
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original ListThenBoxOn0BFE 71:CCAA
; WHAT IT DOES: Plays the frame list at $CCC0; when it ends turns the hit box on (2) and steps the state on (Stage
; 07's overlay).
; HOW: StepObjectFrames, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ListThenBoxOn0BFE:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_71_CCC0)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepWhileLanded0BFE 71:CCE2
; WHAT IT DOES: Plays the frame list at $CD06, taking an X speed by OBJ_WORK_E when the list's step reports carry,
; falls and lands with height $0C, then clears the X speed (Stage 07's overlay).
; HOW: StepObjectFrames, a table read, StopOnLanding, two stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
StepWhileLanded0BFE:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_71_CD06)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_WORK_E,x
    phx
    txa
    asl a
    tax
    lda StepWhileLanded0BFESpeeds,y
    sta OBJ_VX+1,x
    plx
@at0:
    lda #$0C
    CALL VecStopOnLanding
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    ply
    rts

; @original SlideByFacing0BFE 71:CDFB
; WHAT IT DOES: Sets the X speed by the object's facing and falls and lands with height $0C (Stage 07's overlay).
; HOW: A word table by the facing; StopOnLanding.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SlideByFacing0BFE:
    .a8
    .i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda SlideByFacing0BFESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$0C
    CALL VecStopOnLanding
    rts

; @original SlideAndSlow0BFE 71:CE34
; WHAT IT DOES: Moves at the X speed OBJ_WORK_I:OBJ_WORK_J, falling and landing with height $0C, and while that
; speed is not 0 adds a step by facing to it (Stage 07's overlay).
; HOW: StopOnLanding; a 16-bit add from a word table by the facing.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it; D as the caller left it. Exit: A, X, Y and
; the flags as its last instruction or call left them.
SlideAndSlow0BFE:
    .a8
    .i8
    phy
    txa
    asl a
    tay
    lda OBJ_WORK_J,x
    sta OBJ_VX,y
    lda OBJ_WORK_I,x
    sta OBJ_VX+1,y
    ply
    lda #$0C
    CALL VecStopOnLanding
    lda OBJ_WORK_I,x
    ora OBJ_WORK_J,x
    beq @at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    lda OBJ_WORK_J,x
    clc
    adc SlideAndSlow0BFESteps,y
    sta OBJ_WORK_J,x
    lda OBJ_WORK_I,x
    adc SlideAndSlow0BFESteps+1,y
    sta OBJ_WORK_I,x
@at0:
    rts

; @original JumpAtPlayer0BFE 71:CE90
; WHAT IT DOES: Sets X and Y speeds by the player's distance in steps of 32 pixels, frame $89, and steps the
; substate on, turning the X speed when facing left (Stage 07's overlay).
; HOW: A four-byte record by DistanceXToPlayer over 32; NegateVelocityX. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
JumpAtPlayer0BFE:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda JumpAtPlayer0BFESpeeds,y
    sta OBJ_VX,x
    lda JumpAtPlayer0BFESpeeds+2,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$89
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original FrameBySignLand0BFE 71:CEE4
; WHAT IT DOES: Shows a frame by whether it is rising or falling, falls and lands with height $0C on its front
; column, and steps the substate on when it lands (Stage 07's overlay).
; HOW: The Y speed's sign bit indexes the frames; StopOnLandingFrontColumn.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; C as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
FrameBySignLand0BFE:
    .a8
    .i8
    SLOT2F
    lda OBJ_VY+1,y                ; the high byte alone (byte data)
    YKEEP
    rol a
    rol a
    and #$01
    tay
    lda FrameBySignLand0BFEFrames,y
    sta OBJ_FRAME,x
    lda #$0C
    CALL VecStopOnLandingFrontColumn
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListThenState3_0BFE 71:CEFF
; WHAT IT DOES: Plays the frame list at $CF1B; when it ends restarts the animation in state 3, substate 0 (Stage
; 07's overlay).
; HOW: StepObjectFrames, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
ListThenState3_0BFE:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_71_CF1B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HopAtPlayer0BFE 71:CF24
; WHAT IT DOES: Sets an X speed by the player's distance in steps of 32 pixels, Y speed high $FB, frame $89, and
; steps the substate on, turning the X speed when facing left (Stage 07's overlay).
; HOW: A word table by DistanceXToPlayer over 32; NegateVelocityX.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; A as the caller set it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
HopAtPlayer0BFE:
    .a8
    .i8
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda HopAtPlayer0BFESpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FB
    sta OBJ_VY+1,x
    plx
    lda #$89
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original LandFrontColumn0BFE 71:CF60
; WHAT IT DOES: Falls and lands with height $0C on its front column, stepping the substate on when it lands (Stage
; 07's overlay).
; HOW: StopOnLandingFrontColumn, then INC on carry.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandFrontColumn0BFE:
    .a8
    .i8
    lda #$0C
    CALL VecStopOnLandingFrontColumn
    bcc @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LandListThenWakeNext0BFE 71:CF91
; WHAT IT DOES: Falls and lands with height $0C and plays the frame list at $CFBC; when it ends turns the slot
; after into kind $9C, state 0, sets sprite attribute bit 4, OBJ_WORK_D $70 and steps the substate on (Stage 07's
; overlay).
; HOW: StopOnLanding, StepObjectFrames, stores. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; Y as the caller set it; C as the caller left it. Exit: A, X, Y and the flags as its last
; instruction or call left them.
LandListThenWakeNext0BFE:
    .a8
    .i8
    lda #$0C
    CALL VecStopOnLanding
    rep #$20
    .a16
    lda #.loword(List_71_CFBC)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$9C
    sta OBJ_KIND+1,x
    stz OBJ_STATE+1,x
    lda OBJ_SPRITE_ATTR,x
    ora #$10
    sta OBJ_SPRITE_ATTR,x
    lda #$70
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original TurnDownTimed0BFE 71:CFCD
; WHAT IT DOES: Counts OBJ_WORK_D down, removing itself at 0; moves at angle OBJ_WORK_K at speed $120, turning it
; by -2 a frame, and at $E0 sets it to $40 and steps the substate on (Stage 07's overlay).
; HOW: DEC; SetVelocityFromAngle, ApplyVelocity; a subtract and a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnDownTimed0BFE:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda #$20
    sta <zTemp00
    lda #$01
    sta <zTemp01
    lda OBJ_WORK_K,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_K,x
    sec
    sbc #$02
    sta OBJ_WORK_K,x
    cmp #$E0
    bne @at1
    lda #$40
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original TurnUpTimed0BFE 71:CFFC
; WHAT IT DOES: Counts OBJ_WORK_D down, removing itself at 0; moves at angle OBJ_WORK_K at speed $120, turning it
; by 2 a frame, and at $A0 sets it to $40 and steps the substate back (Stage 07's overlay).
; HOW: DEC; SetVelocityFromAngle, ApplyVelocity; an add and a compare.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TurnUpTimed0BFE:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @at0
    JUMP VecClearObject
@at0:
    lda #$20
    sta <zTemp00
    lda #$01
    sta <zTemp01
    lda OBJ_WORK_K,x
    CALL VecSetVelocityFromAngle
    CALL VecApplyVelocity
    lda OBJ_WORK_K,x
    clc
    adc #$02
    sta OBJ_WORK_K,x
    cmp #$A0
    bne @at1
    lda #$40
    sta OBJ_WORK_K,x
    dec OBJ_SUBSTATE,x
@at1:
    rts

; @original FollowPrevBoxByFrame0BFF 71:D02B
; WHAT IT DOES: In state 0 loads the record; then takes the place and facing of the slot before it and gives itself
; the hit box of that slot's frame $86, $8A or $8B, or no box for any other frame (Stage 07's overlay).
; HOW: CopyObjectPlaceBack; three compares pick a four-byte row.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FollowPrevBoxByFrame0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    txa
    tay
    dey
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT-1,x
    sta OBJ_FACING_LEFT,x
    lda OBJ_FRAME-1,x
    cmp #$86
    beq @at1
    cmp #$8A
    beq @at2
    cmp #$8B
    beq @at3
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts
@at1:
    ldy #$00
    bra @at4
@at2:
    ldy #$04
    bra @at4
@at3:
    ldy #$08
@at4:
    lda FollowPrevBoxByFrame0BFFBoxes,y
    sta OBJ_HITBOX_DX,x
    lda FollowPrevBoxByFrame0BFFBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda FollowPrevBoxByFrame0BFFBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda FollowPrevBoxByFrame0BFFBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original LoadRecordDrawTiles09_0BFF 71:D0AE
; WHAT IT DOES: Loads the object's record and draws item 9 of tile script group 0 (Stage 07's overlay).
; HOW: LoadObjectRecord, then DrawTileScript.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordDrawTiles09_0BFF:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$09
    ldy #$00
    JUMP VecDrawTileScript

; @original BreakWallOnHit0BFF 71:D0B7
; WHAT IT DOES: With its X high byte not 0 draws item 9 of tile script group 0; otherwise on a hit of exactly 5
; draws item $0A, sounds $19, starts three debris bursts (16 pixels up, then down 16 and right 4, then down 16 and
; left 8), records its event and removes itself (Stage 07's overlay).
; HOW: DrawTileScript; ApplyVelocityY and ApplyVelocity around StartDebrisBurst; RecordObjectEvent, ClearObject.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
BreakWallOnHit0BFF:
    .a8
    .i8
    SLOT2F
    lda OBJ_X+1,y                ; the high byte alone (byte data)
    YKEEP
    beq @at0
    lda #$09
    ldy #$00
    JUMP VecDrawTileScript
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    beq @sk2923
    jmp @at1
@sk2923:
    lda #$0A
    ldy #$00
    CALL VecDrawTileScript
    lda #$19
    CALL VecSoundCommand
    phy
    txa
    asl a
    tay
    lda #$F0
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocityY
    lda #$01
    CALL StartDebrisBurst
    phy
    txa
    asl a
    tay
    lda #$04
    sta OBJ_VX+1,y
    lda #$10
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocity
    lda #$01
    CALL StartDebrisBurst
    phy
    txa
    asl a
    tay
    lda #$F8
    sta OBJ_VX+1,y
    lda #$10
    sta OBJ_VY+1,y
    ply
    CALL VecApplyVelocity
    lda #$01
    CALL StartDebrisBurst
    CALL VecRecordObjectEvent
    JUMP VecClearObject
@at1:
    rts

; @original TileSwapOnHit0BFF 71:D115
; WHAT IT DOES: In state 0 loads the record, sets the player's hit box Y offset to 4 and sets bit 7 of
; OBJ_HITBOX_ON; then, on a hit below 3, sets OBJ_WORK_D 2 and a frame by OBJ_START_ARG, draws tile item $26 plus
; OBJ_START_ARG the next frame, and once the hits stop draws item $1A plus OBJ_START_ARG with frame 0 (Stage 07's
; overlay).
; HOW: A three-value OBJ_WORK_D; compares of OBJ_HIT_TAKEN; DrawTileScript.
; Converted: calls of other files' routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
TileSwapOnHit0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$04
    sta OBJ_HITBOX_DY
    ldy OBJ_START_ARG,x
    lda OBJ_HITBOX_ON,x
    ora #$80
    sta OBJ_HITBOX_ON,x
    rts
@at0:
    lda OBJ_WORK_D,x
    cmp #$02
    bne @at1
    dec OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    clc
    adc #$26
    ldy #$00
    CALL VecDrawTileScript
@at1:
    lda OBJ_HIT_TAKEN,x
    beq @at2
    cmp #$03
    bcs @at2
    lda OBJ_WORK_D,x
    bne @at3
    lda #$02
    sta OBJ_WORK_D,x
    ldy OBJ_START_ARG,x
    lda TileSwapOnHit0BFFFrames,y
    sta OBJ_FRAME,x
    rts
@at2:
    lda OBJ_WORK_D,x
    beq @at3
    stz OBJ_WORK_D,x
    lda OBJ_START_ARG,x
    clc
    adc #$1A
    ldy #$00
    CALL VecDrawTileScript
    stz OBJ_FRAME,x
@at3:
    rts

; @original FlipPlayerByScroll0BFF 71:D181
; WHAT IT DOES: In state 0 loads the record; then sets the player's sprite flip to $80, or to 0 when OBJ_START_ARG
; is set and the scroll is at screen 3 or more or its X low byte is $C8 or more (Stage 07's overlay).
; HOW: Compares of the scroll; a store to slot 0.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
FlipPlayerByScroll0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    ldy #$80
    lda OBJ_START_ARG,x
    beq @at1
    lda ScrollXHiScreen
    cmp #$03
    bcs @at2
    lda ScrollX
    cmp #$C8
    bcc @at1
@at2:
    ldy #$00
@at1:
    sty OBJ_SPRITE_FLIP
    rts

; @original GrabAndSinkPlayer0BFF 71:D1D4
; WHAT IT DOES: In state 0 loads the record and faces by OBJ_START_ARG's bit 0; then plays the frame list at $D25D:
; in state 1 a hit below 3 sounds $AE and steps the state on; in state 2 clears the slot in OBJ_START_ARG, takes
; the player's hit box off, gives both Y speed $180 and starts kind $A0 there at the player's place ($D220); later
; states sink with the player ($D22F) (Stage 07's overlay).
; HOW: Arms by the state; StepObjectFrames; ClearObjectInY; the falls into $D220. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y as the caller set it (a held frame keeps it).
; Exit: A, X, Y and the flags as its last instruction or call left them.
GrabAndSinkPlayer0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    sta OBJ_FACING_LEFT,x
    rts
@at0:
    pha
    rep #$20
    .a16
    lda #.loword(List_71_D25D)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    pla
    dec a
    bne @at1
    lda OBJ_HIT_TAKEN,x
    beq JustReturn0BFF_22E
    cmp #$03
    bcs JustReturn0BFF_22E
    lda #$AE
    CALL VecSoundCommand
    inc OBJ_STATE,x
    rts
@at1:
    dec a
    bne SinkWithPlayer0BFF
    ldy OBJ_START_ARG,x
    CALL VecClearObjectInY
    stz OBJ_HITBOX_ON
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0180
    sta OBJ_VY,x                ; his own Y speed $0180, one word
    sep #$20
    .a8
    tya
    asl a
    tax
    lda #$01
    sta OBJ_VY+1,x              ; the other slot's Y speed high byte alone (byte data)
    plx
    lda #$80                    ; A the speed's low byte, as StartKindA0AtPlayer0BFF takes it

; @original StartKindA0AtPlayer0BFF 71:D220
; WHAT IT DOES: Sets slot Y's Y speed low byte to A, starts kind $A0 in slot Y at the player's place and steps the
; object's state on (Stage 07's overlay).
; HOW: A store, StartObjectAtPlace with X 0, INC.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; Y the slot; A the Y speed low byte. Exit: A, X, Y and the flags as its last instruction or
; call left them.
StartKindA0AtPlayer0BFF:
    .a8
    .i8
    pha
    phx
    tya
    asl a
    tax
    lda 2,s                     ; the speed's low byte (the A pushed)
    sta OBJ_VY,x                ; the low byte alone (byte data)
    plx
    pla
    phx
    ldx #$00
    lda #$A0
    CALL VecStartObjectAtPlace
    plx
    inc OBJ_STATE,x

; @original JustReturn0BFF_22E 71:D22E
; WHAT IT DOES: Returns at once (Stage 07's overlay).
; HOW: RTS.
; Entry: nothing.. Exit: A, X, Y and the flags as its last instruction or call left them.
JustReturn0BFF_22E:
    .a8
    .i8
    rts

; @original SinkWithPlayer0BFF 71:D22F
; WHAT IT DOES: Moves the object and the slot in its OBJ_START_ARG by their Y speeds, sets the player's OBJ_WORK_E
; $10 and OBJ_WORK_F 0, hands his frame, sprite set and facing to that slot and clears his frame, then puts him at
; the object's place (Stage 07's overlay).
; HOW: ApplyVelocityY on both slots; copies from slot 0; CopyObjectPlace to slot 0.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SinkWithPlayer0BFF:
    .a8
    .i8
    CALL VecApplyVelocityY
    ldy OBJ_START_ARG,x
    SXY_KEEP
    CALL VecApplyVelocityY
    SXY_KEEP
    lda #$10
    sta OBJ_WORK_E
    stz OBJ_WORK_F
    lda OBJ_FRAME
    beq @at0
    sta OBJ_FRAME,y
    lda OBJ_SPRITE_SET
    sta OBJ_SPRITE_SET,y
@at0:
    lda OBJ_FACING_LEFT
    sta OBJ_FACING_LEFT,y
    stz OBJ_FRAME
    ldy #$00
    JUMP VecCopyObjectPlace

; @original LoadOrPlayList0BFF 71:D266
; WHAT IT DOES: In state 0 loads the object's record; in later states plays the frame list at $D279 (Stage 07's
; overlay).
; HOW: A test of the state; LoadObjectRecord or StepObjectFrames. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadOrPlayList0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    rep #$20
    .a16
    lda #.loword(List_71_D279)
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original ClearCarry0BFF 71:D307
; WHAT IT DOES: Returns with the carry clear (Stage 07's overlay).
; HOW: CLC.
; Entry: nothing.. Exit: C clear; A, X, Y and the other flags kept.
ClearCarry0BFF:
    .a8
    .i8
    clc
    rts

; @original StandOnUnlessSide2_0BFF 71:D309
; WHAT IT DOES: Tests the player's contact with the object (width $11, height $1E), unless SideOfPlayer reports bit
; 1 (Stage 07's overlay).
; HOW: SideOfPlayer, then ContactWithPlayer or CLC.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: C set when the player stands on it.
StandOnUnlessSide2_0BFF:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$02
    bne ClearCarry0BFF
    lda #$11
    sta <zTemp08
    lda #$1E
    sta <zTemp09
    JUMP ContactWithPlayer

; @original OpenWhenPartnerReady0BFF 71:D31B
; WHAT IT DOES: In state 0 loads the record and, when zField8F bit 7 is set, goes straight to its open place (frame
; $1E, $D369); in state 1 waits for the slot in OBJ_START_ARG to reach state 2, then sets zField8F bit 7 and steps
; the state on; later states run on at $D343 (Stage 07's overlay).
; HOW: Arms by the state; an OR into zField8F.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
OpenWhenPartnerReady0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne OpenWhenPartnerReady0BFF_at0
    CALL VecLoadObjectRecord
    BBR_KEEP 7, <zField8F, JustReturn0BFF_342
    lda #$1E
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    jmp SetRow7EAndDraw0BFF
OpenWhenPartnerReady0BFF_at0:
    dec a
    bne DropToRow7E0BFF
    ldy OBJ_START_ARG,x
    lda OBJ_STATE,y
    cmp #$02
    bne JustReturn0BFF_342
    SMB_KEEP 7, <zField8F
    inc OBJ_STATE,x

; @original JustReturn0BFF_342 71:D342
; WHAT IT DOES: Returns at once (Stage 07's overlay).
; HOW: RTS.
; Entry: nothing.. Exit: A, X, Y and the flags as its last instruction or call left them.
JustReturn0BFF_342:
    .a8
    .i8
    rts

; @original DropToRow7E0BFF 71:D343
; WHAT IT DOES: In state 2 plays the frame list at $D391 and falls, its Y speed growing by $28 a frame, until its Y
; low byte reaches $7E ($D369); in later states checks its tiles ($D377) (Stage 07's overlay).
; HOW: DEC of the state in A; StepObjectFrames, a 16-bit add, ApplyVelocity, a compare.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register); calls of other files'
; routines are CALL.
; Entry: X the object; A the state less 1. Exit: A, X, Y and the flags as its last instruction or call left them.
DropToRow7E0BFF:
    .a8
    .i8
    dec a
    beq @sk3218
    jmp RedrawIfTileChanged0BFF
@sk3218:
    rep #$20
    .a16
    lda #.loword(List_71_D391)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    SLOT2
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0028
    sta OBJ_VY,y                ; one word add
    sep #$20
    .a8
    YKEEP
@at0:
    CALL VecApplyVelocity
    SLOT2F
    lda OBJ_Y,y                ; the low byte alone (byte data)
    YKEEP
    cmp #$7E
    bcc JustReturn0BFF_342

; @original SetRow7EAndDraw0BFF 71:D369
; WHAT IT DOES: Sets Y low $7E, steps the state on and draws item $0D of tile script group 0 (Stage 07's overlay).
; HOW: Stores, then the fall into $D371.
; Converted: the slot's words are handled 16-bit where the original uses them as words (the slot doubled in an index register).
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SetRow7EAndDraw0BFF:
    .a8
    .i8
    phy
    txa
    asl a
    tay
    lda #$7E
    sta OBJ_Y,y
    ply
    inc OBJ_STATE,x

; @original DrawTiles0D0BFF 71:D371
; WHAT IT DOES: Draws item $0D of tile script group 0 (Stage 07's overlay).
; HOW: DrawTileScript.
; Converted: calls of other files' routines are CALL.
; Entry: nothing.. Exit: A, X, Y and the flags as its last instruction or call left them.
DrawTiles0D0BFF:
    .a8
    .i8
    lda #$0D
    ldy #$00
    JUMP VecDrawTileScript

; @original RedrawIfTileChanged0BFF 71:D377
; WHAT IT DOES: With the scroll at screen 0, reads the VRAM word at $0394 and, unless its low byte is $D0, draws
; item $0D of tile script group 0 (Stage 07's overlay).
; HOW: SelectVramReadAddress, SelectVramData, a compare.
; Converted: the video chip read (the address set through st1/st2, then the data port) is the hardware half
; ReadVramWord0394_0BFF; the compare stays.
; Entry: nothing.. Exit: A, X, Y and the flags as its last instruction or call left them.
RedrawIfTileChanged0BFF:
    .a8
    .i8
    lda ScrollXHiScreen
    beq @sk3265
    jmp JustReturn0BFF_342
@sk3265:
    CALL ReadVramWord0394_0BFF  ; hardware: A the low byte and Y the high byte of the background word at VRAM $0394
    cmp #$D0
    bne DrawTiles0D0BFF
    rts

; @original AwaitHitThenList0BFF 71:D39A
; WHAT IT DOES: In state 0 loads the record and, when zField8F bit 7 is set, takes frame $21 and goes to state 2;
; in state 1 a hit of 5 or more steps the state on; in state 2 plays the frame list at $D3D3 and steps the state on
; when it ends (Stage 07's overlay).
; HOW: Arms by the state; StepObjectFrames. 16-bit: the routine's word quantities are handled as word runs (rep #$20 / sep #$20), not byte by byte.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
AwaitHitThenList0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne AwaitHitThenList0BFF_at0
    CALL VecLoadObjectRecord
    BBR_KEEP 7, <zField8F, AwaitHitThenList0BFF_at1
    lda #$21
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    inc OBJ_STATE,x
    rts
AwaitHitThenList0BFF_at0:
    dec a
    bne AwaitHitThenList0BFF_at2
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcs @sk3293
    jmp JustReturn0BFF_342
@sk3293:
    inc OBJ_STATE,x
AwaitHitThenList0BFF_at1:
    rts
AwaitHitThenList0BFF_at2:
    dec a
    bne AwaitHitThenList0BFF_at1
    rep #$20
    .a16
    lda #.loword(List_71_D3D3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne AwaitHitThenList0BFF_at1
    inc OBJ_STATE,x
    rts

; @original CheckTileAndPartner0BFF 71:D42A
; WHAT IT DOES: Reads the VRAM word at $0418: unless its low byte is $19, reports whether the slot in OBJ_START_ARG
; is empty (Stage 07's overlay).
; HOW: SelectVramReadAddress, SelectVramData, a compare; a test of the slot's kind.
; Converted: the video chip read is the hardware half ReadVramWord0418_0BFF; the compares stay.
; Entry: X the object. Exit: C set when the tile is not $19 and the slot's kind is 0; otherwise clear.
CheckTileAndPartner0BFF:
    .a8
    .i8
    CALL ReadVramWord0418_0BFF  ; hardware: A the low byte and Y the high byte of the background word at VRAM $0418
    cmp #$19
    beq @at0
    ldy OBJ_START_ARG,x
    lda OBJ_KIND,y
    bne @at0
    sec
    rts
@at0:
    clc
    rts

; @original LoadRecordScreenY0BFF 71:D471
; WHAT IT DOES: Loads the object's record and takes the scroll's Y low byte off its Y low byte (Stage 07's
; overlay).
; HOW: LoadObjectRecord, a negate and an add.
; Converted: Y is borrowed (pushed and pulled) to hold the slot doubled for the position word; calls of other files'
; routines are CALL.
; Entry: X the object; D as the caller left it. Exit: A, X, Y and the flags as its last instruction or call left
; them.
LoadRecordScreenY0BFF:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda ScrollY                 ; ScrollYLo
    eor #$FF
    inc a
    pha                         ; the negated scroll, kept while Y is borrowed to hold the slot doubled
    phy
    txa
    asl a
    tay
    lda 2,s
    clc
    adc OBJ_Y,y                 ; OBJ_Y_LO,x
    sta OBJ_Y,y
    sta 2,s                     ; the sum is what A holds at the end
    ply
    pla
; @entry LoadRecordScreenY0BFF_LD481 71:D481
LoadRecordScreenY0BFF_LD481:
    .a8
    .i8
    rts

; @original SecretWallOnHit0BFF 71:D482
; WHAT IT DOES: With PlayerDoorReady set and a hit below 3, when the VRAM word at $05BE has low byte $17, steps
; zField8C on, sets zSubStep 3, starts list channel $85 on channel 6 and steps the state on (Stage 07's overlay).
; HOW: Compares; SelectVramReadAddress, SelectVramData; StartListChannelKind2.
; Converted: the video chip read is the hardware half ReadVramWord05BE_0BFF; the compares stay.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
SecretWallOnHit0BFF:
    .a8
    .i8
    lda PlayerDoorReady
    beq @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$03
    bcs @at0
    CALL ReadVramWord05BE_0BFF  ; hardware: A the low byte and Y the high byte of the background word at VRAM $05BE
    cmp #$17
    bne @at0
    inc <zField8C
    lda #$03
    sta <zSubStep
    phx
    lda #$85
    ldx #$06
    CALL VecStartListChannelKind2
    plx
    inc OBJ_STATE,x
@at0:
    rts

; @original LoadRecordFlagPartner0BFF 71:D609
; WHAT IT DOES: In state 0 loads the object's record and, when ProgressCharacter bit 1 is set, sets OBJ_WORK_E $0F
; in the slot in its OBJ_START_ARG (Stage 07's overlay).
; HOW: LoadObjectRecord; a test of bit 1; a store to slot Y.
; Converted: calls of other files' routines are CALL.
; Entry: X the object. Exit: A, X, Y and the flags as its last instruction or call left them.
LoadRecordFlagPartner0BFF:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda ProgressCharacter
    and #$02
    beq @at0
    ldy OBJ_START_ARG,x
    lda #$0F
    sta OBJ_WORK_E,y
@at0:
    rts

; ---- the disc's tables and lists this file reads (made into this file's bank by the build) ----
; @disc load stage 7
; @disc bytes SinkUnderPlayer0BFBWidths 70:B11F 8 at=StartSinkingTop0BFBHeights:4,RiseBackAndKick0BFBHeights:4
; @disc bytes SinkUnderPlayer0BFBDrops 70:B198 8
; @disc bytes ShoveToEdgeWhenHit0BFBSpeeds 70:B24B 4
; @disc bytes SwingSlotsBySine0BFBFrameSteps 70:B3B6 6 at=SwingSlotsBySine0BFBPhases:4
; @disc bytes WobbleThenLeap0BFBSteps 70:B43F 24 at=WobbleThenLeap0BFBSpeeds:8
; @disc bytes StartObjectsFromList0BFBRecords 70:B62D 25
; @disc bytes PieceOnCount0BFBCounts 70:B7A6 24 at=PieceOnCount0BFBSpeeds:8
; @disc bytes FallDroppingPieces0BFCCounts 70:B831 8
; @disc bytes StartAngleByArg0BFCAngles 70:B85E 3
; @disc bytes StartKind34OnTimer0BFCWaits 70:B927 4
; @disc bytes BurstSixPieces0BFCPieces 70:BE85 48
; @disc bytes LeapAtPlayer0BFCSpeeds 70:BEF0 16
; @disc bytes SkipFrameWhenSlowed0BFCMode1 70:A146 64 at=SkipFrameWhenSlowed0BFCMode2:32
; @disc bytes SideStepByArg0BFDSpeeds 71:C0D4 2
; @disc bytes RandomWaitDE0BFDValues 71:C0EA 8
; @disc bytes RandomSpeedFG0BFDValues 71:C106 8
; @disc bytes PickThrow0BFDPicks 71:C206 30 at=PickThrow0BFDCounts:16,PickThrow0BFDWorkJ:28
; @disc bytes ThrowKindByPick0BFDKinds 71:C266 3
; @disc bytes LaunchWithKind3F0BFDSpeeds 71:C395 16
; @disc bytes StartWithKind3FAtOne0BFDSpeeds 71:C463 2
; @disc bytes ScaleByLinkRow0BFDRows 71:C6BC 16
; @disc bytes NextStateOnTimer0BFDWaits 71:C72A 23 at=NextStateOnTimer0BFDSteps:4,NextStateOnTimer0BFDStates:20
; @disc bytes PieceOnCount0BFECounts 71:C961 8
; @disc bytes AimLinkFromBuffer0BFEOffsets 71:C9A9 16
; @disc bytes TurnToTargetByK0BFETargets 71:CA20 9
; @disc bytes FlickerThenBecomeL0BFEFrames 71:CB11 2
; @disc bytes FacePlayerInStates0BFEStates 71:CC5C 8
; @disc bytes StepWhileLanded0BFESpeeds 71:CD04 2
; @disc bytes SlideByFacing0BFESpeeds 71:CDF7 4
; @disc bytes SlideAndSlow0BFESteps 71:CE66 4
; @disc bytes JumpAtPlayer0BFESpeeds 71:CEC4 32
; @disc bytes FrameBySignLand0BFEFrames 71:CEFD 2
; @disc bytes HopAtPlayer0BFESpeeds 71:CF50 16
; @disc bytes FollowPrevBoxByFrame0BFFBoxes 71:D077 12
; @disc bytes TileSwapOnHit0BFFFrames 71:D175 12
; @disc bytes List_70_B47F 70:B47F 11
; @disc bytes List_70_B5BE 70:B5BE 11
; @disc bytes List_70_B6A6 70:B6A6 17
; @disc bytes List_70_B8AA 70:B8AA 11
; @disc bytes List_70_BB88 70:BB88 13
; @disc bytes List_70_BCC1 70:BCC1 13
; @disc bytes List_70_BCEB 70:BCEB 9
; @disc bytes List_70_BCF4 70:BCF4 11
; @disc bytes List_70_BCFF 70:BCFF 9
; @disc bytes List_70_BD11 70:BD11 7
; @disc bytes List_70_BD18 70:BD18 17
; @disc bytes List_70_BD29 70:BD29 3
; @disc bytes List_70_BD2C 70:BD2C 3
; @disc bytes List_70_BDBC 70:BDBC 13
; @disc bytes List_71_C192 71:C192 9
; @disc bytes List_71_C19B 71:C19B 9
; @disc bytes List_71_C291 71:C291 5
; @disc bytes List_71_C296 71:C296 5
; @disc bytes List_71_C29B 71:C29B 5
; @disc bytes List_71_C2A0 71:C2A0 5
; @disc bytes List_71_C31A 71:C31A 11
; @disc bytes List_71_C325 71:C325 11
; @disc bytes List_71_C406 71:C406 5
; @disc bytes List_71_C40B 71:C40B 5
; @disc bytes List_71_C494 71:C494 35
; @disc bytes List_71_C52D 71:C52D 17
; @disc bytes List_71_C53E 71:C53E 5
; @disc bytes List_71_CBBC 71:CBBC 7
; @disc bytes List_71_CBC3 71:CBC3 47
; @disc bytes List_71_CCC0 71:CCC0 9
; @disc bytes List_71_CD06 71:CD06 9
; @disc bytes List_71_CF1B 71:CF1B 9
; @disc bytes List_71_CFBC 71:CFBC 17
; @disc bytes List_71_D25D 71:D25D 9
; @disc bytes List_71_D279 71:D279 17
; @disc bytes List_71_D391 71:D391 9
; @disc bytes List_71_D3D3 71:D3D3 7
; @disc ptrs FacePlayerPlayList0BFCLists 70:BCE3 4
; @disc ptrs HopThenBecome9B_0BFCLists 70:BF58 4
; @disc ptrs ListByWorkHThenState1_0BFDLists 71:C18E 2
; @disc ptrs ListByPickAndJ0BFDLists 71:C285 6
; @disc ptrs NumberKind3CThenClear0BFDLists 71:C316 2
; @disc ptrs FlyByListWorkD0BFDLists 71:C402 2
; @disc ptrs TimedListFollowOwner0BFDLists 71:C529 2
; @disc code FlaggedThenByState0BFBHandlers 70:B3D2 5 map=4000:69 pick=40D2:VecLoadObjectRecord,B3E9:EnterNextStateWhenPlayerNear,B3FF:WobbleThenLeap0BFB,B457:AnimateUntilLanded0BFB,B48A:DebrisAboveAndBelow0BFB
; @disc code PiecesBoxThenByState0BFCHandlers 70:BA72 5 map=4000:69 pick=BAE3:StartAtRandomSpeedTowardPlayer,BB30:AnimateThenFrameRecord,BB58:WalkUntilProbeBit1_0BFC,BB95:AnimateThenRemove,BBB3:ChangeToType9C
; @disc code HitThenByState0BFCHandlers 70:BC59 7 map=4000:69 pick=BC74:LoadRecordWait50_0BFC,BC7D:LandThenStateOn0BFC,BC88:WalkTowardUntilNear0BFC,BD6C:WalkAwayUntilFar0BFC,BD86:ThrowOnFrame47_0BFC,BDC9:LeapBySubstate0BFC,BE3A:BurstSixPieces0BFC
; @disc code FrameChecksThenByState0BFCHandlers 70:BF84 5 map=4000:69 pick=C05F:LoadAndStartFollowers0BFD,C10E:CountWaitAndSpeed0BFD,C16F:ListByWorkHThenState1_0BFD,C1A4:ThrowBySubstate0BFD,C2CB:NumberKind3CThenClear0BFD
; @disc code AimThenBySubstate0BFEHandlers 71:C9DE 4 map=4000:69 pick=C9E6:WorkIByStep0BFE,C9FC:TurnToTargetByK0BFE,CA29:CountThenRewind0BFE,CA3C:TurnTowardHThenState1_0BFE
