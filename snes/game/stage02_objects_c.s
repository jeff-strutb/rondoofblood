; Stage 2's object handlers, the third part: asm/rondo/object/stage02_objects_c.s (the overlay of sectors 051C and 051D, its
; routines from $BDE5 to $C200) converted for the SA-1. Conventions: snes/game/CONVENTIONS.md; the layout of the tables and
; lists is described at the head of snes/game/stage02_objects_a.s. The tables from $C000 are in the second bank of the
; overlay (71).

.p816
.include "state.inc"
.include "slot.inc"

.export BurstIntoTwoPieces051B, LoadThenByStartArgSign051B, SlowAndLandWhileList14_051B, FaceOffThePlayer051B
.export LandSlowList8_051B, SlowByFacing051B, List10ThenLand051B, List0AThenLand051B, NextSubstateOnLanding051B
.export List0EThenState2_051B, StartState8_051B, DecideByDistance051B, StartState7_051B, WaitWhileCharged051B
.export StartState6_051B, ReloadWaitThenNext051B, CountThenState2_051B, List6ThenState2_051B, BySubstate051BBFCA
.export List0TwiceThenTurn051B, List2ThenTurnBack051B, MoveLandThenLookOrJump051B, ChooseAttackByPlayer051B
.export PlayerHeadingToObject051B, SpeedByPlayerSide051B, BySubstate051BC0D5, BreakAndLeapWhenCameraReaches051B
.export ListCStateTwoOnLanding051B, StartState2_051B, SetHitBoxByFrameTable051B, StepListByNumber051B

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc bytes BurstIntoTwoPieces051BArgs 70:BE2A 12 at=BurstIntoTwoPieces051BCounts:2,BurstIntoTwoPieces051BXHigh:4,BurstIntoTwoPieces051BXLow:6,BurstIntoTwoPieces051BYHigh:8,BurstIntoTwoPieces051BYLow:10
; @disc bytes SlowByFacing051BSteps 70:BF03 4
; @disc code BySubstate051BBFCASubstates 70:BFDC 3 pick=BFE2:List0TwiceThenTurn051B,BFFE:List2ThenTurnBack051B
; @disc bytes SpeedByPlayerSide051BSpeeds 71:C0BD 24
; @disc code BySubstate051BC0D5Substates 71:C0E7 3 pick=B690:DrawTileScriptByHighBits,C0ED:BreakAndLeapWhenCameraReaches051B,C150:ListCStateTwoOnLanding051B
; @disc bytes BreakAndLeapWhenCameraReaches051BSpeeds 71:C14C 4
; @disc bytes SetHitBoxByFrameTable051BDx 71:C1A1 95 at=SetHitBoxByFrameTable051BDy:6,SetHitBoxByFrameTable051BHalfW:12,SetHitBoxByFrameTable051BHalfH:18,SetHitBoxByFrameTable051BWorkC:24,SetHitBoxByFrameTable051BWorkB:30,SetHitBoxByFrameTable051BRows:36
; @disc ptrs StepListByNumber051BLists 71:C213 11
; @disc bytes Lists_C229 71:C229 217

; @original BurstIntoTwoPieces051B 70:BDE5
; WHAT IT DOES: Starts two kind $4F objects in free slots from $30 with this one's facing and each piece's argument,
; count and speeds from the tables at $BE2A, then clears this one.
; HOW: A loop of two; the piece number in zBurstCount. The new slot's speed words by the slot doubled in X, the four
; bytes held on the stack meanwhile. The two speed words come off the stack as two 16-bit pulls (the high byte pushed first), stored to OBJ_VY and OBJ_VX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BurstIntoTwoPieces051B:
.a8
.i8
    ldy #$00
