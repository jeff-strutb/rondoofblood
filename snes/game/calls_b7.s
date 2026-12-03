; asm/rondo/object/calls_b7.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc and the word-field macros below.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export ListSpawnOrEnd101C_at0
.export LandAtB5_088B, LoadFaceOrListClear09EC, StartPairFacing0B4C, CountThenStart21_0B4D, ListByFacingThenState3_0CAB, ListLandSounds0E0B
.export ListAtFrame40Spawn0E0B, DissolveThenBecome21_0E0B, StateByPlace0EBF, ListSpawnOrEnd101C, StartRowThenClear101C, FallAndScatter101C
.export LoadFrameByWorkD101E, StartSix9A_101E, ScriptByFrameMatch10CB, ListLandScript10CC, LandThenStartPair10CC, DissolveThenBecome29_10CC
.export LoadOrChannelWhenFrame71_10CD, RasterByLevelX117A, ListSpeedProbe117D, WaitOnLeader117F, ListCountSoundSpawn12DB, ListSoundAt48_12DD
.export ListThenShoot13_12DE, StartEightAtBE_12DE, FallProbeToA8_13FB, SwingFallToBC_13FD, ListSpeedProbe161D, LoadDriftOrFall161E
.export CountScriptSpawn16CB, LoadTossFromSlot17_16CC, ListThenSpawn26_18DB, StartByAnimationStep18DB, ListThenTwoScripts18DC

.segment "CODE"
.a8
.i8

; The slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY: two bytes a slot) are reached with Y := 2 * X: the original's byte array
; OBJ_X_LO,x is `WLDA OBJ_X,0` and OBJ_X_HI,x is `WLDA OBJ_X,1` (the same for STA, ADC, SBC, CMP, ORA, AND, EOR, STZ). Y, X, A (except as
; the one instruction changes it) and every flag are as the original's one instruction leaves them (slot.inc's YKEEP, batch1.inc's SLOT_Y2).
.macro WLDA f_, h_
    phy
    SLOT_Y2
    lda f_+h_,y
    YKEEP
.endmacro
.macro WSTA f_, h_
    phy
    SLOT_Y2
    sta f_+h_,y
    YKEEP
.endmacro
; The same with the slot in Y (the original's OBJ_X_LO,y): X is borrowed (slot.inc's XKEEP).
.macro YSTA f_, h_
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta f_+h_,x
    XKEEP
.endmacro

