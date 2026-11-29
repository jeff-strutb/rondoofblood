; @routine 0EBB:098 DoorWithSecret0EBB
; @run 70:B098
; WHAT IT DOES: A route door (on zField82 3 first needing the kind 7 catch); the argument's high digit picks a list channel, else arguments 2-5 fade the music.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
DoorWithSecret0EBB:
    lda z:zField82
    cmp #$03
    bne DoorWithSecret0EBB_at0
    lda a:OBJ_WORK_F,x
    bne DoorWithSecret0EBB_at0
    lda a:OBJ_KIND+5
    cmp #$07
    bne DoorWithSecret0EBB_at1
    lda #$01
    sta a:PlayerKind7Caught
    inc a:OBJ_WORK_F,x
    rts
DoorWithSecret0EBB_at0:
    lda a:StageDoorHeld
    eor #$01
    and a:PlayerDoorReady
    beq DoorWithSecret0EBB_at1
    lda a:OBJ_HIT_TAKEN,x
    beq DoorWithSecret0EBB_at1
    cmp #$03
    bcs DoorWithSecret0EBB_at1
    lda a:OBJ_START_ARG,x
    and #$0F
    inc a
    sta z:zField8C
    lda #$03
    sta z:zSubStep
    inc a:OBJ_STATE,x
    lda #$40
    sta a:OBJ_WORK_D,x
    lda a:OBJ_START_ARG,x
    and #$F0
    beq DoorWithSecret0EBB_at2
    cmp #$F0
    beq DoorWithSecret0EBB_at1
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    jsr VecStartListChannelKind2
    plx
DoorWithSecret0EBB_at1:
    rts
DoorWithSecret0EBB_at2:
    lda a:OBJ_START_ARG,x
    cmp #$02
    bcc DoorWithSecret0EBB_at1
    cmp #$06
    bcs DoorWithSecret0EBB_at1
    lda #$0C
    jmp BiosCdFade

; @routine 0F6C:622 BrakeSlide0F6C
; @run 70:BE22
; WHAT IT DOES: Slides, braking by the facing's step until it would turn back (or the list ends, or an edge): then hit-tested and $BD30.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
BrakeSlide0F6CBrakes = $BE61 ; step by facing
BrakeSlide0F6CThen = $BD30 ; a routine of this overlay
BrakeSlide0F6C:
    jsr VecApplyVelocityX
    jsr StepListByNumberTableC585
    beq BrakeSlide0F6C_at0
    jsr ProbeTileSideBit1
    bcs BrakeSlide0F6C_at0
    lda a:OBJ_VX_HI,x
    sta z:zTemp00
    lda a:OBJ_FACING_LEFT,x
    asl a
    tay
    lda a:BrakeSlide0F6CBrakes,y
    clc
    adc a:OBJ_VX_LO,x
    sta a:OBJ_VX_LO,x
    lda a:BrakeSlide0F6CBrakes+1,y
    adc a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI,x
    eor z:zTemp00
    and #$80
    bne BrakeSlide0F6C_at0
    rts
BrakeSlide0F6C_at0:
    stz a:OBJ_VX_LO,x
    stz a:OBJ_VX_HI,x
    lda #$02
    sta a:OBJ_HITBOX_ON,x
    jmp BrakeSlide0F6CThen

; @routine 117E:60E ShieldPartByLeader117E
; @run 71:CE0E
; WHAT IT DOES: Rides the kind $2F object before it with the box for its frame (sound $12 when hit); gone without it.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object, Y as the dispatch left it (it reaches the calls below). Exit: no caller reads a register after it.
ShieldPartByLeader117EBoxes = $CE70 ; hit box by the leader's frame
ShieldPartByLeader117E:
    lda a:OBJ_STATE,x
    bne ShieldPartByLeader117E_at0
    jmp VecLoadObjectRecord
ShieldPartByLeader117E_at0:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$02
    bcc ShieldPartByLeader117E_at1
    lda #$12
    jsr VecSoundCommand
    lda #$05
    sta a:OBJ_INVULN_TIMER,x
ShieldPartByLeader117E_at1:
    txa
    tay
    dey
    jsr VecCopyObjectPlaceBack
    lda a:OBJ_FRAME-1,x
    sec
    sbc #$01
    cmp #$2D
    bcs ShieldPartByLeader117E_at2
    asl a
    asl a
    tay
    lda a:ShieldPartByLeader117EBoxes,y
    sta a:OBJ_HITBOX_DX,x
    lda a:ShieldPartByLeader117EBoxes+1,y
    sta a:OBJ_HITBOX_DY,x
    lda a:ShieldPartByLeader117EBoxes+2,y
    sta a:OBJ_HITBOX_HALF_W,x
    lda a:ShieldPartByLeader117EBoxes+3,y
    sta a:OBJ_HITBOX_HALF_H,x
    lda a:OBJ_FACING_LEFT-1,x
    sta a:OBJ_FACING_LEFT,x
    lda a:OBJ_HITBOX_ON-1,x
    sta a:OBJ_HITBOX_ON,x
    lda a:OBJ_KIND-1,x
    cmp #$2F
    beq ShieldPartByLeader117E_at3
    jmp VecClearObject