BurstIntoTwoPieces051B_at0:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc BurstIntoTwoPieces051B_at1
    lda #$4F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    phx
    ldx <zBurstCount
    lda BurstIntoTwoPieces051BArgs,x
    sta OBJ_START_ARG,y
    lda BurstIntoTwoPieces051BCounts,x
    sta OBJ_PIECE_NEXT,y
    lda BurstIntoTwoPieces051BXHigh,x
    pha
    lda BurstIntoTwoPieces051BXLow,x
    pha
    lda BurstIntoTwoPieces051BYHigh,x
    pha
    lda BurstIntoTwoPieces051BYLow,x
    pha
    tya
    asl a
    tax
    rep #$20
    .a16
    pla
    sta OBJ_VY,x
    pla
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    ldy <zBurstCount
    iny
    cpy #$02
    bcc BurstIntoTwoPieces051B_at0
BurstIntoTwoPieces051B_at1:
    JUMP VecClearObject

; @original LoadThenByStartArgSign051B 70:BE36
; WHAT IT DOES: Loads the record and goes to substate 1; with bit 7 of OBJ_START_ARG, also drops the hit box and loop
; flag bit 6 and goes to state 4.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadThenByStartArgSign051B:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_SUBSTATE,x
    lda OBJ_START_ARG,x
    bmi LoadThenByStartArgSign051B_at0
    rts
LoadThenByStartArgSign051B_at0:
    stz OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    and #$BF
    sta OBJ_LOOP_FLAGS,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts

; @original SlowAndLandWhileList14_051B 70:BE58
; WHAT IT DOES: Slows the X speed, steps list $14 ($C200) until it ends, then goes to state 2, else moves and lands.
; HOW: SlowByFacing051B, StepListByNumber051B, MoveAndLand with height 4.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
SlowAndLandWhileList14_051B:
.a8
.i8
    jsr SlowByFacing051B
    ldy #$14
    jsr StepListByNumber051B
    bne SlowAndLandWhileList14_051B_at0
    jmp StartState2_051B
SlowAndLandWhileList14_051B_at0:
    lda #$04
    CALL VecMoveAndLand
    rts

; @original FaceOffThePlayer051B 70:BE6B
; WHAT IT DOES: Facing as the player faces, goes to $BF92. Else substate 0 steps list $12 and, within $40, goes to
; substate 1; substate 1 slows, steps list 4 until it ends (state 2) unless the player faces away in state 3, which goes
; to state $0A facing the other way. Moves and lands while the list runs.
; HOW: Calls and compares.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FaceOffThePlayer051B:
.a8
.i8
    lda OBJ_FACING_LEFT
    eor OBJ_FACING_LEFT,x
    bne FaceOffThePlayer051B_at0
    jmp StartState6_051B
FaceOffThePlayer051B_at0:
    lda OBJ_SUBSTATE,x
    bne FaceOffThePlayer051B_at1
    ldy #$12
    jsr StepListByNumber051B
    CALL VecDistanceXToPlayer
    cmp #$40
    bcs FaceOffThePlayer051B_at3
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    bra FaceOffThePlayer051B_at3
FaceOffThePlayer051B_at1:
    jsr SlowByFacing051B
    CALL VecSideOfPlayer
    and #$01
    cmp OBJ_FACING_LEFT,x
    beq FaceOffThePlayer051B_at2
    lda OBJ_STATE
    cmp #$03
    beq FaceOffThePlayer051B_at4
FaceOffThePlayer051B_at2:
    ldy #$04
    jsr StepListByNumber051B
    bne FaceOffThePlayer051B_at3
    jmp StartState2_051B
FaceOffThePlayer051B_at3:
    lda #$04
    CALL VecMoveAndLand
    rts
FaceOffThePlayer051B_at4:
    lda #$0B
    sta OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    lda #$0A
    sta OBJ_STATE,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original LandSlowList8_051B 70:BED5
