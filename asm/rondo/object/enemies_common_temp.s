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
; @routine 07D9:2C5 DropItemWhenHitA
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $AB3D
; (indexed by those bits minus one) picks the chance; the item comes from a table at $AB45,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (about a quarter of the cases) are NOT CHECKED; they wait for
; coverage (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestA = $AB3D ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckA = $AB45 ; the item by the distance sum's low nibble and the request
DropItemWhenHitA:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestA,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckA,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 0939:2C5 DropItemWhenHitB
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $ABFD
; (indexed by those bits minus one) picks the chance; the item comes from a table at $AC05,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (about a quarter of the cases) are NOT CHECKED; they wait for
; coverage (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestB = $ABFD ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckB = $AC05 ; the item by the distance sum's low nibble and the request
DropItemWhenHitB:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestB,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckB,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 0BF9:2C5 DropItemWhenHitC
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $AC08
; (indexed by those bits minus one) picks the chance; the item comes from a table at $AC10,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (about a quarter of the cases) are NOT CHECKED; they wait for
; coverage (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestC = $AC08 ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckC = $AC10 ; the item by the distance sum's low nibble and the request
DropItemWhenHitC:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestC,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckC,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 0D59:2C5 DropItemWhenHitD
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $ACD2
; (indexed by those bits minus one) picks the chance; the item comes from a table at $ACDA,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (about a quarter of the cases) are NOT CHECKED; they wait for
; coverage (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestD = $ACD2 ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckD = $ACDA ; the item by the distance sum's low nibble and the request
DropItemWhenHitD:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestD,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckD,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 1179:2C5 DropItemWhenHitE
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $AC56
; (indexed by those bits minus one) picks the chance; the item comes from a table at $AC5E,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (about a quarter of the cases) are NOT CHECKED; they wait for
; coverage (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestE = $AC56 ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckE = $AC5E ; the item by the distance sum's low nibble and the request
DropItemWhenHitE:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestE,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckE,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 088A:5AF FaceThePlayerInSomeStatesC
; @run 70:ADAF
; WHAT IT DOES: FaceThePlayerInSomeStates in the overlay at sector 088A, with its table at $ADC0.
; HOW: The shared body.
; WAITS: no.
; Entry, exit: as FaceThePlayerInSomeStates.
FaceThePlayerInSomeStatesCFacingLeft = $ADC0 ; a table of the loaded overlay, read here
FaceThePlayerInSomeStatesC:
    ldy a:OBJ_STATE,x
    lda a:FaceThePlayerInSomeStatesCFacingLeft,y
    beq FaceThePlayerInSomeStatesC_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
FaceThePlayerInSomeStatesC_at0:
    rts

; @routine 0A9C:7FE FaceThePlayerInSomeStatesD
; @run 71:BFFE
; WHAT IT DOES: FaceThePlayerInSomeStates in the overlay at sector 0A9C, with its table at $C00F.
; HOW: The shared body.
; WAITS: no.
; Entry, exit: as FaceThePlayerInSomeStates.
FaceThePlayerInSomeStatesDFacingLefts = $C00F ; by OBJ_STATE: not zero where the object turns to the player
FaceThePlayerInSomeStatesD:
    ldy a:OBJ_STATE,x
    lda a:FaceThePlayerInSomeStatesDFacingLefts,y
    beq FaceThePlayerInSomeStatesD_at0
    jsr VecSideOfPlayer
    and #$01
    sta a:OBJ_FACING_LEFT,x
FaceThePlayerInSomeStatesD_at0:
    rts

; @routine 0A9E:591 ThrowByNextKindB
; @run 71:CD91
; WHAT IT DOES: ThrowByNextKind in the overlay at sector 0A9E, with its X speed table at $CDB4.
; HOW: The shared body.
; WAITS: no.
; Entry, exit: as ThrowByNextKind.
ThrowByNextKindBVxHis = $CDB4 ; the X speed high byte by bit 0 of OBJ_START_ARG
ThrowByNextKindB:
    lda a:OBJ_START_ARG,x
    and #$01
    tay
    lda a:ThrowByNextKindBVxHis,y
    sta a:OBJ_VX_HI,x
    lda a:OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    eor #$FF
    inc a
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocity
    stz a:OBJ_VX_HI,x
    stz a:OBJ_VY_HI,x
    rts

; @routine 0A9E:5B6 PickTimersAtRandomB
; @run 71:CDB6
; WHAT IT DOES: PickTimersAtRandom in the overlay at sector 0A9E, with its table at $CDCA.
; HOW: The shared body.
; WAITS: no.
; Entry, exit: as PickTimersAtRandom.
PickTimersAtRandomBWorkEs = $CDCA ; four pairs by a random number: OBJ_WORK_E, OBJ_WORK_D
PickTimersAtRandomB:
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:PickTimersAtRandomBWorkEs,y
    sta a:OBJ_WORK_E,x
    lda a:PickTimersAtRandomBWorkEs+1,y
    sta a:OBJ_WORK_D,x
    rts

; @routine 0A9E:5D2 PickAngleAtRandomB
; @run 71:CDD2
; WHAT IT DOES: PickAngleAtRandom in the overlay at sector 0A9E, with its table at $CDE6.
; HOW: The shared body.
; WAITS: no.
; Entry, exit: as PickAngleAtRandom.
PickAngleAtRandomBWorkGs = $CDE6 ; four pairs by a random number: OBJ_WORK_G, OBJ_WORK_F
PickAngleAtRandomB:
    jsr VecNextRandom
    and #$03
    asl a
    tay
    lda a:PickAngleAtRandomBWorkGs,y
    sta a:OBJ_WORK_G,x
    lda a:PickAngleAtRandomBWorkGs+1,y
    sta a:OBJ_WORK_F,x
    rts

; @routine 117C:73A WalkWhileFrameChangesD
; @run 70:BF3A
; WHAT IT DOES: WalkWhileFrameChangesB in the overlay at sector 117C: lists at $BF56 plus Y, X
; speeds at $BF5A by f3510.
; HOW: StepObjectFrames, then ApplyVelocityX.
; WAITS: no.
; Entry, exit: as WalkWhileFrameChangesB.
WalkWhileFrameChangesDLists = $BF56 ; a list's address by index
WalkWhileFrameChangesDVxHis = $BF5A ; the X speed high bytes by the same index
WalkWhileFrameChangesD:
    lda a:WalkWhileFrameChangesDLists,y
    sta z:zTemp10
    lda a:WalkWhileFrameChangesDLists+1,y
    sta z:zTemp11
    jsr VecStepObjectFrames
    bcc WalkWhileFrameChangesD_at0
    ldy a:OBJ_WORK_E,x
    lda a:WalkWhileFrameChangesDVxHis,y
    sta a:OBJ_VX_HI,x
    jsr VecApplyVelocityX
WalkWhileFrameChangesD_at0:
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
; @routine 0259:2FE PlayHitSoundA
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $ABEE, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestA = $ABEE ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundA:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundA_at0
    dec a
    tay
    lda a:HitSoundsByRequestA,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundA_at0:
    rts

; @routine 0519:2FE PlayHitSoundB
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC23, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestB = $AC23 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundB:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundB_at0
    dec a
    tay
    lda a:HitSoundsByRequestB,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundB_at0:
    rts

; @routine 07D9:2FE PlayHitSoundC
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AB75, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestC = $AB75 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundC:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundC_at0
    dec a
    tay
    lda a:HitSoundsByRequestC,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundC_at0:
    rts

; @routine 0939:2FE PlayHitSoundD
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC35, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestD = $AC35 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundD:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundD_at0
    dec a
    tay
    lda a:HitSoundsByRequestD,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundD_at0:
    rts

; @routine 09E9:2FE PlayHitSoundE
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC17, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestE = $AC17 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundE:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundE_at0
    dec a
    tay
    lda a:HitSoundsByRequestE,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundE_at0:
    rts

; @routine 0BF9:2FE PlayHitSoundF
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC40, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestF = $AC40 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundF:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundF_at0
    dec a
    tay
    lda a:HitSoundsByRequestF,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundF_at0:
    rts

; @routine 0CA9:2FE PlayHitSoundG
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC64, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestG = $AC64 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundG:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundG_at0
    dec a
    tay
    lda a:HitSoundsByRequestG,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundG_at0:
    rts

; @routine 0D59:2FE PlayHitSoundH
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AD0A, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestH = $AD0A ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundH:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundH_at0
    dec a
    tay
    lda a:HitSoundsByRequestH,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundH_at0:
    rts

; @routine 0EB9:2FE PlayHitSoundI
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC98, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestI = $AC98 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundI:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundI_at0
    dec a
    tay
    lda a:HitSoundsByRequestI,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundI_at0:
    rts

; @routine 1019:2FE PlayHitSoundJ
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC74, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestJ = $AC74 ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundJ:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundJ_at0
    dec a
    tay
    lda a:HitSoundsByRequestJ,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundJ_at0:
    rts

; @routine 1179:2FE PlayHitSoundK
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC8E, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestK = $AC8E ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundK:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundK_at0
    dec a
    tay
    lda a:HitSoundsByRequestK,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundK_at0:
    rts

; @routine 16C9:2FE PlayHitSoundL
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $ABBE, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestL = $ABBE ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundL:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundL_at0
    dec a
    tay
    lda a:HitSoundsByRequestL,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundL_at0:
    rts

; @routine 0259:2C5 DropItemWhenHitF
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $ABC6
; (indexed by those bits minus one) picks the chance; the item comes from a table at $ABCE,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (most of the cases here) are NOT CHECKED; they wait for coverage
; (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestF = $ABC6 ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckF = $ABCE ; the item by the distance sum's low nibble and the request
DropItemWhenHitF:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestF,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckF,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 09E9:2C5 DropItemWhenHitG
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $ABEF
; (indexed by those bits minus one) picks the chance; the item comes from a table at $ABF7,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (most of the cases here) are NOT CHECKED; they wait for coverage
; (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestG = $ABEF ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckG = $ABF7 ; the item by the distance sum's low nibble and the request
DropItemWhenHitG:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestG,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckG,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 0A99:2C5 DropItemWhenHitH
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $AC44
; (indexed by those bits minus one) picks the chance; the item comes from a table at $AC4C,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (most of the cases here) are NOT CHECKED; they wait for coverage
; (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestH = $AC44 ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckH = $AC4C ; the item by the distance sum's low nibble and the request
DropItemWhenHitH:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestH,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckH,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

; @routine 0A99:2FE PlayHitSoundM
; @run 70:A2FE
; WHAT IT DOES: Plays the sound that bits 5 to 7 of the object's f31f8 ask for, when they are not
; zero and the object is on the first screen: a table of sounds at overlay address $AC7C, indexed
; by those bits minus one. Every stage overlay has its own copy with its own table.
; HOW: Shifts the byte right five times, masks three bits, indexes the table, and calls
; SoundIfOnFirstScreen.
; WAITS: no.
; Entry: X object, D clear. Exit: not played: A the masked bits, N, Z from them, C bit 4 of f31f8;
; played: as SoundIfOnFirstScreen leaves it (Y the table index).
HitSoundsByRequestM = $AC7C ; the sound by bits 5 to 7 of OBJ_31F8, less one
PlayHitSoundM:
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$07
    beq PlayHitSoundM_at0
    dec a
    tay
    lda a:HitSoundsByRequestM,y
    jsr VecSoundIfOnFirstScreen
PlayHitSoundM_at0:
    rts

; @routine 0CA9:2C5 DropItemWhenHitI
; @run 70:A2C5
; WHAT IT DOES: When the object has taken a hit of 5 or more and its f31f8 bits 2 to 4 are not
; zero, may drop an item: a random number under the limit in a table at overlay address $AC3C
; (indexed by those bits minus one) picks the chance; the item comes from a table at $AC44,
; indexed by the player distance sum's low nibble plus the bits minus one times $10; it starts in
; a free slot from $30 at the object's place. Every stage overlay has its own copy and tables.
; HOW: NextRandom, PlayerDistanceSum, FindFreeSlotFrom30, StartObjectAtPlace. The arms the draft
; reaches as untraced bytes (most of the cases here) are NOT CHECKED; they wait for coverage
; (PROCEDURE section 6).
; WAITS: no.
; Entry: X object, D clear. Exit: A, N, Z, C, V from the last compare, add or load that ran; Y the
; free slot (or the table index); X kept. Clobbers zTemp00.
DropChanceByRequestI = $AC3C ; the drop's limit by bits 2 to 4 of OBJ_31F8, less one
DropItemByLuckI = $AC44 ; the item by the distance sum's low nibble and the request
DropItemWhenHitI:
    lda a:OBJ_HIT_TAKEN,x
    cmp #$05
    bcc RichterStandStep1
    lda a:OBJ_HIT_REACTION,x
    lsr a
    lsr a
    and #$07
    beq RichterStandStep1
    dec a
    tay
    asl a
    asl a
    asl a
    asl a
    sta z:zTemp00
    jsr VecNextRandom
    cmp a:DropChanceByRequestI,y
    bcs RichterStandStep1
    jsr VecPlayerDistanceSum
    and #$0F
    clc
    adc z:zTemp00
    tay
    lda a:DropItemByLuckI,y
    sta z:zTemp00
    jsr VecFindFreeSlotFrom30
    bcc RichterStandStep1
    lda z:zTemp00
    jsr VecStartObjectAtPlace
    rts

