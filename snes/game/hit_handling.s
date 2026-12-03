; What an object does with the hits it has taken: asm/rondo/object/hit_handling.s converted for the SA-1. Conventions:
; snes/game/player_input.s's head. Every field is a byte of the object table reached by the slot, so nothing here
; needs the slot doubled. The tables come from the disc (tools/snes/logic/gamedata.py).

.p816
.include "state.inc"

.export ObjectHit, HitDamage, ScoreForKind

.import VecSoundIfOnFirstScreen, VecClearObject, VecRecordObjectEvent, VecAddScoreWord
.import GiveExtraLife, DropItemWhenHitF, PlayHitSoundA
.import HitSoundByStrength, InvulnTimeByHit, HurtTimeByHit, HitDamageByAttack, ScoreByKind

.segment "CODE"
.a8
.i8

; @original ObjectHit 70:A186
; WHAT IT DOES: What an object does with the hits it has taken this frame (the handler every enemy's state runs):
; its two attack marks are cleared; an object already marked dead (status bit 7) is left; the player's attacks
; (HitAttackFlags bits 0 and 1) mark it and decide whether it is hit; a hit with damage (HitDamage) shortens its
; health OBJ_HEALTH, flashes it ($86) and gives it a hurt timer; when the health runs out or an attack kills it
; outright it records its event, scores (ScoreForKind), may drop an item (DropItemWhenHitF) and plays its hit
; sound (PlayHitSoundA), then turns into the kind $9B plus its death number (or is cleared when that number is
; 7), or, with no number, is marked dead and its hit state cleared.
; HOW: Bit tests and stores in the order of the original.
; Entry: X object, Y the registers' Y for the sound calls. Exit: as the path leaves them.
ObjectHit:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$9F
    sta OBJ_HIT_STATUS,x
    lda OBJ_HIT_REACTION,x
    and #$03
    beq ObjectHit_at0
    dec OBJ_HIT_REACTION,x
    lda OBJ_HIT_REACTION,x
    and #$03
    bne ObjectHit_at0
    lda OBJ_SAVED_ATTR,x
    sta OBJ_SPRITE_ATTR,x
ObjectHit_at0:
    lda OBJ_HIT_STATUS,x
    and #$80
    beq ObjectHit_at1
    jmp ObjectHit_at2
ObjectHit_at1:
    lda HitAttackFlags
    and #$01
    beq ObjectHit_at3
    lda OBJ_HIT_STATUS,x
    ora #$20
    sta OBJ_HIT_STATUS,x
    lda OBJ_LOOP_FLAGS,x
    and #$20
    bne ObjectHit_at4
ObjectHit_at3:
    lda HitAttackFlags
    and #$02
    beq ObjectHit_at5
    lda OBJ_HIT_STATUS,x
    ora #$40
    sta OBJ_HIT_STATUS,x
    lda OBJ_LOOP_FLAGS,x
    and #$40
    bne ObjectHit_at4
ObjectHit_at5:
    lda OBJ_HEALTH,x
    bmi ObjectHit_at2
    lda OBJ_HIT_TAKEN,x
    beq ObjectHit_at2
    jsr HitDamage
    lda <zTemp00
    bne ObjectHit_at6
    rts
ObjectHit_at6:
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
    bcc ObjectHit_at4
    lda OBJ_HIT_STATUS,x
    lsr a
    lsr a
    lsr a
    and #$03
    tay
    lda HitSoundByStrength,y
    JUMP VecSoundIfOnFirstScreen
ObjectHit_at4:
    CALL VecRecordObjectEvent
    jsr ScoreForKind
    CALL DropItemWhenHitF
    CALL PlayHitSoundA
    lda OBJ_HIT_STATUS,x
    and #$07
    beq ObjectHit_at7
    cmp #$07
    bne ObjectHit_at8
    JUMP VecClearObject
ObjectHit_at8:
    dec a
    clc
    adc #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
ObjectHit_at2:
    rts
ObjectHit_at7:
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

; @original HitDamage 70:A28D
; WHAT IT DOES: Looks up how much damage the object takes from the hit it has taken: a table (HitDamageByAttack)
; indexed by the object's OBJ_WORK_A times sixteen plus its hit; the damage goes to zTemp00.
; HOW: Four shifts, an add, a table read.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage:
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
    lda HitDamageByAttack,y
    sta <zTemp00
    rts

; @original ScoreForKind 70:A2A3
; WHAT IT DOES: When the byte HitAttackFlags has bit 0 clear, adds the score a table (ScoreByKind) gives for the
; object's kind less $20 (two bytes of BCD, to zTemp00-01); when that carries over the player gets an extra
; life (GiveExtraLife).
; HOW: VecAddScoreWord, a table read.
; Entry: X object, Y the sound driver's. Exit: as the path leaves them.
ScoreForKind:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne ScoreForKind_at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda ScoreByKind,y
    sta <zTemp00
    lda ScoreByKind+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc ScoreForKind_at0
    CALL GiveExtraLife
ScoreForKind_at0:
    rts
