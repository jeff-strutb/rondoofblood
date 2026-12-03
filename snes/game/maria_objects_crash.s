; Maria's crash kind 1: asm/rondo/object/maria_objects_crash.s converted for the SA-1 (9 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one word a slot, reached with the slot doubled in Y (or in X
; for a short while); a byte the original uses on its own is the low or high byte of that word.

.p816
.include "state.inc"
.include "huc.inc"

.export MariaCrash1Object, MariaCrash1Clear, MariaCrash1Start, MariaCrash1Enter
.export MariaCrash1Wait, MariaCrash1Come, MariaCrash1Cross, MariaCrash1Go
.export MariaCrash1Leave

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaCrash1States 6E:D279 5
; @disc bytes MariaCrash1Sounds 6E:D305 2
; @disc bytes MariaCrash1Sides 6E:D3CD 4

; @original MariaCrash1Object 6E:D273
; WHAT IT DOES: The handler of kind 14, crash kind 1's object: its state's routine from MariaCrash1States (start, come
; to her, cross twice, go).
; HOW: No word arithmetic. MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaCrash1Object:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaCrash1States,x)

; @original MariaCrash1Clear 6E:D283
; WHAT IT DOES: Clears crash kind 1's object when she is hit or below the screen.
; HOW: The tail JMP to ClearObject through the kernel's vector.
; Entry: X the object. Exit: X kept.
MariaCrash1Clear:
.a8
.i8
    JUMP VecClearObject

; @original MariaCrash1Start 6E:D286
; WHAT IT DOES: State 0 of crash kind 1's object: when she is hit or below the screen it is cleared; it waits for her
; crash's frame $52, then starts script 0 in slot 3, a hitbox $40 by $20, live, OBJ_WORK_N $0D, takes her facing and
; her Y (kept in OBJ_WORK_D) and her X (kept in OBJ_WORK_E), sprite set 1, frame $25, and enters from the side.
; HOW: Her OBJ_STATE, OBJ_Y_HI and OBJ_FRAME; MariaStartScriptSlot3, MariaObjectFromPlayer; on into MariaCrash1Enter.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash1Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    beq MariaCrash1Clear
    lda OBJ_Y+1
    dec a
    beq MariaCrash1Clear
    lda OBJ_FRAME
    cmp #$52
    beq @r72
    jmp MariaCrash1Wait
@r72:
    CLA_KEEP
    CALL MariaStartScriptSlot3
    lda #$20
    sta OBJ_HITBOX_HALF_H,x
    lda #$10
    sta OBJ_HITBOX_HALF_W,x
    lda #$00
    sta OBJ_HITBOX_DX,x
    lda #$00
    sta OBJ_HITBOX_DY,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0D
    sta OBJ_WORK_N,x
    CALL MariaObjectFromPlayer
    txa
    asl a
    tay
    lda OBJ_Y
    sta OBJ_Y,y
    sta OBJ_WORK_D,x
    lda OBJ_X
    sta OBJ_WORK_E,x
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$25
    sta OBJ_FRAME,x

