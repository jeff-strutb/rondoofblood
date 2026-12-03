; OBJECT_BANK bank, kinds: the routines of one stage's object bank (snes/game/object_banks.s's head): asm/rondo/object/object_loop.s's RunObjects
; (70:A000), hit_handling.s's ObjectHit (70:A186), HitDamage (70:A28D) and ScoreForKind (70:A2A3), enemies_common_temp.s's DropItemWhenHit (70:A2C5)
; and PlayHitSound (70:A2FE), object_dispatch.s's DispatchByKind (70:A313). bank: the bank's sector as a string; kinds: the length of its kind table.
; The file that uses it holds the bank's tables (@disc): ObjWin<bank> with ObjDamageTab, ObjDropChance, ObjDropItem, ObjSoundTab and ObjScoreTab
; in it, and ObjKindJump<bank>; it imports SlowModeSteps1, SlowModeSteps2, ObjectCueScripts, InvulnTimeByHit, HurtTimeByHit, HitSoundByStrength
; (the tables at fixed addresses in $A000-$A312, the same bytes in every bank).

.macro OBJECT_BANK bank, kinds
.local loop, has_kind, has_state, speed_x_positive, speed_y_positive, placed, alive, clear, x_right, x_on_first_screen, y_down
.local hit_handler, timer, slow_mode, mode_not_3, mode_1, dispatch, next, cue, done
.local h_at0, h_at1, h_at2, h_at3, h_at4, h_at5, h_at6, h_at7, h_at8, s_at0, d_ret, p_ret, k_none, k_without

