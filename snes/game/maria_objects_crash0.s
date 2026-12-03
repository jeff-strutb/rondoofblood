; Maria's crash kind 0: asm/rondo/object/maria_objects_crash0.s converted for the SA-1 (9 routines). Conventions: snes/game/player_input.s's head.
; The HuC6280 instructions the 65816 lacks come from snes/game/huc.inc.
; A slot's word fields (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are one 16-bit word a slot: slot 0's are NAME, the others NAME by the slot doubled.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MariaCrash0Object, MariaCrash0Clear, MariaCrash0Start, MariaCrash0Rise
.export MariaCrash0Hover, MariaCrash0Rain, MariaCrash0Leave, MariaCrash0Drop
.export MariaCrash0Piece

.segment "CODE"
.a8
.i8

; @disc load stage 0 1
; @disc code MariaCrash0States 6E:D3D9 5
; @disc bytes MariaCrash0PieceFrames 6E:D57C 4
; @disc bytes MariaCrash0PiecePlaces 6E:D580 64




; @original MariaCrash0Object 6E:D3D3
; WHAT IT DOES: The handler of kind 13, crash kind 0's object: its state's routine from MariaCrash0States (start,
; rise, hover, rain, leave).
; HOW: MariaStateDoubled, then the JMP (table,X).
; Entry: zRichterObject the slot. Exit: X (the result) as the state's routine leaves it, the slot; MariaRunObjects
; reads nothing else.
MariaCrash0Object:
.a8
.i8
    CALL MariaStateDoubled
    jmp (MariaCrash0States,x)

; @original MariaCrash0Clear 6E:D3E3
; WHAT IT DOES: Clears crash kind 0's object when she is hit or below the screen before it starts.
; HOW: The tail JMP to ClearObject through the kernel's vector.
; Entry: X the object. Exit: X kept.
MariaCrash0Clear:
.a8
.i8
    JUMP VecClearObject

; @original MariaCrash0Start 6E:D3E6
; WHAT IT DOES: State 0 of crash kind 0's object: cleared when she is hit or below the screen; at her crash's frame $52
; it starts script 3 in slot 3, keeps the raster stage (PlayerKeptRasterStage) and sets stage 2, takes a hitbox $40
; square at $20 across and $0C down, live, OBJ_WORK_N $0D, her facing and X, sprite set 1, frame $23, Y speed entry 8,
; and its next state.
; HOW: Her OBJ_STATE, OBJ_Y_HI and OBJ_FRAME; MariaStartScriptSlot3, MariaObjectFromPlayer, MariaSetVelocityYFromTable;
; the tail JMP to MariaObjectNextState.
; Only OBJ_X's low byte is copied from her (the high byte stays as MariaObjectFromPlayer left it): 8-bit store by the slot doubled in Y.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash0Start:
.a8
.i8
    ldx <zRichterObject
    lda OBJ_STATE
    cmp #$09
    beq MariaCrash0Clear
    lda OBJ_Y+1
    dec a
    beq MariaCrash0Clear
    lda OBJ_FRAME
    cmp #$52
    bne MariaCrash0Start_at0
    lda #$03
    CALL MariaStartScriptSlot3
    lda <zRasterStage
    sta PlayerKeptRasterStage
    lda #$02
    sta <zRasterStage
    lda #$20
    sta OBJ_HITBOX_HALF_H,x
    lda #$20
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_DX,x
    lda #$0C
    sta OBJ_HITBOX_DY,x
    lda #$01
    sta OBJ_HITBOX_ON,x
    lda #$0D
    sta OBJ_WORK_N,x
    CALL MariaObjectFromPlayer
    txa
    asl a
    tay
    lda OBJ_X
    sta OBJ_X,y
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$23
    sta OBJ_FRAME,x
    lda #$08
    CALL MariaSetVelocityYFromTable
    JUMP MariaObjectNextState
MariaCrash0Start_at0:
    rts