ShieldPartByLeader117E_at3:
    rts
ShieldPartByLeader117E_at2:
    stz a:OBJ_HITBOX_HALF_W,x
    stz a:OBJ_HITBOX_HALF_H,x
    rts

; @routine 13FA:636 SpewAndSettle13FA
; @run 70:AE36
; WHAT IT DOES: Fills the free slots with kind $9A bits along a ring, then becomes kind $88 at level X $20C.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
SpewAndSettle13FASteps = $AE96 ; vx and vy, eight of two
SpewAndSettle13FA:
    lda a:OBJ_STATE,x
    bne SpewAndSettle13FA_at0
    jsr VecLoadObjectRecord
    rts
SpewAndSettle13FA_at0:
    lda a:OBJ_WORK_D,x
    and #$07
    asl a
    tay
    lda a:SpewAndSettle13FASteps,y
    sta a:OBJ_VX_HI,x
    lda a:SpewAndSettle13FASteps+1,y
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    inc a:OBJ_WORK_D,x
    jsr VecFindFreeSlotFrom30
    bcc SpewAndSettle13FA_at1
    lda #$9A
    jsr VecStartObjectAtPlace
    lda #$01
    sta a:OBJ_WORK_D,y
    jsr VecNextRandom
    and #$07
    sta a:OBJ_WORK_E,y
    bra SpewAndSettle13FA_at0
SpewAndSettle13FA_at1:
    lda #$88
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    lda #$0C
    sec
    sbc a:ScrollXLo
    sta a:OBJ_X_LO,x
    lda #$02
    sbc a:ScrollXHiScreen
    sta a:OBJ_X_HI,x
    lda #$A8
    sta a:OBJ_Y_LO,x
    rts

; @routine 161E:700 ConveyorByCharacter161E
; @run 71:CF00
; WHAT IT DOES: At the player's height (exactly $1E) pushes them along, by direction, within a reach that depends on the character.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: no caller reads a register after it.
ConveyorByCharacter161EReaches = $CF6B ; reach by side
ConveyorByCharacter161EPushes = $CF6D ; push X by direction
ConveyorByCharacter161E:
    lda a:OBJ_STATE,x
    bne ConveyorByCharacter161E_at0
    jsr VecLoadObjectRecord
ConveyorByCharacter161E_at1:
    stz a:OBJ_WORK_D,x
    rts
ConveyorByCharacter161E_at0:
    jsr VecDistanceYToPlayer
    cmp #$1E
    bne ConveyorByCharacter161E_at1
    lda a:OBJ_WORK_D,x
    bne ConveyorByCharacter161E_at2
    jsr VecSideOfPlayer
    and #$01
    inc a
    asl a
    sta a:OBJ_WORK_D,x
ConveyorByCharacter161E_at2:
    lda a:OBJ_START_ARG,x
    sta z:zBiosAl
    jsr VecSideOfPlayer
    pha
    lsr a
    bcs ConveyorByCharacter161E_at3
    lsr z:zBiosAl
ConveyorByCharacter161E_at3:
    lda z:zBiosAl
    and #$01
    tay
    pla
    lsr a
    bcs ConveyorByCharacter161E_at4
    iny
    iny
ConveyorByCharacter161E_at4:
    jsr VecDistanceXToPlayer
    clc
    adc z:zCharacter
    clc
    adc z:zCharacter
    cmp a:ConveyorByCharacter161EReaches,y
    beq ConveyorByCharacter161E_at5
    bcs ConveyorByCharacter161E_at1
ConveyorByCharacter161E_at6:
    ldy a:OBJ_WORK_D,x
    lda z:zPlayerPush
    ora #$10
    sta z:zPlayerPush
    lda a:ConveyorByCharacter161EPushes,y
    sta z:zPushXLo
    lda a:ConveyorByCharacter161EPushes+1,y
    sta z:zPushXHi
    rts
ConveyorByCharacter161E_at5:
    jsr VecSideOfPlayer
    and #$01
    inc a
    asl a
    sta a:OBJ_WORK_D,x
    bra ConveyorByCharacter161E_at6
