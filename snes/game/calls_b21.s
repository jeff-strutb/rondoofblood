; calls_b21.s: asm/rondo/object/calls_b21.s converted for the SA-1 (snes/game/CONVENTIONS.md): 19 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "xram.inc"
.include "huc.inc"
.include "slot.inc"

.export FlyPatternUnlessHeld072C, RunAndRecordPath088A, StartParts09EB, SplitInTwo101B
.export WakeBeforeLevelX101B, WalkByTable101E, SeedWhileLeader10CB, ThrowByFrame10CB
.export ListSeedFreeSlot10CC, StartSixSegments117F, HoldThenShoot12DB, WalkByTable12DC
.export BoxByLeader12DD, LoadShotByArg12DD, WalkByTable12DE, WalkByTable13FB
.export SpawnWhileWaiting161B, ListLunge161D, LoadWithLimbs16CC

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 25 27
; @disc bytes FlyPatternUnlessHeld072CVxHi 70:B46E 192
; @disc bytes FlyPatternUnlessHeld072CVxLo 70:B52E 192
; @disc bytes FlyPatternUnlessHeld072CVyHi 70:B5EE 192
; @disc bytes FlyPatternUnlessHeld072CVyLo 70:B6AE 192
; @disc bytes FlyPatternUnlessHeld072CPatterns 70:BE24 21
; @disc bytes List072C_BF4E 70:BF4E 21
; @original FlyPatternUnlessHeld072C 70:BF08
; WHAT IT DOES: Not hit-tested; while slot $10 allows, flies the pattern for OBJ_WORK_D, cleared below the first screen.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
FlyPatternUnlessHeld072C:
.a8
.i8
    stz OBJ_HITBOX_ON,x
    lda OBJ_WORK_D+16
    and #$03
    bne @at0
    rep #$20
.a16
    lda #.loword(List072C_BF4E)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    ldy OBJ_WORK_D,x
    lda FlyPatternUnlessHeld072CPatterns,y
    clc
    adc #$04
    tay
    phx
    txa
    asl a
    tax
    lda FlyPatternUnlessHeld072CVxHi,y
    xba
    lda FlyPatternUnlessHeld072CVxLo,y
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda FlyPatternUnlessHeld072CVyHi,y
    xba
    lda FlyPatternUnlessHeld072CVyLo,y
    rep #$20
.a16
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocity
    CALL BurstAtHeightE0
    txa
    asl a
    tay
    lda OBJ_Y+1,y              ; the high byte alone (byte data)
    beq @at0
    JUMP VecClearObject
@at0:
    rts

; @original RunAndRecordPath088A 70:AD6A
; WHAT IT DOES: Runs the overlay's checks and state, records the place in two 64-byte paths, and starts the list channel for the frame.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; Entry: X object. Exit: as the last call, compare or load left them.
RunAndRecordPath088A:
.a8
.i8
    inc OBJ_WORK_J,x
    CALL FaceThePlayerInSomeStatesC
    CALL ToState11WhenHit088A
    CALL StateSixteenWhenHit088A
    CALL SetHitBoxFromFrameTable
    CALL JumpByStateTable088A661
    ldy #$3F
    XB_ON
@at0:
    lda .loword(OverlayRamBB66)-1,y
    sta .loword(OverlayRamBB66),y
    lda .loword(OverlayRamBBA6)-1,y
    sta .loword(OverlayRamBBA6),y
    dey
    bne @at0
    XB_OFF
    txa
    asl a
    tay
    lda OBJ_X,y                 ; the low bytes alone (byte data)
    sta f:OverlayRamBB66
    lda OBJ_Y,y
    sta f:OverlayRamBBA6
    lda OBJ_WORK_L,x
    bne @at1
    phx
    lda OBJ_FRAME,x
    sec
    sbc #$01
    clc
    adc #$85
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@at1:
    rts

; @original StartParts09EB 70:B239
; WHAT IT DOES: Starts five kind $2B and eight kind $2C parts, places itself below the screen, waits $E0, state on.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
StartParts09EB:
.a8
.i8
    ldy #$20
@at0:
    CALL VecClearObjectInY
    lda #$2B
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    iny
    cpy #$25
    bcc @at0
@at1:
    CALL VecClearObjectInY
    lda #$2C
    CALL VecStartObjectAtPlace
    iny
    cpy #$2D
    bcc @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    phx
    txa
    asl a
    tax
    lda #$C0
    sec
    sbc ScrollX
    rep #$20
.a16
    and #$00FF
    sta OBJ_X,x                 ; the 8-bit difference as the word
    lda #$0180
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    lda #$E0
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
    rts

