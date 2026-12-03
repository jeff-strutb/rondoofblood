; The hit handler's helpers (score for a kind, item drop, hit sound), one copy for each overlay that has its own tables:
; asm/rondo/object/hit_copies.s converted for the SA-1. The tables are the disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.

.p816
.include "state.inc"

.export ScoreForKind0519, DropItemWhenHit0519, ScoreForKind05C9, DropItemWhenHit05C9
.export PlayHitSound05C9, ScoreForKind0729, DropItemWhenHit0729, PlayHitSound0729
.export ScoreForKind07D9, ScoreForKind0889, DropItemWhenHit0889, PlayHitSound0889
.export ScoreForKind0939, ScoreForKind09E9, ScoreForKind0A99, ScoreForKind0B49
.export DropItemWhenHit0B49, PlayHitSound0B49, ScoreForKind0BF9, ScoreForKind0CA9
.export ScoreForKind0D59, ScoreForKind0E09, DropItemWhenHit0E09, PlayHitSound0E09
.export ScoreForKind0EB9, ScoreForKind0F69, DropItemWhenHit0F69, PlayHitSound0F69
.export ScoreForKind1019, ScoreForKind10C9, DropItemWhenHit10C9, PlayHitSound10C9
.export ScoreForKind1179, ScoreForKind12D9, DropItemWhenHit12D9, PlayHitSound12D9
.export ScoreForKind13F9, DropItemWhenHit13F9, PlayHitSound13F9, ScoreForKind1619
.export DropItemWhenHit1619, PlayHitSound1619, ScoreForKind16C9, DropItemWhenHit16C9
.export ScoreForKind18D9, DropItemWhenHit18D9, PlayHitSound18D9

.segment "CODE"
.a8
.i8

; @original ScoreForKind0519 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0519: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC2A gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0519: overlay 0519's score by object kind less $20, a word each, for ScoreForKind0519
; @disc load scene 21
; @disc bytes KindScores0519 70:AC2A 512
ScoreForKind0519:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0519,y
    sta <zTemp00
    lda KindScores0519+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit0519 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 0519: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $ABFB and the item from $AC03.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances0519: overlay 0519's drop chance by drop class less one: a random number below it drops
; @disc load scene 21
; @disc bytes DropChances0519 70:ABFB 8
; DropItems0519: overlay 0519's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 21
; @disc bytes DropItems0519 70:AC03 39
DropItemWhenHit0519:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances0519,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems0519,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original ScoreForKind05C9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 05C9: with HitAttackFlags bit 0 clear, adds the score its table at
; $ABEE gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores05C9: overlay 05C9's score by object kind less $20, a word each, for ScoreForKind05C9
; @disc load scene 24
; @disc bytes KindScores05C9 70:ABEE 33
ScoreForKind05C9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores05C9,y
    sta <zTemp00
    lda KindScores05C9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit05C9 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 05C9: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $ABBF and the item from $ABC7.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances05C9: overlay 05C9's drop chance by drop class less one: a random number below it drops
; @disc load scene 24
; @disc bytes DropChances05C9 70:ABBF 8
; DropItems05C9: overlay 05C9's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 24
; @disc bytes DropItems05C9 70:ABC7 32
DropItemWhenHit05C9:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances05C9,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems05C9,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound05C9 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 05C9: plays the sound its table at $ABE7 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds05C9: overlay 05C9's hit sound by sound class less one
; @disc load scene 24
; @disc bytes HitSounds05C9 70:ABE7 7
PlayHitSound05C9:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds05C9,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind0729 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0729: with HitAttackFlags bit 0 clear, adds the score its table at
; $ABF6 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0729: overlay 0729's score by object kind less $20, a word each, for ScoreForKind0729
; @disc load scene 27
; @disc bytes KindScores0729 70:ABF6 33
ScoreForKind0729:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0729,y
    sta <zTemp00
    lda KindScores0729+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit0729 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 0729: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $ABC7 and the item from $ABCF.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances0729: overlay 0729's drop chance by drop class less one: a random number below it drops
