; The enemy routines of asm/rondo/object/enemies_stage06_temp.s converted for the SA-1: object routines of the stage overlays whose enemy kinds the
; original lists together. Conventions: snes/game/player_input.s's head; macros: huc.inc, slot.inc and the word macros below.
;
; The tables and animation lists the routines read are the disc's own, as the overlay held them, declared by @disc lines (the lists
; the routines hand to StepObjectFrames in zTemp10-11 are local tables of this file: the callee reads them in the data bank it was called
; with). The words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are reached with the slot doubled (WLD, WST and their kin below), X and Y kept.

.p816
.include "state.inc"
.include "xram.inc"
.include "huc.inc"
.include "slot.inc"

.export HitTilePiece10CA, BounceThenOpen10CA
.export TilePieceObject072A, BitMaskFromIndex072A, TilePieceInRange072A
.export DrawTilePiece072A, ContactWithPlayer, RisingDriftBlock
.export MoveAndWrapDriftA, WrapVerticalDrift, LevelDriftBlock
.export MoveAndWrapDriftB, StartRisingPiece, StepPieceOnParent
.export DropPieceEvery32, FallingPieceStep, StartLevelPiece
.export FollowParentUntilTouched, FallingPieceMove, BreakIntoPieces
.export StartOnFirstState, FallingDebris, RunDriftObject
.export RaiseStateOnFlag, FlashByHeight, FaceByVelocityAndCatch
.export JumpByStateTableB, StartWithEvent, StartPieceChain
.export StepThenMusicAgain, StartPieceStreamA, OrbitingObject
.export ShiftObjectsX, StartPieceStreamB, StepFallingPieceStream
.export HitboxByVerticalDirection, LiftObjectsBySlowFraction, StartPieceStreamC
.export AccelerateAndSway, StepThenCount, StepPieceEmitter
.export StepThenStop, FallUntilLevel2, JumpByStageStep
.export SetHitboxThenFollowPath, FollowPathAndShow, ShowByVelocity
.export BurstAtHeightE0, FollowPathB, StopVerticalSpeed
.export StartDriftingPiece, DropAndBurst, StepFallAfterFour
.export StartScriptsAndLists, DrawTilePiece025A, DrawTilePiece051A
.export DrawTilePiece05CA, DrawTilePiece07DA, DrawTilePiece088A
.export DrawTilePiece093A, DrawTilePiece09EA, DrawTilePiece0A9A
.export DrawTilePiece0B4A, DrawTilePiece0BFA, DrawTilePiece0CAA
.export DrawTilePiece0D5A, DrawTilePiece0E0A, DrawTilePiece0EBA
.export DrawTilePiece0F6A, DrawTilePiece101A, DrawTilePiece10CA
.export DrawTilePiece117A, DrawTilePiece12DA, DrawTilePiece13FA
.export DrawTilePiece161A, DrawTilePiece16CA, DrawTilePiece18DA
.export TilePieceObject025A, TilePieceObject051A, TilePieceObject07DA
.export TilePieceObject093A, TilePieceObject0A9A, TilePieceObject0BFA
.export TilePieceObject0D5A

; The byte of a word field (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot) of the slot X (WLD, WST, WSTZ, WOP, WRMW) or of the slot Y
; (WLDY, WSTY, WSTZY): the slot doubled in the other index register, which is saved and put back. A and X, Y and every flag
; are kept as the original's byte access kept them: WLD sets N and Z from the byte and keeps C and V; WOP and WRMW are the
; operation's own flags.
.macro WLD field
    php
    phy
    txa
    asl a
    tay
    lda field,y
    ply
    plp
    ora #$00
.endmacro
.macro WST field
    php
    pha
    phy
    txa
    asl a
    tay
    lda 2,s
    sta field,y
    ply
    pla
    plp
.endmacro
.macro WSTZ field
    php
    pha
    phy
    txa
    asl a
    tay
    lda #$00
    sta field,y
    ply
    pla
    plp
.endmacro
; A := A op the byte (adc sbc cmp and ora eor); the carry in is the carry before.
; ror rol asl lsr inc dec on the byte, A kept.

.segment "CODE"
.a8
.i8

; The animation lists and records the routines point at (listed before the other tables: a pointer takes the first table that holds it).
; @disc load stage 20
; @disc bytes AnimList_LB203 70:B203 5
; @disc bytes AnimList_LB7AD 70:B7AD 87
; @disc bytes AnimList_LB9B3 70:B9B3 11
; @disc bytes AnimList_LBA96 70:BA96 9
; @disc bytes AnimList_LBAE6 70:BAE6 67
; @disc bytes AnimList_LBB45 70:BB45 7
; @disc bytes AnimList_LBFEF 70:BFEF 5
; @disc bytes AnimList_LC010 71:C010 41

; @disc load stage 20
; @disc bytes RichterItemAttacks_T 70:BA38 10
; @disc load stage 0
; @disc bytes PieceRecords025A_T 70:AE9B 31
; @disc bytes PieceEntries025A_T 70:AE9A 32
; @disc load stage 2
; @disc bytes PieceRecords051A_T 70:B07F 127
; @disc bytes PieceEntries051A_T 70:B0DE 32
; @disc load stage 19
; @disc bytes PieceRecords05CA_T 70:AE61 47
; @disc bytes PieceEntries05CA_T 70:AE70 32
; @disc load stage 4
; @disc bytes PieceRecords07DA_T 71:D39B 103
; @disc bytes PieceEntries07DA_T 71:D3CA 56
; @disc load stage 21
; @disc bytes PieceRecords088A_T 71:C222 256
; @disc bytes PieceEntries088A_T 71:C231 256
; @disc load stage 5
; @disc bytes PieceRecords093A_T 70:B3A8 47
; @disc bytes PieceEntries093A_T 70:B3B7 32
; @disc load stage 22
; @disc bytes PieceRecords09EA_T 70:BCE2 47
; @disc bytes PieceEntries09EA_T 70:BCF1 32
; @disc load stage 6
; @disc bytes PieceRecords0A9A_T 70:B678 111
; @disc bytes PieceEntries0A9A_T 70:B6C7 32
; @disc load stage 23
; @disc bytes PieceRecords0B4A_T 70:B36F 256
; @disc bytes PieceEntries0B4A_T 70:B36E 256
; @disc load stage 7
; @disc bytes PieceRecords0BFA_T 70:B037 143
; @disc bytes PieceEntries0BFA_T 70:B0A6 32
; @disc load stage 24
; @disc bytes PieceRecords0CAA_T 70:AE9D 63
; @disc bytes PieceEntries0CAA_T 70:AEBC 32
; @disc load stage 8
; @disc bytes PieceRecords0D5A_T 70:B01C 127
; @disc bytes PieceEntries0D5A_T 70:B07B 32
; @disc load stage 25
; @disc bytes PieceRecords0E0A_T 70:AEF4 256
; @disc bytes PieceEntries0E0A_T 70:AF03 256
; @disc load stage 9
; @disc bytes PieceRecords0EBA_T 70:AF1D 63
; @disc bytes PieceEntries0EBA_T 70:AF3C 32
; @disc load stage 26
; @disc bytes PieceRecords0F6A_T 70:ADBD 15
; @disc bytes PieceEntries0F6A_T 70:ADBC 16
; @disc load stage 10
; @disc bytes PieceRecords101A_T 70:B017 79
; @disc bytes PieceEntries101A_T 70:B046 32
; @disc load stage 27
; @disc bytes PieceRecords10CA_T 70:AEF4 47
; @disc bytes PieceEntries10CA_T 70:AF03 32
; @disc load stage 11
; @disc bytes PieceRecords117A_T 70:B073 95
; @disc bytes PieceEntries117A_T 70:B0B2 32
; @disc load stage 12
; @disc bytes PieceRecords12DA_T 70:AEDF 63
; @disc bytes PieceEntries12DA_T 70:AEFE 32
; @disc load stage 29
; @disc bytes PieceRecords13FA_T 70:AEA7 63
; @disc bytes PieceEntries13FA_T 70:AEC6 32
; @disc load stage 14
; @disc bytes PieceRecords161A_T 70:B0A3 111
; @disc bytes PieceEntries161A_T 70:B0F2 32
; @disc load stage 31
; @disc bytes PieceRecords16CA_T 70:AE7D 127
; @disc bytes PieceEntries16CA_T 70:AEBC 64
; @disc load stage 16
; @disc bytes PieceRecords18DA_T 70:AE85 127
; @disc bytes PieceEntries18DA_T 70:AEC4 64