; RunObjects (70:A000): runs every object slot from $10 to $57 once. For each slot with a kind and a state: unless its flags bit 0 says it
; stays put, it moves by the scroll speeds (the table entry by its flags); an object whose flags bit 1 is clear and which is far off the first
; screen is cleared; the hit handler runs; an object whose flags bit 2 is set is held while it is outside the window; one with a hurt timer
; counts it down; the player's mode (TimeSlowMode) may skip the object on some frames by a wave-counter table; the rest dispatch by kind. A
; slot with no state dispatches at once. At the end, every fourth wave tick it starts the next script of the cue table.
; As snes/game/object_loop.s's RunObjects (the 16-bit position words, the window tests from one load), with this bank's hit handler and kind
; dispatch (JSR: the same bank, as the original's). Entry: X pushed and pulled back. Exit: A and the flags as the last instruction left them.
.ident(.concat("ObjRun", bank)):
.a8
.i8
    phx
    ldx #$10
loop:
    lda OBJ_KIND,x
    bne has_kind
    jmp next
has_kind:
    lda OBJ_STATE,x
    bne has_state
    jmp dispatch
has_state:
    lda OBJ_LOOP_FLAGS,x
    and #$01
    bne placed
    lda OBJ_SCROLL_BAND,x
    and #$7F
    tay
    lda ScrollSpeedX,y
    sta <zTemp00
    stz <zTemp01
    bpl speed_x_positive
    dec <zTemp01
speed_x_positive:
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
    bpl speed_y_positive
    dec <zTemp01
speed_y_positive:
    rep #$20
.a16
    lda OBJ_Y,x
    sec
    sbc <zTemp00
    sta OBJ_Y,x
    sep #$20
.a8
    plx
placed:
    lda OBJ_STATE,x
    bne alive
    jmp dispatch
alive:
    lda OBJ_LOOP_FLAGS,x
    and #$02
    bne hit_handler
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    bit #$FF00
    sep #$20
.a8
    beq x_on_first_screen
    bpl x_right
    cmp #$80
    bcs x_on_first_screen
clear:
    CALL VecClearObject
    jmp next
x_right:
    cmp #$80
    bcs clear
x_on_first_screen:
    rep #$20
.a16
    lda OBJ_Y,y
    bit #$FF00
    sep #$20
.a8
    beq hit_handler
    bpl y_down
    cmp #$80
    bcs hit_handler
    bra clear
y_down:
    cmp #$80
    bcs clear
hit_handler:
    jsr .ident(.concat("ObjHit", bank))
    lda OBJ_LOOP_FLAGS,x
    and #$04
    beq timer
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
    bcs next
timer:
    lda OBJ_HURT_TIMER,x
    beq slow_mode
    dec OBJ_HURT_TIMER,x
    lda OBJ_PACE,x
    and #$04
    bne slow_mode
    bra next
slow_mode:
    lda TimeSlowMode
    beq dispatch
    cmp #$03
    bne mode_not_3
    lda <zWaveCounter
    and #$03
    bne next
    bra dispatch
mode_not_3:
    cmp #$02
    bne mode_1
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
    bne next
    bra dispatch
mode_1:
    lda OBJ_PACE,x
    and #$18
    sta <zTemp00
    lda <zWaveCounter
    and #$07
    clc
    adc <zTemp00
    tay
    lda SlowModeSteps1,y
    bne next
dispatch:
    jsr .ident(.concat("ObjDispatch", bank))
next:
    inx
    cpx #$58
    bcs cue
    jmp loop
cue:
    lda <zWaveCounter
    and #$03
    bne done
    ldy ObjectCueIndex
    lda ObjectCueScripts,y
    ldx #$00
    CALL VecStartScriptSlotKind4
    inc ObjectCueIndex
    lda ObjectCueIndex
    cmp #$0A
    bcc done
    stz ObjectCueIndex
done:
    plx
    rts

; ObjectHit (70:A186): what an object does with the hits it has taken this frame: its two attack marks are cleared; an object already marked
; dead (status bit 7) is left; the player's attacks (HitAttackFlags bits 0 and 1) mark it and decide whether it is hit; a hit with damage
; shortens its health, flashes it ($86) and gives it a hurt timer; when the health runs out or an attack kills it outright it records its
; event, scores, may drop an item and plays its hit sound, then turns into the kind $9B plus its death number (or is cleared when that number
; is 7), or, with no number, is marked dead and its hit state cleared. Bit tests and stores in the order of the original; this bank's damage,
; score, drop and sound (JSR: the same bank). Entry: X object, Y the registers' Y for the sound calls. Exit: as the path leaves them.
.ident(.concat("ObjHit", bank)):
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$9F
    sta OBJ_HIT_STATUS,x
    lda OBJ_HIT_REACTION,x
    and #$03
    beq h_at0
    dec OBJ_HIT_REACTION,x
    lda OBJ_HIT_REACTION,x
    and #$03
    bne h_at0
    lda OBJ_SAVED_ATTR,x
    sta OBJ_SPRITE_ATTR,x
h_at0:
    lda OBJ_HIT_STATUS,x
    and #$80
    beq h_at1
    jmp h_at2
h_at1:
    lda HitAttackFlags
    and #$01
    beq h_at3
    lda OBJ_HIT_STATUS,x
    ora #$20
    sta OBJ_HIT_STATUS,x
    lda OBJ_LOOP_FLAGS,x
    and #$20
    bne h_at4
h_at3:
    lda HitAttackFlags
    and #$02
    beq h_at5
    lda OBJ_HIT_STATUS,x
    ora #$40
    sta OBJ_HIT_STATUS,x
    lda OBJ_LOOP_FLAGS,x
    and #$40
    bne h_at4
h_at5:
    lda OBJ_HEALTH,x
    bmi h_at2
    lda OBJ_HIT_TAKEN,x
    beq h_at2
    jsr .ident(.concat("ObjDamage", bank))
    lda <zTemp00
    bne h_at6
    rts
h_at6:
    ldy OBJ_HIT_TAKEN,x
    lda InvulnTimeByHit,y
    sta OBJ_INVULN_TIMER,x
    lda HurtTimeByHit,y
    sta OBJ_HURT_TIMER,x
    lda OBJ_SPRITE_ATTR,x
    sta OBJ_SAVED_ATTR,x
    lda #$86
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_HIT_REACTION,x
    ora #$03
    sta OBJ_HIT_REACTION,x
    lda OBJ_HEALTH,x
    sec
    sbc <zTemp00
    sta OBJ_HEALTH,x
    bcc h_at4
    lda OBJ_HIT_STATUS,x
    lsr a
    lsr a
    lsr a
    and #$03
    tay
    lda HitSoundByStrength,y
    JUMP VecSoundIfOnFirstScreen
h_at4:
    CALL VecRecordObjectEvent
    jsr .ident(.concat("ObjScore", bank))
    jsr .ident(.concat("ObjDrop", bank))
    jsr .ident(.concat("ObjSound", bank))
    lda OBJ_HIT_STATUS,x
    and #$07
    beq h_at7
    cmp #$07
    bne h_at8
    JUMP VecClearObject
h_at8:
    dec a
    clc
    adc #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
h_at2:
    rts
h_at7:
    lda OBJ_LOOP_FLAGS,x
    and #$FB
    sta OBJ_LOOP_FLAGS,x
    lda OBJ_PACE,x
    and #$87
    ora #$04
    sta OBJ_PACE,x
    lda OBJ_HIT_STATUS,x
    ora #$80
    sta OBJ_HIT_STATUS,x
    rts

; HitDamage (70:A28D): the damage the object takes from the hit it has taken: this bank's damage table by OBJ_WORK_A times sixteen plus the
; hit, to zTemp00. Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
.ident(.concat("ObjDamage", bank)):
.a8
.i8
    lda OBJ_WORK_A,x
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    lda OBJ_HIT_TAKEN,x
    clc
    adc <zTemp00
    tay
    lda .ident(.concat("ObjDamageTab", bank)),y
    sta <zTemp00
    rts

; ScoreForKind (70:A2A3): with HitAttackFlags bit 0 clear, adds the score this bank's table gives for the object's kind less $20 (two bytes
; of BCD, to zTemp00-01); when that carries over the mark, the extra life. Entry: X object, Y the sound driver's. Exit: as the path leaves them.
.ident(.concat("ObjScore", bank)):
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne s_at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda .ident(.concat("ObjScoreTab", bank)),y
    sta <zTemp00
    lda .ident(.concat("ObjScoreTab", bank))+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc s_at0
    CALL GiveExtraLife
s_at0:
    rts

; DropItemWhenHit (70:A2C5): when the object has taken a hit of 5 or more and bits 2 to 4 of its OBJ_HIT_REACTION are not zero, may drop an
; item: a random number under this bank's chance for those bits less one; the item from this bank's item table by those bits less one times
; $10 plus the player distance sum's low nibble, started in a free slot from $30 at the object's place. Entry: X object. Exit: A, N, Z, C, V
; from the last compare, add or load that ran; Y the free slot (or the table index); X kept. Clobbers zTemp00.
.ident(.concat("ObjDrop", bank)):
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc d_ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq d_ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp .ident(.concat("ObjDropChance", bank)),y
    bcs d_ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda .ident(.concat("ObjDropItem", bank)),y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc d_ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
d_ret:
    rts

; PlayHitSound (70:A2FE): plays the sound that bits 5 to 7 of the object's OBJ_HIT_REACTION ask for, when they are not zero, from this bank's
; sound table by those bits less one (when the object is on the first screen). Entry: X object. Exit: not played: A the masked bits, N and Z
; from them, C bit 4 of OBJ_HIT_REACTION; played: as VecSoundIfOnFirstScreen.
.ident(.concat("ObjSound", bank)):
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq p_ret
    dec a
    tay
    lda .ident(.concat("ObjSoundTab", bank)),y
    CALL VecSoundIfOnFirstScreen
p_ret:
    rts

; DispatchByKind (70:A313): sends an object to the code its kind names in this bank's kind table (kind 1 first; the kind less one doubled in a
; byte, so the kinds from $81 name the first 128 entries again: the dying kinds $9B up, the falling items'). Kind 0 does nothing. The original's
; table word to zTemp00-01 (the disc's window) and the converted handler's address less one pushed, an RTS to it; at the jump A the table
; word's high byte, Y the index, N and Z from A, C bit 7 of the kind less one, as the original. An entry past the table's length (the
; original's words there are the data that follows it) goes to DispatchKindWithoutHandler, which halts.
; Entry: X object. Exit: as the code jumped to; kind 0: A 0, Z set.
.ident(.concat("ObjDispatch", bank)):
.a8
.i8
    lda OBJ_KIND,x
    beq k_none
    dec a
    and #$7F
    cmp #kinds
    bcs k_without
    lda OBJ_KIND,x
    dec a
    asl a
    tay
    rep #$20
.a16
    lda .ident(.concat("ObjWin", bank)),y
    sta <zTemp00
    lda .ident(.concat("ObjKindJump", bank)),y
    pha
    sep #$20
.a8
    lda <zTemp01
k_none:
    rts
k_without:
    JUMP DispatchKindWithoutHandler
.endmacro
