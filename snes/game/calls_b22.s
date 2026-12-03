; calls_b22.s: asm/rondo/object/calls_b22.s converted for the SA-1 (snes/game/CONVENTIONS.md): 18 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export RiseTrailingDebris072C, WaterByLeader0B4D, OpenArena0E0B, WalkTurnOrStop0E0B
.export ChooseAttack0E0B, ListThenLeapByDistance0E0B, AmbushFromBehind0EBD, PlatformCarry0EC0
.export SteerAndBob101E, ChooseState117E, SpiralDown12DB, SteerAndBob12DC
.export FlyOverWater12DD, LeapUntilLand13FB, BreakIntoSix161C, CrushingPlatform161F
.export BreakableDoor161F, AmbushFromBehind0EBDThen

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 25 27
; @disc bytes List072C_BC8A 70:BC8A 11
; @original RiseTrailingDebris072C 70:BC3F
; WHAT IT DOES: Rises with debris every fourth count until falling; then not hit-tested and substate on.
; HOW: The calls in turn.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
RiseTrailingDebris072C:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$03
    bne @at0
    lda #$23
    CALL VecSoundCommand
    lda #$00
    CALL StartDebrisBurst
@at0:
    rep #$20
.a16
    lda #.loword(List072C_BC8A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$002C
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    sep #$20
.a8
    bmi @at1
    stz OBJ_HITBOX_ON,x
    lda #$07
    sta OBJ_WORK_I,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$16
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @disc load scene 5 0 43 45
; @disc bytes WaterByLeader0B4DFrames 71:C085 2
; @disc bytes WaterByLeader0B4DLines 71:C087 8
; @original WaterByLeader0B4D 71:C03B
; WHAT IT DOES: Rides $80 above slot $10 for OBJ_WORK_D counts, flickering, waving the water line; then the line off and cleared.
; HOW: The calls in turn.
; 16-bit: OBJ_Y as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
WaterByLeader0B4D:
.a8
.i8
    ldy #$10
    CALL VecCopyObjectPlaceBack
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_Y,y
    sec
    sbc #$0080
    sta OBJ_Y,y
    sep #$20
.a8
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    lda OBJ_WORK_D,x
    and #$01
    tay
    lda WaterByLeader0B4DFrames,y
    sta OBJ_FRAME,x
    lda OBJ_WORK_D,x
    and #$03
    asl a
    tay
    lda WaterByLeader0B4DLines+1,y
    sta LevelYHi
    lda WaterByLeader0B4DLines,y
    sta RasterWaterWanted
    dec OBJ_WORK_D,x
    bne @at0
    stz LevelYHi
    stz RasterWaterWanted
    JUMP VecClearObject
@at0:
    rts

; @original OpenArena0E0B 70:B120
; WHAT IT DOES: Entered with the raster effect in A: holds the scroll at X $280; there, $80 counts, the CD track again, state on.
; HOW: The calls in turn.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
OpenArena0E0B:
.a8
.i8
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    lda #$02
    sta ScrollXMaxHi
    lda #$80
    sta ScrollXMaxLo
    lda OBJ_SUBSTATE,x
    bne @at0
    lda ScrollXHiScreen
    cmp #$02
    bne @at1
    lda #$80
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at1:
    rts
@at0:
    dec OBJ_WORK_D,x
    bne @at2
    RMB_KEEP 3, <zField8E
    RMB_KEEP 4, <zField8E
    CALL VecCdPlayAgain
    lda #$48
    sta OBJ_WORK_D,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FFC0
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$01
    sta OBJ_FRAME,x
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at2:
    rts

; @original WalkTurnOrStop0E0B 70:B302
; WHAT IT DOES: Walks; off the ground stops in state 3; at a wall turns round (carry set).
; HOW: The calls in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkTurnOrStop0E0B:
.a8
.i8
    CALL VecApplyVelocityX
    lda #$04
    sta <zProduct1
    lda #$01
    CALL VecProbeTerrain
    and #$01
    beq @at0
    lda #$04
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    asl a
    lda #$0000
    rol a
    eor #$0001
    asl a
    sep #$20
.a8
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @at1
    clc
    rts
@at1:
    CALL VecNegateVelocityX
    CALL VecApplyVelocityX
    sec
    rts
@at0:
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$03
    sta OBJ_STATE,x
    clc
    rts