; @disc load scene 27
; @disc bytes DropChances0729 70:ABC7 8
; DropItems0729: overlay 0729's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 27
; @disc bytes DropItems0729 70:ABCF 32
DropItemWhenHit0729:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances0729,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems0729,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound0729 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 0729: plays the sound its table at $ABEF gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds0729: overlay 0729's hit sound by sound class less one
; @disc load scene 27
; @disc bytes HitSounds0729 70:ABEF 7
PlayHitSound0729:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds0729,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind07D9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 07D9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AB7C gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores07D9: overlay 07D9's score by object kind less $20, a word each, for ScoreForKind07D9
; @disc load scene 30
; @disc bytes KindScores07D9 70:AB7C 97
ScoreForKind07D9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores07D9,y
    sta <zTemp00
    lda KindScores07D9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0889 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0889: with HitAttackFlags bit 0 clear, adds the score its table at
; $AAE3 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0889: overlay 0889's score by object kind less $20, a word each, for ScoreForKind0889
; @disc load scene 33
; @disc bytes KindScores0889 70:AAE3 33
ScoreForKind0889:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0889,y
    sta <zTemp00
    lda KindScores0889+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit0889 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 0889: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AAC4 and the item from $AACC.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances0889: overlay 0889's drop chance by drop class less one: a random number below it drops
; @disc load scene 33
; @disc bytes DropChances0889 70:AAC4 8
; DropItems0889: overlay 0889's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 33
; @disc bytes DropItems0889 70:AACC 16
DropItemWhenHit0889:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances0889,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems0889,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound0889 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 0889: plays the sound its table at $AADC gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds0889: overlay 0889's hit sound by sound class less one
; @disc load scene 33
; @disc bytes HitSounds0889 70:AADC 7
PlayHitSound0889:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds0889,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind0939 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0939: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC3C gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0939: overlay 0939's score by object kind less $20, a word each, for ScoreForKind0939
; @disc load scene 36
; @disc bytes KindScores0939 70:AC3C 512
ScoreForKind0939:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0939,y
    sta <zTemp00
    lda KindScores0939+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind09E9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 09E9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC1E gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores09E9: overlay 09E9's score by object kind less $20, a word each, for ScoreForKind09E9
; @disc load scene 39
; @disc bytes KindScores09E9 70:AC1E 297
ScoreForKind09E9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores09E9,y
    sta <zTemp00
    lda KindScores09E9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0A99 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0A99: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC83 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0A99: overlay 0A99's score by object kind less $20, a word each, for ScoreForKind0A99
; @disc load scene 42
; @disc bytes KindScores0A99 70:AC83 512
ScoreForKind0A99:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0A99,y
    sta <zTemp00
    lda KindScores0A99+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0B49 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0B49: with HitAttackFlags bit 0 clear, adds the score its table at
; $AAE7 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0B49: overlay 0B49's score by object kind less $20, a word each, for ScoreForKind0B49
; @disc load scene 45
; @disc bytes KindScores0B49 70:AAE7 65
ScoreForKind0B49:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0B49,y
    sta <zTemp00
    lda KindScores0B49+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit0B49 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 0B49: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AAC8 and the item from $AAD0.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances0B49: overlay 0B49's drop chance by drop class less one: a random number below it drops
; @disc load scene 45
; @disc bytes DropChances0B49 70:AAC8 8
; DropItems0B49: overlay 0B49's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 45
; @disc bytes DropItems0B49 70:AAD0 16
DropItemWhenHit0B49:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances0B49,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems0B49,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound0B49 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 0B49: plays the sound its table at $AAE0 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds0B49: overlay 0B49's hit sound by sound class less one
; @disc load scene 45
; @disc bytes HitSounds0B49 70:AAE0 7
PlayHitSound0B49:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds0B49,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind0BF9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0BF9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC47 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0BF9: overlay 0BF9's score by object kind less $20, a word each, for ScoreForKind0BF9
; @disc load scene 48
; @disc bytes KindScores0BF9 70:AC47 512
ScoreForKind0BF9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0BF9,y
    sta <zTemp00
    lda KindScores0BF9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0CA9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0CA9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC6B gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0CA9: overlay 0CA9's score by object kind less $20, a word each, for ScoreForKind0CA9
