; The stage's pickups and flashes (asm/rondo/object/stage_pickups.s) converted for the SA-1. Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export StageGateAdvance, StageObjectRemove, StageObjectBecomeScore, StageFlashStart, StagePickupPotion, StageFlashEnd
.export StageObjectRiseToTop, StageGateShow, StageGateWaitRoom, StageGateRise, StageGateFall, StagePickupExtraLife
.export StageDropStart, StageDropPickup, StageDropFly, StageFlyerSlow
.export StageScrollTableVector
.import StepVerticalScrollTable

; @disc load stage 0
; @disc bytes StageGateFrames 6B:99EB 2
; @disc bytes StageGateLists 6B:99ED 2
; @disc bytes StageDropFlyList 70:B921 5
; @disc bytes StageFlyerSlowList 70:BB69 13

.segment "CODE"
.a8
.i8

; @original StageScrollTableVector 70:B0ED
; WHAT IT DOES: Goes to StepVerticalScrollTable.
; HOW: One jump.
; Entry, exit: as StepVerticalScrollTable.
StageScrollTableVector:
.a8
.i8
    JUMP StepVerticalScrollTable

; @original StageGateAdvance 6B:9A9D
; WHAT IT DOES: Unless zField8C is negative, advances the object's state with $04 in its OBJ_GATE_WAIT, twice for the
; start arguments whose low nibble is 2 to 5, $0A or $0B.
; HOW: CMP chain on OBJ_START_ARG's low nibble.
; Entry: X object. Exit: negative: A zField8C; else A the nibble, N, Z and C from the last compare or INC.
StageGateAdvance:
.a8
.i8
    lda <zField8C
    bmi StageGateAdvance_at0
    inc OBJ_STATE,x
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$0F
    cmp #$02
    bcc StageGateAdvance_at1
    cmp #$06
    bcc StageGateAdvance_at2
    cmp #$0A
    beq StageGateAdvance_at2
    cmp #$0B
    beq StageGateAdvance_at2
StageGateAdvance_at1:
    bra StageGateAdvance_at0
StageGateAdvance_at2:
    inc OBJ_STATE,x
StageGateAdvance_at0:
    rts

; @original StageObjectRemove 70:A36A
; WHAT IT DOES: Empties the object's slot.
; HOW: The tail JMP to the kernel's ClearObject vector.
; Entry: X object. Exit: A, X, Y and flags kept.
StageObjectRemove:
.a8
.i8
    JUMP VecClearObject

; @original StageObjectBecomeScore 70:A5DA
; WHAT IT DOES: Turns the object into the score marker (kind $9F) after blending the score added: its OBJ_MARKER_VALUE from
; the value in Y, its state cleared.
; HOW: PHY, BlendStageScoreAddRows by its $9181 C, PLA.
; Entry: X object, Y the marker's value. Exit: A $9F, N and Z from it; X, Y, C and V as the blend left them.
StageObjectBecomeScore:
.a8
.i8
    phy
    CALL BlendStageScoreAddRows
    pla
    sta OBJ_MARKER_VALUE,x
    lda #$9F
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    rts

; @original StageFlashStart 70:A675
; WHAT IT DOES: Starts the screen flash unless one is running, in which case the object is cleared: the sound $50, the
; sole script slot 3 with script 0, $12 frames, bit 1 of HitAttackFlags set, the object's frame cleared and its state
; counted on.
; HOW: StageFlashActive; the sound hook; StartSoleScriptSlot with X kept on the stack.
; Entry: X object. Exit: running: as ClearObject (A the flag); else N and Z from the state's INC, A HitAttackFlags.
StageFlashStart:
.a8
.i8
    lda StageFlashActive
    beq StageFlashStart_at0
    JUMP VecClearObject
StageFlashStart_at0:
    lda #$01
    sta StageFlashActive
    lda #$50
    CALL VecSoundCommand
    phx
    lda #$00
    ldx #$03
    CALL VecStartSoleScriptSlot
    plx
    lda #$12
    sta OBJ_FLASH_FRAMES,x
    lda HitAttackFlags
    ora #$02
    sta HitAttackFlags
    stz OBJ_FRAME,x
    inc OBJ_STATE,x
    rts

; @original StagePickupPotion 70:A6A3
; WHAT IT DOES: The potion taken: sound $0B, the player's invincibility timer $80, the object cleared.
; HOW: The sound hook, a store, the tail JMP to ClearObject.
; Entry: X object. Exit: A $80, N and Z from it; X, Y, C and V as the sound left them.
StagePickupPotion:
.a8
.i8
    lda #$0B
    CALL VecSoundCommand
    lda #$80
    sta PlayerInvincibleTimer
    JUMP VecClearObject