; @disc load scene 5 0 55 57
; @disc bytes ChooseAttack0E0BOrders 70:B3F8 48
; @disc bytes ChooseAttack0E0BSubstates 70:B428 6
; @original ChooseAttack0E0B 70:B3AF
; WHAT IT DOES: Picks the next attack: by the health and a count when the player is near in height, at random when not; 0 means state 4.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ChooseAttack0E0B:
.a8
.i8
    CALL VecDistanceYToPlayer
    cmp #$30
    bcc @at0
    CALL VecNextRandom
    and #$01
    clc
    adc #$04
    bra @at1
@at0:
    lda OBJ_HEALTH,x
    lsr a
    and #$F0
    sta <zTemp00
    lda OBJ_WORK_G,x
    and #$0F
    clc
    adc <zTemp00
    tay
    inc OBJ_WORK_G,x
    lda ChooseAttack0E0BOrders,y
    bne @at1
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    rts
@at1:
    tay
    lda ChooseAttack0E0BSubstates,y
    sta OBJ_SUBSTATE,x
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    rts

; @disc bytes ListThenLeapByDistance0E0BLeaps 70:B4C9 32
; @disc bytes List0E0B_B4BC 70:B4BC 13
; @original ListThenLeapByDistance0E0B 70:B472
; WHAT IT DOES: At the list's end sets the raster effect and leaps at speeds by the distance to the player.
; HOW: The calls in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenLeapByDistance0E0B:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List0E0B_B4BC)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    CALL VecDistanceXToPlayer
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    asl a
    asl a
    tay
    SLOT2X
    rep #$20
.a16
    lda ListThenLeapByDistance0E0BLeaps,y
    sta OBJ_VX,x
    lda ListThenLeapByDistance0E0BLeaps+2,y
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    lda OBJ_FACING_LEFT,x
    beq @at0
    CALL VecNegateVelocityX
@at0:
    rts

; @original AmbushFromBehind0EBD 71:C1D8
; WHAT IT DOES: Far from the player and on one side, becomes kind $38 $34 to the right; on the other side goes back a state.
; HOW: The calls in turn.
; 16-bit: OBJ_X as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
AmbushFromBehind0EBD:
.a8
.i8
    lda <zGameSubMode
    cmp #$03
    bne @at0
    rts
@at0:
    CALL VecSideOfPlayer
    and #$01
    beq @at1
    CALL VecDistanceXToPlayer
    cmp #$78
    bcc @at2
    lda #$10
    sta OBJ_WORK_D-1,x
    lda #$38
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0034
    sta OBJ_X,y
    sep #$20
.a8
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda #$60
    sta OBJ_LOOP_FLAGS,x
    jmp AmbushFromBehind0EBDThen
@at1:
    CALL VecDistanceXToPlayer
    cmp #$78
    bcc @at2
    dec OBJ_STATE,x
@at2:
    rts