; @original TilePieceObject072A 70:A81D
; WHAT IT DOES: A piece of the scenery drawn from a tile script. In state 0 the object is cleared when the bit its OBJ_START_ARG names is set in zField8F; otherwise it loads
; its record, takes OBJ_WORK_E as OBJ_START_ARG times 16, copies two bytes of the table at $AE95 into its hit box and draws the tile script the table's third byte (plus
; OBJ_WORK_D) names. In later states TilePieceInRange072A.
; HOW: BitMaskFromIndex, ClearObject, LoadObjectRecord, DrawTileScript.
; Entry: X object. Exit: as the draw, as ClearObject, or as TilePieceInRange072A.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes TilePieceObject072AHitboxHalfW 70:AE95 47
TilePieceObject072A:
    .a8
    .i8
    lda OBJ_STATE,x
    bne TilePieceInRange072A
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda TilePieceObject072AHitboxHalfW,y
    sta OBJ_HITBOX_HALF_W,x
    lda TilePieceObject072AHitboxHalfW+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda TilePieceObject072AHitboxHalfW+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original BitMaskFromIndex072A 70:A855
; WHAT IT DOES: Gives the byte with only bit Y set (1 shifted left Y times; 0 if Y is 8 or more). This is the overlay at sector 072A's copy of BitMaskFromIndex.
; HOW: BitMaskFromIndex.
; Entry: Y the bit number. Exit: A the mask; Y 0; Z and C set, N clear.
BitMaskFromIndex072A:
    .a8
    .i8
    lda #$01
@at1:
    cpy #$00
    beq @at0
    asl a
    dey
    bra @at1
@at0:
    rts

; @original TilePieceInRange072A 70:A860
; WHAT IT DOES: Decides from the object's position whether its piece is drawn: with a high X it is; with high X 0 and high Y 0 it goes straight on to the table entry
; (DrawTilePiece072A from $A890); high Y $FF draws it from low Y $C0 up, high Y 1 up to low Y $3F, and any other high Y not at all.
; HOW: Compares of the position bytes, then DrawTilePiece072A or its second part.
; Entry: X object. Exit: not drawn: the last compare; else as DrawTilePiece072A.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
TilePieceInRange072A:
    .a8
    .i8
    WLD OBJ_X+1
    bne DrawTilePiece072A
    WLD OBJ_Y+1
    beq DrawTilePiece072A_EE
    cmp #$FF
    beq @at0
    cmp #$01
    bne TilePieceInRange072A_rts_A8ED
    WLD OBJ_Y
    cmp #$40
    bcc DrawTilePiece072A
    rts
@at0:
    WLD OBJ_Y
    cmp #$C0
    bcs DrawTilePiece072A
    rts
TilePieceInRange072A_rts_A8ED:
    rts

; @original DrawTilePiece072A 70:A882
; WHAT IT DOES: Draws the object's tile script (the item the table at $AE97 gives by OBJ_WORK_E, plus OBJ_WORK_D), then looks in the table at $AEA4 (the row $AE98 gives
; by OBJ_WORK_E, plus OBJ_HIT_TAKEN) and goes on to the code at $A8A8 when the entry is not zero, else to the return at $A8ED (072A:0ED).
; HOW: DrawTileScript, a table read (bank 70), then a tail jump into the original bytes at $A8A8 (never run in a script).
; Entry: X object. Exit: entry zero: as the table read; else the jump's.
; SNES: its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes DrawTilePiece072ATerms 70:AE97 45
; @disc bytes DrawTilePiece072ATable 70:AEA4 32
DrawTilePiece072A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda DrawTilePiece072ATerms,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
DrawTilePiece072A_EE:
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda DrawTilePiece072ATerms+1,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda DrawTilePiece072ATable,y
    beq DrawTilePiece072A_rts_A8ED
    JUMP HitTilePiece072A   ; runs on into the code at $A8A8
DrawTilePiece072A_rts_A8ED:
    rts

; @original ContactWithPlayer 70:AA35
; WHAT IT DOES: Tests whether the object, a block that carries or bars the player, touches the player
; (slot 0): the width is in zTemp08 and the height in zTemp09. Says touching with C set (the player
; stands on its top), and sets the player's push: zPlayerPush bits for the side or top touched, the
; push depth, the way the player is pushed and PlayerAnchorObject.
; HOW: The player's falling speed (not rising) is required; the horizontal distance is made positive
; (the object's hitbox offset turned by its facing); the width must reach it; the vertical distance is
; made positive and compared against the height band above and below the top; the first match decides
; the side. The paths that ran in no script: the player a character other than 0 (width less 4, A$AA3E),
; the push depth when the width is 3 or more on the left side (AAF8) and on the right (AB0A).
; Curated cases: tools/rondo/curated/contact_with_player.txt (traced arms; 737 of 1240 cases checked, none differ).
; Entry: X object, zTemp08 width, zTemp09 height. Exit: C set when standing on it; A and N, Z as the last
; load or compare left them; V as the last add or subtract.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
ContactWithPlayer:
    .a8
    .i8
    CALL VecSideOfPlayer
    sta <zTemp0E
    lda <zCharacter
    beq @at0
    lda <zTemp08
    sec
    sbc #$04
    sta <zTemp08
@at0:
    rep #$20
    .a16
    lda OBJ_VY                  ; the player's falling speed: N the word's sign
    sep #$20
    .a8
    xba                         ; A the high byte, N and Z from it, as the original's load
    bpl @at1
    jmp @at2
@at1:
    lda OBJ_HITBOX_DX,x
    sta <zTemp0D
    lda OBJ_FACING_LEFT,x
    beq @at3
    lda <zTemp0D
    eor #$FF
    inc a
    sta <zTemp0D
@at3:
    lda <zTemp09
    clc
    adc #$05
    sta <zTemp0A
    lda <zTemp09
    sec
    sbc #$04
    sta <zTemp0B
    phx
    txa
    asl a
    tax
    lda OBJ_X,x                 ; the low byte plus the offset, its carry dropped as the original drops it
    clc
    adc <zTemp0D
    xba
    lda OBJ_X+1,x
    xba                         ; A the object's X with that low byte
    plx
    rep #$20
    .a16
    sec
    sbc OBJ_X                   ; minus the player's X
    bpl @dxabs
    eor #$FFFF                  ; the distance made positive
    inc a
@dxabs:
    .a16
    sta <zTemp00
    sep #$20
    .a8
@at4:
    lda <zTemp01
    bne @at2
    lda <zTemp08
    cmp <zTemp00
    bcc @at2
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_Y,x
    plx                         ; (PLX with 8-bit X: the 16-bit A is untouched)
    sec
    sbc OBJ_Y                   ; minus the player's Y
    bpl @dyabs
    eor #$FFFF                  ; the distance made positive
    inc a
@dyabs:
    .a16
    sep #$20
    .a8
    sta <zTemp02                ; low byte to zTemp02, high byte to zTemp01 (not adjacent)
    xba
    sta <zTemp01
@at5:
    lda <zTemp01
    bne @at2
    lda <zTemp0E
    and #$02
    beq @at6
    lda <zTemp02
    cmp <zTemp09
    bcc @at7
@at2:
    clc
    rts
@at6:
    lda <zTemp02
    cmp <zTemp0B
    bcc @at7
    cmp <zTemp0A
    bcc @at8
    clc
    rts
@at7:
    lda <zTemp08
    sec
    sbc <zTemp00
    sta <zTemp08
    lda <zTemp0E
    and #$01
    bne @at9
    lda <zPlayerPush
    ora #$02
    sta <zPlayerPush
    lda <zTemp08
    cmp #$03
    bcc @at10
    lda #$02
@at10:
    sta <zPlayerPushDepth
    clc
    rts
@at9:
    lda <zPlayerPush
    ora #$04
    sta <zPlayerPush
    lda <zTemp08
    cmp #$03
    bcc @at11
    lda #$05
    sta <zPlayerPushDepth
    clc
    rts
@at11:
    lda #$07
    sec
    sbc <zTemp08
    sta <zPlayerPushDepth
    clc
    rts
@at8:
    lda <zTemp00
    cmp <zTemp08
    beq @at2
    stx PlayerAnchorObject
    WLD OBJ_Y
    sec
    sbc OBJ_Y
    sta <zTemp02
    lda <zPlayerPush
    ora #$01
    sta <zPlayerPush
    lda <zTemp09
    sec
    sbc <zTemp02
    sta <zFieldCA
    sec
    rts

; @original RisingDriftBlock 70:B11B
; WHAT IT DOES: A block that drifts up and down: from state 0 it loads its record, shows frame $12,
; takes its start height from a table by its next kind (two bytes each, at $B144) and an upward speed
; of $FF80; in any later state it goes on as MoveAndWrapDriftA.
; HOW: drift_start with this block's frame, table and speed; tables read from the disc (bank 70).
; Entry: X object. Exit: started: A $80, Y the table index, C bit 7 of the next kind, N set, Z clear;
; else as MoveAndWrapDriftA.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes RisingDriftBlockYLo 70:B144 8
RisingDriftBlock:
    .a8
    .i8
    lda OBJ_STATE,x
    bne MoveAndWrapDriftA
    CALL VecLoadObjectRecord
    lda #$12
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda RisingDriftBlockYLo,y
    sta OBJ_Y,x
    lda #$FF80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original MoveAndWrapDriftA 70:B14C
; WHAT IT DOES: The later frames of RisingDriftBlock: moves by the Y speed and wraps the position.
; HOW: ApplyVelocityY, WrapVerticalDrift.
; Entry: X object. Exit: the move's flags with the wrap's compare or load over them.
MoveAndWrapDriftA:
    .a8
    .i8
    CALL VecApplyVelocityY
    jsr WrapVerticalDrift
    rts

; @original WrapVerticalDrift 70:B153
; WHAT IT DOES: Keeps a drifting object's Y position between two wrap points: at high byte $FF with
; the low byte under $80 it jumps to high byte 1; at high byte 1 with the low byte of $81 or more it
; jumps back to $FF.
; HOW: Compares the high byte with $FF and with 1, then the low byte, and stores the new high byte.
; Entry: X object. Exit: A and flags of the last compare or load.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
WrapVerticalDrift:
    .a8
    .i8
    WLD OBJ_Y+1
    cmp #$FF
    beq @at0
    cmp #$01
    beq @at1
    rts
@at0:
    WLD OBJ_Y
    cmp #$80
    bcs @at2
    lda #$01
    WST OBJ_Y+1
    rts
@at1:
    WLD OBJ_Y
    cmp #$81
    bcc @at2
    lda #$FF
    WST OBJ_Y+1
@at2:
    rts

; @original LevelDriftBlock 70:B179
; WHAT IT DOES: The same drifting block with frame $13, its start from the table at $B1A2 and a
; resting Y speed of $0080 (it drifts down).
; HOW: drift_start; later frames go on as MoveAndWrapDriftB.
; Entry: X object. Exit: as RisingDriftBlock.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes LevelDriftBlockYLo 70:B1A2 8
LevelDriftBlock:
    .a8
    .i8
    lda OBJ_STATE,x
    bne MoveAndWrapDriftB
    CALL VecLoadObjectRecord
    lda #$13
    sta OBJ_FRAME,x
    lda OBJ_START_ARG,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda LevelDriftBlockYLo,y
    sta OBJ_Y,x
    lda #$0080
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original MoveAndWrapDriftB 70:B1AA
; WHAT IT DOES: The later frames of LevelDriftBlock: as MoveAndWrapDriftA.
; HOW: ApplyVelocityY, WrapVerticalDrift.
; Entry and exit: as MoveAndWrapDriftA.
MoveAndWrapDriftB:
    .a8
    .i8
    CALL VecApplyVelocityY
    jsr WrapVerticalDrift
    rts

; @original StartRisingPiece 70:B1C9
; WHAT IT DOES: Starts a piece that rises: record loaded, Y speed $FF80, frame $14.
; HOW: LoadObjectRecord and three stores.
; Entry: X object. Exit: A $14, Y 11, C from the record, N and Z from $14.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
StartRisingPiece:
    .a8
    .i8
    CALL VecLoadObjectRecord
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FF80
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$14
    sta OBJ_FRAME,x
    rts

; @original StepPieceOnParent 70:B1DC
; WHAT IT DOES: A piece that rides the object 8 slots before it: steps its animation (list $B203), drops
; a piece every 32 frames, takes the parent's place and, when the player touches it (width $14, height
; $1D), moves on one state.
; HOW: StepObjectFrames, DropPieceEvery32, CopyObjectPlaceBack from slot less 8, ContactWithPlayer. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object. Exit: see the wrapper; the contact's registers, then N and Z of the state when touched.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepPieceOnParent:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LB203)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr DropPieceEvery32
    txa
    sec
    sbc #$08
    tay
    CALL VecCopyObjectPlaceBack
    lda #$14
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    jsr ContactWithPlayer
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original DropPieceEvery32 70:B208
; WHAT IT DOES: Every 32nd frame of the wave counter, starts an object of kind $AD at this object's
; place in the first free slot from $30.
; HOW: Wave counter AND $1F; FindFreeSlotFrom30; StartObjectAtPlace.
; Untraced: one byte (the later arm of the search).
; Entry: X object. Exit: waiting: A the masked wave counter; no slot: as FindFreeSlotFrom30; started: as
; StartObjectAtPlace with C and Y from the search.
DropPieceEvery32:
    .a8
    .i8
    lda <zWaveCounter
    and #$1F
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$AD
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original FallingPieceStep 70:B219
; WHAT IT DOES: FallingPieceMove with the animation (list $B203) stepped first and a piece dropped every 32
; frames.
; HOW: StepObjectFrames, DropPieceEvery32, then as FallingPieceMove.
; Entry: X object. Exit: as FallingPieceMove.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
FallingPieceStep:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LB203)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr DropPieceEvery32
    CALL VecApplyVelocityY
    lda #$14
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    jsr ContactWithPlayer
    bcs @at0
    dec OBJ_STATE,x
    rts