; @disc load stage 10
; @disc bytes SplitInTwo101BArgs 70:B4C8 2
; @disc bytes SplitInTwo101BWaits 70:B4CA 2
; @disc bytes SplitInTwo101BVxHi 70:B4CC 2
; @disc bytes SplitInTwo101BVxLo 70:B4CE 2
; @disc bytes SplitInTwo101BVyHi 70:B4D0 2
; @disc bytes SplitInTwo101BVyLo 70:B4D2 2
; @original SplitInTwo101B 70:B483
; WHAT IT DOES: Replaced by two kind $2D halves, each with its argument, wait and speeds.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y. 16-bit: OBJ_VX, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
SplitInTwo101B:
.a8
.i8
    ldy #$00
@at1:
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$2D
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    phx
    ldx <zBurstCount
    lda SplitInTwo101BArgs,x
    sta OBJ_START_ARG,y
    lda SplitInTwo101BWaits,x
    sta OBJ_WORK_D,y
    phy
    tya
    asl a
    tay
    lda SplitInTwo101BVxHi,x
    xba
    lda SplitInTwo101BVxLo,x
    rep #$20
.a16
    sta OBJ_VX,y
    sep #$20
.a8
    lda SplitInTwo101BVyHi,x
    xba
    lda SplitInTwo101BVyLo,x
    rep #$20
.a16
    sta OBJ_VY,y
    sep #$20
.a8
    ply
    plx
    ldy <zBurstCount
    iny
    cpy #$02
    bcc @at1
@at0:
    JUMP VecClearObject

; @disc bytes WakeBeforeLevelX101BSpeeds 70:B7C8 4
; @original WakeBeforeLevelX101B 70:B783
; WHAT IT DOES: When the player's level X is in $200-$2ED: wakes, hit-tested, leaping by the side the player is on.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y. 16-bit: OBJ_X, WakeBeforeLevelX101BSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
WakeBeforeLevelX101B:
.a8
.i8
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; B:A the scroll's screen and low byte
    rep #$20
.a16
    clc
    adc OBJ_X
    sep #$20
.a8
    sta <zTemp00
    rep #$20
.a16
    sec
    sbc #$0200                  ; level X from $200 ...
    cmp #$00EE                  ; ... to $2ED: C clear
    sep #$20
.a8
    bcs @at0
    CALL VecRecordObjectEvent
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
    lda WakeBeforeLevelX101BSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    lda #$FC
    sta OBJ_VY+1,x              ; the high byte alone (byte data)
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes WalkByTable101ESpeeds 71:C995 4
; @disc bytes List101E_C999 71:C999 9
; @original WalkByTable101E 71:C951
; WHAT IT DOES: Animates and moves across at the speed OBJ_WORK_I picks, turning round at a wall.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, WalkByTable101ESpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkByTable101E:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List101E_C999)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_I,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda WalkByTable101ESpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocityX
    lda #$08
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y             ; the high byte alone (byte data)
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @at0
    rts
@at0:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @disc load scene 5 0 67 69
; @disc bytes List10CB_B777 70:B777 43
; @original SeedWhileLeader10CB 70:B72F
; WHAT IT DOES: Runs the list at $B777 throwing kind $27 at frame $4F; when slot 0 reaches state 9, substate 5.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
SeedWhileLeader10CB:
.a8
.i8
    lda OBJ_STATE
    cmp #$09
    bne @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_SUBSTATE,x
    rts
@at0:
    rep #$20
.a16
    lda #.loword(List10CB_B777)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at1
    bcc @at2
    lda OBJ_FRAME,x
    cmp #$4F
    bne @at2
    ldy #$30
@at4:
    lda OBJ_KIND,y
    beq @at3
    iny
    cpy #$34
    bcc @at4
    rts
@at3:
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    lda #$1E
    CALL VecSoundCommand
    rts
@at1:
    inc OBJ_SUBSTATE,x
@at2:
    rts

; @disc bytes List10CB_B7E6 70:B7E6 27
; @original ThrowByFrame10CB 70:B7A2
; WHAT IT DOES: Runs the list at $B7E6, throwing kind $2B at frame $58 and $2C (with sound $E5) at $5C; at its end substate 6.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowByFrame10CB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List10CB_B7E6)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$58
    beq @at2
    cmp #$5C
    bne @at1
    lda #$E5
    CALL VecSoundCommand
    ldy #$11
    CALL VecClearObjectInY
    lda #$2C
    CALL VecStartObjectAtPlace
    rts
@at2:
    ldy #$30
    CALL VecClearObjectInY
    lda #$2B
    CALL VecStartObjectAtPlace
    rts
@at0:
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
    stz OBJ_WORK_G,x
    lda #$06
    sta OBJ_SUBSTATE,x
@at1:
    rts