; WHAT IT DOES: Moves and lands, slows, steps list 8 and goes to state 2 when it ends.
; HOW: MoveAndLand, SlowByFacing051B, StepListByNumber051B.
; Entry: X the object; Y and C as the dispatch left them (MoveAndLand's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
LandSlowList8_051B:
.a8
.i8
    lda #$04
    CALL VecMoveAndLand
    jsr SlowByFacing051B
    ldy #$08
    jsr StepListByNumber051B
    bne LandSlowList8_051B_at0
    jsr StartState2_051B
LandSlowList8_051B_at0:
    rts

; @original SlowByFacing051B 70:BEE8
; WHAT IT DOES: Takes the value for the facing in the table at $BF03 from the X speed.
; HOW: A 16-bit subtraction, the speed's bytes by X doubled. OBJ_VX less the table's word is one 16-bit subtraction (C, N, V identical; Z and A are not read by the callers).
; Entry: X the object. Exit: X kept; its callers set Y and the flags again before reading them.
SlowByFacing051B:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    and #$01
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    sec
    lda OBJ_VX,x
    sbc SlowByFacing051BSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    rts

; @original List10ThenLand051B 70:BF07
; WHAT IT DOES: Substate 0 steps list $10 and lands ($BF1D); substate 1 is $BF2E.
; HOW: StepListByNumber051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
List10ThenLand051B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne List0EThenState2_051B
    ldy #$10
    jsr StepListByNumber051B
    bra NextSubstateOnLanding051B

; @original List0AThenLand051B 70:BF13
; WHAT IT DOES: Substate 0 steps list $0A and lands ($BF1D); substate 1 is $BF2E.
; HOW: StepListByNumber051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). It runs on into
; NextSubstateOnLanding051B.
List0AThenLand051B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne List0EThenState2_051B
    ldy #$0A
    jsr StepListByNumber051B

