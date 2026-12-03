; One frame of hit testing: asm/rondo/object/hit_test.s converted for the SA-1 (the stage group whose hit test is
; at $9466; the other group's copies, which Stage 0 never runs, are not converted). Conventions:
; snes/game/player_input.s's head; snes/game/objects.s for the words reached by the slot doubled.
;
; The hit test ends by an indirect jump to a handler by the hit slot's value, through zTemp00-01. The original
; leaves the handler's address there; the port jumps through its own table (HitTestObjectJump, the handlers'
; addresses less one, to RTS to) and leaves the original's address in zTemp00-01 too, from the disc's table
; (HitTestObjectHandlers, tools/snes/logic/gamedata.py, which checks that its words are the ones the port's
; table is written for): those two bytes are state the proof compares.

.p816
.include "state.inc"

.export HitTestAllObjects, HitTestObject, HitStoreHandler, HitStoreHandler_at0, HitReportHandler
.export HitReportHandlerStore, HitTestAllObjectsLong, HitTestObjectLong, HitTestObjectLongB, HitStoreHandlerLong
.export HitStoreHandlerLong_at0, HitReportHandlerLong, HitReportHandlerLongStore

.import ComputeHitboxPositions, ComputeHitboxPositionsLong, HitTestObjectHandlers
.import StageHitReportLow, StageHitReportHigh, StageHitReportTop

.export NoRoutine24_986D, NoRoutine24_9899
.segment "CODE"
.a8
.i8

; @original HitTestAllObjects 6B:93F8
; WHAT IT DOES: One frame of hit testing: places the first sixteen hitboxes and tests the objects from $57
; down to $10, clearing the hit-taken byte of each whose timer is running and counting that timer down.
; HOW: ComputeHitboxPositions, then HitTestObject for each object.
; Entry: X kept on the stack. Exit: as the last object left it; X kept, C 0.
HitTestAllObjects:
.a8
.i8
    phx
    CALL ComputeHitboxPositions
    ldx #$57
@next:
    jsr HitTestObject
    lda OBJ_INVULN_TIMER,x
    beq @idle
    stz OBJ_HIT_TAKEN,x
    dec OBJ_INVULN_TIMER,x
@idle:
    dex
    cpx #$10
    bcs @next
    plx
    rts

; @original HitTestObject 6B:9466
; WHAT IT DOES: Tests the object X's hitbox against the hitboxes of the other side's sixteen slots (an object
; with its high bit set in hitbox_on tests the first, the rest the last) and, on the first overlap, runs the
; handler its kind names.
; HOW: The hitbox is placed by its offsets, mirrored when the object faces left; each live slot not already hit
; is compared by the sum of the half sizes on both axes. The object's X and Y words are read by Y, doubled
; from the slot (Y pushed, and pulled where the original's Y is still the caller's, with N and Z set from A
; again). The handler is reached as the head of this file says, with A the table word's high byte and Y the
; hit slot as the original has them.
; The hitbox's place on each axis is the offset sign-extended to 16 bits (AND, EOR, SEC/SBC $0080) and added to the object's word by one 16-bit add: C, V, N as the original's high-byte add; the low byte goes to WorkByteA/B and XBA makes A the sum's high byte again, so the BNE and the off-screen exit (A, N, Z, C, V) are the original's. zTemp00, the original's scratch sign byte, is no longer written.
; Entry: X the object. Exit: with no hit A the last value, Y $FF, N set; with one, as the handler.
HitTestObject:
.a8
.i8
    stz OBJ_HIT_TAKEN,x
    lda OBJ_HITBOX_ON,x
    bne @has_box
    jmp @return
@has_box:
    lda OBJ_HITBOX_HALF_W,x
    ora OBJ_HITBOX_HALF_H,x
    bne @sized
    jmp @return