@at0:
    lda <zPlayerPush
    ora #$21
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sta <zPushYLo               ; zPushYLo-zPushYHi, adjacent: the speed word
    sep #$20
    .a8
    ora #$00                    ; A the low byte, N and Z from it, as the original's last load
    rts

; @original StartLevelPiece 70:B264
; WHAT IT DOES: Starts a piece that hangs: record loaded, Y speed $0080, frame $15.
; HOW: LoadObjectRecord and three stores.
; Entry: X object. Exit: A $15, Y 11, C from the record, N and Z from $15.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
StartLevelPiece:
    .a8
    .i8
    CALL VecLoadObjectRecord
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0080
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    lda #$15
    sta OBJ_FRAME,x
    rts

; @original FollowParentUntilTouched 70:B277
; WHAT IT DOES: Takes the place of the object 8 slots before it and, when the player touches it, moves on
; one state.
; HOW: CopyObjectPlaceBack from slot less 8, ContactWithPlayer (width $14, height $1D).
; Entry: X object. Exit: as StepPieceOnParent.
FollowParentUntilTouched:
    .a8
    .i8
    txa
    sec
    sbc #$08
    tay
    CALL VecCopyObjectPlaceBack
    lda #$14
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    jsr ContactWithPlayer
    bcc @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original FallingPieceMove 70:B290
; WHAT IT DOES: Moves a piece by its Y speed; if the player stands on it (width $14, height $1D) the
; player is pushed along by its speed, else the piece's state goes back one.
; HOW: ApplyVelocityY, ContactWithPlayer, DEC of the state or the push.
; Entry: X object. Exit: the contact's registers, then the push's last load or the state's N and Z.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
FallingPieceMove:
    .a8
    .i8
    CALL VecApplyVelocityY
    lda #$14
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    jsr ContactWithPlayer
    bcs @at0
    dec OBJ_STATE,x
    rts
@at0:
    lda <zPlayerPush
    ora #$21
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sta <zPushYLo               ; zPushYLo-zPushYHi, adjacent: the speed word
    sep #$20
    .a8
    ora #$00                    ; A the low byte, N and Z from it, as the original's last load
    rts

; @original BreakIntoPieces 70:B2B5
; WHAT IT DOES: In state 0 loads the object's record. Once it has taken a hit of 5 or more it records its event, starts a kind $84 piece at its place in each of slots $3D to $3F with
; a speed row (four bytes each) from the table at $B30F, plays sound $19, starts a burst of debris (timer 1) and becomes a kind $9C object in state 0.
; HOW: LoadObjectRecord, RecordObjectEvent, ClearObjectInY and StartObjectAtPlace in a loop, SoundCommand, StartDebrisBurst.
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes BreakIntoPiecesVxLo 70:B30F 12
BreakIntoPieces:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    rts
@at0:
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    CALL VecRecordObjectEvent
    stz <zTemp00
    ldy #$3D
@at2:
    CALL VecClearObjectInY
    lda #$84
    CALL VecStartObjectAtPlace
    phx
    ldx <zTemp00
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda BreakIntoPiecesVxLo,x
    sta OBJ_VX,y
    lda BreakIntoPiecesVxLo+2,x
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    plx
    lda <zTemp00
    clc
    adc #$04
    sta <zTemp00
    iny
    cpy #$40
    bcc @at2
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    lda #$9C
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at1:
    rts

; @original StartOnFirstState 70:B31B
; WHAT IT DOES: An object that only needs its record loaded: in state 0 it does LoadObjectRecord, otherwise nothing.
; HOW: A tail jump into LoadObjectRecord.
; Entry: X object. Exit: state 0: as LoadObjectRecord; else A the state, N and Z from it.
StartOnFirstState:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    rts