; @disc bytes List10CC_BD97 70:BD97 35
; @original ListSeedFreeSlot10CC 70:BD50
; WHAT IT DOES: At step 1 of every fourth count starts a kind $28 object in a free slot of $13-$1F; at the list's end substate on.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSeedFreeSlot10CC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List10CC_BD97)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    lda OBJ_ANIM_STEP,x
    cmp #$01
    bne @at1
    lda OBJ_WORK_D,x
    and #$03
    bne @at1
    ldy #$13
@at3:
    lda OBJ_KIND,y
    beq @at2
    iny
    cpy #$20
    bcc @at3
    rts
@at2:
    lda #$28
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda #$01
    sta OBJ_START_ARG,y
    rts
@at0:
    lda #$01
    sta OBJ_WORK_L,x
    lda #$B0
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original StartSixSegments117F 71:D07E
; WHAT IT DOES: Health 3; starts six numbered kind $3E segments two slots on, lags 8 apart.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartSixSegments117F:
.a8
.i8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
    lda #$F0
    sta OBJ_WORK_D,x
    lda #$03
    sta OBJ_HEALTH,x
    txa
    tay
    iny
    iny
    lda #$06
    sta <zTemp00
    lda #$03
    sta <zTemp01
    stz <zTemp02
@at0:
    CALL VecClearObjectInY
    lda #$3E
    CALL VecStartObjectAtPlace
    txa
    sta OBJ_WORK_L,y
    lda <zTemp01
    sta OBJ_WORK_D,y
    clc
    adc #$08
    sta <zTemp01
    lda <zTemp02
    sta OBJ_WORK_M,y
    inc <zTemp02
    iny
    dec <zTemp00
    bne @at0
    rts

; @disc load stage 12
; @disc bytes List12DB_B1B4 70:B1B4 67
; @original HoldThenShoot12DB 70:B16D
; WHAT IT DOES: Holds the player and the scroll's limit at X $380; throws kind $25 at step 9; at the list's end a wait of $40 and state on.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store.
; Entry: X object. Exit: as the last call, compare or load left them.
HoldThenShoot12DB:
.a8
.i8
    lda #$03
    sta OBJ_WORK_E
    lda #$02
    sta PlayerStartPose
    stz OBJ_WORK_F
    lda #$03
    sta ScrollXMaxHi
    lda #$80
    sta ScrollXMaxHi+1
    rep #$20
.a16
    lda #.loword(List12DB_B1B4)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$09
    bne @at1
    ldy #$50
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    rts
@at0:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$40
    sta OBJ_WORK_D,x
    inc OBJ_STATE,x
@at1:
    rts

; @disc bytes WalkByTable12DCSpeeds 70:BC84 4
; @disc bytes List12DC_BC88 70:BC88 9
; @original WalkByTable12DC 70:BC40
; WHAT IT DOES: Animates and moves across at the speed OBJ_WORK_I picks, turning round at a wall.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; The original runs on into MoveBounceOffWall12DC from here: its instructions follow (labels @tail, @off). 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, WalkByTable12DCSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkByTable12DC:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List12DC_BC88)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    lda OBJ_WORK_I,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda WalkByTable12DCSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
@tail:
    CALL VecApplyVelocityX
    lda #$04
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y             ; the high byte alone (byte data)
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @t0
    rts
@t0:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @disc bytes BoxByLeader12DDBoxes 71:C6E1 24
; @original BoxByLeader12DD 71:C69D
; WHAT IT DOES: Rides slot $10 with a box by its frame ($43-$48); no box otherwise.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
BoxByLeader12DD:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    JUMP VecLoadObjectRecord
@at0:
    lda OBJ_FRAME+16
    cmp #$43
    bcc @at1
    cmp #$49
    bcs @at1
    sec
    sbc #$43
    asl a
    asl a
    tay
    lda BoxByLeader12DDBoxes,y
    sta OBJ_HITBOX_DX,x
    lda BoxByLeader12DDBoxes+1,y
    sta OBJ_HITBOX_DY,x
    lda BoxByLeader12DDBoxes+2,y
    sta OBJ_HITBOX_HALF_W,x
    lda BoxByLeader12DDBoxes+3,y
    sta OBJ_HITBOX_HALF_H,x
    ldy #$10
    CALL VecCopyObjectPlaceBack
    lda OBJ_FACING_LEFT+16
    sta OBJ_FACING_LEFT,x
    rts
@at1:
    stz OBJ_HITBOX_HALF_W,x
    stz OBJ_HITBOX_HALF_H,x
    rts

; @disc bytes LoadShotByArg12DDPlaces 71:C81D 12
; @original LoadShotByArg12DD 71:C7D6
; WHAT IT DOES: Loads at one of the places the start argument names, X mirrored while OBJ_WORK_D is set.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y. 16-bit: OBJ_VY, LoadShotByArg12DDPlaces, OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadShotByArg12DD:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_HITBOX_ON,x
    ora #$80
    sta OBJ_HITBOX_ON,x
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    lda #$24
    sta OBJ_WORK_E,x
    lda OBJ_START_ARG,x
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda LoadShotByArg12DDPlaces,y
    sta OBJ_X,x
    lda LoadShotByArg12DDPlaces+2,y
    sta OBJ_Y,x
    sep #$20
