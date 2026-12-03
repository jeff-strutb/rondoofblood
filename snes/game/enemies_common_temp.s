; Two routines every stage overlay has its own copy of, in Stage 0's: asm/rondo/object/enemies_common_temp.s
; (DropItemWhenHitF, PlayHitSoundA) converted for the SA-1. Conventions: snes/game/player_input.s's head. The
; tables are the disc's, read when the program is built (tools/snes/logic/batch1data.py).

.p816
.include "state.inc"
.include "huc.inc"

.export DropItemWhenHitF, PlayHitSoundA

.import VecNextRandom, VecPlayerDistanceSum, VecFindFreeSlotFrom30, VecStartObjectAtPlace
.import VecSoundIfOnFirstScreen
.import DropChanceByRequestF, DropItemByLuckF, HitSoundsByRequestA

.segment "CODE"
.a8
.i8

; @original DropItemWhenHitF 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and bits 2 to 4 of its OBJ_HIT_REACTION are not
; zero, may drop an item: a random number under the limit in a table (indexed by those bits minus one) picks
; the chance; the item comes from a second table, indexed by the player distance sum's low nibble plus the
; bits minus one times $10; it starts in a free slot from $30 at the object's place.
; HOW: VecNextRandom, VecPlayerDistanceSum, VecFindFreeSlotFrom30, VecStartObjectAtPlace.
; Entry: X object. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitF:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @done
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @done
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestF,y
    bcs @done
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckF,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @done
    lda <zTemp00
    CALL VecStartObjectAtPlace
@done:
    rts

; @original PlayHitSoundA 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's OBJ_HIT_REACTION ask for, when they are not
; zero and the object is on the first screen: a table of sounds, indexed by those bits minus one.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; VecSoundIfOnFirstScreen.
; Entry: X object. Exit: not played: A the masked bits, N, Z from them, C bit 4 of OBJ_HIT_REACTION; played:
; as VecSoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundA:
.a8
.i8
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq @done
    dec a
    tay
    lda HitSoundsByRequestA,y
    CALL VecSoundIfOnFirstScreen
@done:
    rts

; ---- the routines of asm/rondo/object/enemies_common_temp.s the first conversion did not reach ----



.export DropItemWhenHitA, DropItemWhenHitB, DropItemWhenHitC, DropItemWhenHitD
.export DropItemWhenHitE, FaceThePlayerInSomeStatesC, FaceThePlayerInSomeStatesD, ThrowByNextKindB
.export PickTimersAtRandomB, PickAngleAtRandomB, WalkWhileFrameChangesD, PlayHitSoundB
.export PlayHitSoundC, PlayHitSoundD, PlayHitSoundE, PlayHitSoundF
.export PlayHitSoundG, PlayHitSoundH, PlayHitSoundI, PlayHitSoundJ
.export PlayHitSoundK, PlayHitSoundL, DropItemWhenHitG, DropItemWhenHitH
.export PlayHitSoundM, DropItemWhenHitI

.segment "CODE"
.a8
.i8

; @original DropItemWhenHitA 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $AB3D (indexed by those bits minus one) picks the
; chance; the item comes from a table at $AB45, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (about a quarter of the cases) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitA:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestA,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckA,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original DropItemWhenHitB 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $ABFD (indexed by those bits minus one) picks the
; chance; the item comes from a table at $AC05, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (about a quarter of the cases) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitB:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestB,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckB,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original DropItemWhenHitC 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $AC08 (indexed by those bits minus one) picks the
; chance; the item comes from a table at $AC10, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (about a quarter of the cases) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitC:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestC,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckC,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original DropItemWhenHitD 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $ACD2 (indexed by those bits minus one) picks the
; chance; the item comes from a table at $ACDA, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (about a quarter of the cases) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitD:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestD,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckD,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original DropItemWhenHitE 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $AC56 (indexed by those bits minus one) picks the
; chance; the item comes from a table at $AC5E, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (about a quarter of the cases) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitE:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestE,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckE,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original FaceThePlayerInSomeStatesC 70:ADAF
; WHAT IT DOES: FaceThePlayerInSomeStates in the overlay at sector 088A, with its table at $ADC0.
; HOW: The shared body.
; Entry, exit: as FaceThePlayerInSomeStates.
FaceThePlayerInSomeStatesC:
.a8
.i8
    ldy OBJ_STATE,x
    lda FaceThePlayerInSomeStatesCFacingLeft,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original FaceThePlayerInSomeStatesD 71:BFFE
