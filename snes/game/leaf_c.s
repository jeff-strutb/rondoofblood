; Leaf routines of the stage overlays (the third set): asm/rondo/object/leaf_c.s converted for the SA-1. The tables are the
; disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words reached with the slot doubled in Y (or X); the registers and flags
; the original keeps are kept.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StepField82Table0A8D, BecomeKindInA0A99, DriftWithScrollSpeed0A9A, CountDownThenState0A9A
.export CountKind2CFrom30_0A9B, CheckPartnerOrHit0A9B, WaitForSlotThenFind0A9C, FlipBelowRow50AtRight0A9D
.export SetSpeedByFacingAndStep0A9E, RepeatOrStand0A9E, HitBoxByFrame0A9F_197, StaggerWhenHit0A9F
.export HitBoxByFrame0A9F_5F4, NextPatternStep0A9F, State4WhenHitTwice0AA0, StateOnAtColumn0AA0
.export StepField82Table0BED, ReturnCarrySet0BFB, OpenWhenGuardsDown0BFB, State5WhenHitInState4_0BFB
.export RiseAtScreen3_0BFB, CountThenFall0BFB, HitBoxXByFrame0BFD, RepeatOrStand0BFD
.export HitBoxByFrame0BFD, MarkPartsByBlink0BFD, EaseWorkFToTarget0BFD, SetNineAfterToState2_0BFE
.export ClampA50ToB0_0BFE, SetNineAfterToState3_0BFE, SetNineFromYToState3_0BFE, WorkIByStep0BFE
.export CountThenRewind0BFE, LaunchByStep0BFE, PickPhaseOfFour0BFE, SetFrame89Wait28_0BFE
.export HitBoxOffWait40_0BFE, StateOnAndMarkField8C0BFF, SetUpByStartArg0D2D, StepField82Table0D4D
.export State4WhenHit0D5B, EaseWorkFToTarget0D5B, WorkIByStep0D5B, LaunchByStep0D5C
.export BecomeWorkLKind0D5C, BreakUnlessLeaderAlive0D5C, BreakUpWhenHit0D5C, TurnBackPastColumn0D5C
.export SetFrame60_0D5C, WakeSlotInStartArg0D5D, OthersInState2_0D5D, PassRecordFromState2_0D5D
.export HitBoxWidthByFrame0D5D, WaitThenStepPattern0D5D, LeapByNextFacing0D5E, HitBoxXByFrame0D5F
.export RepeatOrStand0D5F, HitBoxByFrame0D5F, FallFasterTo4_0D60, RiseByTemp02_0D60
.export StartWhenWorkH0D6C, SetUpSmallPiece0D6C

.segment "CODE"
.a8
.i8


; @original StepField82Table0A8D 6B:866A
; WHAT IT DOES: Steps zField82 on and copies the byte of the overlay's table at that step into zField83 (Stage 06's
; $8000 overlay).
; HOW: INC, then a table read by the new step.
; Entry: nothing. Exit: the step and the byte; A the byte, Y the step, N and Z from the byte (the stage's
; flow stores A).
; StepField82Table0A8DBytes: the byte for each step of zField82
; @disc load scene 42
; @disc bytes StepField82Table0A8DBytes 6B:9CAC 512
StepField82Table0A8D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StepField82Table0A8DBytes,y
    sta <zField83
    rts

; @original BecomeKindInA0A99 70:A6BD
; WHAT IT DOES: Turns the object into the kind in A, with OBJ_WORK_D 3 and its state back to 0 (Stage 06's
; overlay).
; HOW: Three stores.
; Entry: the object and the new kind (X and A). Exit: X kept; no caller reads more.
BecomeKindInA0A99:
.a8
.i8
    sta OBJ_KIND,x
    lda #$03
    sta OBJ_WORK_D,x
    stz OBJ_STATE,x
    rts

; @original DriftWithScrollSpeed0A9A 70:AF94
; WHAT IT DOES: While the scroll moves (ScrollSpeedX not 0), moves the object's X by a step chosen by the speed's
; sign (Stage 06's overlay).
; HOW: Bit 7 of the speed rolled down to bit 1 gives the word's index; a 16-bit add to the X position.
; Entry: the object (X). Exit: X kept; no caller reads more.
; DriftWithScrollSpeed0A9ASteps: two X steps, a word each: for a speed of 0 to $7F, then for $80 up
; @disc load scene 42
; @disc bytes DriftWithScrollSpeed0A9ASteps 70:AFB3 4
DriftWithScrollSpeed0A9A:
.a8
.i8
    lda ScrollSpeedX
    beq @at0
    rol a
    rol a
    and #$01
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    clc
    lda OBJ_X,x
    adc DriftWithScrollSpeed0A9ASteps,y
    sta OBJ_X,x
    sep #$20
.a8
    XKEEP
@at0:
    rts

; @original CountDownThenState0A9A 70:AFF9
; WHAT IT DOES: Counts OBJ_WORK_D down; once it is zero, steps the object's state on (Stage 06's overlay).
; HOW: A load, then DEC or INC.
; Entry: the object (X). Exit: X kept; no caller reads more.
CountDownThenState0A9A:
.a8
.i8
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    rts
@at0:
    inc OBJ_STATE,x
    rts