; @original FallingDebris 70:B324
; WHAT IT DOES: A piece of debris: from state 0 it loads its record and takes frame $19 or $1A at random; later it
; falls under unlimited gravity and goes away once its Y high byte is not 0.
; HOW: NextRandom, ApplyGravityUnlimited, ApplyVelocityY, a tail jump into ClearObject.
; Entry: X object. Exit: state 0: A the frame, N and Z from it, C and V from the add; else the move's registers
; then the compare of the Y high byte.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
FallingDebris:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$01
    clc
    adc #$19
    sta OBJ_FRAME,x
    rts
@at0:
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocityY
    WLD OBJ_Y+1
    beq @at1
    JUMP VecClearObject
@at1:
    rts

; @original RunDriftObject 70:B348
; WHAT IT DOES: One frame of the drifting object: its life timer goes up, RaiseStateOnFlag, FlashByHeight and FaceByVelocityAndCatch run, the code its state names runs, then the four path tables at $B46E,
; $B52E, $B5EE and $B6AE are shifted up one entry (a trail of its speeds, 192 entries each) and its speeds go into their first entries.
; HOW: Four calls, one jump through a table run as the original, two loops of table stores.
; Entry: X object. Exit: A the Y speed's low byte, Y 0, N and Z of the last table copy.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
RunDriftObject:
    .a8
    .i8
    inc OBJ_WORK_D,x
    jsr RaiseStateOnFlag
    jsr FlashByHeight
    jsr FaceByVelocityAndCatch
    jsr JumpByStateTableB
    ldy #$BF
    XB_ON
@at0:
    lda .loword(StartPieceChainBuffer)-1,y
    sta .loword(StartPieceChainBuffer),y
    lda .loword(StartPieceChainBuffer2)-1,y
    sta .loword(StartPieceChainBuffer2),y
    lda .loword(StartPieceChainBuffer3)-1,y
    sta .loword(StartPieceChainBuffer3),y
    lda .loword(StartPieceChainBuffer4)-1,y
    sta .loword(StartPieceChainBuffer4),y
    dey
    bne @at0
    XB_OFF
    WLD OBJ_VX+1
    sta f:StartPieceChainBuffer
    WLD OBJ_VX
    sta f:StartPieceChainBuffer2
    WLD OBJ_VY+1
    sta f:StartPieceChainBuffer3
    WLD OBJ_VY
    sta f:StartPieceChainBuffer4
    rts

; @original RaiseStateOnFlag 70:B38D
; WHAT IT DOES: When bit 7 of the object's status flags is set, an object in a state below 3 enters state 3 and
; clears OBJ_SUBSTATE.
; HOW: Compares the state with 3.
; Untraced: every arm past the flag test (B394 to B39A) ran in no script.
; Entry: X object. Exit: the last AND, compare or load.
RaiseStateOnFlag:
    .a8
    .i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$03
    bcs @at0
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original FlashByHeight 70:B3A4
; WHAT IT DOES: Sets the object's flash flag: $86 while slot $10's flash flag is $86; else, when slot $10 is in state 2,
; a byte of a table at $B3CB picked by the object's height in sixteens; else 0.
; HOW: Reads slot $10's flash flag and state, then the object's Y low byte shifted four times.
; Entry: X object. Exit: A the byte stored, N and Z from it; Y the table index when read.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes FlashByHeightSpriteAttr 70:B3CB 16
FlashByHeight:
    .a8
    .i8
    lda OBJ_SPRITE_ATTR+16
    cmp #$86
    beq @at0
    lda OBJ_STATE+16
    cmp #$02
    bne @at1
    WLD OBJ_Y
    lsr a
    lsr a
    lsr a
    lsr a
    tay
    lda FlashByHeightSpriteAttr,y
    sta OBJ_SPRITE_ATTR,x
    rts
@at1:
    stz OBJ_SPRITE_ATTR,x
    rts
@at0:
    lda #$86
    sta OBJ_SPRITE_ATTR,x
    rts

; @original FaceByVelocityAndCatch 70:B3DB
; WHAT IT DOES: The object faces the way it moves (facing is the X speed's sign bit turned round) and its OBJ_SPRITE_FLIP is cleared; it is then set to $80 when the stage's flag word (OBJ_WORK_N of slot
; $10) has the bit the Y speed's direction names (1 for falling, 2 for rising), the object is on the first screen row and its Y low byte is from $74 to $AF.
; HOW: Shifts through carry for the sign bits, an AND with the byte at $3838 (OBJ_WORK_N slot $10), compares.
; Entry: X object. Exit: the last AND, compare or load; C bit 6 of the Y speed.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
FaceByVelocityAndCatch:
    .a8
    .i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y                ; the two ROLs of the word: the sign in bit 0, bit 14 in the carry as the original
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    eor #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_SPRITE_FLIP,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y                ; the two ROLs of the word leave the sign in bit 0 and bit 14 (the original's C) in the carry
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    inc a
    and OBJ_WORK_N+16
    beq @at0
    WLD OBJ_Y+1
    bne @at0
    WLD OBJ_Y
    cmp #$74
    bcc @at0
    cmp #$B0
    bcs @at0
    lda #$80
    sta OBJ_SPRITE_FLIP,x
@at0:
    rts

; @original JumpByStateTableB 70:B40D
; WHAT IT DOES: Goes to the code a table at $B41F names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 20
; @disc code JumpByStateTableBHandlers 70:B41F 4 pick=B427:StartWithEvent,B76E:StepThenMusicAgain,B804:JumpByPhaseTable072C004,BB5D:JumpByPhaseKeepingPoint072C35D
JumpByStateTableB:
    .a8
    .i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
    .a16
    lda JumpByStateTableBHandlers,y
    sta <zTemp00               ; the handler address, one word
    sep #$20
    .a8
    xba                         ; A the high byte as the original left it
    jmp (zTemp00)

; @original StartWithEvent 70:B427
; WHAT IT DOES: Loads the object's record and records its event (when it is one the save remembers).
; HOW: LoadObjectRecord, RecordObjectEvent.
; Entry: X object. Exit: as RecordObjectEvent.
StartWithEvent:
    .a8
    .i8
    CALL VecLoadObjectRecord
    CALL VecRecordObjectEvent
    rts

; @original StartPieceChain 70:B42E
; WHAT IT DOES: Stops the object, clears four 192-byte work tables the overlay keeps at $B46E, $B52E,
; $B5EE and $B6AE, then starts 22 objects of kind $25 in the slots after this one, each at this object's
; place, each with its own number 0 to 21 in its life timer (the chain of pieces that follow it).
; HOW: Clears the four speed bytes and OBJ_SPRITE_FLIP; a loop of 192 stores to each table; a loop of 22 of
; ClearObjectInY and StartObjectAtPlace. The tables have no names yet.
; Entry: X object. Exit: A 21, Y the slot plus 23, N 0, Z 1, C 1; V kept.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
StartPieceChain:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    stz OBJ_SPRITE_FLIP,x
    CLA_KEEP
    CLY_KEEP
    XB_ON
@at0:
    sta .loword(StartPieceChainBuffer),y
    sta .loword(StartPieceChainBuffer2),y
    sta .loword(StartPieceChainBuffer3),y
    sta .loword(StartPieceChainBuffer4),y
    iny
    cpy #$C0
    bcc @at0
    XB_OFF
    txa
    tay
    iny
    lda #$16
    sta <zTemp00
    stz <zTemp01
@at1:
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    lda <zTemp01
    sta OBJ_WORK_D,y
    iny
    inc <zTemp01
    dec <zTemp00
    bne @at1
    rts

; @original StepThenMusicAgain 70:B76E
; WHAT IT DOES: Steps the animation list at $B7AD; on the new frame with animation step 2 it sets bit 4 of zField8E and plays sound $FE; when the list ends it turns on the object's
; hitbox flag (2), clears bits 3 and 4 of zField8E, plays the music again (CdPlayAgain), clears OBJ_2F38, sets bit 2 of zField8E and bit 4 and 6 of OBJ_PACE, and enters its next state.
; HOW: StepObjectFrames, SoundCommand, CdPlayAgain. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenMusicAgain:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LB7AD)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$02
    bne @at1
    SMB_KEEP 4, <zField8E
    lda #$FE
    CALL VecSoundCommand
    rts
@at0:
    lda #$02
    sta OBJ_HITBOX_ON,x
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    stz OBJ_SCROLL_BAND,x
    lda <zField8E
    ora #$04
    sta <zField8E
    lda OBJ_PACE,x
    ora #$50
    sta OBJ_PACE,x
    inc OBJ_STATE,x
@at1:
    rts