; @original AmbushFromBehind0EBDThen 71:CC24
; WHAT IT DOES: Restarts the animation, substate 0, state 5 (Stage 09's overlay; the code at 71:CC24, which the disassembly has no routine for).
; HOW: Decoded from the disc image: the instructions of the original, one for one.
; Entry: X object. Exit: as the last instruction left them.
AmbushFromBehind0EBDThen:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz OBJ_SUBSTATE,x
    lda #$05
    sta OBJ_STATE,x
    rts

; @original PlatformCarry0EC0 71:DC4A
; WHAT IT DOES: A moving platform: carries the player at its speed; the first step on it at Y $BC starts it down.
; HOW: The calls in turn.
; 16-bit: OBJ_Y, OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
PlatformCarry0EC0:
.a8
.i8
    lda #$30
    sta <zTemp08
    lda #$16
    sta <zTemp09
    CALL ContactWithPlayer
    bcs @at0
    lda OBJ_WORK_D,x
    beq @at1
    lda #$08
    sta OBJ_WORK_E,x
@at1:
    stz OBJ_WORK_D,x
    rts
@at0:
    lda <zPlayerPush
    ora #$10
    and #$F9
    sta <zPlayerPush
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VX,y
    sta <zPushXLo
    sep #$20
.a8
    lda OBJ_WORK_D,x
    bne @at2
    lda OBJ_Y,y
    cmp #$BC
    bne @at2
    rep #$20
.a16
    lda #$0140
    sta OBJ_VY,y
    sep #$20
.a8
@at2:
    lda #$01
    sta OBJ_WORK_D,x
    rts

; @original SteerAndBob101E 71:C9A2
; WHAT IT DOES: Turns OBJ_WORK_D toward angle $40 and adds a cosine bob into OBJ_WORK_E-F; each cycle restarts it with OBJ_WORK_J $80.
; HOW: The calls in turn.
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last call, compare or load left them.
SteerAndBob101E:
.a8
.i8
    lda #$40
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
    rep #$20
.a16
    lda #$0200
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    lda OBJ_WORK_F,x
    clc
    adc <zProduct1
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc <zProduct2
    sta OBJ_WORK_E,x
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    bcc @at0
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
    lda #$80
    sta OBJ_WORK_J,x
@at0:
    rts

; @disc load stage 11
; @disc bytes ChooseState117ECycle 71:CBD7 8
; @disc bytes ChooseState117EStates 71:CBDF 3
; @disc bytes ChooseState117EWaits 71:CBE2 4
; @original ChooseState117E 71:CB8B
; WHAT IT DOES: Rushes (state 9) when slot 0 is in substate 1 and the player is far; else after OBJ_WORK_F counts picks the next state.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ChooseState117E:
.a8
.i8
    lda OBJ_SUBSTATE
    cmp #$01
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$50
    bcc @at0
    CALL VecPlayerDistanceSum
    and #$01
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$09
    sta OBJ_STATE,x
    rts
@at0:
    dec OBJ_WORK_F,x
    bne @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    CALL VecPlayerDistanceSum
    and #$03
    tay
    lda ChooseState117EWaits,y
    sta OBJ_WORK_F,x
    lda OBJ_WORK_M,x
    and #$07
    tay
    lda ChooseState117ECycle,y
    tay
    lda ChooseState117EStates,y
    sta OBJ_STATE,x
    inc OBJ_WORK_M,x
@at1:
    rts

; @original SpiralDown12DB 70:B2F4
; WHAT IT DOES: Circles at half the Y speed while OBJ_WORK_D opens to $8E; off the left, placed at Y $50 for the next state.
; HOW: The calls in turn.
; 16-bit: OBJ_X, OBJ_Y, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
SpiralDown12DB:
.a8
.i8
    lda OBJ_WORK_D,x
    cmp #$8E
    bcs @at0
    lda OBJ_WORK_D,x
    clc
    adc #$03
    sta OBJ_WORK_D,x
@at0:
    rep #$20
.a16
    lda #$0380
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_D,x
    CALL VecSetVelocityFromAngle
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    cmp #$8000
    ror a
    sta OBJ_VY,y
    sep #$20
.a8
    CALL VecApplyVelocity
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    cmp #$0010
    sep #$20
.a8
    bcs @at1
    stz OBJ_FRAME,x
    lda #$50
    sta OBJ_Y,y
    lda #$80
    sta OBJ_WORK_E,x
    inc OBJ_STATE,x
@at1:
    rts

; @disc load stage 12
; @disc bytes SteerAndBob12DCAngles 70:BCD9 2
; @original SteerAndBob12DC 70:BC91
; WHAT IT DOES: Turns OBJ_WORK_D toward the facing's angle and adds a cosine bob into OBJ_WORK_E-F, restarted each cycle.
; HOW: The calls in turn.
; The original runs on into WaveAccumulate12DC from here: its instructions follow (labels @tail, @off).
; 16-bit: zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last call, compare or load left them.
SteerAndBob12DC:
.a8
.i8
    ldy OBJ_FACING_LEFT,x
    lda SteerAndBob12DCAngles,y
    sta <zTemp02
    lda #$08
    sta <zTemp00
    lda OBJ_WORK_D,x
    sta <zTemp01
    CALL VecTurnAngleToward
    sta OBJ_WORK_D,x
@tail:
    rep #$20
.a16
    lda #$00C0
    sta <zTemp00
    sep #$20
.a8
    lda OBJ_WORK_G,x
    CALL VecScaleByCosine
    lda OBJ_WORK_F,x
    clc
    adc <zProduct1
    sta OBJ_WORK_F,x
    lda OBJ_WORK_E,x
    adc <zProduct2
    sta OBJ_WORK_E,x
    lda OBJ_WORK_G,x
    clc
    adc #$04
    sta OBJ_WORK_G,x
    bcc @t0
    stz OBJ_WORK_E,x
    stz OBJ_WORK_F,x
@t0:
    rts

; @disc bytes List12DD_C743 71:C743 9
; @original FlyOverWater12DD 71:C6F9
; WHAT IT DOES: Crosses down the screen with a raster effect, cleared below.
; HOW: The calls in turn.
; 16-bit: OBJ_Y, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyOverWater12DD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    lda #$04
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    txa
    asl a
    tay
    rep #$20
.a16
    lda #$FF60
    sta OBJ_Y,y
    lda #$0300
    sta OBJ_VY,y
    sep #$20
.a8
    lda #$0B
    sta <zRasterEffect
    lda #$BF
    sta <zRasterArg
    rts
@at0:
    rep #$20
.a16
    lda #.loword(List12DD_C743)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityY
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$02
    bne @at1
    stz <zRasterEffect
    stz <zRasterArg
    CALL VecClearObject
@at1:
    rts

; @disc load scene 5 0 76 78
; @disc bytes List13FB_B63A 70:B63A 5
; @original LeapUntilLand13FB 70:B5EF
; WHAT IT DOES: Falls until it lands at Y $A8; then hit-tested, turned round, substate on.
; HOW: The calls in turn.
; 16-bit: OBJ_Y, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
LeapUntilLand13FB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List13FB_B63A)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    CALL SpawnEveryFew13FB_63F
    CALL VecApplyVelocity
    lda #$04
    sta <zProduct1
    lda #$22
    CALL VecProbeTerrain
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0080
    sta OBJ_VY,y
    sep #$20
