; The object loop: asm/rondo/object/object_loop.s's RunObjects converted for the SA-1 (the copy of the overlay at
; sector 0259, which Stage 0 runs). Conventions: snes/game/player_input.s's head; snes/game/objects.s for the
; words reached by the slot doubled.
;
; X is the slot, as the original, and stays the slot except where an object's position words are moved: there it
; is doubled (and pushed first), Y holding the scroll band in the original's place. Elsewhere the words (OBJ_X,
; OBJ_Y) are read as native 16-bit words with Y the slot doubled (Y is free in the loop there).

.p816
.include "state.inc"

.export RunObjects

.import ObjectHit, DispatchByKind0259, VecClearObject, VecStartScriptSlotKind4
.import ObjectCueScripts, SlowModeSteps1, SlowModeSteps2

.segment "CODE"
.a8
.i8

; @original RunObjects 70:A000
; WHAT IT DOES: Runs every object slot from $10 to $57 once. For each slot with a kind and a state: unless its flags
; bit 0 says it stays put, it moves by the scroll speeds (the table entry by its flags); an object whose flags
; bit 1 is clear and which is far off the first screen is cleared; the hit handler runs (ObjectHit); an object
; whose flags bit 2 is set is held while it is outside the window; one with a hurt timer counts it down; the
; player's mode (TimeSlowMode) may skip the object on some frames by a wave-counter table; the rest dispatch by
; kind (DispatchByKind0259). A slot with no state dispatches at once. At the end, every fourth wave tick it
; starts the next script of a cue table (ObjectCueScripts).
; HOW: OBJ_X and OBJ_Y are 16-bit words: the scroll step is two 16-bit subtracts (the speed byte sign-extended through zTemp00/01 as one word), the window tests load the word once and test its high byte (BIT #$FF00, N) and low byte (8-bit CMP) from that one load, the held test is one 16-bit add and compare; no flag or A after them is read. A loop of X from $10, as the original; the original's branches to ScrollSpeedsFromBands ($A073: the name
; the listing gives the address of another routine) are branches to its call of VecClearObject, the instruction
; at that address, and its jump to RichterVecStart ($A003) is the loop's start.
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps2,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps1,y
    bne @next
@dispatch:
    CALL DispatchByKind0259
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; The other banks' copies below are superseded by snes/game/object_banks.s (each stage's own bank: its loop, hit handling and kind table):
; kept out of the build, not deleted.
.if 0
; @original RunObjects07D9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 07D9 (stage 4): the same instructions, its dispatch by kind through DispatchByKind07D9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects07D9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps207D9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps107D9,y
    bne @next
@dispatch:
    CALL DispatchByKind07D9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts07D9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0889 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0889 (stage 21): the same instructions, its dispatch by kind through DispatchByKind0889
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0889:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20889,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10889,y
    bne @next
@dispatch:
    CALL DispatchByKind0889
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0889,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0A99 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0A99 (stage 6): the same instructions, its dispatch by kind through DispatchByKind0A99
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0A99:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20A99,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10A99,y
    bne @next
@dispatch:
    CALL DispatchByKind0A99
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0A99,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0B49 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0B49 (stage 23): the same instructions, its dispatch by kind through DispatchByKind0A99
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0B49:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20B49,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10B49,y
    bne @next
@dispatch:
    CALL DispatchByKind0A99
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0B49,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0CA9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0CA9 (stage 24): the same instructions, its dispatch by kind through DispatchByKind0CA9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0CA9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20CA9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10CA9,y
    bne @next
@dispatch:
    CALL DispatchByKind0CA9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0CA9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0D59 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0D59 (stage 8): the same instructions, its dispatch by kind through DispatchByKind0CA9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0D59:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20D59,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10D59,y
    bne @next
@dispatch:
    CALL DispatchByKind0CA9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0D59,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0E09 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0E09 (stage 25): the same instructions, its dispatch by kind through DispatchByKind0E09
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0E09:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20E09,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10E09,y
    bne @next
@dispatch:
    CALL DispatchByKind0E09
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0E09,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0EB9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0EB9 (stage 9): the same instructions, its dispatch by kind through DispatchByKind0E09
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0EB9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20EB9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10EB9,y
    bne @next