; @original NextSubstateOnLanding051B 70:BF1D
; WHAT IT DOES: Stops on landing; landed, the next substate with the animation from its start.
; HOW: StopOnLanding with height 4.
; Entry: X the object; Y and C as the frame list's step left them (StopOnLanding's column and carry). Exit: X kept; no
; caller reads more (it ends an object's handler).
NextSubstateOnLanding051B:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc NextSubstateOnLanding051B_at0
    inc OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
NextSubstateOnLanding051B_at0:
    rts

; @original List0EThenState2_051B 70:BF2E
; WHAT IT DOES: Steps list $0E and goes to state 2 when it ends.
; HOW: StepListByNumber051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
List0EThenState2_051B:
.a8
.i8
    ldy #$0E
    jsr StepListByNumber051B
    bne NextSubstateOnLanding051B_at0
    jmp StartState2_051B

; @original StartState8_051B 70:BF38
; WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 6, then state 8 from its start.
; HOW: SpeedByPlayerSide051B and stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartState8_051B:
.a8
.i8
    lda #$06
    sta OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    lda #$08
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original DecideByDistance051B 70:BF4F
; WHAT IT DOES: Within $40 backs off ($BF92). Further, unless slot 3 holds a kind under $58 (then $BF81), the pad's bit
; 6 clear goes to state 8 ($BF38), set to state 7 ($BF65).
; HOW: DistanceXToPlayer, the kind in slot 3 and BiosPadState. Runs on into StartState7_051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DecideByDistance051B:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$40
    bcc StartState6_051B
    ldy OBJ_KIND+3
    beq WaitWhileCharged051B
    cmp #$58
    bcs WaitWhileCharged051B
    lda BiosPadState
    asl a
    bpl StartState8_051B

; @original StartState7_051B 70:BF65
; WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 4, then state 7 rising at -4.
; HOW: SpeedByPlayerSide051B and stores; the Y speed's high byte by X doubled. Only the high byte of OBJ_VY is stored (byte data).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartState7_051B:
.a8
.i8
    lda #$04
    sta OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    lda #$07
    sta OBJ_STATE,x
    phx
    txa
    asl a
    tax
    lda #$FC
    sta OBJ_VY+1,x
    plx
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @original WaitWhileCharged051B 70:BF81
; WHAT IT DOES: Substate 0: while the player moves toward it, counts OBJ_SWOOP_SPEED_LO out and backs off ($BF92) at
; zero; otherwise reloads the count ($BFAE). Substate 1 counts down ($BFB7).
; HOW: PlayerHeadingToObject051B. Runs on into StartState6_051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WaitWhileCharged051B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne CountThenState2_051B
    jsr PlayerHeadingToObject051B
    bcc ReloadWaitThenNext051B
    bne ReloadWaitThenNext051B
    dec OBJ_SWOOP_SPEED_LO,x
    bne StartState6_051B_at0

; @original StartState6_051B 70:BF92
; WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 2, then state 6 rising at -6.
; HOW: SpeedByPlayerSide051B and stores; the Y speed's high byte by X doubled. Only the high byte of OBJ_VY is stored (byte data).
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartState6_051B:
.a8
.i8
    lda #$02
    sta OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    lda #$06
    sta OBJ_STATE,x
    phx
    txa
    asl a
    tax
    lda #$FA
    sta OBJ_VY+1,x
    plx
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
StartState6_051B_at0:
    rts

; @original ReloadWaitThenNext051B 70:BFAE
; WHAT IT DOES: A wait of $50 in OBJ_SWOOP_SPEED_LO and the next substate.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ReloadWaitThenNext051B:
.a8
.i8
    lda #$50
    sta OBJ_SWOOP_SPEED_LO,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountThenState2_051B 70:BFB7
; WHAT IT DOES: Counts OBJ_SWOOP_SPEED_LO down and goes to state 2 at zero.
; HOW: A decrement.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CountThenState2_051B:
.a8
.i8
    dec OBJ_SWOOP_SPEED_LO,x
    bne StartState6_051B_at0
    jmp StartState2_051B

; @original List6ThenState2_051B 70:BFBF
; WHAT IT DOES: Steps list 6 and goes to state 2 when it ends.
; HOW: StepListByNumber051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
List6ThenState2_051B:
.a8
.i8
    ldy #$06
    jsr StepListByNumber051B
    bne List6ThenState2_051B_at0
    jsr StartState2_051B
List6ThenState2_051B_at0:
    rts

; @original BySubstate051BBFCA 70:BFCA
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers (BySubstate051BBFCASubstates) by the substate doubled.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate051BBFCA:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate051BBFCASubstates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original List0TwiceThenTurn051B 70:BFE2
; WHAT IT DOES: Steps list 0; the second time it ends, counts OBJ_PIECE_PLACE up and sets the speed anew. Moves on
; ($C012), or while the list runs looks at the player ($C01E) when the step's carry is clear.
; HOW: StepListByNumber051B and the substate as the count.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
List0TwiceThenTurn051B:
.a8
.i8
    ldy #$00
    jsr StepListByNumber051B
    beq List0TwiceThenTurn051B_at0
    bcc ChooseAttackByPlayer051B
    bra MoveLandThenLookOrJump051B
List0TwiceThenTurn051B_at0:
    inc OBJ_SUBSTATE,x
    lda OBJ_SUBSTATE,x
    cmp #$02
    bne MoveLandThenLookOrJump051B
    inc OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    bra MoveLandThenLookOrJump051B

; @original List2ThenTurnBack051B 70:BFFE
; WHAT IT DOES: Steps list 2; when it ends, substate 0 with OBJ_PIECE_PLACE 0 and the speed anew. Moves on ($C012), or
; while the list runs looks at the player ($C01E) when the step's carry is clear.
; HOW: StepListByNumber051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At the list's end it runs on
; into MoveLandThenLookOrJump051B.
List2ThenTurnBack051B:
.a8
.i8
    ldy #$02
    jsr StepListByNumber051B
    beq List2ThenTurnBack051B_at0
    bcc ChooseAttackByPlayer051B
    bra MoveLandThenLookOrJump051B
List2ThenTurnBack051B_at0:
    stz OBJ_SUBSTATE,x
    stz OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B

; @original MoveLandThenLookOrJump051B 71:C012
; WHAT IT DOES: Moves and lands; off the ground (bit 0 clear) goes to state 7 ($BF65), else looks at the player
; ($C01E).
; HOW: MoveAndLand with height 4.
; Entry: X the object; Y and C as the step before left them (MoveAndLand's column and carry). Exit: X kept; no caller
; reads more (it ends an object's handler).
MoveLandThenLookOrJump051B:
.a8
.i8
    lda #$04
    CALL VecMoveAndLand
    and #$01
    bne ChooseAttackByPlayer051B
    jmp StartState7_051B

; @original ChooseAttackByPlayer051B 71:C01E
; WHAT IT DOES: Within $28 goes to state 3. Under state 3 with the player facing the other way, to state 9. Otherwise,
; while the player moves away with the list stopped, to state 5.
; HOW: DistanceXToPlayer, facing, PlayerHeadingToObject051B; the X speed's two bytes cleared by X doubled. OBJ_VX is cleared by a 16-bit store.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ChooseAttackByPlayer051B:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$28
    bcc ChooseAttackByPlayer051B_at2
    lda OBJ_STATE,x
    cmp #$03
    bcs ChooseAttackByPlayer051B_at0
    lda OBJ_FACING_LEFT
    eor OBJ_FACING_LEFT,x
    bne ChooseAttackByPlayer051B_at4
ChooseAttackByPlayer051B_at0:
    jsr PlayerHeadingToObject051B
    bcc ChooseAttackByPlayer051B_at1
    beq ChooseAttackByPlayer051B_at3
ChooseAttackByPlayer051B_at1:
    rts
ChooseAttackByPlayer051B_at2:
    stz OBJ_PIECE_PLACE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts
ChooseAttackByPlayer051B_at3:
    stz OBJ_PIECE_PLACE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sep #$20
    .a8
    lda #$40
    sta OBJ_SWOOP_SPEED_LO,x
    lda #$32
    sta OBJ_FRAME,x
    jsr SetHitBoxByFrameTable051B
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts
ChooseAttackByPlayer051B_at4:
    lda #$08
    sta OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    lda #$09
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    rts

; @original PlayerHeadingToObject051B 71:C08D
; WHAT IT DOES: Carry clear when the player is not moving; else carry set and A bit 0 of the sign of its X speed against
; the object's facing.
; HOW: The player's X speed bytes; two ROLs bring the sign to bit 0. The player's OBJ_VX is zero-tested as one 16-bit load (Z identical; A is 0 when it is zero as the original's A; N is 0 either way); the sign byte is read as a byte.
; Entry: X the object. Exit: true (C set) when the player moves along X; then A (Z) is 1 when his speed's sign is not
; the object's facing, else 0. Not moving: C clear, A 0, Z set.
PlayerHeadingToObject051B:
.a8
.i8
    rep #$20
    .a16
    lda OBJ_VX
    sep #$20
    .a8
    beq PlayerHeadingToObject051B_at0
    lda OBJ_VX+1
    rol a
    rol a
    eor OBJ_FACING_LEFT,x
    and #$01
    sec
    rts
PlayerHeadingToObject051B_at0:
    clc
    rts

; @original SpeedByPlayerSide051B 71:C0A3
; WHAT IT DOES: Faces the player and takes the X speed the table at $C0BD holds for the facing and OBJ_PIECE_PLACE.
; HOW: SideOfPlayer and a word table. The speed word by X doubled; the PHP/PLP keep the carry of the ASL and a final
; load of the low byte sets N and Z as the original's last load did. OBJ_VX is a 16-bit store of the table's word; the final byte load sets N and Z as before.
; Entry: X the object. Exit: Y the table offset and C the bit shifted out of it (the next MoveAndLand's column and
; carry where a caller runs on into one); A the speed's low byte.
SpeedByPlayerSide051B:
.a8
.i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    eor OBJ_PIECE_PLACE,x
    asl a
    tay
    php
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda SpeedByPlayerSide051BSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    plp
    lda SpeedByPlayerSide051BSpeeds,y
    rts

; @original BySubstate051BC0D5 71:C0D5
; WHAT IT DOES: Goes to the substate's handler.
; HOW: A table of handlers (BySubstate051BC0D5Substates) by the substate doubled.
; Entry: X the object. Exit: as the handler leaves them.
BySubstate051BC0D5:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    rep #$20
    .a16
    lda BySubstate051BC0D5Substates,y
    sta <zTemp00
    sep #$20
    .a8
    xba
    jmp (zTemp00)

; @original BreakAndLeapWhenCameraReaches051B 71:C0ED
; WHAT IT DOES: Once its X reaches the column in OBJ_START_ARG's low digit: draws the tile script the high digit names,
; clears the next slot, starts four pieces ($B6ED), records the event, sound $81, and leaps by the player's side.
; HOW: As BreakWhenCameraReaches051B, then a speed from the table at $C14C and -4 upward. OBJ_X's high and low bytes are tested as bytes; OBJ_VX is a 16-bit store of the table's word, the high byte of OBJ_VY alone is stored.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BreakAndLeapWhenCameraReaches051B:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne BreakAndLeapWhenCameraReaches051B_at0
    lda OBJ_START_ARG,x
    and #$0F
    sta <zTemp00
    lda OBJ_X,y
    lsr a
    lsr a
    lsr a
    lsr a
    cmp <zTemp00
    bcs BreakAndLeapWhenCameraReaches051B_at0
    lda OBJ_START_ARG,x
    and #$70
    lsr a
    lsr a
    lsr a
    lsr a
    inc a
    ldy #$00
    CALL VecDrawTileScript
    txa
    tay
    iny
    CALL VecClearObjectInY
    CALL StartFourPiecesWithCount
    CALL VecRecordObjectEvent
    lda #$81
    CALL VecSoundCommand
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_LOOP_FLAGS,x
    ora #$40
    sta OBJ_LOOP_FLAGS,x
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
    lda BreakAndLeapWhenCameraReaches051BSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    lda #$FC
    sta OBJ_VY+1,x
    plx
    inc OBJ_SUBSTATE,x
BreakAndLeapWhenCameraReaches051B_at0:
    rts

; @original ListCStateTwoOnLanding051B 71:C150
; WHAT IT DOES: Steps list $0C and, on landing, goes to state 2 ($C15C).
; HOW: StepListByNumber051B, StopOnLanding with height 4. Runs on into StartState2_051B.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
ListCStateTwoOnLanding051B:
.a8
.i8
    ldy #$0C
    jsr StepListByNumber051B
    lda #$04
    CALL VecStopOnLanding
    bcc StartState2_051B_at0

; @original StartState2_051B 71:C15C
; WHAT IT DOES: Velocity by $C0A3 with OBJ_PIECE_PLACE 0, then state 2 from its start.
; HOW: SpeedByPlayerSide051B and stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartState2_051B:
.a8
.i8
    stz OBJ_PIECE_PLACE,x
    jsr SpeedByPlayerSide051B
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
StartState2_051B_at0:
    rts

; @original SetHitBoxByFrameTable051B 71:C171
; WHAT IT DOES: The hit box and OBJ_WORK_C and B from the tables, by the frame from $29.
; HOW: A row index table, then six columns.
; Entry: X the object. Exit: Y the frame's row (returned), A its OBJ_WORK_B byte.
SetHitBoxByFrameTable051B:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$29
    tay
    lda SetHitBoxByFrameTable051BRows,y
    tay
    lda SetHitBoxByFrameTable051BDx,y
    sta OBJ_HITBOX_DX,x
    lda SetHitBoxByFrameTable051BDy,y
    sta OBJ_HITBOX_DY,x
    lda SetHitBoxByFrameTable051BHalfW,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetHitBoxByFrameTable051BHalfH,y
    sta OBJ_HITBOX_HALF_H,x
    lda SetHitBoxByFrameTable051BWorkC,y
    sta OBJ_WORK_C,x
    lda SetHitBoxByFrameTable051BWorkB,y
    sta OBJ_WORK_B,x
    rts

; @original StepListByNumber051B 71:C200
; WHAT IT DOES: Steps the list the table at $C213 names for Y, then sets the hit box by the frame ($C171), keeping the
; step's flags.
; HOW: PHP and PLP around the call; the list's address from the table of pointers (StepListByNumber051BLists). The list pointer zTemp10-11 is one 16-bit copy from the table.
; Entry: X the object, Y the list's number (doubled). Exit: the step's flags (Z the list ended, C the frame changed:
; the PLP), and Y the hit box row (returned), A that row's OBJ_WORK_B byte.
StepListByNumber051B:
.a8
.i8
    rep #$20
    .a16
    lda StepListByNumber051BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    php
    jsr SetHitBoxByFrameTable051B
    plp
    rts