.a8
    plx
    lda OBJ_WORK_D,x
    beq @at0
    phx
    txa
    asl a
    tax
    lda OBJ_X,x                 ; the low byte alone is negated (byte data)
    eor #$FF
    inc a
    sta OBJ_X,x
    plx
@at0:
    rts

; @disc bytes WalkByTable12DESpeeds 71:CB81 4
; @disc bytes MoveBounceByTable12DESpeeds 71:CB81 4
; @disc bytes List12DE_CB85 71:CB85 13
; @original WalkByTable12DE 71:CB3B
; WHAT IT DOES: On each new frame of the list moves across at the speed OBJ_WORK_E picks, turning round at a wall.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; The original runs on into MoveBounceByTable12DE from here: its instructions follow (labels @tail, @off). 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, MoveBounceByTable12DESpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkByTable12DE:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List12DE_CB85)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @off32
@tail:
    lda OBJ_WORK_E,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda MoveBounceByTable12DESpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocityX
    lda #$0A
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y             ; the high byte alone (byte data)
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @t0
@off32:
    rts
@t0:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @disc load scene 5 0 76 78
; @disc bytes WalkByTable13FBSpeeds 70:B579 4
; @disc bytes List13FB_B56C 70:B56C 13
; @original WalkByTable13FB 70:B525
; WHAT IT DOES: On each new frame of the list moves across at the speed OBJ_WORK_J picks, turning round at a wall.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, WalkByTable13FBSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
WalkByTable13FB:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List13FB_B56C)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @at0
    lda OBJ_WORK_J,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda WalkByTable13FBSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    CALL VecApplyVelocityX
    lda #$04
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y             ; the high byte alone (byte data)
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @at1
@at0:
    rts
@at1:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @original SpawnWhileWaiting161B 70:B646
; WHAT IT DOES: Throws kind $34 pieces while OBJ_WORK_H counts, then shows itself, waits again and becomes hit-tested, state on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnWhileWaiting161B:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda OBJ_WORK_H,x
    and #$07
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$34
    CALL VecStartObjectAtPlace
    CALL VecNextRandom
    and #$07
    sta OBJ_START_ARG,y
@at1:
    dec OBJ_WORK_H,x
    bne @at2
    lda #$20
    sta OBJ_WORK_H,x
    lda #$0E
    sta OBJ_FRAME,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    inc OBJ_SUBSTATE,x
@at2:
    rts
@at0:
    dec OBJ_WORK_H,x
    bne @at2
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_SPRITE_ATTR,x
    inc OBJ_STATE,x
    rts

; @disc load stage 14
; @disc bytes ListLunge161DSpeeds 71:C789 4
; @disc bytes List161D_C766 71:C766 35
; @original ListLunge161D 71:C71F
; WHAT IT DOES: Lunges during steps 7-10 of the list (sounds at 8); at its end state 3.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y.
; The frame lists are @disc tables of this file, and the list pointer is their native address. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: zTemp10, ListLunge161DSpeeds, OBJ_VX handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
ListLunge161D:
.a8
.i8
    rep #$20
.a16
    lda #.loword(List161D_C766)
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    beq @at0
    lda OBJ_ANIM_STEP,x
    cmp #$07
    bcc @at1
    cmp #$0B
    bcs @at1
    cmp #$08
    bne @at2
    lda #$87
    CALL VecSoundCommand
    lda #$1A
    CALL VecSoundIfOnFirstScreen
@at2:
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ListLunge161DSpeeds,y
    sta OBJ_VX,x
    sep #$20
.a8
    plx
    lda #$0C
    sta <zProduct1
    JUMP BounceAtWalls
@at0:
    lda #$03
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at1:
    rts

; @original LoadWithLimbs16CC 70:B886
; WHAT IT DOES: Loads above the screen, counted in slot $10, with five kind $24 and two kind $25 limbs.
; HOW: The calls in turn.
; OBJ_X/Y/VX/VY are words, reached by the slot doubled in X (put on the stack and back) or in Y. 16-bit: OBJ_X, OBJ_Y, OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadWithLimbs16CC:
.a8
.i8
    CALL VecLoadObjectRecord
    inc OBJ_WORK_L+16
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda #$00A0
    sta OBJ_X,x
    lda #$FFA0
    sta OBJ_Y,x
    lda #$0260
    sta OBJ_VY,x
    sep #$20
.a8
    plx
    ldy #$11
@at0:
    CALL VecClearObjectInY
    lda #$24
    CALL VecStartObjectAtPlace
    iny
    cpy #$16
    bcc @at0
    iny
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    iny
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    rts

