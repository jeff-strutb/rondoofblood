; Converted from asm/rondo/object/enemies_l8_hit_damage.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. No routine here touches a 16-bit quantity (the attack table index is one byte).

.p816
.include "state.inc"

.export HitDamage0519, HitDamage05C9, HitDamage0729, HitDamage07D9
.export HitDamage0889, HitDamage0939, HitDamage0A99, HitDamage0B49
.export HitDamage0BF9, HitDamage0CA9, HitDamage0D59, HitDamage0E09
.export HitDamage0EB9, HitDamage1019, HitDamage10C9, HitDamage1179
.export HitDamage16C9, HitDamage0F69, HitDamage12D9, HitDamage13F9
.export HitDamage1619, HitDamage18D9

.segment "CODE"
.a8
.i8

; @original HitDamage0519 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $ABDB: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0519:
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
    lda HitDamageByAttack0519,y
    sta <zTemp00
    rts

; @original HitDamage05C9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AB8F: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage05C9:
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
    lda HitDamageByAttack05C9,y
    sta <zTemp00
    rts

; @original HitDamage0729 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AB97: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0729:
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
    lda HitDamageByAttack0729,y
    sta <zTemp00
    rts

; @original HitDamage07D9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AB0D: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage07D9:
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
    lda HitDamageByAttack07D9,y
    sta <zTemp00
    rts

; @original HitDamage0889 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AA94: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0889:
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
    lda HitDamageByAttack0889,y
    sta <zTemp00
    rts

; @original HitDamage0939 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $ABCD: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0939:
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
    lda HitDamageByAttack0939,y
    sta <zTemp00
    rts

; @original HitDamage0A99 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC14: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0A99:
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
    lda HitDamageByAttack0A99,y
    sta <zTemp00
    rts

; @original HitDamage0B49 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AA98: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0B49:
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
    lda HitDamageByAttack0B49,y
    sta <zTemp00
    rts

; @original HitDamage0BF9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $ABE8: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0BF9:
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
    lda HitDamageByAttack0BF9,y
    sta <zTemp00
    rts

; @original HitDamage0CA9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $ABFC: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0CA9:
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
    lda HitDamageByAttack0CA9,y
    sta <zTemp00
    rts

; @original HitDamage0D59 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $ACA2: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0D59:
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
    lda HitDamageByAttack0D59,y
    sta <zTemp00
    rts

; @original HitDamage0E09 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AB01: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0E09:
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
    lda HitDamageByAttack0E09,y
    sta <zTemp00
    rts

; @original HitDamage0EB9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC50: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0EB9:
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
    lda HitDamageByAttack0EB9,y
    sta <zTemp00
    rts

; @original HitDamage1019 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC0C: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage1019:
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
    lda HitDamageByAttack1019,y
    sta <zTemp00
    rts

; @original HitDamage10C9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $ABAB: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage10C9:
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
    lda HitDamageByAttack10C9,y
    sta <zTemp00
    rts

; @original HitDamage1179 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC16: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage1179:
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
    lda HitDamageByAttack1179,y
    sta <zTemp00
    rts

; @original HitDamage16C9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AB66: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage16C9:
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
    lda HitDamageByAttack16C9,y
    sta <zTemp00
    rts

; @original HitDamage0F69 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AA98: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage0F69:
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
    lda HitDamageByAttack0F69,y
    sta <zTemp00
    rts

; @original HitDamage12D9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC28: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage12D9:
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
    lda HitDamageByAttack12D9,y
    sta <zTemp00
    rts

; @original HitDamage13F9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC38: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage13F9:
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
    lda HitDamageByAttack13F9,y
    sta <zTemp00
    rts

; @original HitDamage1619 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AC22: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage1619:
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
    lda HitDamageByAttack1619,y
    sta <zTemp00
    rts

; @original HitDamage18D9 70:A28D
; WHAT IT DOES: HitDamage with the overlay's own table at $AB3A: the damage the object takes from the hit it has
; taken, into zTemp00.
; HOW: hit_damage_from.
; Entry: X object. Exit: A the damage, Y the table index, N and Z from A, C and V from the add.
HitDamage18D9:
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
    lda HitDamageByAttack18D9,y
    sta <zTemp00
    rts

; @disc load scene 21
; @disc bytes HitDamageByAttack0519 70:ABDB 16
; @disc load scene 24
; @disc bytes HitDamageByAttack05C9 70:AB8F 16
; @disc load scene 27
; @disc bytes HitDamageByAttack0729 70:AB97 16
; @disc load scene 30
; @disc bytes HitDamageByAttack07D9 70:AB0D 16
; @disc load scene 33
; @disc bytes HitDamageByAttack0889 70:AA94 16
; @disc load scene 36
; @disc bytes HitDamageByAttack0939 70:ABCD 16
; @disc load scene 42
; @disc bytes HitDamageByAttack0A99 70:AC14 16
; @disc load scene 45
; @disc bytes HitDamageByAttack0B49 70:AA98 16
; @disc load scene 48
; @disc bytes HitDamageByAttack0BF9 70:ABE8 16
; @disc load scene 51
; @disc bytes HitDamageByAttack0CA9 70:ABFC 16
; @disc load scene 54
; @disc bytes HitDamageByAttack0D59 70:ACA2 16
; @disc load scene 57
; @disc bytes HitDamageByAttack0E09 70:AB01 16
; @disc load scene 60
; @disc bytes HitDamageByAttack0EB9 70:AC50 16
; @disc load scene 66
; @disc bytes HitDamageByAttack1019 70:AC0C 16
; @disc load scene 69
; @disc bytes HitDamageByAttack10C9 70:ABAB 16
; @disc load scene 72
; @disc bytes HitDamageByAttack1179 70:AC16 16
; @disc load scene 84
; @disc bytes HitDamageByAttack16C9 70:AB66 16
; @disc load scene 63
; @disc bytes HitDamageByAttack0F69 70:AA98 16
; @disc load scene 75
; @disc bytes HitDamageByAttack12D9 70:AC28 16
; @disc load scene 78
; @disc bytes HitDamageByAttack13F9 70:AC38 16
; @disc load scene 81
; @disc bytes HitDamageByAttack1619 70:AC22 16
; @disc load scene 87
; @disc bytes HitDamageByAttack18D9 70:AB3A 16