@sized:
    phy
    txa
    asl a
    tay
    lda OBJ_HITBOX_DX,x
    sta <zTemp01
    lda OBJ_FACING_LEFT,x
    beq @facing_right
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
@facing_right:
    lda <zTemp01
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta WorkByteA
    xba
    bne @off_screen
    lda OBJ_HITBOX_DY,x
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_Y,y
    sep #$20
.a8
    sta WorkByteB
    xba
    bne @off_screen
    ply
    lda OBJ_HITBOX_ON,x
    bpl @tests_last
    ldy #$00
    bra @test
@tests_last:
    ldy #$0F
@test:
    lda OBJ_HITBOX_ON,y
    beq @next_slot
    lda HitboxHi,y
    bne @next_slot
    lda OBJ_HITBOX_HALF_W,x
    clc
    adc OBJ_HITBOX_HALF_W,y
    sta StreamStepLo
    lda OBJ_HITBOX_HALF_H,x
    clc
    adc OBJ_HITBOX_HALF_H,y
    sta StreamStepHi
    lda WorkByteA
    sec
    sbc HitboxXLo,y
    bcs @across
    eor #$FF
    inc a
@across:
    cmp StreamStepLo
    bcs @next_slot
    lda WorkByteB
    sec
    sbc HitboxYLo,y
    bcs @down
    eor #$FF
    inc a
@down:
    cmp StreamStepHi
    bcc @hit
@next_slot:
    dey
    bpl @test
@return:
    rts
@off_screen:
    ply
    ora #$00                    ; N and Z from the sum again (PLY took them); C and V are the add's
    rts
@hit:
    txa
    sta OBJ_WORK_O,y
    sty zHitSlot
    lda OBJ_WORK_N,y
    bne @handler
    jmp HitStoreHandler_at0
@handler:
    dec a
    asl a
    tay
    rep #$20
.a16
    lda HitTestObjectHandlers,y
    sta <zTemp00
    lda HitTestObjectJump,y
    pha
    sep #$20
.a8
    lda <zTemp01
    ldy zHitSlot
    rts

; The handlers by the hit slot's value less 1, each one less than the address to jump to: the disc's table at $9525
; ($9543 HitStoreHandler four times, $9568 HitReportHandler, $955B StageHitReportLow, $9580 the tail of
; HitReportHandler, $9593 StageHitReportTop, $9587 StageHitReportHigh, then $9568, $9568, $9580, $9568 three
; times); tools/snes/logic/gamedata.py checks the disc's words.
HitTestObjectJump:
    .addr HitStoreHandler-1, HitStoreHandler-1, HitStoreHandler-1, HitStoreHandler-1
    .addr HitReportHandler-1, NEAR_StageHitReportLow-1, HitReportHandlerStore-1, NEAR_StageHitReportTop-1
    .addr NEAR_StageHitReportHigh-1, HitReportHandler-1, HitReportHandler-1, HitReportHandlerStore-1
    .addr HitReportHandler-1, HitReportHandler-1, HitReportHandler-1

; @original HitStoreHandler 6B:9543
; WHAT IT DOES: What a hit does for the kinds that take the hit's value: the hit slot's value goes into the
; object's hit-taken byte, and when slot 0's hit-taken byte was empty it is given the object's own two stored
; bytes.
; HOW: The entry of the hit test's jump table for the first four kinds.
; Entry: X the object, Y the hit slot. Exit: A the last byte loaded, N and Z from it. C and V kept.
HitStoreHandler:
.a8
.i8
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
    lda OBJ_HIT_TAKEN
    bne HitStoreHandler_at0
    lda OBJ_WORK_C,x
    sta OBJ_HIT_TAKEN
    lda OBJ_WORK_B,x
    sta OBJ_HEALTH
HitStoreHandler_at0:
    rts