; WHAT IT DOES: FaceThePlayerInSomeStates in the overlay at sector 0A9C, with its table at $C00F.
; HOW: The shared body.
; Entry, exit: as FaceThePlayerInSomeStates.
FaceThePlayerInSomeStatesD:
.a8
.i8
    ldy OBJ_STATE,x
    lda FaceThePlayerInSomeStatesDFacingLefts,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original ThrowByNextKindB 71:CD91
; WHAT IT DOES: ThrowByNextKind in the overlay at sector 0A9E, with its X speed table at $CDB4.
; HOW: The shared body. Only the high bytes of OBJ_VX and OBJ_VY are set and cleared (the low bytes stay, as the original): 8-bit stores by the slot doubled in Y.
; Entry, exit: as ThrowByNextKind.
ThrowByNextKindB:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda ThrowByNextKindBVxHis,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    eor #$FF
    inc a
    sta OBJ_VY+1,y
    CALL VecApplyVelocity
    txa
    asl a
    tay
    lda #$00
    sta OBJ_VX+1,y
    sta OBJ_VY+1,y
    rts

; @original PickTimersAtRandomB 71:CDB6
; WHAT IT DOES: PickTimersAtRandom in the overlay at sector 0A9E, with its table at $CDCA.
; HOW: The shared body.
; Entry, exit: as PickTimersAtRandom.
PickTimersAtRandomB:
.a8
.i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda PickTimersAtRandomBWorkEs,y
    sta OBJ_WORK_E,x
    lda PickTimersAtRandomBWorkEs+1,y
    sta OBJ_WORK_D,x
    rts

; @original PickAngleAtRandomB 71:CDD2
; WHAT IT DOES: PickAngleAtRandom in the overlay at sector 0A9E, with its table at $CDE6.
; HOW: The shared body.
; Entry, exit: as PickAngleAtRandom.
PickAngleAtRandomB:
.a8
.i8
    CALL VecNextRandom
    and #$03
    asl a
    tay
    lda PickAngleAtRandomBWorkGs,y
    sta OBJ_WORK_G,x
    lda PickAngleAtRandomBWorkGs+1,y
    sta OBJ_WORK_F,x
    rts

; @original WalkWhileFrameChangesD 70:BF3A
; WHAT IT DOES: WalkWhileFrameChangesB in the overlay at sector 117C: lists at $BF56 plus Y, X speeds at $BF5A by
; f3510.
; HOW: StepObjectFrames, then ApplyVelocityX. The list pointer is one table word copied to zTemp10-11 (16-bit; A, N, Z differ and the call sets them); OBJ_VX's high byte alone is set: 8-bit by Y doubled.
; Entry, exit: as WalkWhileFrameChangesB.
WalkWhileFrameChangesD:
.a8
.i8
    rep #$20
.a16
    lda WalkWhileFrameChangesDLists,y
    sta <zTemp10
    sep #$20
.a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_WORK_E,x
    lda WalkWhileFrameChangesDVxHis,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
@at0:
    rts
    ; TEMPORARY: object routines every stage overlay carries its own copy of (they differ only in the
    ; disc tables they read), kept together here until each has a home.
    ; The disc tables are named here by their overlay address until the typed data layer reads them.
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;
    ;

; @original PlayHitSoundB 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC23, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundB:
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
    lda HitSoundsByRequestB,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundC 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AB75, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundC:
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
    lda HitSoundsByRequestC,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundD 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC35, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundD:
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
    lda HitSoundsByRequestD,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundE 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC17, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundE:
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
    lda HitSoundsByRequestE,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundF 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC40, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundF:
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
    lda HitSoundsByRequestF,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundG 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC64, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundG:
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
    lda HitSoundsByRequestG,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundH 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AD0A, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundH:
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
    lda HitSoundsByRequestH,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundI 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC98, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundI:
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
    lda HitSoundsByRequestI,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundJ 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC74, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundJ:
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
    lda HitSoundsByRequestJ,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundK 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC8E, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundK:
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
    lda HitSoundsByRequestK,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original PlayHitSoundL 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $ABBE, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundL:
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
    lda HitSoundsByRequestL,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original DropItemWhenHitG 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $ABEF (indexed by those bits minus one) picks the