; @original StageFlashEnd 70:A809
; WHAT IT DOES: The flash's countdown: bit 1 of HitAttackFlags cleared; when the object's OBJ_FLASH_FRAMES runs out the
; flash is over and the object cleared.
; HOW: AND and a store, DEC, the tail JMP to ClearObject.
; Entry: X object. Exit: A HitAttackFlags' new value; counting N and Z from the DEC, else as ClearObject.
StageFlashEnd:
.a8
.i8
    lda HitAttackFlags
    and #$FD
    sta HitAttackFlags
    dec OBJ_FLASH_FRAMES,x
    bne StageFlashEnd_at0
    stz StageFlashActive
    JUMP VecClearObject
StageFlashEnd_at0:
    rts

; @original StageObjectRiseToTop 70:B926
; WHAT IT DOES: Moves the object up a pixel while its Y low byte is $30 or more.
; HOW: CMP, DEC. OBJ_Y's low byte alone is tested and counted down (byte data; the slot doubled in X, put back with A and the flags kept).
; Entry: X object. Exit: A its Y low, C 1 when it moved, N and Z from the compare or the DEC.
StageObjectRiseToTop:
.a8
.i8
    SLOT2X
    lda OBJ_Y,x
    cmp #$30
    bcc StageObjectRiseToTop_at0
    dec OBJ_Y,x
StageObjectRiseToTop_at0:
    XKEEP
    rts


; @original StageGateShow 6B:99DB
; WHAT IT DOES: Sets a gate up: its object record loaded and its frame by side.
; HOW: LoadObjectRecord; StageGateFrames by the start argument's bit 0.
; Entry: X object. Exit: A the frame, N and Z from it, Y the side; C as the record load left it, V and X kept.
StageGateShow:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames,y
    sta OBJ_FRAME,x
    rts

; @original StageGateWaitRoom 6B:9A55
; WHAT IT DOES: Waits for the stage's step 2 (zField85), then advances the gate's state.
; HOW: CMP, INC.
; Entry: X object. Exit: A zField85; C and Z from the compare, or N and Z from the INC.
StageGateWaitRoom:
.a8
.i8
    lda <zField85
    cmp #$02
    bne StageGateWaitRoom_ret
    inc OBJ_STATE,x
StageGateWaitRoom_ret:
    rts

; @original StageGateRise 6B:9A5F
; WHAT IT DOES: Opens a gate a step every four frames; at the fourth step the gate's state advances, bit 7 of zField8C
; is set and the sound $71 goes out.
; HOW: OBJ_GATE_WAIT counts the frames, OBJ_GATE_STEP the steps; the frame and its list as gate_frame.
; Entry: X object. Exit: waiting: N and Z from the DEC; the last step as SoundCommand; else as the list start, X
; kept.
StageGateRise:
.a8
.i8
    dec OBJ_GATE_WAIT,x
    bne StageGateRise_at0
    inc OBJ_GATE_STEP,x
    lda OBJ_GATE_STEP,x
    cmp #$04
    bne StageGateRise_at1
    inc OBJ_STATE,x
    lda <zField8C
    ora #$80
    sta <zField8C
    lda #$71
    JUMP VecSoundCommand
StageGateRise_at1:
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames,y
    clc
    adc OBJ_GATE_STEP,x
    sta OBJ_FRAME,x
    clc
    adc StageGateLists,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
StageGateRise_at0:
    rts

; @original StageGateFall 6B:9AC4
; WHAT IT DOES: Closes a gate a step every four frames; past step 0 the gate's state advances with the sound $71.
; HOW: As StageGateRise, counting the step down.
; Entry: X object. Exit: as StageGateRise.
StageGateFall:
.a8
.i8
    dec OBJ_GATE_WAIT,x
    bne StageGateFall_at0
    dec OBJ_GATE_STEP,x
    bpl StageGateFall_at1
    inc OBJ_STATE,x
    lda #$71
    JUMP VecSoundCommand
StageGateFall_at1:
    lda #$04
    sta OBJ_GATE_WAIT,x
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda StageGateFrames,y
    clc
    adc OBJ_GATE_STEP,x
    sta OBJ_FRAME,x
    clc
    adc StageGateLists,y
    phx
    ldx #$05
    CALL VecStartListChannelKind2
    plx
StageGateFall_at0:
    rts

; @original StagePickupExtraLife 70:A6DB
; WHAT IT DOES: The 1-up taken: the object becomes the score marker, zField90 1, the sound $52, one added to the stock
; in decimal (held at 99), and the stock rows blended.
; HOW: SED, CLC, ADC #1, CLD; BCC; the tail JMP to $9151 (BlendStageStockRows).
; Entry: X object. Exit: as the blend.
StagePickupExtraLife:
.a8
.i8
    lda #$9F
    sta OBJ_KIND,x
    lda #$04
    sta OBJ_MARKER_VALUE,x
    stz OBJ_STATE,x
    lda #$01
    sta <zField90
    lda #$52
    CALL VecSoundCommand
    sed
    lda <zStock
    clc
    adc #$01
    sta <zStock
    cld
    bcc StagePickupExtraLife_at0
    lda #$99
    sta <zStock