; @original HitReportHandler 6B:9568
; WHAT IT DOES: What a hit does for the kinds that report it: the hit's position (the two work bytes and the
; other side's hitbox position) go to the stage hit report, and the hit slot's value to the object's hit-taken
; byte.
; HOW: Four copies into StageHitReport, then the same store as HitStoreHandler's first (HitReportHandlerStore,
; the jump table's entry $9580 for the kinds that store only).
; Entry: X the object, Y the hit slot. Exit: A the value stored, N and Z from it. C and V kept.
HitReportHandler:
.a8
.i8
    lda WorkByteA
    sta StageHitReport
    lda WorkByteB
    sta StageHitReport+1
    lda HitboxXLo+3
    sta StageHitReport+2
    lda HitboxYLo+3
    sta StageHitReport+3
HitReportHandlerStore:
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
    rts

; @original HitTestAllObjectsLong 6B:970A
; WHAT IT DOES: HitTestAllObjects for the other stage group, whose hit test is at $9778.
; HOW: The same code at other run addresses, calling ComputeHitboxPositionsLong and HitTestObjectLong.
; Entry, exit: as HitTestAllObjects.
HitTestAllObjectsLong:
.a8
.i8
    phx
    CALL ComputeHitboxPositionsLong
    ldx #$57
@next:
    jsr HitTestObjectLong
    lda OBJ_INVULN_TIMER,x
    beq @idle
    stz OBJ_HIT_TAKEN,x
    dec OBJ_INVULN_TIMER,x
@idle:
    dex
    cpx #$10
    bcs @next
    plx
    rts