; @original StartPieceStreamA 70:B853
; WHAT IT DOES: Starts a stream of pieces from one of two sides: sound $88, OBJ_WORK_I 1, OBJ_WORK_N 2, frame $10;
; the side (OBJ_WORK_M) is a random bit and picks the start position from a table at $B894 (four bytes a side);
; then StartPieceChain, OBJ_WORK_L 0 and the next OBJ_SUBSTATE state.
; HOW: SoundCommand, NextRandom, tables read from the disc (bank 70).
; Entry: X object. Exit: N and Z from the new state, C 1 from the chain's loop, V as the random's add left it.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes StartPieceStreamAXLo 70:B894 8
StartPieceStreamA:
    .a8
    .i8
    lda #$88
    CALL VecSoundCommand
    lda #$01
    sta OBJ_WORK_I,x
    lda #$02
    sta OBJ_WORK_N,x
    lda #$10
    sta OBJ_FRAME,x
    CALL VecNextRandom
    and #$01
    sta OBJ_WORK_M,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartPieceStreamAXLo,y
    sta OBJ_X,x
    lda StartPieceStreamAXLo+2,y
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    jsr StartPieceChain
    stz OBJ_WORK_L,x
    inc OBJ_SUBSTATE,x
    rts

; @original OrbitingObject 70:B89C
; WHAT IT DOES: An object that circles: it shifts the others (ShiftObjectsX), sets its speed from its angle
; (OBJ_WORK_L) with a length of $0400, adds a drift word from the table at $B8E3 by its side (OBJ_WORK_M),
; moves, turns its angle on by a byte from the table at $B8E7, and when its X high byte reaches $FE or 2
; it clears its OBJ_SUBSTATE flag.
; HOW: SetVelocityFromAngle, ApplyVelocity, tables from the disc (bank 70).
; Untraced: one byte (the second compare's exit).
; Entry: X object. Exit: A the X high byte, N, Z and C from the last compare, Y the side, V from the angle's add.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes OrbitingObjectSteps 70:B8E3 6
; @disc bytes OrbitingObjectSteps2 70:B8E7 2
OrbitingObject:
    .a8
    .i8
    jsr ShiftObjectsX
    rep #$20
    .a16
    lda #$0400                  ; the speed's length
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_L,x
    CALL VecSetVelocityFromAngle
    lda OBJ_WORK_M,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,x
    clc
    adc OrbitingObjectSteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    ldy OBJ_WORK_M,x
    lda OBJ_WORK_L,x
    clc
    adc OrbitingObjectSteps2,y
    sta OBJ_WORK_L,x
    WLD OBJ_X+1
    cmp #$FE
    beq @at0
    cmp #$02
    beq @at0
    rts
@at0:
    stz OBJ_SUBSTATE,x
    rts

; @original ShiftObjectsX 70:B8E9
; WHAT IT DOES: On every second frame of the object's life timer, moves every object slot from $10 to $26
; along X by a signed 16-bit step from the table at $B912, picked by the object's OBJ_WORK_M (0 or 1).
; HOW: The table index is kept in X while the loop runs (X is pushed and pulled).
; Entry: X object. Exit: odd timer: A 1, N 0, Z 0; else A the last high byte, Y $27, C 1, N and Z from X, V
; from the last add.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes ShiftObjectsXSteps 70:B912 4
ShiftObjectsX:
    .a8
    .i8
    lda OBJ_WORK_D,x
    and #$01
    bne @at0
    lda OBJ_WORK_M,x
    asl a
    phx
    tax
    ldy #$10
@at1:
    phy
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    clc
    adc ShiftObjectsXSteps,x
    sta OBJ_X,y
    sep #$20
    .a8
    ply
    iny
    cpy #$27
    bcc @at1
    plx
@at0:
    rts

; @original StartPieceStreamB 70:B916
; WHAT IT DOES: Starts a stream of pieces from the top: OBJ_WORK_N 2, sound $89, animation reset, X 0 with a
; random low byte, Y $0110, StartPieceChain, then random X and Y speeds from tables at $B970 and $B978 (two
; bytes each, four of them) and the next OBJ_SUBSTATE state; when the object is on the player's left
; (SideOfPlayer bit 0) its X speed is reversed.
; HOW: SoundCommand, NextRandom three times, SideOfPlayer, NegateVelocityX.
; Entry: X object. Exit: A the side bits (or the reversed speed's high byte), N and Z from it, C and V from the
; reversal when made, else C from the side and V from the last random.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes StartPieceStreamBVxLo 70:B970 16
; @disc bytes StartPieceStreamBVyLo 70:B978 8
StartPieceStreamB:
    .a8
    .i8
    lda #$02
    sta OBJ_WORK_N,x
    lda #$89
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecNextRandom
    pha
    txa
    asl a
    tay
    pla
    rep #$20
    .a16
    and #$00FF                  ; OBJ_X the random byte, the high byte 0
    sta OBJ_X,y
    sep #$20
    .a8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0110
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    jsr StartPieceChain
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartPieceStreamBVxLo,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    CALL VecNextRandom
    and #$03
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartPieceStreamBVyLo,y
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
    CALL VecSideOfPlayer
    and #$01
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original StepFallingPieceStream 70:B980
; WHAT IT DOES: One frame of a falling piece stream: steps the animation list at $B9B3, sets the hitbox
; flag by its direction, lifts the other objects (LiftObjectsBySlowFraction), adds $002C to its Y speed, moves,
; and when its Y high byte reaches 8 clears its flash flag and OBJ_SUBSTATE.
; HOW: StepObjectFrames, HitboxByVerticalDirection, LiftObjectsBySlowFraction, ApplyVelocity.
; Entry: X object, Y kept unless the step sets it. Exit: A the Y high byte, N, Z and C from its compare with 8,
; V from the move; Y as the lift left it ($27).
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepFallingPieceStream:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LB9B3)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr HitboxByVerticalDirection
    jsr LiftObjectsBySlowFraction
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$002C
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    WLD OBJ_Y+1
    cmp #$08
    bne @at0
    stz OBJ_SPRITE_ATTR,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitboxByVerticalDirection 70:B9BE
; WHAT IT DOES: Sets the object's hitbox flag from a two-byte table at $B9CD by whether it is moving up
; (its Y speed's top bit): index 1 when rising, 0 otherwise.
; HOW: Two ROLs take the top bit to bit 0; the table is read from the disc (bank 70).
; Entry: X object. Exit: A the table byte, Y the index, N and Z from A, C bit 6 of the Y speed.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes HitboxByVerticalDirectionHitboxOn 70:B9CD 2
HitboxByVerticalDirection:
    .a8
    .i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y                ; the two ROLs of the word: the sign in bit 0, bit 14 in the carry as the original
    rol a
    rol a
    and #$0001
    sep #$20
    .a8
    tay
    lda HitboxByVerticalDirectionHitboxOn,y
    sta OBJ_HITBOX_ON,x
    rts

; @original LiftObjectsBySlowFraction 70:B9CF
; WHAT IT DOES: For each object slot from $10 to $26, adds $E0 to this object's Y fraction and carries
; the sum into that slot's Y position (low then high byte).
; HOW: A loop of 23, the carry of each fraction add running through the two position adds.
; Entry: X object. Exit: A the last high byte, Y $27, N 0, Z 1, C 1 from the loop's compare, V from the
; last add.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
LiftObjectsBySlowFraction:
    .a8
    .i8
    ldy #$10
@at0:
    lda OBJ_Y_FRAC,x
    clc
    adc #$E0
    sta OBJ_Y_FRAC,x
    bcc @nocarry                ; the fraction's carry goes into slot Y's OBJ_Y: one 16-bit increment
    phx
    tya
    asl a
    tax
    rep #$20
    .a16
    inc OBJ_Y,x
    sep #$20
    .a8
    plx
@nocarry:
    iny
    cpy #$27
    bcc @at0
    lda OBJ_Y+$4D               ; A the last high byte (slot $26), then the loop's compare again: N 0, Z 1, C 1
    cpy #$27
    rts

; @original StartPieceStreamC 70:B9F0
; WHAT IT DOES: Starts a stream of pieces from the bottom: OBJ_WORK_N 3, OBJ_WORK_E 0, a random side (OBJ_WORK_M)
; picks X from the table at $BA3E and the X speed from $BA40; Y is $0110; StartPieceChain; Y speed $F7;
; frame $80, animation reset, OBJ_WORK_I 2, OBJ_WORK_J $30 and the next OBJ_SUBSTATE state.
; HOW: NextRandom, tables from the disc (bank 70).
; Entry: X object. Exit: N and Z from the new state, C 1 from the chain's loop, V as the random's add left it.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
StartPieceStreamC:
    .a8
    .i8
    lda #$03
    sta OBJ_WORK_N,x
    stz OBJ_WORK_E,x
    CALL VecNextRandom
    and #$01
    sta OBJ_WORK_M,x
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda RichterItemAttacks_T+6,y
    and #$00FF                  ; OBJ_X the table's byte, the high byte 0
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$0110
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    jsr StartPieceChain
    ldy OBJ_WORK_M,x
    lda RichterItemAttacks_T+8,y
    WST OBJ_VX+1
    lda #$F7
    WST OBJ_VY+1
    lda #$80
    sta OBJ_FRAME,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$02
    sta OBJ_WORK_I,x
    lda #$30
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
    rts

; @original AccelerateAndSway 70:BA42
; WHAT IT DOES: A thing that falls and sways: its Y speed gains $002C, it moves, its X speed gains a drift
; word from the table at $BA7C by its side (OBJ_WORK_M); when its counter OBJ_WORK_J runs out it takes
; OBJ_WORK_I 3 and moves on one OBJ_SUBSTATE state.
; HOW: Adds, ApplyVelocity, DEC of the counter.
; Entry: X object. Exit: counter not zero: N and Z from it, C and V from the X speed's add; zero: A 3, N and Z
; from the new state.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes AccelerateAndSwaySteps 70:BA7C 4
AccelerateAndSway:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VY,x
    clc
    adc #$002C
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    CALL VecApplyVelocity
    lda OBJ_WORK_M,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda OBJ_VX,x
    clc
    adc AccelerateAndSwaySteps,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    dec OBJ_WORK_J,x
    bne @at0
    lda #$03
    sta OBJ_WORK_I,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepThenCount 70:BA80
; WHAT IT DOES: Steps the animation list at $BA96; when the list ends, sets the counter OBJ_WORK_J to $80 and
; moves on one OBJ_SUBSTATE state.
; HOW: StepObjectFrames, then the stores. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object, Y kept unless the step sets it. Exit: list running: as the step; ended: N and Z from the new state.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenCount:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LBA96)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$80
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StepPieceEmitter 70:BA9F
; WHAT IT DOES: An object that sheds pieces while it plays its animation (list $BAE6): when the list ends it
; moves on one OBJ_SUBSTATE state; otherwise, every fourth frame of its life timer, once its animation step is
; $10 or more, on frame $13 and while OBJ_WORK_E is under 4, it starts an object of kind $26 at its place in the
; first free slot from $20, copies its facing and gives it the count OBJ_WORK_E, which then goes up one.
; HOW: StepObjectFrames, FindFreeSlotFrom20, StartObjectAtPlace. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Untraced: one byte.
; Entry: X object, Y kept unless a callee sets it. Exit: the last compare, load or INC.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepPieceEmitter:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LBAE6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    lda OBJ_WORK_D,x
    and #$03
    bne @at1
    lda OBJ_ANIM_STEP,x
    cmp #$10
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$13
    bne @at1
    lda OBJ_WORK_E,x
    cmp #$04
    bcs @at1
    CALL VecFindFreeSlotFrom20
    bcc @at1
    lda #$26
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_WORK_E,x
    sta OBJ_WORK_D,y
    inc OBJ_WORK_E,x
    rts
@at0:
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original StepThenStop 70:BB29
; WHAT IT DOES: Steps the animation list at $BB45; when the list ends, sets OBJ_WORK_I to 4, stops the Y
; speed and moves on one OBJ_SUBSTATE state.
; HOW: StepObjectFrames, then the stores.
; Entry: X object, Y kept unless the step sets it. Exit: list running: as the step; ended: A 4, N and Z from
; the new state.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepThenStop:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LBB45)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$04
    sta OBJ_WORK_I,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original FallUntilLevel2 70:BB4C