; @original CountKind2CFrom30_0A9B 70:B312
; WHAT IT DOES: Counts the objects of kind $2C in slots $30 to $3F into zTemp00 and leaves the count in A (Stage
; 06's overlay).
; HOW: A loop over the slots with a compare of each kind.
; Entry: nothing. Exit: the count (A, N and Z from it); Y $40, C set; X kept.
CountKind2CFrom30_0A9B:
.a8
.i8
    stz <zTemp00
    ldy #$30
@at1:
    lda OBJ_KIND,y
    cmp #$2C
    bne @at0
    inc <zTemp00
@at0:
    iny
    cpy #$40
    bcc @at1
    lda <zTemp00
    rts

; @original CheckPartnerOrHit0A9B 70:B33F
; WHAT IT DOES: With OBJ_WORK_I not 5, puts the object in state 3 unless the slot 5 less OBJ_WORK_I after it holds
; kind $2B; with 5, once it has been hit (OBJ_HIT_STATUS bits 5 to 7) it becomes kind $2C in state 0 (Stage 06's
; overlay).
; HOW: A compare of OBJ_WORK_I; the slot found by an add of X; stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
CheckPartnerOrHit0A9B:
.a8
.i8
    lda OBJ_WORK_I,x
    cmp #$05
    beq @at0
    lda #$05
    sec
    sbc OBJ_WORK_I,x
    sta <zTemp00
    txa
    clc
    adc <zTemp00
    tay
    lda OBJ_KIND,y
    cmp #$2B
    beq @at1
    lda #$03
    sta OBJ_STATE,x
@at1:
    rts
@at0:
    lda OBJ_HIT_STATUS,x
    and #$E0
    beq @at1
    lda #$2C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original WaitForSlotThenFind0A9C 70:B918
; WHAT IT DOES: In substate 0 waits for the slot in OBJ_START_ARG to be empty, then counts OBJ_WORK_P down from 0;
; when the count runs out looks in slots $10 to $4F for kind $C9 and keeps its slot in OBJ_START_ARG (Stage 06's
; overlay).
; HOW: Two arms by the substate; a search loop.
; Entry: the object (X). Exit: X kept; no caller reads more.
WaitForSlotThenFind0A9C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    lda OBJ_KIND,y
    bne @at1
    stz OBJ_START_ARG,x
    stz OBJ_WORK_P,x
    inc OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    dec OBJ_WORK_P,x
    bne @at2
    ldy #$10
@at4:
    lda OBJ_KIND,y
    cmp #$C9
    beq @at3
    iny
    cpy #$50
    bne @at4
@at2:
    rts
@at3:
    tya
    sta OBJ_START_ARG,x
    stz OBJ_SUBSTATE,x
    rts

; @original FlipBelowRow50AtRight0A9D 71:C737
; WHAT IT DOES: Clears OBJ_SPRITE_FLIP unless the object is at Y $50 or more and its screen X is $830 or more; then
; sets it from a table by the state (Stage 06's overlay).
; HOW: A compare of Y, a 16-bit screen X from the scroll and two compares, a table read.
; Entry: the object (X). Exit: X kept; no caller reads more.
; FlipBelowRow50AtRight0A9DFlips: the sprite flip byte by state
; @disc load scene 42
; @disc bytes FlipBelowRow50AtRight0A9DFlips 71:C767 6
FlipBelowRow50AtRight0A9D:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y,y
    cmp #$50
    bcs @at0
@at1:
    stz OBJ_SPRITE_FLIP,x
    rts
@at0:
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX
    rep #$20
.a16
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta <zTemp00
    xba
    cmp #$08
    bcc @at1
    bne @at2
    lda <zTemp00
    cmp #$30
    bcc @at1
@at2:
    ldy OBJ_STATE,x
    lda FlipBelowRow50AtRight0A9DFlips,y
    sta OBJ_SPRITE_FLIP,x
    rts

; @original SetSpeedByFacingAndStep0A9E 71:C87E
; WHAT IT DOES: Sets the object's X and Y speeds from a table of four-byte records chosen by its facing and
; OBJ_WORK_D, then steps the state on (Stage 06's overlay).
; HOW: The facing's base plus four times OBJ_WORK_D indexes the records.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: the object (X). Exit: X kept; no caller reads more.
; SetSpeedByFacingAndStep0A9EBases: the record index for each facing
; @disc load scene 42
; @disc bytes SetSpeedByFacingAndStep0A9EBases 71:C8AB 2
; SetSpeedByFacingAndStep0A9ESpeeds: X speed low, high, Y speed low, high per record
; @disc load scene 42
; @disc bytes SetSpeedByFacingAndStep0A9ESpeeds 71:C8AD 40
SetSpeedByFacingAndStep0A9E:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    lda SetSpeedByFacingAndStep0A9EBases,y
    sta <zTemp00
    lda OBJ_WORK_D,x
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    SLOT2X
    rep #$20
.a16
    lda SetSpeedByFacingAndStep0A9ESpeeds,y
    sta OBJ_VX,x
    lda SetSpeedByFacingAndStep0A9ESpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    inc OBJ_STATE,x
    rts

; @original RepeatOrStand0A9E 71:CF85
; WHAT IT DOES: Counts OBJ_WORK_K down: while it runs, restarts the animation in substate 1; when it ends, goes on
; at $CF96, the stand that another routine jumps to as well (Stage 06's overlay).
; HOW: DEC; at zero a tail into the routine at $CF96, else three stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
RepeatOrStand0A9E:
.a8
.i8
    dec OBJ_WORK_K,x
    bne :+
    JUMP StandInState1_0A9E
:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_SUBSTATE,x
    rts

; @original HitBoxByFrame0A9F_197 71:D197
; WHAT IT DOES: Gives the object the hit box of its frame from $92 on (Stage 06's overlay).
; HOW: Four times the frame less $92 indexes four-byte records: X and Y offset, half width, half height.
; Entry: the object (X). Exit: X kept; no caller reads more.
; HitBoxByFrame0A9F_197Boxes: X offset, Y offset, half width, half height per frame
; @disc load scene 42
; @disc bytes HitBoxByFrame0A9F_197Boxes 71:D1B9 28
HitBoxByFrame0A9F_197:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$92
    asl a
    asl a
    tay
    lda HitBoxByFrame0A9F_197Boxes,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrame0A9F_197Boxes+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrame0A9F_197Boxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrame0A9F_197Boxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original StaggerWhenHit0A9F 71:D5A7
; WHAT IT DOES: In the states a table marks, an object hit 5 times or more restarts its animation in state 7 (Stage
; 06's overlay).
; HOW: A table read by the state, a compare of OBJ_HIT_TAKEN, stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
; StaggerWhenHit0A9FStates: nonzero for the states in which a hit counts
; @disc load scene 42
; @disc bytes StaggerWhenHit0A9FStates 71:D5C2 16
StaggerWhenHit0A9F:
.a8
.i8
    ldy OBJ_STATE,x
    lda StaggerWhenHit0A9FStates,y
    beq @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
@at1:
    sta OBJ_STATE,x
@at0:
    rts

; @original HitBoxByFrame0A9F_5F4 71:D5F4
; WHAT IT DOES: Gives the object the hit box of its frame $AD to $CC; from frame $CD on it has none (Stage 06's
; overlay).
; HOW: A compare, then four times the frame less $AD indexes four-byte records.
; Entry: the object (X). Exit: X kept; no caller reads more.
; HitBoxByFrame0A9F_5F4Boxes: X offset, Y offset, half width, half height per frame
; @disc load scene 42
; @disc bytes HitBoxByFrame0A9F_5F4Boxes 71:DC3D 128
HitBoxByFrame0A9F_5F4:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$CD
    bcc @at0
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts
@at0:
    sec
    sbc #$AD
    asl a
    asl a
    tay
    lda HitBoxByFrame0A9F_5F4Boxes,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrame0A9F_5F4Boxes+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrame0A9F_5F4Boxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrame0A9F_5F4Boxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original NextPatternStep0A9F 71:D726
; WHAT IT DOES: Restarts the animation and takes the next step of an eight-step pattern: its substate and
; OBJ_WORK_C by OBJ_WORK_K (Stage 06's overlay).
; HOW: OBJ_WORK_K's low three bits index the substates; the substate indexes OBJ_WORK_C's values.
; Entry: the object (X). Exit: X kept; no caller reads more.
; NextPatternStep0A9FSubstates: the substate for each of the eight steps
; @disc load scene 42
; @disc bytes NextPatternStep0A9FSubstates 71:D743 8
; NextPatternStep0A9FWorkC: OBJ_WORK_C for each substate
; @disc load scene 42
; @disc bytes NextPatternStep0A9FWorkC 71:D74B 5
NextPatternStep0A9F:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda OBJ_WORK_K,x
    and #$07
    tay
    lda NextPatternStep0A9FSubstates,y
    sta OBJ_SUBSTATE,x
    tay
    lda NextPatternStep0A9FWorkC,y
    sta OBJ_WORK_C,x
    inc OBJ_WORK_K,x
    rts

; @original State4WhenHitTwice0AA0 71:DCDC
; WHAT IT DOES: Puts an object hit twice or more in state 4, substate 0, unless it is in state 4 already (Stage
; 06's overlay).
; HOW: Two compares, two stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
State4WhenHitTwice0AA0:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$02
    bcc @at0
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original StateOnAtColumn0AA0 71:DCF3
; WHAT IT DOES: Steps the state on when the object stands in the first screen column its OBJ_START_ARG names (X
; high byte 0, X low byte's top four bits equal to it) (Stage 06's overlay).
; HOW: Two compares and INC.
; Entry: the object (X). Exit: X kept; no caller reads more.
StateOnAtColumn0AA0:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at0
    txa
    asl a
    tay
    lda OBJ_X,y
    and #$F0
    cmp OBJ_START_ARG,x
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original StepField82Table0BED 6B:866A
; WHAT IT DOES: Steps zField82 on and copies the byte of the overlay's table at that step into zField83 (Stage 07's
; $8000 overlay).
; HOW: INC, then a table read by the new step.
; Entry: nothing. Exit: the step and the byte; A the byte, Y the step, N and Z from the byte (the stage's
; flow stores A).
; StepField82Table0BEDBytes: the byte for each step of zField82
; @disc load scene 48
; @disc bytes StepField82Table0BEDBytes 6B:9CC4 512
StepField82Table0BED:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StepField82Table0BEDBytes,y
    sta <zField83
    rts

; @original ReturnCarrySet0BFB 70:B006
; WHAT IT DOES: Returns with the carry set (Stage 07's overlay).
; HOW: SEC.
; Entry: nothing. Exit: true (C set); A, X, Y and the other flags kept.
ReturnCarrySet0BFB:
.a8
.i8
    sec
    rts

; @original OpenWhenGuardsDown0BFB 70:B51F
; WHAT IT DOES: In states 4 and 5, once no object of kind $2D in slots $49 to $4B is in a state other than 2, takes
; the hit box off, steps the next three slots' states on and goes to state 6, substate 0 (Stage 07's overlay).
; HOW: Two compares of the state, a search loop, stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
OpenWhenGuardsDown0BFB:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcc @at0
    cmp #$06
    bcs @at0
    ldy #$49
@at2:
    lda OBJ_KIND,y
    cmp #$2D
    bne @at1
    lda OBJ_STATE,y
    cmp #$02
    beq @at1
    rts
@at1:
    iny
    cpy #$4C
    bcc @at2
    stz OBJ_HITBOX_ON,x
    inc OBJ_STATE+1,x
    inc OBJ_STATE+2,x
    inc OBJ_STATE+3,x
    lda #$06
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original State5WhenHitInState4_0BFB 70:B555
; WHAT IT DOES: An object hit twice or more while in state 4 goes to state 5, substate 0 (Stage 07's overlay).
; HOW: Two compares, two stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
State5WhenHitInState4_0BFB:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$02
    bcc @at0
    lda OBJ_STATE,x
    cmp #$04
    bne @at0
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original RiseAtScreen3_0BFB 70:B570
; WHAT IT DOES: When the scroll reaches screen 3, holds the scroll's X limits at screen 3, starts the object rising
; at -$60 a frame and steps its state on (Stage 07's overlay).
; HOW: A compare of ScrollXHiScreen, stores.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: the object (X). Exit: X kept; no caller reads more.
RiseAtScreen3_0BFB:
.a8
.i8
    lda ScrollXHiScreen
    cmp #$03
    bne @at0
    lda #$03
    sta ScrollXMinHi
    sta ScrollXMaxHi
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFA0
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_STATE,x
@at0:
    rts

; @original CountThenFall0BFB 70:B732
; WHAT IT DOES: Counts OBJ_WORK_H down; when it runs out, starts the object falling at 1 pixel a frame and steps
; the substate on (Stage 07's overlay).
; HOW: DEC, stores.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: the object (X). Exit: X kept; no caller reads more.
CountThenFall0BFB:
.a8
.i8
    dec OBJ_WORK_H,x
    bne @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0100
    sta OBJ_VY,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original HitBoxXByFrame0BFD 71:C03B
; WHAT IT DOES: Turns the hit box on with an X offset by frame for frames up to $61; from $62 on, the box is off
; (Stage 07's overlay).
; HOW: A compare of the frame, a table read by the frame less $5C.
; Entry: the object (X). Exit: X kept; no caller reads more.
; HitBoxXByFrame0BFDOffsets: the hit box's X offset for frames $5C to $61
; @disc load scene 48
; @disc bytes HitBoxXByFrame0BFDOffsets 71:C059 6
HitBoxXByFrame0BFD:
.a8
.i8
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FRAME,x
    cmp #$62
    bcs @at0
    sec
    sbc #$5C
    tay
    lda HitBoxXByFrame0BFDOffsets,y
    sta OBJ_HITBOX_DX,x
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    stz OBJ_HITBOX_DX,x
    rts

; @original RepeatOrStand0BFD 71:C2A5
; WHAT IT DOES: Counts OBJ_WORK_K down: while it runs, restarts the animation in substate 1; when it ends, goes on
; at $C2B6, the stand that another routine jumps to as well (Stage 07's overlay).
; HOW: DEC; at zero a tail into the routine at $C2B6, else three stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
RepeatOrStand0BFD:
.a8
.i8
    dec OBJ_WORK_K,x
    bne :+
    JUMP Stand5COr5F_0BFD
:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_SUBSTATE,x
    rts

; @original HitBoxByFrame0BFD 71:C4B7
; WHAT IT DOES: Gives the object the hit box of its frame from $6E on (Stage 07's overlay).
; HOW: Four times the frame less $6E indexes four-byte records.
; Entry: the object (X). Exit: X kept; no caller reads more.
; HitBoxByFrame0BFDBoxes: X offset, Y offset, half width, half height per frame
; @disc load scene 48
; @disc bytes HitBoxByFrame0BFDBoxes 71:C4D9 28
HitBoxByFrame0BFD:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$6E
    asl a
    asl a
    tay
    lda HitBoxByFrame0BFDBoxes,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrame0BFDBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrame0BFDBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrame0BFDBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original MarkPartsByBlink0BFD 71:C57D
; WHAT IT DOES: In state 1 writes 2 (while OBJ_INVULN_TIMER runs) or 0 into OBJ_WORK_J of the object's slot and the
; nine after it, and halves OBJ_WORK_O once it has been hit 5 times or more (Stage 07's overlay).
; HOW: A loop of ten stores from Y = X; a compare and LSR.
; Entry: the object (X). Exit: X kept; no caller reads more.
MarkPartsByBlink0BFD:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$01
    bne @at0
    stz <zTemp00
    lda OBJ_INVULN_TIMER,x
    beq @at1
    lda #$02
    sta <zTemp00
@at1:
    txa
    tay
    lda #$0A
    sta <zTemp01
@at2:
    lda <zTemp00
    sta OBJ_WORK_J,y
    iny
    dec <zTemp01
    bne @at2
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lsr OBJ_WORK_O,x
@at0:
    rts

; @original EaseWorkFToTarget0BFD 71:C77B
; WHAT IT DOES: Moves the 16-bit value OBJ_WORK_F:OBJ_WORK_G toward the target of its step (OBJ_WORK_J) by that
; step's speed, up or down, and stops on the target (Stage 07's overlay).
; HOW: Twice OBJ_WORK_J indexes the targets and the speeds; a compare picks the direction; 16-bit adds or
; subtracts.
; Entry: the object (X). Exit: X kept; no caller reads more.
; EaseWorkFToTarget0BFDTargets: the target high byte per step, two bytes apart
; @disc load scene 48
; @disc bytes EaseWorkFToTarget0BFDTargets 71:C7CF 5
; EaseWorkFToTarget0BFDSpeeds: the speed per step, a word each
; @disc load scene 48
; @disc bytes EaseWorkFToTarget0BFDSpeeds 71:C7D4 6
EaseWorkFToTarget0BFD:
.a8
.i8
    lda OBJ_WORK_J,x
    asl a
    tay
    lda OBJ_WORK_F,x
    cmp EaseWorkFToTarget0BFDTargets,y
    bcc @at0
    bne @at1
    lda OBJ_WORK_G,x
    bne @at1
    rts
@at0:
    lda OBJ_WORK_G,x
    clc
    adc EaseWorkFToTarget0BFDSpeeds,y
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc EaseWorkFToTarget0BFDSpeeds+1,y
    sta OBJ_WORK_F,x
    cmp EaseWorkFToTarget0BFDTargets,y
    bne @at2
    stz OBJ_WORK_G,x
@at2:
    rts
@at1:
    lda OBJ_WORK_G,x
    sec
    sbc EaseWorkFToTarget0BFDSpeeds,y
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc EaseWorkFToTarget0BFDSpeeds+1,y
    sta OBJ_WORK_F,x
    cmp EaseWorkFToTarget0BFDTargets,y
    bcs @at2
    lda EaseWorkFToTarget0BFDTargets,y
    sta OBJ_WORK_F,x
    stz OBJ_WORK_G,x
    rts

; @original SetNineAfterToState2_0BFE 71:C82D
; WHAT IT DOES: Puts the nine slots after the object's in state 2, substate 0 (Stage 07's overlay).
; HOW: A loop from Y = X + 1.
; Entry: the object (X). Exit: X kept; no caller reads more.
SetNineAfterToState2_0BFE:
.a8
.i8
    txa
    tay
    iny
    lda #$09
    sta <zTemp01
@at0:
    lda #$02
    sta OBJ_STATE,y
    lda #$00
    sta OBJ_SUBSTATE,y
    iny
    dec <zTemp01
    bne @at0
    rts

; @original ClampA50ToB0_0BFE 71:C896
; WHAT IT DOES: Clamps A to $50 to $B0 (Stage 07's overlay).
; HOW: Two compares.
; Entry: the value (A). Exit: the value clamped (A); N, Z and C from the last compare or load; X and Y kept.
ClampA50ToB0_0BFE:
.a8
.i8
    cmp #$50
    bcc @at0
    cmp #$B0
    bcs @at1
    rts
@at0:
    lda #$50
    rts
@at1:
    lda #$B0
    rts

; @original SetNineAfterToState3_0BFE 71:C924
; WHAT IT DOES: Puts the nine slots after the object's in state 3 with the object's OBJ_START_ARG in their
; OBJ_WORK_L (Stage 07's overlay).
; HOW: Y = X + 1, then the loop that follows.
; Entry: the object (X). Exit: X kept; no caller reads more.
SetNineAfterToState3_0BFE:
.a8
.i8
    txa
    tay
    iny

; @original SetNineFromYToState3_0BFE 71:C927
; WHAT IT DOES: Puts nine slots from Y on in state 3, substate 0, with the object's OBJ_START_ARG in their
; OBJ_WORK_L (Stage 07's overlay).
; HOW: A loop of nine.
; Entry: the object and the first slot (X and Y). Exit: X kept; no caller reads more.
SetNineFromYToState3_0BFE:
.a8
.i8
    lda #$09
    sta <zTemp01
@at0:
    lda #$03
    sta OBJ_STATE,y
    lda OBJ_START_ARG,x
    sta OBJ_WORK_L,y
    lda #$00
    sta OBJ_SUBSTATE,y
    iny
    dec <zTemp01
    bne @at0
    rts

; @original WorkIByStep0BFE 71:C9E6
; WHAT IT DOES: Sets OBJ_WORK_I from a table by OBJ_WORK_K and steps the substate on (Stage 07's overlay).
; HOW: A table read.
; Entry: the object (X). Exit: X kept; no caller reads more.
; WorkIByStep0BFEValues: OBJ_WORK_I for each value of OBJ_WORK_K
; @disc load scene 48
; @disc bytes WorkIByStep0BFEValues 71:C9F3 9
WorkIByStep0BFE:
.a8
.i8
    ldy OBJ_WORK_K,x
    lda WorkIByStep0BFEValues,y
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original CountThenRewind0BFE 71:CA29
; WHAT IT DOES: Counts OBJ_WORK_I down; when it runs out, reloads it with $30, sets OBJ_WORK_J and steps the
; substate on (Stage 07's overlay).
; HOW: DEC, stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
CountThenRewind0BFE:
.a8
.i8
    dec OBJ_WORK_I,x
    bne @at0
    lda #$30
    sta OBJ_WORK_I,x
    lda #$01
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LaunchByStep0BFE 71:CA7C
; WHAT IT DOES: Sets the object's X and Y speeds from a four-byte record by OBJ_WORK_K, takes its hit box off,
; clears OBJ_PACE bits 3 to 6 and steps the substate on (Stage 07's overlay).
; HOW: Four times OBJ_WORK_K indexes the records.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: the object (X). Exit: X kept; no caller reads more.
; LaunchByStep0BFESpeeds: X speed low, high, Y speed low, high per step
; @disc load scene 48
; @disc bytes LaunchByStep0BFESpeeds 71:CAA9 36
LaunchByStep0BFE:
.a8
.i8
    lda OBJ_WORK_K,x
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LaunchByStep0BFESpeeds,y
    sta OBJ_VX,x
    lda LaunchByStep0BFESpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_HITBOX_ON,x
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    inc OBJ_SUBSTATE,x
    rts

; @original PickPhaseOfFour0BFE 71:CD8A
; WHAT IT DOES: Takes the substate and OBJ_WORK_H of the next of four phases by OBJ_WORK_F, and steps OBJ_WORK_F on
; (Stage 07's overlay).
; HOW: OBJ_WORK_F's low two bits index two tables.
; Entry: the object (X). Exit: X kept; no caller reads more.
; PickPhaseOfFour0BFESubstates: the substate of each phase
; @disc load scene 48
; @disc bytes PickPhaseOfFour0BFESubstates 71:CDA0 4
; PickPhaseOfFour0BFEWorkH: OBJ_WORK_H of each phase
; @disc load scene 48
; @disc bytes PickPhaseOfFour0BFEWorkH 71:CDA4 4
PickPhaseOfFour0BFE:
.a8
.i8
    lda OBJ_WORK_F,x
    and #$03
    tay
    lda PickPhaseOfFour0BFESubstates,y
    sta OBJ_SUBSTATE,x
    lda PickPhaseOfFour0BFEWorkH,y
    sta OBJ_WORK_H,x
    inc OBJ_WORK_F,x
    rts

; @original SetFrame89Wait28_0BFE 71:CDA8
; WHAT IT DOES: Sets frame $89 and a wait of $28 in OBJ_WORK_D, and steps the substate on (Stage 07's overlay).
; HOW: Stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
SetFrame89Wait28_0BFE:
.a8
.i8
    lda #$28
    sta OBJ_WORK_D,x
    lda #$89
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
    rts

; @original HitBoxOffWait40_0BFE 71:CF85
; WHAT IT DOES: Takes the hit box off, sets OBJ_WORK_K to $40 and steps the substate on (Stage 07's overlay).
; HOW: Stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
HitBoxOffWait40_0BFE:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    lda #$40
    sta OBJ_WORK_K,x
    inc OBJ_SUBSTATE,x
    rts

; @original StateOnAndMarkField8C0BFF 71:D4C1
; WHAT IT DOES: Steps the state on and sets bit 7 of zField8C, then returns through ReturnFromStep0BFF (Stage 07's
; overlay).
; HOW: INC, ORA; it runs into the RTS other steps jump to.
; Entry: the object (X). Exit: X kept; no caller reads more.
StateOnAndMarkField8C0BFF:
.a8
.i8
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C

; @original SetUpByStartArg0D2D 81:C29C
; WHAT IT DOES: Starts the object: sprite set 3, hit box on, health $80, state on; the record five on when
; zCharacter is not 0, or when it is 0 and zField93's byte (by a table) is the record's key; then its hit box,
; OBJ_WORK_D and OBJ_WORK_E from the record of OBJ_START_ARG (Stage 08's overlay).
; HOW: The record index in OBJ_START_ARG; a compare through two tables; table reads by twice the index and by the
; index.
; Entry: the object (X). Exit: X kept; no caller reads more.
; SetUpByStartArg0D2DByField93: the byte compared for each value of zField93
; @disc load scene 54
; @disc bytes SetUpByStartArg0D2DByField93 81:C374 9
; SetUpByStartArg0D2DKeys: the byte each record is kept for
; @disc load scene 54
; @disc bytes SetUpByStartArg0D2DKeys 81:C1D0 20
; SetUpByStartArg0D2DSizes: half width, half height per record
; @disc load scene 54
; @disc bytes SetUpByStartArg0D2DSizes 81:C1E4 40
; SetUpByStartArg0D2DOffsets: X offset, Y offset per record
; @disc load scene 54
; @disc bytes SetUpByStartArg0D2DOffsets 81:C20C 120
; SetUpByStartArg0D2DWaits: OBJ_WORK_D and OBJ_WORK_E per record
; @disc load scene 54
; @disc bytes SetUpByStartArg0D2DWaits 81:C1BC 20
SetUpByStartArg0D2D:
.a8
.i8
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$80
    sta OBJ_HEALTH,x
    inc OBJ_STATE,x
    lda <zCharacter
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    ldx <zField93
    lda SetUpByStartArg0D2DByField93,x
    plx
    cmp SetUpByStartArg0D2DKeys,y
    bne @at1
@at0:
    lda OBJ_START_ARG,x
    clc
    adc #$05
    sta OBJ_START_ARG,x
@at1:
    lda OBJ_START_ARG,x
    asl a
    tay
    lda SetUpByStartArg0D2DSizes,y
    sta OBJ_HITBOX_HALF_W,x
    lda SetUpByStartArg0D2DSizes+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda SetUpByStartArg0D2DOffsets,y
    sta OBJ_HITBOX_DX,x
    lda SetUpByStartArg0D2DOffsets+1,y
    sta OBJ_HITBOX_DY,x
    ldy OBJ_START_ARG,x
    lda SetUpByStartArg0D2DWaits,y
    sta OBJ_WORK_D,x
    sta OBJ_WORK_E,x
    rts

; @original StepField82Table0D4D 6B:866A
; WHAT IT DOES: Steps zField82 on and copies the byte of the overlay's table at that step into zField83 (Stage 08's
; $8000 overlay).
; HOW: INC, then a table read by the new step.
; Entry: nothing. Exit: the step and the byte; A the byte, Y the step, N and Z from the byte (the stage's
; flow stores A).
; StepField82Table0D4DBytes: the byte for each step of zField82
; @disc load scene 54
; @disc bytes StepField82Table0D4DBytes 6B:9CE7 512
StepField82Table0D4D:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    lda StepField82Table0D4DBytes,y
    sta <zField83
    rts

; @original State4WhenHit0D5B 70:B312
; WHAT IT DOES: Once the object is hit (OBJ_HIT_STATUS bit 7) in a state below 4, puts it in state 4, substate 0
; (Stage 08's overlay).
; HOW: Two tests, two stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
State4WhenHit0D5B:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original EaseWorkFToTarget0D5B 70:B527
; WHAT IT DOES: Moves the 16-bit value OBJ_WORK_F:OBJ_WORK_G toward the target of its step (OBJ_WORK_J) by that
; step's speed, up or down, and stops on the target (Stage 08's overlay).
; HOW: Twice OBJ_WORK_J indexes the targets and the speeds; a compare picks the direction; 16-bit adds or
; subtracts.
; Entry: the object (X). Exit: X kept; no caller reads more.
; EaseWorkFToTarget0D5BTargets: the target high byte per step, two bytes apart
; @disc load scene 54
; @disc bytes EaseWorkFToTarget0D5BTargets 70:B57B 5
; EaseWorkFToTarget0D5BSpeeds: the speed per step, a word each
; @disc load scene 54
; @disc bytes EaseWorkFToTarget0D5BSpeeds 70:B580 6
EaseWorkFToTarget0D5B:
.a8
.i8
    lda OBJ_WORK_J,x
    asl a
    tay
    lda OBJ_WORK_F,x
    cmp EaseWorkFToTarget0D5BTargets,y
    bcc @at0
    bne @at1
    lda OBJ_WORK_G,x
    bne @at1
    rts
@at0:
    lda OBJ_WORK_G,x
    clc
    adc EaseWorkFToTarget0D5BSpeeds,y
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    adc EaseWorkFToTarget0D5BSpeeds+1,y
    sta OBJ_WORK_F,x
    cmp EaseWorkFToTarget0D5BTargets,y
    bne @at2
    stz OBJ_WORK_G,x
@at2:
    rts
@at1:
    lda OBJ_WORK_G,x
    sec
    sbc EaseWorkFToTarget0D5BSpeeds,y
    sta OBJ_WORK_G,x
    lda OBJ_WORK_F,x
    sbc EaseWorkFToTarget0D5BSpeeds+1,y
    sta OBJ_WORK_F,x
    cmp EaseWorkFToTarget0D5BTargets,y
    bcs @at2
    lda EaseWorkFToTarget0D5BTargets,y
    sta OBJ_WORK_F,x
    stz OBJ_WORK_G,x
    rts

; @original WorkIByStep0D5B 70:B79B
; WHAT IT DOES: Sets OBJ_WORK_I from a table by OBJ_WORK_K and steps the substate on (Stage 08's overlay).
; HOW: A table read.
; Entry: the object (X). Exit: X kept; no caller reads more.
; WorkIByStep0D5BValues: OBJ_WORK_I for each value of OBJ_WORK_K
; @disc load scene 54
; @disc bytes WorkIByStep0D5BValues 70:B7A8 9
WorkIByStep0D5B:
.a8
.i8
    ldy OBJ_WORK_K,x
    lda WorkIByStep0D5BValues,y
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
    rts

; @original LaunchByStep0D5C 70:B831
; WHAT IT DOES: Sets the object's X and Y speeds from a four-byte record by OBJ_WORK_K, takes its hit box off,
; clears OBJ_PACE bits 3 to 6 and steps the substate on (Stage 08's overlay).
; HOW: Four times OBJ_WORK_K indexes the records.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: the object (X). Exit: X kept; no caller reads more.
; LaunchByStep0D5CSpeeds: X speed low, high, Y speed low, high per step
; @disc load scene 54
; @disc bytes LaunchByStep0D5CSpeeds 70:B85E 36
LaunchByStep0D5C:
.a8
.i8
    lda OBJ_WORK_K,x
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda LaunchByStep0D5CSpeeds,y
    sta OBJ_VX,x
    lda LaunchByStep0D5CSpeeds+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_HITBOX_ON,x
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    inc OBJ_SUBSTATE,x
    rts

; @original BecomeWorkLKind0D5C 70:B8BC
; WHAT IT DOES: Turns the object into the kind in its OBJ_WORK_L, state 0 (Stage 08's overlay).
; HOW: Two stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
BecomeWorkLKind0D5C:
.a8
.i8
    lda OBJ_WORK_L,x
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original BreakUnlessLeaderAlive0D5C 70:B8E8
; WHAT IT DOES: Unless the slot in OBJ_WORK_D holds a kind $22 in a state other than 4, turns the object into kind
; $9C, state 0, and returns with C set; else with C clear (Stage 08's overlay).
; HOW: Two compares, stores.
; Entry: the object (X). Exit: true (C set) when the object was turned; X kept; the caller reads C alone.
BreakUnlessLeaderAlive0D5C:
.a8
.i8
    ldy OBJ_WORK_D,x
    lda OBJ_KIND,y
    cmp #$22
    bne @at0
    lda OBJ_STATE,y
    cmp #$04
    bne @at1
@at0:
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    sec
    rts
@at1:
    clc
    rts

; @original BreakUpWhenHit0D5C 70:BA0E
; WHAT IT DOES: Once the object is hit (OBJ_HIT_STATUS bit 7) outside state 4: the next slot becomes kind $9C, the
; six after it get OBJ_WORK_N from a table, their hit boxes off and OBJ_PACE bits 3 to 6 cleared; the object loses
; its hit box and frame and goes to state 4 (Stage 08's overlay).
; HOW: Two tests, then a loop of six over X with Y the table's index, X kept on the stack.
; Entry: the object (X). Exit: X kept; no caller reads more.
; BreakUpWhenHit0D5CWorkN: OBJ_WORK_N for each of the six pieces
; @disc load scene 54
; @disc bytes BreakUpWhenHit0D5CWorkN 70:BA4C 6
BreakUpWhenHit0D5C:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$04
    beq @at0
    phx
    inx
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    inx
    CLY_KEEP
@at1:
    lda BreakUpWhenHit0D5CWorkN,y
    sta OBJ_WORK_N,x
    stz OBJ_HITBOX_ON,x
    lda OBJ_PACE,x
    and #$87
    sta OBJ_PACE,x
    inx
    iny
    cpy #$06
    bcc @at1
    plx
    stz OBJ_HITBOX_ON,x
    stz OBJ_FRAME,x
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original TurnBackPastColumn0D5C 70:BA8B
; WHAT IT DOES: On the first screen, once the object's X reaches the column of the record in slot Y's
; OBJ_START_ARG, sets its X speed to -$20 and steps the substate on (Stage 08's overlay).
; HOW: A table read by the record's low seven bits, a compare, stores.
; 16-bit: OBJ_VX as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: the object and the slot whose record counts (X and Y). Exit: X kept; no caller reads more.
; TurnBackPastColumn0D5CColumns: the X where the object turns, by record
; @disc load scene 54
; @disc bytes TurnBackPastColumn0D5CColumns 70:BAAC 4
TurnBackPastColumn0D5C:
.a8
.i8
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_X+1,y
    YKEEP
    bne @at0
    lda OBJ_START_ARG,y
    and #$7F
    tay
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
    lda OBJ_X,y
    YKEEP
    cmp TurnBackPastColumn0D5CColumns,y
    bcc @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFE0
    sta OBJ_VX,y
    sep #$20
.a8
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SetFrame60_0D5C 70:BD77
; WHAT IT DOES: Sets frame $60 and clears OBJ_WORK_C (Stage 08's overlay).
; HOW: Two stores, then the RTS at $BD7F, which other code branches to as well.
; Entry: the object (X). Exit: X kept; no caller reads more.
SetFrame60_0D5C:
.a8
.i8
    lda #$60
    sta OBJ_FRAME,x
    stz OBJ_WORK_C,x

; @original WakeSlotInStartArg0D5D 71:C145
; WHAT IT DOES: Steps the slot named by OBJ_START_ARG's low seven bits from state 1 to state 2 (Stage 08's
; overlay).
; HOW: A test, a compare, INC A and a store.
; Entry: the object (X). Exit: X kept; no caller reads more.
WakeSlotInStartArg0D5D:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$7F
    beq @at0
    tay
    lda OBJ_STATE,y
    cmp #$01
    bne @at0
    inc a
    sta OBJ_STATE,y
@at0:
    rts

; @original OthersInState2_0D5D 71:C27F
; WHAT IT DOES: For an object in slot $33, $34 or $35, tests whether the other two of those slots are in state 2;
; returns Z set when one is (Stage 08's overlay).
; HOW: Two compares of X choose the slots; compares of their states.
; Entry: the slot (X). Exit: the state last looked at, 2 when another of slots $33 to $35 is in it (A; Z and
; C from its compare with 2); X and Y kept.
OthersInState2_0D5D:
.a8
.i8
    cpx #$33
    beq @at0
    cpx #$34
    beq @at1
    lda OBJ_STATE+51
@at3:
    cmp #$02
    beq @at2
    lda OBJ_STATE+52
    cmp #$02
@at2:
    rts
@at0:
    lda OBJ_STATE+53
    bra @at3
@at1:
    lda OBJ_STATE+51
    cmp #$02
    beq @at2
    lda OBJ_STATE+53
    cmp #$02
    rts

; @original PassRecordFromState2_0D5D 71:C2A6
; WHAT IT DOES: For slot $35 with OBJ_START_ARG set: finds the first of slots $33 to $35 in state 2 and gives its
; OBJ_START_ARG to the occupied slots from $10 on, up to $1A (Stage 08's overlay).
; HOW: Three compares, then a copy loop that stops at an empty slot.
; Entry: the object (X). Exit: X kept; no caller reads more.
PassRecordFromState2_0D5D:
.a8
.i8
    cpx #$35
    bne @at0
    lda OBJ_START_ARG,x
    beq @at0
    ldy #$33
    lda OBJ_STATE,y
    cmp #$02
    beq @at1
    iny
    lda OBJ_STATE,y
    cmp #$02
    beq @at1
    iny
    lda OBJ_STATE,y
    cmp #$02
    beq @at1
@at0:
    rts
@at1:
    lda OBJ_START_ARG,y
    sta <zTemp00
    ldy #$10
@at3:
    lda OBJ_KIND,y
    beq @at2
    lda OBJ_START_ARG,x
    lda <zTemp00
    sta OBJ_START_ARG,y
    iny
    cpy #$1B
    bne @at3
@at2:
    rts

; @original HitBoxWidthByFrame0D5D 71:C44A
; WHAT IT DOES: Sets the hit box's half width to 8, or $13 for frame $2F (Stage 08's overlay).
; HOW: A compare, stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
HitBoxWidthByFrame0D5D:
.a8
.i8
    lda #$08
    sta OBJ_HITBOX_HALF_W,x
    lda OBJ_FRAME,x
    cmp #$2F
    bne @at0
    lda #$13
    sta OBJ_HITBOX_HALF_W,x
@at0:
    rts

; @original WaitThenStepPattern0D5D 71:C4FD
; WHAT IT DOES: Counts OBJ_WORK_D down, returning with C clear; once it is zero, takes the next wait from the table
; by OBJ_START_ARG and OBJ_WORK_I, restarts the animation in state 4, substate 0 and returns with C set (Stage 08's
; overlay).
; HOW: DEC, or eight times OBJ_START_ARG plus OBJ_WORK_I's low three bits indexing the waits.
; Entry: the object (X). Exit: true (C set) when the pattern stepped, false while waiting; X kept; the
; callers read C alone.
; WaitThenStepPattern0D5DWaits: eight waits for each record
; @disc load scene 54
; @disc bytes WaitThenStepPattern0D5DWaits 71:C52E 24
WaitThenStepPattern0D5D:
.a8
.i8
    lda OBJ_WORK_D,x
    beq @at0
    dec OBJ_WORK_D,x
    clc
    rts
@at0:
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_WORK_I,x
    and #$07
    clc
    adc <zTemp00
    tay
    lda WaitThenStepPattern0D5DWaits,y
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    sec
    rts

; @original LeapByNextFacing0D5E 71:C912
; WHAT IT DOES: Starts the object upward at -2 with an X speed by the facing of the next slot, and steps the state
; on (Stage 08's overlay).
; HOW: A table read by the next slot's OBJ_FACING_LEFT.
; Entry: the object (X). Exit: X kept; no caller reads more.
; LeapByNextFacing0D5EXSpeeds: the X speed high byte for each facing
; @disc load scene 54
; @disc bytes LeapByNextFacing0D5EXSpeeds 71:C924 2
LeapByNextFacing0D5E:
.a8
.i8
    lda #$FE
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VY+1,y
    ldy OBJ_FACING_LEFT+1,x
    lda LeapByNextFacing0D5EXSpeeds,y
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_VX+1,y
    inc OBJ_STATE,x
    rts

; @original HitBoxXByFrame0D5F 71:D255
; WHAT IT DOES: Turns the hit box on with an X offset by frame for frames up to $8F; from $90 on, the box is off
; (Stage 08's overlay).
; HOW: A compare of the frame, a table read by the frame less $8A.
; Entry: the object (X). Exit: X kept; no caller reads more.
; HitBoxXByFrame0D5FOffsets: the hit box's X offset for frames $8A to $8F
; @disc load scene 54
; @disc bytes HitBoxXByFrame0D5FOffsets 71:D273 6
HitBoxXByFrame0D5F:
.a8
.i8
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FRAME,x
    cmp #$90
    bcs @at0
    sec
    sbc #$8A
    tay
    lda HitBoxXByFrame0D5FOffsets,y
    sta OBJ_HITBOX_DX,x
    rts
@at0:
    stz OBJ_HITBOX_ON,x
    stz OBJ_HITBOX_DX,x
    rts

; @original RepeatOrStand0D5F 71:D4BF
; WHAT IT DOES: Counts OBJ_WORK_K down: while it runs, restarts the animation in substate 1; when it ends, goes on
; at $D4D0, the stand that another routine jumps to as well (Stage 08's overlay).
; HOW: DEC; at zero a tail into the routine at $D4D0, else three stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
RepeatOrStand0D5F:
.a8
.i8
    dec OBJ_WORK_K,x
    bne :+
    JUMP BackToState1Frame0D5F
:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_SUBSTATE,x
    rts

; @original HitBoxByFrame0D5F 71:D6D1
; WHAT IT DOES: Gives the object the hit box of its frame from $9C on (Stage 08's overlay).
; HOW: Four times the frame less $9C indexes four-byte records.
; Entry: the object (X). Exit: X kept; no caller reads more.
; HitBoxByFrame0D5FBoxes: X offset, Y offset, half width, half height per frame
; @disc load scene 54
; @disc bytes HitBoxByFrame0D5FBoxes 71:D6F3 28
HitBoxByFrame0D5F:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$9C
    asl a
    asl a
    tay
    lda HitBoxByFrame0D5FBoxes,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxByFrame0D5FBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda HitBoxByFrame0D5FBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxByFrame0D5FBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original FallFasterTo4_0D60 71:DA7E
; WHAT IT DOES: Adds $10 to the object's Y speed, up to 4 pixels a frame (Stage 08's overlay).
; HOW: A 16-bit add and a clamp.
; Entry: the object (X). Exit: X kept; no caller reads more.
FallFasterTo4_0D60:
.a8
.i8
    txa
    asl a
    tay
    rep #$20
.a16
    clc
    lda OBJ_VY,y
    adc #$0010
    sta OBJ_VY,y
    sep #$20
.a8
    xba
    cmp #$04
    bcc @at0
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0400
    sta OBJ_VY,y
    sep #$20
.a8
@at0:
    rts

; @original RiseByTemp02_0D60 71:DB0E
; WHAT IT DOES: Moves the object up by zTemp02 pixels and clears its Y fraction (Stage 08's overlay).
; HOW: A 16-bit subtract: OBJ_Y less the byte zTemp02 zero-extended (added as its complement with the carry set).
; Entry: the object (X); zTemp02 the pixels. Exit: X kept; no caller reads more.
RiseByTemp02_0D60:
.a8
.i8
    txa
    asl a
    tay
    lda <zTemp02
    rep #$20
.a16
    and #$00FF
    eor #$FFFF
    sec
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
.a8
    stz OBJ_Y_FRAC,x
    rts

; @original StartWhenWorkH0D6C 74:DA56
; WHAT IT DOES: Once OBJ_WORK_H is set, sets OBJ_WORK_F to $FF, OBJ_WORK_E to $0C and steps the state on (Stage
; 08's overlay).
; HOW: A test, stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
StartWhenWorkH0D6C:
.a8
.i8
    lda OBJ_WORK_H,x
    beq @at0
    lda #$FF
    sta OBJ_WORK_F,x
    lda #$0C
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original SetUpSmallPiece0D6C 74:DD46
; WHAT IT DOES: Sets sprite set 6, frame $62 and a 4 by 4 hit box offset by -$0C and 8 (Stage 08's overlay).
; HOW: Stores.
; Entry: the object (X). Exit: X kept; no caller reads more.
SetUpSmallPiece0D6C:
.a8
.i8
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$62
    sta OBJ_FRAME,x
    lda #$04
    sta OBJ_HITBOX_HALF_W,x
    lda #$04
    sta OBJ_HITBOX_HALF_H,x
    lda #$F4
    sta OBJ_HITBOX_DX,x
    lda #$08
    sta OBJ_HITBOX_DY,x
    inc OBJ_STATE,x
    rts