@dispatch:
    CALL DispatchByKind0E09
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0EB9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects0F69 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 0F69 (stage 26): the same instructions, its dispatch by kind through DispatchByKind0E09
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects0F69:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps20F69,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps10F69,y
    bne @next
@dispatch:
    CALL DispatchByKind0E09
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts0F69,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects1019 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 1019 (stage 10): the same instructions, its dispatch by kind through DispatchByKind10C9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects1019:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps21019,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps11019,y
    bne @next
@dispatch:
    CALL DispatchByKind10C9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts1019,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects10C9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 10C9 (stage 27): the same instructions, its dispatch by kind through DispatchByKind10C9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects10C9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps210C9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps110C9,y
    bne @next
@dispatch:
    CALL DispatchByKind10C9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts10C9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects1179 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 1179 (stage 11): the same instructions, its dispatch by kind through DispatchByKind10C9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects1179:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps21179,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps11179,y
    bne @next
@dispatch:
    CALL DispatchByKind10C9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts1179,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects12D9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 12D9 (stage 12): the same instructions, its dispatch by kind through DispatchByKind12D9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects12D9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps212D9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps112D9,y
    bne @next
@dispatch:
    CALL DispatchByKind12D9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts12D9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects13F9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 13F9 (stage 29): the same instructions, its dispatch by kind through DispatchByKind12D9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects13F9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps213F9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps113F9,y
    bne @next
@dispatch:
    CALL DispatchByKind12D9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts13F9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects1619 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 1619 (stage 14): the same instructions, its dispatch by kind through DispatchByKind16C9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects1619:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps21619,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps11619,y
    bne @next
@dispatch:
    CALL DispatchByKind16C9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts1619,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects16C9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 16C9 (stage 31): the same instructions, its dispatch by kind through DispatchByKind16C9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects16C9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps216C9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps116C9,y
    bne @next
@dispatch:
    CALL DispatchByKind16C9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts16C9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts

; @original RunObjects18D9 70:A000
; WHAT IT DOES: The copy of RunObjects in the overlay of sector 18D9 (stage 16): the same instructions, its dispatch by kind through DispatchByKind18D9
; and its own copies of the three tables it reads (the cue scripts, the slow modes' step tables).
; HOW: RunObjects's body (above) with its 16-bit words, the calls to other files CALLed; the tables are @disc tables of this file (end of file).
; Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
RunObjects18D9:
.a8
.i8
    phx
    ldx #$10
@loop:
    lda OBJ_KIND,x
    bne @has_kind
    jmp @next
@has_kind:
    lda OBJ_STATE,x
    bne @has_state
    jmp @dispatch
@has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne @placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_x_positive
    dec <zTemp01
@speed_x_positive:
    phx                         ; the slot kept, X doubled for the position's words
    txa
    asl a
    tax
    rep #$20
.a16
    lda OBJ_X,x
    sec
    sbc <zTemp00
    sta OBJ_X,x
    sep #$20
.a8
    lda ScrollSpeedY,y
    sta <zTemp00
    stz <zTemp01
    bpl @speed_y_positive
    dec <zTemp01
@speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
@placed:
    lda OBJ_STATE,x
    bne @alive
    jmp @dispatch
@alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne @hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq @x_on_first_screen
    bpl @x_right
    cmp #$80
    bcs @x_on_first_screen
@clear:
    CALL VecClearObject
    jmp @next
@x_right:
    cmp #$80
    bcs @clear
@x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq @hit_handler
    bpl @y_down
    cmp #$80
    bcs @hit_handler
    bra @clear
@y_down:
    cmp #$80
    bcs @clear
@hit_handler:
    CALL ObjectHit
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq @timer
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    clc
    adc #$0040
    cmp #$0140
    sep #$20
.a8
    bcs @next
@timer:
    lda OBJ_HURT_TIMER,x
    beq @slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne @slow_mode
    bra @next
@slow_mode:
    lda TimeSlowMode
    beq @dispatch
    cmp #$03
    bne @mode_not_3
    lda <zWaveCounter
    and #$03
    bne @next
    bra @dispatch
@mode_not_3:
    cmp #$02
    bne @mode_1
    lda OBJ_PACE,x
    and #$60
    lsr a
    lsr a
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps218D9,y
    bne @next
    bra @dispatch
@mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps118D9,y
    bne @next
@dispatch:
    CALL DispatchByKind18D9
@next:
    inx
    cpx #$58
    bcs @cue
    jmp @loop
@cue:
    lda <zWaveCounter
    and #$03
    bne @done
    ldy ObjectCueIndex
    lda ObjectCueScripts18D9,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc @done
    stz ObjectCueIndex
@done:
    plx
    rts
.endif

; The tables of the copies of RunObjects above (gamegen reads them from the disc: each group is the memory after loading that stage).
; @disc load stage 4
; @disc bytes ObjectCueScripts07D9 70:A13C 10
; @disc bytes SlowModeSteps107D9 70:A146 32
; @disc bytes SlowModeSteps207D9 70:A166 32
; @disc load stage 6
; @disc bytes ObjectCueScripts0A99 70:A13C 10
; @disc bytes SlowModeSteps10A99 70:A146 32
; @disc bytes SlowModeSteps20A99 70:A166 32
; @disc load stage 8
; @disc bytes ObjectCueScripts0D59 70:A13C 10
; @disc bytes SlowModeSteps10D59 70:A146 32
; @disc bytes SlowModeSteps20D59 70:A166 32
; @disc load stage 9
; @disc bytes ObjectCueScripts0EB9 70:A13C 10
; @disc bytes SlowModeSteps10EB9 70:A146 32
; @disc bytes SlowModeSteps20EB9 70:A166 32
; @disc load stage 10
; @disc bytes ObjectCueScripts1019 70:A13C 10
; @disc bytes SlowModeSteps11019 70:A146 32
; @disc bytes SlowModeSteps21019 70:A166 32
; @disc load stage 11
; @disc bytes ObjectCueScripts1179 70:A13C 10
; @disc bytes SlowModeSteps11179 70:A146 32
; @disc bytes SlowModeSteps21179 70:A166 32
; @disc load stage 12
; @disc bytes ObjectCueScripts12D9 70:A13C 10
; @disc bytes SlowModeSteps112D9 70:A146 32
; @disc bytes SlowModeSteps212D9 70:A166 32
; @disc load stage 14
; @disc bytes ObjectCueScripts1619 70:A13C 10
; @disc bytes SlowModeSteps11619 70:A146 32
; @disc bytes SlowModeSteps21619 70:A166 32
; @disc load stage 16
; @disc bytes ObjectCueScripts18D9 70:A13C 10
; @disc bytes SlowModeSteps118D9 70:A146 32
; @disc bytes SlowModeSteps218D9 70:A166 32
; @disc load stage 21
; @disc bytes ObjectCueScripts0889 70:A13C 10
; @disc bytes SlowModeSteps10889 70:A146 32
; @disc bytes SlowModeSteps20889 70:A166 32
; @disc load stage 23
; @disc bytes ObjectCueScripts0B49 70:A13C 10
; @disc bytes SlowModeSteps10B49 70:A146 32
; @disc bytes SlowModeSteps20B49 70:A166 32
; @disc load stage 24
; @disc bytes ObjectCueScripts0CA9 70:A13C 10
; @disc bytes SlowModeSteps10CA9 70:A146 32
; @disc bytes SlowModeSteps20CA9 70:A166 32
; @disc load stage 25
; @disc bytes ObjectCueScripts0E09 70:A13C 10
; @disc bytes SlowModeSteps10E09 70:A146 32
; @disc bytes SlowModeSteps20E09 70:A166 32
; @disc load stage 26
; @disc bytes ObjectCueScripts0F69 70:A13C 10
; @disc bytes SlowModeSteps10F69 70:A146 32
; @disc bytes SlowModeSteps20F69 70:A166 32
; @disc load stage 27
; @disc bytes ObjectCueScripts10C9 70:A13C 10
; @disc bytes SlowModeSteps110C9 70:A146 32
; @disc bytes SlowModeSteps210C9 70:A166 32
; @disc load stage 29
; @disc bytes ObjectCueScripts13F9 70:A13C 10
; @disc bytes SlowModeSteps113F9 70:A146 32
; @disc bytes SlowModeSteps213F9 70:A166 32
; @disc load stage 31
; @disc bytes ObjectCueScripts16C9 70:A13C 10
; @disc bytes SlowModeSteps116C9 70:A146 32
; @disc bytes SlowModeSteps216C9 70:A166 32