; WHAT IT DOES: Applies gravity and moves the object down; when its Y high byte is 2 its OBJ_SUBSTATE is cleared.
; HOW: ApplyGravity, ApplyVelocityY, a compare.
; Entry: X object. Exit: A the Y high byte, N, Z and C of the compare with 2, V from the move.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
FallUntilLevel2:
    .a8
    .i8
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    WLD OBJ_Y+1
    cmp #$02
    bne @at0
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original JumpByStageStep 70:BDAB
; WHAT IT DOES: Goes to the code a table at $BDBD names for the stage's step counter OBJ_WORK_I slot $10.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them. 16-bit runs (rep #$20 / sep #$20): zTemp00.
; Entry: nothing. Exit: as the code jumped to; A the high byte, Y the doubled step.
; SNES: its tables are read from the disc into this file (@disc); the jump goes through a table of this file's routines (near stubs for other files').
; @disc load stage 20
; @disc code JumpByStageStepHandlers 70:BDBD 8 pick=BDCD:SetHitboxThenFollowPath,BE6E:JumpToFollowPathAndShow,BE71:FollowPathB,BEAE:StopVerticalSpeed,BEB5:FallAndGo072C,BEBF:HideThenFall072C,BEC4:LaunchByPattern072C,BF08:FlyPatternUnlessHeld072C
JumpByStageStep:
    .a8
    .i8
    lda OBJ_WORK_I+16
    asl a
    tay
    rep #$20
    .a16
    lda JumpByStageStepHandlers,y
    sta <zTemp00               ; the handler address, one word
    sep #$20
    .a8
    xba                         ; A the high byte as the original left it
    jmp (zTemp00)

; @original SetHitboxThenFollowPath 70:BDCD
; WHAT IT DOES: Sets the object's hitbox flag by its direction (HitboxByVerticalDirection) and goes on as FollowPathAndShow.
; HOW: HitboxByVerticalDirection, then the next routine's bytes.
; Entry: X object, Y the sound driver's. Exit: as FollowPathAndShow.
SetHitboxThenFollowPath:
    .a8
    .i8
    jsr HitboxByVerticalDirection
    ; runs on into the next routine

; @original FollowPathAndShow 70:BDD0
; WHAT IT DOES: Takes the object's speed from the four path tables (index from the table at $BE24 by its timer, plus 4), moves it and goes on as ShowByVelocity.
; HOW: Table reads (bank 70), ApplyVelocity, then the next routine's bytes.
; Entry: X object, Y the sound driver's. Exit: as ShowByVelocity, over the move's.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes FollowPathAndShowTerms 70:BE24 50
FollowPathAndShow:
    .a8
    .i8
    ldy OBJ_WORK_D,x
    lda FollowPathAndShowTerms,y
    clc
    adc #$04
    tay
    XLD_Y StartPieceChainBuffer
    WST OBJ_VX+1
    XLD_Y StartPieceChainBuffer2
    WST OBJ_VX
    XLD_Y StartPieceChainBuffer3
    WST OBJ_VY+1
    XLD_Y StartPieceChainBuffer4
    WST OBJ_VY
    CALL VecApplyVelocity
    ; runs on into the next routine

; @original ShowByVelocity 70:BDF5
; WHAT IT DOES: Runs BurstAtHeightE0; the object's frame comes from a table at $BE39 by its timer, its hitbox half width and height from a table at $BE4F by that frame less one;
; when its X speed's high byte is not between 2 and $FD the frame goes up 7.
; HOW: BurstAtHeightE0, table reads (bank 70).
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes ShowByVelocityFrame 70:BE39 29
; @disc bytes ShowByVelocityHitboxHalfW 70:BE4F 7
ShowByVelocity:
    .a8
    .i8
    jsr BurstAtHeightE0
    ldy OBJ_WORK_D,x
    lda ShowByVelocityFrame,y
    sta OBJ_FRAME,x
    sec
    sbc #$01
    tay
    lda ShowByVelocityHitboxHalfW,y
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_HALF_H,x
    WLD OBJ_VX+1
    cmp #$02
    bcc @at0
    cmp #$FE
    bcs @at0
    rts
@at0:
    lda OBJ_FRAME,x
    clc
    adc #$07
    sta OBJ_FRAME,x
    rts

; @original BurstAtHeightE0 70:BE56
; WHAT IT DOES: When the object is on the first screen row and its Y low byte is in $E0 to $EF it plays sound $23 and starts a burst of debris (StartDebrisBurst, timer 0).
; HOW: Two compares, SoundCommand, a tail jump into StartDebrisBurst.
; Entry: X object, Y the sound driver's. Exit: no burst: the last compare or load; else as StartDebrisBurst.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
BurstAtHeightE0:
    .a8
    .i8
    WLD OBJ_Y+1
    bne @at0
    WLD OBJ_Y
    and #$F0
    cmp #$E0
    bne @at0
    lda #$23
    CALL VecSoundCommand
    lda #$00
    JUMP StartDebrisBurst
@at0:
    rts

; @original FollowPathB 70:BE71
; WHAT IT DOES: As FollowPathAndShow with the index table at $BE99, going on as ShowByVelocity by a jump.
; HOW: Table reads (bank 70), ApplyVelocity, a tail jump.
; Entry: X object, Y the sound driver's. Exit: as FollowPathAndShow.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes FollowPathBTerms 70:BE99 21
FollowPathB:
    .a8
    .i8
    ldy OBJ_WORK_D,x
    lda FollowPathBTerms,y
    clc
    adc #$04
    tay
    XLD_Y StartPieceChainBuffer
    WST OBJ_VX+1
    XLD_Y StartPieceChainBuffer2
    WST OBJ_VX
    XLD_Y StartPieceChainBuffer3
    WST OBJ_VY+1
    XLD_Y StartPieceChainBuffer4
    WST OBJ_VY
    CALL VecApplyVelocity
    jmp ShowByVelocity