; @original MariaCrash1Enter 6E:D2DA
; WHAT IT DOES: Crash kind 1's object enters from the side it faces away from: its X at that edge (MariaCrash1Sides),
; its next state, X speed entry 8 the way it faces, and its sound by the way it moves (MariaCrash1Sounds: $39 right,
; $38 left).
; HOW: OBJ_X is written as a 16-bit copy from MariaCrash1Sides; the sign of OBJ_VX is tested in 16-bit (bit 15 rolled into bit 0;
; the original's high byte alone, same result). The facing doubled; MariaObjectNextState, the velocity table, MariaObjectFacingVelocity; bit 7 of the X speed
; rolled into bit 0; the tail JMP to SoundCommand.
; Entry: X the object. Exit: X kept; its callers end their handler after it.
MariaCrash1Enter:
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
    lda MariaCrash1Sides,y
    sta OBJ_X,x
    sep #$20
    .a8
    plx
    CALL MariaObjectNextState
    lda #$08
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    asl a
    rol a
    and #$0001
    sep #$20
    .a8
    tay
    lda MariaCrash1Sounds,y
    JUMP VecSoundCommand

; @original MariaCrash1Wait 6E:D304
; WHAT IT DOES: Crash kind 1's object waiting for her crash's frame: nothing more this frame.
; HOW: RTS (the branch from MariaCrash1Start).
; Entry: X the object. Exit: X kept.
MariaCrash1Wait:
.a8
.i8
    rts

; @original MariaCrash1Come 6E:D307
; WHAT IT DOES: State 1 of crash kind 1's object: it moves toward her; when she is hit or below the screen, or it is on
; another screen or not near her, it is cleared once far off the screen; at the meeting released (zFieldD2 2) it goes
; on (MariaObjectFrame24Next); within $10 of her, it marks the meeting (zFieldD2 1).
; HOW: MariaObjectMove; her OBJ_STATE and OBJ_Y_HI; zFieldD2; the X difference plus $10 against $20; a BSR to
; MariaObjectFarOffScreen and the tail JMP to ClearObject.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash1Come:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectMove
    lda OBJ_STATE
    cmp #$09
    beq MariaCrash1Come_at0
    lda OBJ_Y+1
    dec a
    beq MariaCrash1Come_at0
    lda <zFieldD2
    cmp #$02
    bne @sk123
    JUMP MariaObjectFrame24Next
@sk123:
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne MariaCrash1Come_at0
    lda OBJ_X,y
    sec
    sbc OBJ_X
    clc
    adc #$10
    cmp #$20
    bcs MariaCrash1Come_at0
    lda #$01
    sta <zFieldD2
    rts
MariaCrash1Come_at0:
    CALL MariaObjectFarOffScreen
    bne MariaCrash1Come_at1
    rts
MariaCrash1Come_at1:
    JUMP VecClearObject

; @original MariaCrash1Cross 6E:D367
; WHAT IT DOES: States 2 and 3 of crash kind 1's object: its frame follows her frame (MariaObjectFrameByPlayerFrame);
; it moves; once far off the screen it turns: its Y mirrored about $68, its facing the other way, and it enters again
; (MariaCrash1Enter).
; HOW: BSRs to MariaObjectFrameByPlayerFrame and MariaObjectFarOffScreen; MariaObjectMove; the JMP to MariaCrash1Enter.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash1Cross:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectFrameByPlayerFrame
    CALL MariaObjectMove
    CALL MariaObjectFarOffScreen
    bne MariaCrash1Cross_at0
    rts
MariaCrash1Cross_at0:
    txa
    asl a
    tay
    lda #$68
    sec
    sbc OBJ_Y,y
    clc
    adc #$68
    sta OBJ_Y,y
    lda OBJ_FACING_LEFT,x
    eor #$FF
    and #$01
    sta OBJ_FACING_LEFT,x
    jmp MariaCrash1Enter

; @original MariaCrash1Go 6E:D39A
; WHAT IT DOES: State 4 of crash kind 1's object: it moves with frame $25; until the meeting it follows her frame and,
; within $10 of her on the first screen, marks the meeting (zFieldD2 1) and shows frame $25 again; otherwise it is
; cleared once far off the screen (MariaCrash1Leave).
; HOW: MariaObjectMove, BSRs to MariaObjectFrame25 and MariaObjectFrameByPlayerFrame; the X difference plus $10 against
; $20; on into MariaObjectFrame25, or the branch to MariaCrash1Leave.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash1Go:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectMove
    CALL MariaObjectFrame25
    lda <zFieldD2
    bne MariaCrash1Leave
    CALL MariaObjectFrameByPlayerFrame
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne MariaCrash1Leave
    lda OBJ_X,y
    sec
    sbc OBJ_X
    clc
    adc #$10
    cmp #$20
    bcs MariaCrash1Leave
    lda #$01
    sta <zFieldD2
    JUMP MariaObjectFrame25  ; the original runs on into it

; @original MariaCrash1Leave 6E:D3C4
; WHAT IT DOES: Clears crash kind 1's object once it is far off the screen.
; HOW: MariaObjectFarOffScreen's Z; the tail JMP to ClearObject.
; Entry: X the object. Exit: X kept.
MariaCrash1Leave:
.a8
.i8
    CALL MariaObjectFarOffScreen
    bne MariaCrash1Leave_to1
    rts
MariaCrash1Leave_to1:
    JUMP VecClearObject