; @original HitTestObjectLong 6B:9778
; WHAT IT DOES: HitTestObject for the other stage group, which keeps its hit test at $9778 and its handlers at $9855 and $987A
; (the overlay at sector 18CF keeps the same code and the same table: HitTestObjectLongB is its copy).
; HOW: The same code as HitTestObject with its own table (HitTestObjectLongJump, the disc's words at $9837 and the port's addresses,
; as HitTestObject's two).
; The hitbox's place on each axis is the offset sign-extended to 16 bits (AND, EOR, SEC/SBC $0080) and added to the object's word by one 16-bit add: C, V, N as the original's high-byte add; the low byte goes to WorkByteA/B and XBA makes A the sum's high byte again, so the BNE and the off-screen exit (A, N, Z, C, V) are the original's. zTemp00, the original's scratch sign byte, is no longer written.
; Entry, exit: as HitTestObject.
; @disc load scene 24
; @disc words HitTestObjectLongHandlers 6B:9837 15
; @disc rets HitTestObjectLongJump 6B:9837 15 pick=9855:HitStoreHandlerLong,986D:NoRoutine24_986D,987A:HitReportHandlerLong,9892:HitReportHandlerLongStore,9899:NoRoutine24_9899,98A5:HitKindFromBit7
HitTestObjectLong:
.a8
.i8
    stz OBJ_HIT_TAKEN,x
    lda OBJ_HITBOX_ON,x
    bne @has_box
    jmp @return
@has_box:
    lda OBJ_HITBOX_HALF_W,x
    ora OBJ_HITBOX_HALF_H,x
    bne @sized
    jmp @return
@sized:
    phy
    txa
    asl a
    tay
    lda OBJ_HITBOX_DX,x
    sta <zTemp01
    lda OBJ_FACING_LEFT,x
    beq @facing_right
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
@facing_right:
    lda <zTemp01
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta WorkByteA
    xba
    bne @off_screen
    lda OBJ_HITBOX_DY,x
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_Y,y
    sep #$20
.a8
    sta WorkByteB
    xba
    bne @off_screen
    ply
    lda OBJ_HITBOX_ON,x
    bpl @tests_last
    ldy #$00
    bra @test
@tests_last:
    ldy #$0F
@test:
    lda OBJ_HITBOX_ON,y
    beq @next_slot
    lda HitboxHi,y
    bne @next_slot
    lda OBJ_HITBOX_HALF_W,x
    clc
    adc OBJ_HITBOX_HALF_W,y
    sta StreamStepLo
    lda OBJ_HITBOX_HALF_H,x
    clc
    adc OBJ_HITBOX_HALF_H,y
    sta StreamStepHi
    lda WorkByteA
    sec
    sbc HitboxXLo,y
    bcs @across
    eor #$FF
    inc a
@across:
    cmp StreamStepLo
    bcs @next_slot
    lda WorkByteB
    sec
    sbc HitboxYLo,y
    bcs @down
    eor #$FF
    inc a
@down:
    cmp StreamStepHi
    bcc @hit
@next_slot:
    dey
    bpl @test
@return:
    rts
@off_screen:
    ply
    ora #$00                    ; N and Z from the sum again (PLY took them); C and V are the add's
    rts
@hit:
    txa
    sta OBJ_WORK_O,y
    sty zHitSlot
    lda OBJ_WORK_N,y
    bne @handler
    jmp HitStoreHandlerLong_at0
@handler:
    dec a
    asl a
    tay
    rep #$20
.a16
    lda HitTestObjectLongHandlers,y
    sta <zTemp00
    lda HitTestObjectLongJump,y
    pha
    sep #$20
.a8
    lda <zTemp01
    ldy zHitSlot
    rts

; @original HitTestObjectLongB 6B:9778
; WHAT IT DOES: HitTestObjectLong for the overlay at sector 18CF, whose bytes the intake keeps apart from the other overlays' because
; its handler table and what follows it differ in the listing: the code and the table's words are the same.
; HOW: The same code as HitTestObjectLong with its table (HitTestObjectLongJump); the branch it makes at its end to the RTS at $986C of
; its overlay is a branch to the RTS of this routine.
; The hitbox's place on each axis is the offset sign-extended to 16 bits (AND, EOR, SEC/SBC $0080) and added to the object's word by one 16-bit add: C, V, N as the original's high-byte add; the low byte goes to WorkByteA/B and XBA makes A the sum's high byte again, so the BNE and the off-screen exit (A, N, Z, C, V) are the original's. zTemp00, the original's scratch sign byte, is no longer written.
; Entry, exit: as HitTestObject.
HitTestObjectLongB:
.a8
.i8
    stz OBJ_HIT_TAKEN,x
    lda OBJ_HITBOX_ON,x
    bne @has_box
    jmp @return
@has_box:
    lda OBJ_HITBOX_HALF_W,x
    ora OBJ_HITBOX_HALF_H,x
    bne @sized
    jmp @return
@sized:
    phy
    txa
    asl a
    tay
    lda OBJ_HITBOX_DX,x
    sta <zTemp01
    lda OBJ_FACING_LEFT,x
    beq @facing_right
    lda <zTemp01
    eor #$FF
    inc a
    sta <zTemp01
@facing_right:
    lda <zTemp01
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_X,y
    sep #$20
.a8
    sta WorkByteA
    xba
    bne @off_screen
    lda OBJ_HITBOX_DY,x
    rep #$20
.a16
    and #$00FF
    eor #$0080
    sec
    sbc #$0080
    clc
    adc OBJ_Y,y
    sep #$20
.a8
    sta WorkByteB
    xba
    bne @off_screen
    ply
    lda OBJ_HITBOX_ON,x
    bpl @tests_last
    ldy #$00
    bra @test
@tests_last:
    ldy #$0F
@test:
    lda OBJ_HITBOX_ON,y
    beq @next_slot
    lda HitboxHi,y
    bne @next_slot
    lda OBJ_HITBOX_HALF_W,x
    clc
    adc OBJ_HITBOX_HALF_W,y
    sta StreamStepLo
    lda OBJ_HITBOX_HALF_H,x
    clc
    adc OBJ_HITBOX_HALF_H,y
    sta StreamStepHi
    lda WorkByteA
    sec
    sbc HitboxXLo,y
    bcs @across
    eor #$FF
    inc a
@across:
    cmp StreamStepLo
    bcs @next_slot
    lda WorkByteB
    sec
    sbc HitboxYLo,y
    bcs @down
    eor #$FF
    inc a
@down:
    cmp StreamStepHi
    bcc @hit
@next_slot:
    dey
    bpl @test
@return:
    rts
@off_screen:
    ply
    ora #$00                    ; N and Z from the sum again (PLY took them); C and V are the add's
    rts
@hit:
    txa
    sta OBJ_WORK_O,y
    sty zHitSlot
    lda OBJ_WORK_N,y
    bne @handler
    jmp @return
@handler:
    dec a
    asl a
    tay
    rep #$20
.a16
    lda HitTestObjectLongHandlers,y
    sta <zTemp00
    lda HitTestObjectLongJump,y
    pha
    sep #$20
.a8
    lda <zTemp01
    ldy zHitSlot
    rts

; @original HitStoreHandlerLong 6B:9855
; WHAT IT DOES: HitStoreHandler in 05BF's group of stage overlays: the hit slot's value into the object's hit-taken byte, and slot 0's
; given the object's two stored bytes when its own was empty.
; HOW: The same instructions as HitStoreHandler, the entry of HitTestObjectLong's table for the first four kinds.
; Entry: X the object, Y the hit slot. Exit: A the last byte loaded, N and Z from it. C and V kept.
HitStoreHandlerLong:
.a8
.i8
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
    lda OBJ_HIT_TAKEN
    bne HitStoreHandlerLong_at0
    lda OBJ_WORK_C,x
    sta OBJ_HIT_TAKEN
    lda OBJ_WORK_B,x
    sta OBJ_HEALTH
HitStoreHandlerLong_at0:
    rts

; @original HitReportHandlerLong 6B:987A
; WHAT IT DOES: HitReportHandler in 05BF's group of stage overlays: the hit's position to the stage hit report and the hit slot's value to
; the object's hit-taken byte.
; HOW: The same instructions as HitReportHandler; HitReportHandlerLongStore is the table's entry for the kinds that store only.
; Entry: X the object, Y the hit slot. Exit: A the value stored, N and Z from it. C and V kept.
HitReportHandlerLong:
.a8
.i8
    lda WorkByteA
    sta StageHitReport
    lda WorkByteB
    sta StageHitReport+1
    lda HitboxXLo+3
    sta StageHitReport+2
    lda HitboxYLo+3
    sta StageHitReport+3
HitReportHandlerLongStore:
    lda OBJ_WORK_N,y
    sta OBJ_HIT_TAKEN,x
    rts

; @original NoRoutine24_986D 6B:986D
; WHAT IT DOES: A handler the stage group's table names that the disassembly has no routine for: the dissolve phase P from bit 0 of OBJ_PACE
; plus 1; when it is not 2 the hit is reported and stored as HitReportHandlerLong does.
; HOW: Converted from the disc bytes; the report is HitReportHandlerLong.
; Entry: X the object, Y the hit slot. Exit: as HitReportHandlerLong, or A 2 and Z set.
NoRoutine24_986D:
.a8
.i8
    lda OBJ_PACE,x
    and #$01
    inc a
    sta OBJ_WORK_P,y
NoRoutine24_986D_at76:
    cmp #$02
    beq @done
    jmp HitReportHandlerLong
@done:
    rts

; @original NoRoutine24_9899 6B:9899
; WHAT IT DOES: As NoRoutine24_986D with the phase taken from bit 1 of OBJ_PACE.
; HOW: Converted from the disc bytes; it joins NoRoutine24_986D at its compare.
; Entry: X the object, Y the hit slot. Exit: as NoRoutine24_986D.
NoRoutine24_9899:
.a8
.i8
    lda OBJ_PACE,x
    and #$02
    lsr a
    inc a
    sta OBJ_WORK_P,y
    bra NoRoutine24_986D_at76