; @original StopVerticalSpeed 70:BEAE
; WHAT IT DOES: Sets the object's Y speed to 0.
; HOW: Two stores.
; Entry: X object. Exit: all registers and flags kept.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept).
StopVerticalSpeed:
    .a8
    .i8
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original StartDriftingPiece 70:BF7B
; WHAT IT DOES: Loads the object's record, takes its X speed from a table at $BFA2 by its timer, a Y speed of 4, and reverses the X speed with sound $25 when slot $10 faces left.
; HOW: LoadObjectRecord, NegateVelocityX, SoundCommand.
; Entry: X object, Y the sound driver's. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); its tables are read from the disc into this file (@disc).
; @disc load stage 20
; @disc bytes StartDriftingPieceVxLo 70:BFA2 8
StartDriftingPiece:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_WORK_D,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda StartDriftingPieceVxLo,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$04
    WST OBJ_VY+1
    lda OBJ_FACING_LEFT+16
    beq @at0
    CALL VecNegateVelocityX
    lda #$25
    CALL VecSoundCommand
@at0:
    rts

; @original DropAndBurst 70:BFAA
; WHAT IT DOES: Steps the animation list at $BFEF and moves; once its Y low byte reaches $7F it sets it to $7F, plays sound $23, starts a burst of debris (timer 0), sets its hitbox
; to $10 by $0C, stops sideways, sets a Y speed of $FF00, resets the animation and enters its next state.
; HOW: StepObjectFrames, ApplyVelocity, SoundCommand, StartDebrisBurst.
; Entry: X object, Y kept unless the step sets it. Exit: see the wrapper.
; SNES: the words OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY are 16-bit accesses when whole (rep #$20 / sep #$20, the slot doubled); a lone byte of one goes through WLD / WST and kin (X and Y kept); the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
DropAndBurst:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LBFEF)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocity
    WLD OBJ_Y
    cmp #$7F
    bcc @at0
    lda #$7F
    WST OBJ_Y
    lda #$23
    CALL VecSoundCommand
    lda #$00
    CALL StartDebrisBurst
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$0C
    sta OBJ_HITBOX_HALF_H,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    stz OBJ_VX,x
    sep #$20
    .a8
    plx
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StepFallAfterFour 70:BFF4
; WHAT IT DOES: Steps the animation list at $C010; once its animation step is 4 or more the hitbox goes off and the object falls (ApplyGravity, ApplyVelocity).
; HOW: StepObjectFrames, ApplyGravity, ApplyVelocity. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X object, Y kept unless the step sets it. Exit: as ApplyVelocity when it falls; else the compare's flags.
; SNES: the list handed to StepObjectFrames in zTemp10-11 is a table of this file.
StepFallAfterFour:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(AnimList_LC010)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_ANIM_STEP,x
    cmp #$04
    bcc @at0
    stz OBJ_HITBOX_ON,x
    CALL VecApplyGravity
    CALL VecApplyVelocity
@at0:
    rts

; @original StartScriptsAndLists 71:C09F
; WHAT IT DOES: In state 0 starts script slot 4 with script $91 and loads the object's record; later it starts list channel 4 with the list $AE plus the low nibble of ScrollYLo.
; HOW: StartScriptSlotKind1, LoadObjectRecord (a tail jump), StartListChannelKind2; X is pushed around each start.
; Entry: X object. Exit: state 0: as LoadObjectRecord; else A the channel's kind, N and Z from X, C and V from the add.
StartScriptsAndLists:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    phx
    lda #$91
    ldx #$04
    CALL VecStartScriptSlotKind1
    plx
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollY
    and #$0F
    clc
    adc #$AE
    phx
    ldx #$04
    CALL StageVec800F_071D
    plx
    rts

; @original DrawTilePiece025A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 025A: draws the object's tile script (the item $AE9D gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AE9A at the row $AE9E gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece025A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords025A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords025A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries025A_T,y
    beq DrawTilePiece025A_rts_A8ED
    JUMP HitTilePiece025A   ; runs on into the code at $A8A8
DrawTilePiece025A_rts_A8ED:
    rts

; @original DrawTilePiece051A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 051A: draws the object's tile script (the item $B081 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B0DE at the row $B082 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece051A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords051A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords051A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries051A_T,y
    beq DrawTilePiece051A_rts_A8ED
    JUMP HitTilePiece051A   ; runs on into the code at $A8A8
DrawTilePiece051A_rts_A8ED:
    rts

; @original DrawTilePiece05CA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 05CA: draws the object's tile script (the item $AE63 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AE70 at the row $AE64 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece05CA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords05CA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords05CA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries05CA_T,y
    beq DrawTilePiece05CA_rts_A8ED
    JUMP HitTilePiece05CA   ; runs on into the code at $A8A8
DrawTilePiece05CA_rts_A8ED:
    rts

; @original DrawTilePiece07DA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 07DA: draws the object's tile script (the item $D39D gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $D3CA at the row $D39E gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece07DA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords07DA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords07DA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries07DA_T,y
    beq DrawTilePiece07DA_rts_A8ED
    JUMP HitTilePiece07DA   ; runs on into the code at $A8A8
DrawTilePiece07DA_rts_A8ED:
    rts

; @original DrawTilePiece088A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 088A: draws the object's tile script (the item $C224 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $C231 at the row $C225 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece088A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords088A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords088A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries088A_T,y
    beq DrawTilePiece088A_rts_A8ED
    JUMP HitTilePiece088A   ; runs on into the code at $A8A8
DrawTilePiece088A_rts_A8ED:
    rts

; @original DrawTilePiece093A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 093A: draws the object's tile script (the item $B3AA gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B3B7 at the row $B3AB gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece093A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords093A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords093A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries093A_T,y
    beq DrawTilePiece093A_rts_A8ED
    JUMP HitTilePiece093A   ; runs on into the code at $A8A8
DrawTilePiece093A_rts_A8ED:
    rts

; @original DrawTilePiece09EA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 09EA: draws the object's tile script (the item $BCE4 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $BCF1 at the row $BCE5 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece09EA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords09EA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords09EA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries09EA_T,y
    beq DrawTilePiece09EA_rts_A8ED
    JUMP HitTilePiece09EA   ; runs on into the code at $A8A8
DrawTilePiece09EA_rts_A8ED:
    rts

; @original DrawTilePiece0A9A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0A9A: draws the object's tile script (the item $B67A gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B6C7 at the row $B67B gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0A9A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0A9A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0A9A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0A9A_T,y
    beq DrawTilePiece0A9A_rts_A8ED
    JUMP HitTilePiece0A9A   ; runs on into the code at $A8A8
DrawTilePiece0A9A_rts_A8ED:
    rts

; @original DrawTilePiece0B4A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0B4A: draws the object's tile script (the item $B371 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B36E at the row $B372 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0B4A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0B4A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0B4A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0B4A_T,y
    beq DrawTilePiece0B4A_rts_A8ED
    JUMP HitTilePiece0B4A   ; runs on into the code at $A8A8
DrawTilePiece0B4A_rts_A8ED:
    rts

; @original DrawTilePiece0BFA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0BFA: draws the object's tile script (the item $B039 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B0A6 at the row $B03A gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0BFA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0BFA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0BFA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0BFA_T,y
    beq DrawTilePiece0BFA_rts_A8ED
    JUMP HitTilePiece0BFA   ; runs on into the code at $A8A8
DrawTilePiece0BFA_rts_A8ED:
    rts

; @original DrawTilePiece0CAA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0CAA: draws the object's tile script (the item $AE9F gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AEBC at the row $AEA0 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0CAA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0CAA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0CAA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0CAA_T,y
    beq DrawTilePiece0CAA_rts_A8ED
    JUMP HitTilePiece0CAA   ; runs on into the code at $A8A8
DrawTilePiece0CAA_rts_A8ED:
    rts

; @original DrawTilePiece0D5A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0D5A: draws the object's tile script (the item $B01E gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B07B at the row $B01F gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0D5A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0D5A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0D5A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0D5A_T,y
    beq DrawTilePiece0D5A_rts_A8ED
    JUMP HitTilePiece0D5A   ; runs on into the code at $A8A8
DrawTilePiece0D5A_rts_A8ED:
    rts

; @original DrawTilePiece0E0A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0E0A: draws the object's tile script (the item $AEF6 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AF03 at the row $AEF7 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0E0A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0E0A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0E0A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0E0A_T,y
    beq DrawTilePiece0E0A_rts_A8ED
    JUMP HitTilePiece0E0A   ; runs on into the code at $A8A8