StagePickupExtraLife_at0:
    JUMP BlendStageStockRows

; @original StageDropStart 70:B892
; WHAT IT DOES: Starts the thing flying: the pickup ordered, list $83 on channel 5, no hitbox, its animation reset,
; speed 3 along X, the next substate.
; HOW: StageDropPickup, StartListChannelKind2 with X kept, stores. OBJ_VX = $0300 is one 16-bit store (Y kept by SLOT2/YKEEP; A = 3 reloaded as the original leaves it).
; Entry: X object. Exit: A 3, N and Z from the substate's INC, X kept.
StageDropStart:
.a8
.i8
    jsr StageDropPickup
    phx
    lda #$83
    ldx #$05
    CALL VecStartListChannelKind2
    plx
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    SLOT2
    rep #$20
    .a16
    lda #$0300
    sta OBJ_VX,y
    sep #$20
    .a8
    YKEEP
    lda #$03
    stz OBJ_FLY_PHASE,x
    inc OBJ_SUBSTATE,x
    rts

; @original StageDropPickup 70:B8B6
; WHAT IT DOES: Orders the pickup in slot $50: if one of kind $29 is there, order 2; else, unless this object has
; OBJ_SPAWN_HELD, a kind $29 started at this object's place with order 1.
; HOW: ClearObjectInY and StartObjectAtPlace with Y $50.
; Entry: X object. Exit: Y $50; ordering: A the order, N and Z from it, C 1 when slot $50 held kind $29; held: A the
; hold.
StageDropPickup:
.a8
.i8
    ldy #$50
    lda OBJ_KIND+80
    cmp #$29
    beq StageDropPickup_at0
    lda OBJ_SPAWN_HELD,x
    bne StageDropPickup_at1
    CALL VecClearObjectInY
    lda #$29
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_CHILD_ORDER,y
StageDropPickup_at1:
    rts
StageDropPickup_at0:
    lda #$02
    sta OBJ_CHILD_ORDER,y
    rts

; @original StageDropFly 70:B8D8
; WHAT IT DOES: The flying thing: its frames stepped, moved along X and up to the top, slowed by $18 a frame; once
; it flies back past X $E0 on the first screen: the sound $73, its animation reset, the next substate and a wait.
; HOW: StepObjectFrames on the list at $B921, ApplyVelocityX, StageObjectRiseToTop, the two-byte subtract. The list pointer is one 16-bit store; OBJ_VX gets $18 subtracted as one 16-bit subtract (C V N identical; A = the high byte and Z reproduced by xba); OBJ_X's halves are tested one at a time (byte data); Y kept (SLOT2/YKEEP).
; Entry: X object. Exit: as the last compare, subtract or INC.
StageDropFly:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StageDropFlyList)         ; the list at $B921 of the overlay, here the same bytes
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL VecApplyVelocityX
    jsr StageObjectRiseToTop
    SLOT2
    rep #$20
    .a16
    sec
    lda OBJ_VX,y
    sbc #$0018
    sta OBJ_VX,y
    sep #$20
    .a8
    xba
    YKEEP
    bpl StageDropFly_at0
    SLOT2
    lda OBJ_X+1,y
    YKEEP
    bne StageDropFly_at0
    SLOT2
    lda OBJ_X,y
    YKEEP
    cmp #$E0
    bcs StageDropFly_at0
    lda #$73
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_FLY_PHASE,x
    lda #$B0
    sta OBJ_FLYER_WAIT,x
    inc OBJ_SUBSTATE,x
StageDropFly_at0:
    rts

; @original StageFlyerSlow 70:BCFD
; WHAT IT DOES: A flyer's frames stepped, its X speed less $30, and moved.
; HOW: StepObjectFrames on the list at $BB69, the subtract, the tail JMP to ApplyVelocity. The list pointer is one 16-bit store; OBJ_VX gets $30 subtracted as one 16-bit subtract; Y kept.
; Entry: X object. Exit: as ApplyVelocity.
StageFlyerSlow:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(StageFlyerSlowList)       ; the list at $BB69 of the overlay, here the same bytes
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    SLOT2
    rep #$20
    .a16
    sec
    lda OBJ_VX,y
    sbc #$0030
    sta OBJ_VX,y
    sep #$20
    .a8
    YKEEP
    JUMP VecApplyVelocity