; @original MariaCrash0Rise 6E:D442
; WHAT IT DOES: State 1 of crash kind 0's object: it moves; released at the meeting (zFieldD2 2), it hovers: frame $22,
; Y speed entry 9, $20 frames, its next state. Within 8 rows of her on the first screen it marks the meeting; when she
; is hit or below the screen, or it is not near her, it is cleared once it is high on the screen below (Y under $C0 on
; screen 1).
; HOW: MariaObjectApplyVelocity; her OBJ_STATE and OBJ_Y_HI; zFieldD2; the Y difference plus 8 against $10; the tail
; JMPs to MariaObjectNextState and ClearObject.
; OBJ_Y is tested by its halves (high byte zero or 1, low byte compared): 8-bit reads by the slot doubled in Y.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash0Rise:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectApplyVelocity
    lda OBJ_STATE
    cmp #$09
    beq MariaCrash0Rise_to1
    lda OBJ_Y+1
    dec a
    beq MariaCrash0Rise_to1
    lda <zFieldD2
    cmp #$02
    beq MariaCrash0Rise_at0
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    bne MariaCrash0Rise_to1
    lda OBJ_Y,y
    sec
    sbc OBJ_Y
    clc
    adc #$08
    cmp #$10
    bcs MariaCrash0Rise_to1
    lda #$01
    sta <zFieldD2
    rts
MariaCrash0Rise_to1:
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    bne MariaCrash0Rise_at1
    lda OBJ_Y,y
    cmp #$C0
    bcs MariaCrash0Rise_at1
    JUMP VecClearObject
MariaCrash0Rise_at1:
    rts
MariaCrash0Rise_at0:
    lda #$22
    sta OBJ_FRAME,x
    stz <zFieldD2
    lda #$09
    CALL MariaSetVelocityYFromTable
    lda #$20
    sta OBJ_ANIM_TIMER,x
    JUMP MariaObjectNextState

; @original MariaCrash0Hover 6E:D498
; WHAT IT DOES: State 2 of crash kind 0's object: it moves, no higher than the top of the map; when its timer runs
; out it stops, sets $80 frames of rain with sound $34, and goes to its next state.
; HOW: MariaObjectApplyVelocity; DEC of OBJ_ANIM_TIMER; MariaObjectStop, SoundCommand, the tail JMP to
; MariaObjectNextState.
; OBJ_Y's high byte alone is compared with $FF (8-bit); OBJ_Y is then cleared by one 16-bit store.
; Entry: zRichterObject the slot (the Y its sound pushes is not game state). Exit: X the slot (the result).
MariaCrash0Hover:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectApplyVelocity
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$FF
    bne MariaCrash0Hover_at0
    rep #$20
.a16
    lda #$0000
    sta OBJ_Y,y
    sep #$20
.a8
MariaCrash0Hover_at0:
    dec OBJ_ANIM_TIMER,x
    beq MariaCrash0Hover_at1
    rts
MariaCrash0Hover_at1:
    CALL MariaObjectStop
    lda #$80
    sta OBJ_ANIM_TIMER,x
    lda #$34
    CALL VecSoundCommand
    JUMP MariaObjectNextState

; @original MariaCrash0Rain 6E:D4C0
; WHAT IT DOES: State 3 of crash kind 0's object: it moves; every $20 frames script 3 starts again; each frame a piece
; may drop (MariaCrash0Drop). When the rain's timer runs out it rises (Y speed entry $0A), marks the meeting again
; (zFieldD2 1), shows frame $23 and goes to its next state.
; HOW: MariaObjectApplyVelocity; DEC of OBJ_ANIM_TIMER and its low five bits; MariaStartScriptSlot3; the JMP to
; MariaCrash0Drop; the tail JMP to MariaObjectNextState.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash0Rain:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectApplyVelocity
    dec OBJ_ANIM_TIMER,x
    beq MariaCrash0Rain_at0
    lda OBJ_ANIM_TIMER,x
    and #$1F
    cmp #$1F
    bne MariaCrash0Rain_at1
    lda #$03
    CALL MariaStartScriptSlot3
MariaCrash0Rain_at1:
    jmp MariaCrash0Drop
MariaCrash0Rain_at0:
    lda #$0A
    CALL MariaSetVelocityYFromTable
    lda #$01
    sta <zFieldD2
    lda #$23
    sta OBJ_FRAME,x
    JUMP MariaObjectNextState

; @original MariaCrash0Leave 6E:D4EC
; WHAT IT DOES: State 4 of crash kind 0's object: it moves; above the top of the map it puts the raster stage back
; (PlayerKeptRasterStage) and is cleared.
; HOW: MariaObjectMove; the tail JMP to ClearObject.
; OBJ_Y's high byte alone is compared with $FF: 8-bit read by Y doubled.
; Entry: zRichterObject the slot. Exit: X the slot (the result).
MariaCrash0Leave:
.a8
.i8
    ldx <zRichterObject
    CALL MariaObjectMove
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$FF
    beq MariaCrash0Leave_at0
    rts