; @disc load scene 51
; @disc bytes KindScores0CA9 70:AC6B 223
ScoreForKind0CA9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0CA9,y
    sta <zTemp00
    lda KindScores0CA9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0D59 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0D59: with HitAttackFlags bit 0 clear, adds the score its table at
; $AD11 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0D59: overlay 0D59's score by object kind less $20, a word each, for ScoreForKind0D59
; @disc load scene 54
; @disc bytes KindScores0D59 70:AD11 512
ScoreForKind0D59:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0D59,y
    sta <zTemp00
    lda KindScores0D59+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0E09 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0E09: with HitAttackFlags bit 0 clear, adds the score its table at
; $AB50 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0E09: overlay 0E09's score by object kind less $20, a word each, for ScoreForKind0E09
; @disc load scene 57
; @disc bytes KindScores0E09 70:AB50 33
ScoreForKind0E09:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0E09,y
    sta <zTemp00
    lda KindScores0E09+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit0E09 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 0E09: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AB31 and the item from $AB39.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances0E09: overlay 0E09's drop chance by drop class less one: a random number below it drops
; @disc load scene 57
; @disc bytes DropChances0E09 70:AB31 8
; DropItems0E09: overlay 0E09's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 57
; @disc bytes DropItems0E09 70:AB39 16
DropItemWhenHit0E09:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances0E09,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems0E09,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound0E09 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 0E09: plays the sound its table at $AB49 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds0E09: overlay 0E09's hit sound by sound class less one
; @disc load scene 57
; @disc bytes HitSounds0E09 70:AB49 7
PlayHitSound0E09:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds0E09,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind0EB9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0EB9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC9F gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0EB9: overlay 0EB9's score by object kind less $20, a word each, for ScoreForKind0EB9
; @disc load scene 60
; @disc bytes KindScores0EB9 70:AC9F 512
ScoreForKind0EB9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0EB9,y
    sta <zTemp00
    lda KindScores0EB9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind0F69 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 0F69: with HitAttackFlags bit 0 clear, adds the score its table at
; $AB07 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores0F69: overlay 0F69's score by object kind less $20, a word each, for ScoreForKind0F69
; @disc load scene 63
; @disc bytes KindScores0F69 70:AB07 355
ScoreForKind0F69:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores0F69,y
    sta <zTemp00
    lda KindScores0F69+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit0F69 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 0F69: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AAD8 and the item from $AAE0.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances0F69: overlay 0F69's drop chance by drop class less one: a random number below it drops
; @disc load scene 63
; @disc bytes DropChances0F69 70:AAD8 8
; DropItems0F69: overlay 0F69's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 63
; @disc bytes DropItems0F69 70:AAE0 32
DropItemWhenHit0F69:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances0F69,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems0F69,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound0F69 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 0F69: plays the sound its table at $AB00 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds0F69: overlay 0F69's hit sound by sound class less one
; @disc load scene 63
; @disc bytes HitSounds0F69 70:AB00 7
PlayHitSound0F69:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds0F69,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind1019 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 1019: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC7B gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores1019: overlay 1019's score by object kind less $20, a word each, for ScoreForKind1019
; @disc load scene 66
; @disc bytes KindScores1019 70:AC7B 512
ScoreForKind1019:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores1019,y
    sta <zTemp00
    lda KindScores1019+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind10C9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 10C9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC29 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores10C9: overlay 10C9's score by object kind less $20, a word each, for ScoreForKind10C9