; chance; the item comes from a table at $ABF7, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (most of the cases here) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitG:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestG,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckG,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original DropItemWhenHitH 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $AC44 (indexed by those bits minus one) picks the
; chance; the item comes from a table at $AC4C, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (most of the cases here) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitH:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestH,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckH,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @original PlayHitSoundM 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not zero and the object
; is on the first screen: a table of sounds at overlay address $AC7C, indexed by those bits minus one. Every stage
; overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls SoundIfOnFirstScreen.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8; played: as
; SoundIfOnFirstScreen leaves it (Y the table index).
PlayHitSoundM:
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
    lda HitSoundsByRequestM,y
    CALL VecSoundIfOnFirstScreen
@at0:
    rts

; @original DropItemWhenHitI 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not zero, may drop an item:
; a random number under the limit in a table at overlay address $AC3C (indexed by those bits minus one) picks the
; chance; the item comes from a table at $AC44, indexed by the player distance sum's low nibble plus the bits minus
; one times $10; it starts in a free slot from $30 at the object's place. Every stage overlay has its own copy and
; tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft reaches as untraced
; bytes (most of the cases here) are NOT CHECKED; they wait for coverage (PROCEDURE section 6).
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the free slot (or the
; table index); X kept. Clobbers zTemp00.
DropItemWhenHitI:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @off38
    lda OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq @off38
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta <zTemp00
    CALL VecNextRandom
    cmp DropChanceByRequestI,y
    bcs @off38
    CALL VecPlayerDistanceSum
    and #$0F
    clc
    adc <zTemp00
    tay
    lda DropItemByLuckI,y
    sta <zTemp00
    CALL VecFindFreeSlotFrom30
    bcc @off38
    lda <zTemp00
    CALL VecStartObjectAtPlace
@off38:
    rts

; @disc load scene 30
; @disc bytes DropChanceByRequestA 70:AB3D 8
; @disc bytes DropItemByLuckA 70:AB45 112
; @disc bytes HitSoundsByRequestC 70:AB75 8
; @disc load scene 36
; @disc bytes DropChanceByRequestB 70:ABFD 8
; @disc bytes DropItemByLuckB 70:AC05 112
; @disc bytes HitSoundsByRequestD 70:AC35 8
; @disc load scene 48
; @disc bytes DropChanceByRequestC 70:AC08 8
; @disc bytes DropItemByLuckC 70:AC10 112
; @disc bytes HitSoundsByRequestF 70:AC40 8
; @disc load scene 54
; @disc bytes DropChanceByRequestD 70:ACD2 8
; @disc bytes DropItemByLuckD 70:ACDA 112
; @disc bytes HitSoundsByRequestH 70:AD0A 8
; @disc load scene 72
; @disc bytes DropChanceByRequestE 70:AC56 8
; @disc bytes DropItemByLuckE 70:AC5E 112
; @disc ptrs WalkWhileFrameChangesDLists 70:BF56 2
; @disc bytes WalkWhileFrameChangesDListsListBF5C 70:BF5C 10
; @disc bytes WalkWhileFrameChangesDListsListBF65 70:BF65 10
; @disc bytes WalkWhileFrameChangesDVxHis 70:BF5A 20
; @disc bytes HitSoundsByRequestK 70:AC8E 8
; @disc load scene 33
; @disc bytes FaceThePlayerInSomeStatesCFacingLeft 70:ADC0 24
; @disc load scene 42
; @disc bytes FaceThePlayerInSomeStatesDFacingLefts 71:C00F 16
; @disc bytes ThrowByNextKindBVxHis 71:CDB4 8
; @disc bytes PickTimersAtRandomBWorkEs 71:CDCA 8
; @disc bytes PickAngleAtRandomBWorkGs 71:CDE6 8
; @disc bytes DropChanceByRequestH 70:AC44 8
; @disc bytes DropItemByLuckH 70:AC4C 112
; @disc bytes HitSoundsByRequestM 70:AC7C 8
; @disc load scene 21
; @disc bytes HitSoundsByRequestB 70:AC23 8
; @disc load scene 39
; @disc bytes HitSoundsByRequestE 70:AC17 8
; @disc bytes DropChanceByRequestG 70:ABEF 8
; @disc bytes DropItemByLuckG 70:ABF7 112
; @disc load scene 51
; @disc bytes HitSoundsByRequestG 70:AC64 8
; @disc bytes DropChanceByRequestI 70:AC3C 8
; @disc bytes DropItemByLuckI 70:AC44 112
; @disc load scene 60
; @disc bytes HitSoundsByRequestI 70:AC98 8
; @disc load scene 66
; @disc bytes HitSoundsByRequestJ 70:AC74 8
; @disc load scene 84
; @disc bytes HitSoundsByRequestL 70:ABBE 8