MariaCrash0Leave_at0:
    lda PlayerKeptRasterStage
    sta <zRasterStage
    JUMP VecClearObject

; @original MariaCrash0Drop 6E:D501
; WHAT IT DOES: On even frames, drops a piece of kind 21 into the next of slots 6 to 14 (OBJ_PIECE_NEXT) if it is
; empty: at the place OBJ_PIECE_PLACE picks in MariaCrash0PiecePlaces (Y, and X plus the frame count's low three
; bits), sprite set 1, frame $31, X speed entry 4 the way it faces, Y speed entry $0B, OBJ_WORK_N $0B. The place
; steps on through sixteen, the slot through nine.
; HOW: zWaveCounter; the piece's slot in X by SXY while the object's is in Y and on the stack; the velocity tables and
; MariaObjectFacingVelocity for the piece.
; The piece's OBJ_Y is one table word copied by 16-bit load and store, and the table's next word goes to zTemp02-03 the same way (X doubled, pushed and pulled back); OBJ_X's two bytes are stored separately because the original adds the frame count to the low byte alone, with no carry into the high byte.
; Entry: X the object. Exit: X (the result) as it came: the PLX gives it back.
MariaCrash0Drop:
.a8
.i8
    lda <zWaveCounter
    and #$01
    beq MariaCrash0Drop_at0
    rts
MariaCrash0Drop_at0:
    lda OBJ_PIECE_NEXT,x
    clc
    adc #$06
    tay
    lda OBJ_KIND,y
    beq MariaCrash0Drop_at1
    rts
MariaCrash0Drop_at1:
    lda #$15
    sta OBJ_KIND,y
    lda OBJ_PIECE_PLACE,x
    phx
    SXY_KEEP
    asl a
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda MariaCrash0PiecePlaces,y
    sta OBJ_Y,x
    lda MariaCrash0PiecePlaces+2,y
    sta <zTemp02
    sep #$20
.a8
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp02
    sta OBJ_X,x
    lda <zTemp03
    sta OBJ_X+1,x
    plx
    lda #$01
    sta OBJ_SPRITE_SET,x
    lda #$31
    sta OBJ_FRAME,x
    lda #$04
    CALL MariaSetVelocityXFromTable
    CALL MariaObjectFacingVelocity
    lda #$0B
    CALL MariaSetVelocityYFromTable
    lda #$0B
    sta OBJ_WORK_N,x
    plx
    lda OBJ_PIECE_PLACE,x
    inc a
    and #$0F
    sta OBJ_PIECE_PLACE,x
    lda OBJ_PIECE_NEXT,x
    inc a
    cmp #$09
    sta OBJ_PIECE_NEXT,x
    bcc MariaCrash0Drop_at2
    stz OBJ_PIECE_NEXT,x
MariaCrash0Drop_at2:
    rts

; @original MariaCrash0Piece 6E:D5C0
; WHAT IT DOES: The handler of kind 21, a piece crash kind 0's object drops: a hitbox $C0 by $E0 at $70 across and $0C
; down, its frame by the frame count and its slot's low bit (MariaCrash0PieceFrames); it moves; below the screen it is
; cleared; its hitbox is live one frame in eight.
; HOW: The stores, MariaObjectMove, zWaveCounter; INC of OBJ_HITBOX_ON; the tail JMP to ClearObject.
; OBJ_Y's high byte alone is compared with 1: 8-bit read by Y doubled.
; Entry: zRichterObject the slot. Exit: X the slot (the result); MariaRunObjects reads nothing else.
MariaCrash0Piece:
.a8
.i8
    ldx <zRichterObject
    lda #$60
    sta OBJ_HITBOX_HALF_H,x
    lda #$70
    sta OBJ_HITBOX_HALF_W,x
    sta OBJ_HITBOX_DX,x
    lda #$0C
    sta OBJ_HITBOX_DY,x
    txa
    and #$01
    eor <zWaveCounter
    and #$03
    tay
    lda MariaCrash0PieceFrames,y
    sta OBJ_FRAME,x
    CALL MariaObjectMove
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$01
    beq MariaCrash0Piece_at0
    stz OBJ_HITBOX_ON,x
    lda <zWaveCounter
    and #$07
    beq MariaCrash0Piece_at1
    rts
MariaCrash0Piece_at1:
    inc OBJ_HITBOX_ON,x
    rts
MariaCrash0Piece_at0:
    JUMP VecClearObject