; @disc load scene 69
; @disc bytes KindScores10C9 70:AC29 376
ScoreForKind10C9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores10C9,y
    sta <zTemp00
    lda KindScores10C9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit10C9 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 10C9: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $ABFA and the item from $AC02.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances10C9: overlay 10C9's drop chance by drop class less one: a random number below it drops
; @disc load scene 69
; @disc bytes DropChances10C9 70:ABFA 8
; DropItems10C9: overlay 10C9's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 69
; @disc bytes DropItems10C9 70:AC02 32
DropItemWhenHit10C9:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances10C9,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems10C9,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound10C9 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 10C9: plays the sound its table at $AC22 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds10C9: overlay 10C9's hit sound by sound class less one
; @disc load scene 69
; @disc bytes HitSounds10C9 70:AC22 7
PlayHitSound10C9:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds10C9,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind1179 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 1179: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC96 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores1179: overlay 1179's score by object kind less $20, a word each, for ScoreForKind1179
; @disc load scene 72
; @disc bytes KindScores1179 70:AC96 512
ScoreForKind1179:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores1179,y
    sta <zTemp00
    lda KindScores1179+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original ScoreForKind12D9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 12D9: with HitAttackFlags bit 0 clear, adds the score its table at
; $ACB7 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores12D9: overlay 12D9's score by object kind less $20, a word each, for ScoreForKind12D9
; @disc load scene 75
; @disc bytes KindScores12D9 70:ACB7 439
ScoreForKind12D9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores12D9,y
    sta <zTemp00
    lda KindScores12D9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit12D9 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 12D9: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AC88 and the item from $AC90.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances12D9: overlay 12D9's drop chance by drop class less one: a random number below it drops
; @disc load scene 75
; @disc bytes DropChances12D9 70:AC88 8
; DropItems12D9: overlay 12D9's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 75
; @disc bytes DropItems12D9 70:AC90 32
DropItemWhenHit12D9:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances12D9,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems12D9,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound12D9 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 12D9: plays the sound its table at $ACB0 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds12D9: overlay 12D9's hit sound by sound class less one
; @disc load scene 75
; @disc bytes HitSounds12D9 70:ACB0 7
PlayHitSound12D9:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds12D9,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind13F9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 13F9: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC97 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores13F9: overlay 13F9's score by object kind less $20, a word each, for ScoreForKind13F9
; @disc load scene 78
; @disc bytes KindScores13F9 70:AC97 415
ScoreForKind13F9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores13F9,y
    sta <zTemp00
    lda KindScores13F9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit13F9 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 13F9: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AC68 and the item from $AC70.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances13F9: overlay 13F9's drop chance by drop class less one: a random number below it drops
; @disc load scene 78
; @disc bytes DropChances13F9 70:AC68 8
; DropItems13F9: overlay 13F9's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 78
; @disc bytes DropItems13F9 70:AC70 32
DropItemWhenHit13F9:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances13F9,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems13F9,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound13F9 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 13F9: plays the sound its table at $AC90 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds13F9: overlay 13F9's hit sound by sound class less one
; @disc load scene 78
; @disc bytes HitSounds13F9 70:AC90 7
PlayHitSound13F9:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds13F9,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind1619 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 1619: with HitAttackFlags bit 0 clear, adds the score its table at
; $AC91 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores1619: overlay 1619's score by object kind less $20, a word each, for ScoreForKind1619
; @disc load scene 81
; @disc bytes KindScores1619 70:AC91 512
ScoreForKind1619:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores1619,y
    sta <zTemp00
    lda KindScores1619+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit1619 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 1619: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AC62 and the item from $AC6A.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances1619: overlay 1619's drop chance by drop class less one: a random number below it drops