.a8
    bmi @at0
    lda OBJ_Y,y
    cmp #$A8
    bcc @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    lda OBJ_FACING_LEFT,x
    eor #$01
    sta OBJ_FACING_LEFT,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc load stage 14
; @disc bytes BreakIntoSix161CPieces 70:B9E9 48
; @original BreakIntoSix161C 70:B99E
; WHAT IT DOES: Replaced by six kind $37 pieces, each with its waits and speeds.
; HOW: The calls in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y); the A and Z the original left from the high byte are read by nothing after.
; Entry: X object. Exit: as the last call, compare or load left them.
BreakIntoSix161C:
.a8
.i8
    ldy #$00
@at1:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$37
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    stx <zClimbStepBefore
    lda <zBurstCount
    asl a
    asl a
    asl a
    tax
    lda BreakIntoSix161CPieces,x
    sta OBJ_WORK_D,y
    lda BreakIntoSix161CPieces+1,x
    sta OBJ_WORK_E,y
    tya
    asl a
    tay
    rep #$20
.a16
    lda BreakIntoSix161CPieces+2,x
    xba
    sta OBJ_VX,y
    lda BreakIntoSix161CPieces+4,x
    xba
    sta OBJ_VY,y
    sep #$20
.a8
    ldx <zClimbStepBefore
    ldy <zBurstCount
    iny
    cpy #$06
    bcc @at1
@at0:
    JUMP VecClearObject

; @original CrushingPlatform161F 71:D21E
; WHAT IT DOES: Stood on, sinks with the player, one every other frame; left, springs back to its height.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
CrushingPlatform161F:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$26
    sta OBJ_WORK_D,x
    rts
@at0:
    lda #$11
    sta <zTemp08
    lda OBJ_WORK_D,x
    sta <zTemp09
    CALL ContactWithPlayer
    bcc @at1
    lda #$01
    sta OBJ_WORK_E,x
    lda <zPlayerPush
    ora #$20
    sta <zPlayerPush
    lda <zWaveCounter
    and #$01
    bne @at2
    lda #$01
    sta <zPushYHi
    dec OBJ_WORK_D,x
@at2:
    rts
@at1:
    CALL VecSideOfPlayer
    and #$02
    beq @at3
    lda <zPlayerPush
    and #$F9
    sta <zPlayerPush
@at3:
    lda #$26
    sta OBJ_WORK_D,x
    stz OBJ_WORK_E,x
    rts

; @original BreakableDoor161F 71:D5DE
; WHAT IT DOES: A door that first needs a hit with kind 7 in slot 5 (PlayerKind7Caught set); then a weak hit takes the route in the start argument.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
BreakableDoor161F:
.a8
.i8
    lda OBJ_WORK_F,x
@at0:
    bne @at1
    lda OBJ_HIT_TAKEN,x
    beq @at2
    lda OBJ_KIND+5
    cmp #$07
    bne @at2
    lda #$01
    sta PlayerKind7Caught
    inc OBJ_WORK_F,x
@at1:
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq @at2
    lda OBJ_HIT_TAKEN,x
    beq @at2
    cmp #$03
    bcs @at2
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda #$03
    sta <zSubStep
    lda #$85
    CALL VecSoundCommand
    inc OBJ_STATE,x
    stz OBJ_WORK_E,x
    lda #$04
    sta OBJ_WORK_D,x
@at2:
    rts