; @original LandAtB5_088B 70:B5D5
; WHAT IT DOES: Falls until landing or Y $B5, then sound $9C and substate on (secret stage 04's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LandAtB5_088B:
    .a8
    .i8
    WLDA OBJ_Y,0
    cmp #$B5
    bcs @at0
    lda #$0A
    sta OBJ_FRAME,x
    lda #$04
    CALL VecStopOnLanding
    bcc @at1
@at0:
    lda #$9C
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$B5
    WSTA OBJ_Y,0
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original LoadFaceOrListClear09EC 70:BBD9
; WHAT IT DOES: In state 0 loads with a random facing; later follows slot $10 playing the list at $BC00, then cleared (secret stage 05's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 37 39
; @disc bytes List_09EC_BC00 70:BC00 19
LoadFaceOrListClear09EC:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    CALL VecNextRandom
    and #$01
    sta OBJ_FACING_LEFT,x
    rts
@at0:
    ldy #$10
    CALL VecCopyObjectPlaceBack
    rep #$20
    .a16
    lda #.loword(List_09EC_BC00)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject
@at1:
    rts

; @original StartPairFacing0B4C 70:BCFC
; WHAT IT DOES: Faces the player and starts a kind $2D object in slot $51 and a $2E in slot $11, substate on (secret stage 06's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartPairFacing0B4C:
    .a8
    .i8
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    ldy #$51
    CALL VecClearObjectInY
    lda #$2D
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    ldy #$11
    CALL VecClearObjectInY
    lda #$2E
    CALL VecStartObjectAtPlace
    inc OBJ_SUBSTATE,x
    rts

; @original CountThenStart21_0B4D 71:C13F
; WHAT IT DOES: Counts OBJ_WORK_D: every other count steps a phase and runs $C164; at zero a kind $21 object in slot $11 and cleared (secret stage 06's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenStart21_0B4D:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @at0
    lda #$21
    ldy #$11
    CALL VecStartObjectAtPlace
    JUMP VecClearObject
@at0:
    lda OBJ_WORK_D,x
    and #$01
    bne @at1
    lda OBJ_WORK_E,x
    clc
    adc #$13
    and #$3F
    sta OBJ_WORK_E,x
    CALL EachOfPatterns0B4D_164
@at1:
    rts

; @original ListByFacingThenState3_0CAB 70:B768
; WHAT IT DOES: Plays the facing's frame list; then state 3 (secret stage 07's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 49 51
; @disc ptrs ListByFacingThenState3_0CABLists 70:B78F 2
; @disc bytes ListByFacingThenState3_0CABListsData 70:B793 22
ListByFacingThenState3_0CAB:
    .a8
    .i8
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    rep #$20
    .a16
    lda ListByFacingThenState3_0CABLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$02
    sta OBJ_WORK_A,x
    lda #$01
    sta OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ListLandSounds0E0B 70:B4E9
; WHAT IT DOES: Plays the list at $B50F while falling; on landing sounds $CE and $4A, substate on (secret stage 08's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 55 57
; @disc bytes List_0E0B_B50F 70:B50F 13
ListLandSounds0E0B:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_0E0B_B50F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    lda #$CE
    CALL VecSoundCommand
    lda #$4A
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListAtFrame40Spawn0E0B 70:B735
; WHAT IT DOES: Plays the list at $B75A; at its frame $40 a kind $2A object in slot $50; when it ends, substate on (secret stage 08's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 55 57
; @disc bytes List_0E0B_B75A 70:B75A 15
ListAtFrame40Spawn0E0B:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_0E0B_B75A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$40
    bne @at1
    ldy #$50
    CALL VecClearObjectInY
    lda #$2A
    CALL VecStartObjectAtPlace
    rts
@at0:
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original DissolveThenBecome21_0E0B 70:B7C6
; WHAT IT DOES: Dissolves patterns 0 to $11 while OBJ_WORK_D counts; then the slot becomes kind $21 (secret stage 08's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveThenBecome21_0E0B:
    .a8
    .i8
    lda #$00
    sta WorkByteA
    lda #$12
    sta WorkByteB
    CALL DissolveStep0E0B7ED
    dec OBJ_WORK_D,x
    bne @at0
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
    lda #$21
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original StateByPlace0EBF 71:D1E4
; WHAT IT DOES: State 3 off the screen along X, 4 along Y, else by the player's distance from a table (Stage 09's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 9
; @disc bytes StateByPlace0EBFStates 71:D20A 16
StateByPlace0EBF:
    .a8
    .i8
    stz OBJ_SUBSTATE,x
    WLDA OBJ_X,1
    beq @at0
    lda #$03
    sta OBJ_STATE,x
    rts
@at0:
    WLDA OBJ_Y,1
    beq @at1
    lda #$04
    sta OBJ_STATE,x
    rts
@at1:
    CALL VecPlayerDistanceSum
    and #$0F
    tay
    lda StateByPlace0EBFStates,y
    sta OBJ_STATE,x
    rts

; @original ListSpawnOrEnd101C 70:BC6F
; WHAT IT DOES: Plays the list at $BC95; on new frames the spawn at $BC4D for step 8; when it ends, state 1 (Stage 0A's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 10
; @disc bytes List_101C_BC95 70:BC95 49
ListSpawnOrEnd101C:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_101C_BC95)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq ListSpawnOrEnd101C_at0
    bcc ListSpawnOrEnd101C_at1
    lda #$08
    sta <zTemp00
    stz <zTemp01
    JUMP SpawnAtStep101C
ListSpawnOrEnd101C_at0:
    lda #$74
    sta OBJ_FRAME,x
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
ListSpawnOrEnd101C_at1:
    rts

; @original StartRowThenClear101C 70:BD04
; WHAT IT DOES: Starts eight kind $25 objects numbered in their start arguments, then clears itself (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartRowThenClear101C:
    .a8
    .i8
    stz <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$25
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda <zTemp00
    sta OBJ_START_ARG,y
    lda #$8C
    sta OBJ_WORK_E,y
    inc <zTemp00
    lda <zTemp00
    cmp #$08
    bcc @at1
@at0:
    JUMP VecClearObject

; @original FallAndScatter101C 70:BDF9
; WHAT IT DOES: Falls and every fourth frame throws a kind $9B object to either side (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: as the last call, compare or load left them.
FallAndScatter101C:
    .a8
    .i8
    CALL VecApplyGravity
    CALL VecApplyVelocity
    lda <zWaveCounter
    and #$03
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$0F
    sec
    sbc #$08
    YSTA OBJ_VX,1
    SXY_KEEP
    CALL VecApplyVelocityX
    SXY_KEEP
@at0:
    rts

; @original LoadFrameByWorkD101E 71:CBAF
; WHAT IT DOES: Loads the record with slot $10's flip; the frame by OBJ_WORK_D, hit-tested only for piece $E (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 10
; @disc bytes LoadFrameByWorkD101EFrames 71:CBD6 15
LoadFrameByWorkD101E:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda OBJ_SPRITE_FLIP+16
    sta OBJ_SPRITE_FLIP,x
    lda OBJ_WORK_D,x
    cmp #$0E
    beq @at0
    stz OBJ_HITBOX_ON,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
@at0:
    ldy OBJ_WORK_D,x
    lda LoadFrameByWorkD101EFrames,y
    sta OBJ_FRAME,x
    lda #$05
    sta OBJ_WORK_I,x
    rts

; @original StartSix9A_101E 71:CD53
; WHAT IT DOES: Starts up to six kind $9A objects numbered in OBJ_WORK_E, Y kept (Stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: as the last call, compare or load left them.
StartSix9A_101E:
    .a8
    .i8
    phy
    CLY_KEEP
@at1:
    sty <zSpreadCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$01
    sta OBJ_WORK_D,y
    lda #$9A
    CALL VecStartObjectAtPlace
    lda #$80
    sta OBJ_SPRITE_FLIP,y
    lda <zSpreadCount
    sta OBJ_WORK_E,y
    ldy <zSpreadCount
    iny
    cpy #$06
    bcc @at1
@at0:
    ply
    rts

; @original ScriptByFrameMatch10CB 70:B383
; WHAT IT DOES: Counts OBJ_WORK_F; when the count is in the table, script $83 plus its place (secret stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 67 69
; @disc bytes ScriptByFrameMatch10CBCounts 70:B3A8 22
ScriptByFrameMatch10CB:
    .a8
    .i8
    lda OBJ_FRAME,x
    beq @at0
    lda OBJ_WORK_F,x
    bmi @at0
    inc OBJ_WORK_F,x
    CLY_KEEP
@at2:
    cmp ScriptByFrameMatch10CBCounts,y
    beq @at1
    iny
    cpy #$16
    bcc @at2
@at0:
    rts
@at1:
    tya
    clc
    adc #$83
    phx
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    rts

; @original ListLandScript10CC 70:BC2B
; WHAT IT DOES: Plays the list at $BC50 falling; on landing script $AF and substate 1 (secret stage 0A's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load scene 5 0 67 69
; @disc bytes List_10CC_BC50 70:BC50 5
ListLandScript10CC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_10CC_BC50)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL LandBelow90OrFall10CC
    bcc @at0
    phx
    lda #$AF
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$01
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original LandThenStartPair10CC 70:BD12
; WHAT IT DOES: On landing, frame $9C and kind $2F and $30 objects in slots $11 and $12, substate on (secret stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LandThenStartPair10CC:
    .a8
    .i8
    CALL LandBelow90OrFall10CC
    bcc @at0
    lda #$9C
    sta OBJ_FRAME,x
    ldy #$11
    CALL VecClearObjectInY
    lda #$2F
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    iny
    CALL VecClearObjectInY
    lda #$30
    CALL VecStartObjectAtPlace
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original DissolveThenBecome29_10CC 70:BDBA
; WHAT IT DOES: Dissolves patterns 0 to $D while OBJ_WORK_E counts; then the slot becomes kind $29 (secret stage 0A's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): OBJ_VX, OBJ_VY.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveThenBecome29_10CC:
    .a8
    .i8
    lda #$00
    sta WorkByteA
    lda #$0E
    sta WorkByteB
    CALL DissolveStep10CC5E1
    dec OBJ_WORK_E,x
    bne @at0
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
    lda #$29
    sta OBJ_KIND,x
    stz OBJ_STATE,x
@at0:
    rts

; @original LoadOrChannelWhenFrame71_10CD 71:C217
; WHAT IT DOES: In state 0 loads with scroll band 1 and frame $71; cleared once slot $10 shows it, else list channel $9C (secret stage 0A's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadOrChannelWhenFrame71_10CD:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$01
    sta OBJ_SCROLL_BAND,x
    lda #$71
    sta OBJ_FRAME,x
    rts
@at0:
    lda OBJ_FRAME+16
    cmp #$71
    bne @at1
    JUMP VecClearObject
@at1:
    phx
    lda #$9C
    ldx #$04
    CALL VecStartListChannelKind2
    plx
    rts

; @original RasterByLevelX117A 70:AEFC
; WHAT IT DOES: In state 0 loads the record; later raster effect $1D below level X $3A0, none above (Stage 0B's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
RasterByLevelX117A:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda ScrollXHiScreen
    cmp #$03
    bcc @at1
    cmp #$04
    bcs @at2
    lda ScrollX
    cmp #$A0
    bcc @at1
@at2:
    lda #$00
    sta <zRasterEffect
    rts
@at1:
    lda #$1D
    sta <zRasterEffect
    rts

; @original ListSpeedProbe117D 71:C563
; WHAT IT DOES: Plays the list at $C58B, the X speed by OBJ_WORK_F, and probes with height 6 (Stage 0B's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes ListSpeedProbe117DSpeeds 71:C587 4
; @disc load stage 11
; @disc bytes List_117D_C58B 71:C58B 13
ListSpeedProbe117D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_117D_C58B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_F,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ListSpeedProbe117DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$06
    sta <zProduct1
    CALL BounceAtWalls
    rts

; @original WaitOnLeader117F 71:D156
; WHAT IT DOES: Keeps the place of the slot OBJ_WORK_L names until it reaches state 3 and OBJ_WORK_D counts out (Stage 0B's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 11
; @disc bytes WaitOnLeader117FFrames 71:D17A 6
WaitOnLeader117F:
    .a8
    .i8
    ldy OBJ_WORK_L,x
    CALL VecCopyObjectPlaceBack
    lda OBJ_STATE,y
    cmp #$03
    bcc @at0
    dec OBJ_WORK_D,x
    bne @at0
    ldy OBJ_WORK_M,x
    lda WaitOnLeader117FFrames,y
    sta OBJ_FRAME,x
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at0:
    rts

; @original ListCountSoundSpawn12DB 70:B581
; WHAT IT DOES: Plays the list at $B5A6 while OBJ_WORK_E counts; then sound $25, a kind $29 object, state 2 (Stage 0C's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DB_B5A6 70:B5A6 15
ListCountSoundSpawn12DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_12DB_B5A6)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    dec OBJ_WORK_E,x
    bne @at0
    lda #$25
    CALL VecSoundCommand
    CALL VecFindFreeSlotFrom50
    bcc @at0
    lda #$29
    CALL VecStartObjectAtPlace
    lda #$02
    sta OBJ_STATE,x
@at0:
    rts

; @original ListSoundAt48_12DD 71:C57C
; WHAT IT DOES: Plays the list at $C5A1 with sound $79 at frame $48; when it ends, state 3 (Stage 0C's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DD_C5A1 71:C5A1 33
ListSoundAt48_12DD:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_12DD_C5A1)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$48
    bne @at1
    lda #$79
    CALL VecSoundCommand
    rts
@at0:
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original ListThenShoot13_12DE 71:CDA6
; WHAT IT DOES: Plays the list at $CDCB; then sound $21, a kind $3A object in slot $13, state 3 (Stage 0C's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 12
; @disc bytes List_12DE_CDCB 71:CDCB 29
ListThenShoot13_12DE:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_12DE_CDCB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$21
    CALL VecSoundCommand
    ldy #$13
    CALL VecClearObjectInY
    lda #$3A
    CALL VecStartObjectAtPlace
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original StartEightAtBE_12DE 71:CF1E
; WHAT IT DOES: Sound $19 and eight kind $2B objects numbered at Y $BE (Stage 0C's overlay).
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP.
; Entry: Exit: as the last call, compare or load left them.
StartEightAtBE_12DE:
    .a8
    .i8
    lda #$19
    CALL VecSoundCommand
    stz <zTemp00
@at1:
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2B
    CALL VecStartObjectAtPlace
    lda #$BE
    YSTA OBJ_Y,0
    lda <zTemp00
    sta OBJ_WORK_D,y
    inc <zTemp00
    lda <zTemp00
    cmp #$08
    bcc @at1
@at0:
    rts

; @original FallProbeToA8_13FB 70:B6CC
; WHAT IT DOES: Moves and falls with a terrain probe; at Y $A8 it stops there with C set (secret stage 0C's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
FallProbeToA8_13FB:
    .a8
    .i8
    CALL VecApplyVelocity
    CALL VecApplyGravity
    lda #$04
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    WLDA OBJ_Y,0
    cmp #$A8
    bcc @at0
    lda #$A8
    WSTA OBJ_Y,0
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
    sec
    rts
@at0:
    rts

; @original SwingFallToBC_13FD 71:C420
; WHAT IT DOES: Swings and falls; from Y $BC zRasterStage 0 and the object cleared (secret stage 0C's overlay).
; HOW: The calls in turn. OBJ_VY += $0C is one 16-bit add.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
SwingFallToBC_13FD:
    .a8
    .i8
    CALL SwingStep13FD
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$000C
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    WLDA OBJ_Y,0
    cmp #$BC
    bcc @at0
    stz <zRasterStage
    CALL VecClearObject
@at0:
    rts

; @original ListSpeedProbe161D 71:C66F
; WHAT IT DOES: Plays the list at $C695, the X speed by OBJ_WORK_E, and probes with height 12 (Stage 0E's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10, OBJ_VX.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 14
; @disc bytes ListSpeedProbe161DSpeeds 71:C6A2 4
; @disc load stage 14
; @disc bytes List_161D_C695 71:C695 13
ListSpeedProbe161D:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_161D_C695)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ListSpeedProbe161DSpeeds,y
    sta OBJ_VX,x
    sep #$20
    .a8
    plx
    lda #$0C
    sta <zProduct1
    CALL BounceAtWalls
    rts

; @original LoadDriftOrFall161E 71:CF73
; WHAT IT DOES: In state 0 loads and tosses; later falls, moves and runs on at $D03A (Stage 0E's overlay).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadDriftOrFall161E:
    .a8
    .i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$36
    sta OBJ_FRAME,x
    lda #$FE
    WSTA OBJ_VX,1
    lda #$FE
    WSTA OBJ_VY,1
    rts
@at0:
    CALL VecApplyGravity
    CALL VecApplyVelocity
    JUMP StepList161F_03A

; @original CountScriptSpawn16CB 70:B64A
; WHAT IT DOES: Counts OBJ_WORK_D; then script $96 and a kind $2B object; with no free slot the count stays out (secret stage 0E's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
CountScriptSpawn16CB:
    .a8
    .i8
    dec OBJ_WORK_D,x
    bne @at0
    phx
    lda #$96
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$2B
    CALL VecStartObjectAtPlace
    lda #$C0
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts
@at1:
    stz OBJ_WORK_D,x
    rts

; @original LoadTossFromSlot17_16CC 70:BB85
; WHAT IT DOES: Loads the record at slot $11's place with a random X speed and a falling Y speed (secret stage 0E's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): OBJ_VY.
; PORT: the words of a slot through the W* macros (the slot doubled in Y); routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadTossFromSlot17_16CC:
    .a8
    .i8
    CALL VecLoadObjectRecord
    ldy #$11
    CALL VecCopyObjectPlaceBack
    CALL VecNextRandom
    and #$03
    clc
    adc #$FD
    WSTA OBJ_VX,1
    CALL VecNextRandom
    WSTA OBJ_VX,0
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$02C0
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original ListThenSpawn26_18DB 70:B22A
; WHAT IT DOES: Plays the list at $B24F; then a kind $26 object in slot $18 at Y $5E with sound $91, substate on (Stage 10's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 16
; @disc bytes List_18DB_B24F 70:B24F 17
ListThenSpawn26_18DB:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_18DB_B24F)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$18
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda #$91
    CALL VecSoundCommand
    lda #$5E
    YSTA OBJ_Y,0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StartByAnimationStep18DB 70:B43D
; WHAT IT DOES: At animation steps 7 and 8, a kind $29 object in slot $30 or $31 with the facing and sound $4D (Stage 10's overlay).
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: as the last call, compare or load left them.
StartByAnimationStep18DB:
    .a8
    .i8
    lda OBJ_ANIM_STEP,x
    cmp #$07
    beq @at0
    cmp #$08
    bne @at1
@at0:
    sec
    sbc #$07
    clc
    adc #$30
    tay
    CALL VecClearObjectInY
    lda #$29
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda #$4D
    CALL VecSoundCommand
@at1:
    rts

; @original ListThenTwoScripts18DC 70:B9DE
; WHAT IT DOES: Plays the list at $BA04; then scripts $85 and $87, OBJ_WORK_E 64, substate on (Stage 10's overlay).
; HOW: The calls in turn. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: as the last call, compare or load left them.
; @disc load stage 16
; @disc bytes List_18DC_BA04 70:BA04 7
ListThenTwoScripts18DC:
    .a8
    .i8
    rep #$20
    .a16
    lda #.loword(List_18DC_BA04)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    phx
    lda #$85
    ldx #$04
    CALL VecStartScriptSlotKind1
    lda #$87
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    lda #$40
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