; @disc load scene 81
; @disc bytes DropChances1619 70:AC62 8
; DropItems1619: overlay 1619's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 81
; @disc bytes DropItems1619 70:AC6A 32
DropItemWhenHit1619:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances1619,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems1619,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound1619 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 1619: plays the sound its table at $AC8A gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds1619: overlay 1619's hit sound by sound class less one
; @disc load scene 81
; @disc bytes HitSounds1619 70:AC8A 7
PlayHitSound1619:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds1619,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original ScoreForKind16C9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 16C9: with HitAttackFlags bit 0 clear, adds the score its table at
; $ABC5 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores16C9: overlay 16C9's score by object kind less $20, a word each, for ScoreForKind16C9
; @disc load scene 84
; @disc bytes KindScores16C9 70:ABC5 357
ScoreForKind16C9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores16C9,y
    sta <zTemp00
    lda KindScores16C9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit16C9 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 16C9: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AB96 and the item from $AB9E.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances16C9: overlay 16C9's drop chance by drop class less one: a random number below it drops
; @disc load scene 84
; @disc bytes DropChances16C9 70:AB96 8
; DropItems16C9: overlay 16C9's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 84
; @disc bytes DropItems16C9 70:AB9E 39
DropItemWhenHit16C9:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances16C9,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems16C9,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original ScoreForKind18D9 70:A2A3
; WHAT IT DOES: ScoreForKind in the overlay at sector 18D9: with HitAttackFlags bit 0 clear, adds the score its table at
; $ABA9 gives for the object's kind less $20, and the extra life when that carries over the mark.
; HOW: score_for_kind_at with this overlay's table.
; Entry: X object, Y the sound driver's. Exit: as ScoreForKind (score_for_kind_exit_shim).
; KindScores18D9: overlay 18D9's score by object kind less $20, a word each, for ScoreForKind18D9
; @disc load scene 87
; @disc bytes KindScores18D9 70:ABA9 393
ScoreForKind18D9:
.a8
.i8
    lda HitAttackFlags
    and #$01
    bne @at0
    lda OBJ_KIND,x
    sec
    sbc #$20
    asl a
    tay
    lda KindScores18D9,y
    sta <zTemp00
    lda KindScores18D9+1,y
    sta <zTemp01
    CALL VecAddScoreWord
    bcc @at0
    CALL GiveExtraLife
@at0:
    rts

; @original DropItemWhenHit18D9 70:A2C5
; WHAT IT DOES: DropItemWhenHit in the overlay at sector 18D9: with a hit of 5 or more and f31f8 bits 2 to 4 set, may drop
; an item, the chance under a limit from $AB7A and the item from $AB82.
; HOW: drop_item_when_hit with this overlay's tables.
; Entry: X object. Exit: as DropItemWhenHitF (drop_item_when_hit_exit_shim).
; DropChances18D9: overlay 18D9's drop chance by drop class less one: a random number below it drops
; @disc load scene 87
; @disc bytes DropChances18D9 70:AB7A 8
; DropItems18D9: overlay 18D9's dropped item, 16 a drop class less one, by the player distance sum's low nibble
; @disc load scene 87
; @disc bytes DropItems18D9 70:AB82 32
DropItemWhenHit18D9:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @ret
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @ret
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChances18D9,y
    bcs @ret
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItems18D9,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @ret
    lda <zTemp00
    CALL VecStartObjectAtPlace
@ret:
    rts

; @original PlayHitSound18D9 70:A2FE
; WHAT IT DOES: PlayHitSound in the overlay at sector 18D9: plays the sound its table at $ABA2 gives for bits 5 to 7
; of the object's f31f8, when they are not zero and the object is on the first screen.
; HOW: sound_from_hit_code with this overlay's table.
; Entry: X object, D clear. Exit: as PlayHitSoundA (play_hit_sound_exit_shim).
; HitSounds18D9: overlay 18D9's hit sound by sound class less one
; @disc load scene 87
; @disc bytes HitSounds18D9 70:ABA2 7
PlayHitSound18D9:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @at0
    dec a
    tay
    lda HitSounds18D9,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