DrawTilePiece0E0A_rts_A8ED:
    rts

; @original DrawTilePiece0EBA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0EBA: draws the object's tile script (the item $AF1F gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AF3C at the row $AF20 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0EBA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0EBA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0EBA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0EBA_T,y
    beq DrawTilePiece0EBA_rts_A8ED
    JUMP HitTilePiece0EBA   ; runs on into the code at $A8A8
DrawTilePiece0EBA_rts_A8ED:
    rts

; @original DrawTilePiece0F6A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 0F6A: draws the object's tile script (the item $ADBF gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $ADBC at the row $ADC0 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece0F6A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords0F6A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords0F6A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries0F6A_T,y
    beq DrawTilePiece0F6A_rts_A8ED
    JUMP HitTilePiece0F6A   ; runs on into the code at $A8A8
DrawTilePiece0F6A_rts_A8ED:
    rts

; @original DrawTilePiece101A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 101A: draws the object's tile script (the item $B019 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B046 at the row $B01A gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece101A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords101A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords101A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries101A_T,y
    beq DrawTilePiece101A_rts_A8ED
    JUMP HitTilePiece101A   ; runs on into the code at $A8A8
DrawTilePiece101A_rts_A8ED:
    rts

; @original DrawTilePiece10CA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 10CA: draws the object's tile script (the item $AEF6 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AF03 at the row $AEF7 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece10CA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords10CA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords10CA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries10CA_T,y
    beq DrawTilePiece10CA_rts_A8ED
    jmp HitTilePiece10CA   ; runs on into the code at $A8A8
DrawTilePiece10CA_rts_A8ED:
    rts

; @original HitTilePiece10CA 70:A8A8
; WHAT IT DOES: HitTilePiece0E0A in the overlay at sector 10CA (secret stage 08's twin): a hit tile piece's first frame: unhittable for $18
; frames (OBJ_INVULN_TIMER), the piece's tile script drawn at the next frame (the item plus OBJ_WORK_D plus 1); it runs into BounceThenOpen10CA.
; HOW: Not in the original's listing (no script ran it: DrawTilePiece10CA's stop at $A8A8). Its bytes on the disc are those of HitTilePiece0E0A
; (the code of 70:A800 to A9FF is the same in both overlays; the tables differ), so it is that routine over this overlay's tables.
; Entry: X the object. Exit: as BounceThenOpen10CA leaves it.
; @disc load stage 27
; @disc bytes BounceThenOpen10CACounts 70:AEF3 96 at=HitTilePiece10CAItems:3
HitTilePiece10CA:
    .a8
    .i8
    lda #$18
    sta OBJ_INVULN_TIMER,x
    ldy OBJ_WORK_E,x
    lda HitTilePiece10CAItems,y
    clc
    adc OBJ_WORK_D,x
    inc a
    ldy #$00
    CALL VecDrawTileScript

; @original BounceThenOpen10CA 70:A8BC
; WHAT IT DOES: BounceThenOpen0E0A in the overlay at sector 10CA: a hit piece bounces a few times (sound $19, a debris burst, the speeds of the
; table row), then notes itself broken in zField8F and becomes what it holds.
; HOW: As HitTilePiece10CA: not in the original's listing, the code of BounceThenOpen0E0A over this overlay's tables at $AEF3.
; Entry: X the object. Exit: after a bounce as ApplyVelocity leaves it; at the opening A the new kind, Y the piece, N and Z from the kind.
BounceThenOpen10CA:
    .a8
    .i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_WORK_E,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    cmp BounceThenOpen10CACounts,y
    bcs @at0
    lda OBJ_WORK_D,x
    dec a
    asl a
    clc
    adc OBJ_WORK_E,x
    tay
    lda BounceThenOpen10CACounts+6,y
    WST OBJ_VX+1
    lda BounceThenOpen10CACounts+7,y
    WST OBJ_VY+1
    CALL VecApplyVelocity
    rts
@at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex
    ora <zField8F
    sta <zField8F
    ldy OBJ_WORK_E,x
    lda BounceThenOpen10CACounts+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    WSTZ OBJ_VX+1
    WSTZ OBJ_VY+1
    rts

; @original DrawTilePiece117A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 117A: draws the object's tile script (the item $B075 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B0B2 at the row $B076 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece117A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords117A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords117A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries117A_T,y
    beq DrawTilePiece117A_rts_A8ED
    JUMP HitTilePiece117A   ; runs on into the code at $A8A8
DrawTilePiece117A_rts_A8ED:
    rts

; @original DrawTilePiece12DA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 12DA: draws the object's tile script (the item $AEE1 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AEFE at the row $AEE2 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece12DA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords12DA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords12DA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries12DA_T,y
    beq DrawTilePiece12DA_rts_A8ED
    JUMP HitTilePiece12DA   ; runs on into the code at $A8A8
DrawTilePiece12DA_rts_A8ED:
    rts

; @original DrawTilePiece13FA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 13FA: draws the object's tile script (the item $AEA9 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AEC6 at the row $AEAA gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece13FA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords13FA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords13FA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries13FA_T,y
    beq DrawTilePiece13FA_rts_A8ED
    JUMP HitTilePiece13FA   ; runs on into the code at $A8A8
DrawTilePiece13FA_rts_A8ED:
    rts

; @original DrawTilePiece161A 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 161A: draws the object's tile script (the item $B0A5 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $B0F2 at the row $B0A6 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece161A:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords161A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords161A_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries161A_T,y
    beq DrawTilePiece161A_rts_A8ED
    JUMP HitTilePiece161A   ; runs on into the code at $A8A8
DrawTilePiece161A_rts_A8ED:
    rts

; @original DrawTilePiece16CA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 16CA: draws the object's tile script (the item $AE7F gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AEBC at the row $AE80 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece16CA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords16CA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords16CA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries16CA_T,y
    beq DrawTilePiece16CA_rts_A8ED
    JUMP HitTilePiece16CA   ; runs on into the code at $A8A8
DrawTilePiece16CA_rts_A8ED:
    rts

; @original DrawTilePiece18DA 70:A882
; WHAT IT DOES: DrawTilePiece072A in the overlay at sector 18DA: draws the object's tile script (the item $AE87 gives by
; OBJ_WORK_E, plus OBJ_WORK_D), then looks in $AEC4 at the row $AE88 gives plus OBJ_HIT_TAKEN and goes on to $A8A8 or $A8ED.
; HOW: draw_tile_piece_at with this overlay's tables.
; Entry: X object. Exit: as DrawTilePiece072A.
DrawTilePiece18DA:
    .a8
    .i8
    ldy OBJ_WORK_E,x
    lda PieceRecords18DA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    lda OBJ_HIT_TAKEN,x
    sta <zTemp00
    ldy OBJ_WORK_E,x
    lda PieceRecords18DA_T+3,y
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    tay
    lda PieceEntries18DA_T,y
    beq DrawTilePiece18DA_rts_A8ED
    JUMP HitTilePiece18DA   ; runs on into the code at $A8A8
DrawTilePiece18DA_rts_A8ED:
    rts

; @original TilePieceObject025A 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 025A: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $AE9B.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject025A:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords025A_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords025A_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords025A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceObject051A 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 051A: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $B07F.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject051A:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords051A_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords051A_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords051A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceObject07DA 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 07DA: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $D39B.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject07DA:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords07DA_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords07DA_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords07DA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceObject093A 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 093A: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $B3A8.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject093A:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords093A_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords093A_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords093A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceObject0A9A 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 0A9A: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $B678.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject0A9A:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords0A9A_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords0A9A_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords0A9A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceObject0BFA 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 0BFA: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $B037.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject0BFA:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords0BFA_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords0BFA_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords0BFA_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

; @original TilePieceObject0D5A 70:A81D
; WHAT IT DOES: TilePieceObject072A in the overlay at sector 0D5A: a piece of the scenery drawn from a tile script,
; with this overlay's tile piece records at $B01C.
; HOW: tile_piece_object_at with this overlay's records.
; Entry: X object. Exit: as TilePieceObject072A.
TilePieceObject0D5A:
    .a8
    .i8
    lda OBJ_STATE,x
    beq :+
    jmp TilePieceInRange072A
:
    ldy OBJ_START_ARG,x
    jsr BitMaskFromIndex072A
    and <zField8F
    beq @at0
    JUMP VecClearObject
@at0:
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    sta OBJ_WORK_E,x
    tay
    lda PieceRecords0D5A_T,y
    sta OBJ_HITBOX_HALF_W,x
    lda PieceRecords0D5A_T+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda PieceRecords0D5A_T+2,y
    clc
    adc OBJ_WORK_D,x
    ldy #$00
    CALL VecDrawTileScript
    rts

