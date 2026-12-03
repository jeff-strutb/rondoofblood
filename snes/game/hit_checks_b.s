; What objects do on being hit, in the stage overlays' own routines (second part): asm/rondo/object/hit_checks_b.s converted for the SA-1.
; The tables are the disc's, read at build time.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
; The object-table words (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are native 16-bit words reached with the slot doubled in X (SLOT2X / SLOTY2XF, X and Y kept).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export MarkWhenPlayerNear0EBD, HitToState4Frame0EBD, HitSoundAndSix0EBF, StartSixAt0EBF
.export HitToState4_101B, HitToState11_101B, HitSoundToState4_101C, HitBoxSizeByFrame101C
.export CycleWhileUnderState2_101C, HitBringDownSlots101C, ToState4WhenPlayerClose101D, HitToState5_101D
.export HitToState2Frame101E, HitToState4_12DB, DropAndShake12DD, HitStopAll12DD
.export HalveWhenHit12DE, HitStopAll12DE, HitSpawn92_161B, HitHold32_161B
.export HitToState7_161C, SpawnAtRandom18DB, HealthByFirstHit18DB

.segment "CODE"
.a8
.i8

; X := the slot in Y doubled, the old X on the stack; A lost, every flag kept (the counterpart of slot.inc's SLOT2F).
.macro SLOTY2XF
    phx
    php
    tya
    asl a
    tax
    plp
.endmacro


; @original MarkWhenPlayerNear0EBD 71:C44D
; WHAT IT DOES: While OBJ_WORK_G's bit 7 is clear, sets it to 1 once the player is within $30 dots along X (Stage 09's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last call, compare or load; X kept.
MarkWhenPlayerNear0EBD:
.a8
.i8
    lda OBJ_WORK_G,x
    bmi @at0
    CALL VecDistanceXToPlayer
    cmp #$30
    bcs @at0
    lda #$01
    sta OBJ_WORK_G,x
@at0:
    rts

; @original HitToState4Frame0EBD 71:C45F
; WHAT IT DOES: Under state 4, once hit: frame $05, no vertical speed, state 4, substate 0 and the hit box off.
; HOW: The tests and stores in turn.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
HitToState4Frame0EBD:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$05
    sta OBJ_FRAME,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_ON,x
@at0:
    rts

; @original HitSoundAndSix0EBF 71:D0EB
; WHAT IT DOES: Once hit, not yet in state 6 (Stage 09's overlay): sound $C7, six pieces, the hit box off, the animation restarted,
; state 6.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: A 6 or as the test; C from the state's compare; X kept.
; The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
HitSoundAndSix0EBF:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$06
    beq @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$C7
    CALL VecSoundCommand
    jsr StartSixAt0EBF
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$06
    sta OBJ_STATE,x
@at0:
    rts

; @original StartSixAt0EBF 71:D110
; WHAT IT DOES: Starts six kind $3E objects at this place in free slots from $30, each with its OBJ_WORK_D, OBJ_WORK_E and speed
; high bytes from the table at $D146 (Stage 09's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: X kept; as the last compare, or C clear with no free slot.
; StartSixAt0EBFPieces: four bytes per piece: OBJ_WORK_D, OBJ_WORK_E, X and Y speed high bytes
; @disc load scene 60
; @disc bytes StartSixAt0EBFPieces 71:D146 24
StartSixAt0EBF:
.a8
.i8
    CLY_KEEP
@at1:
    sty <zSpreadCount
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$3E
    CALL VecStartObjectAtPlace
    stx <zSpreadSource
    lda <zSpreadCount
    asl a
    asl a
    tax
    lda StartSixAt0EBFPieces,x
    sta OBJ_WORK_D,y
    lda StartSixAt0EBFPieces+1,x
    sta OBJ_WORK_E,y
    lda StartSixAt0EBFPieces+2,x
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_VX+1,x
    XKEEP
    lda StartSixAt0EBFPieces+3,x
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
    sta OBJ_VY+1,x
    XKEEP
    ldx <zSpreadSource
    ldy <zSpreadCount
    iny
    cpy #$06
    bcc @at1
@at0:
    rts

; @original HitToState4_101B 70:B088
; WHAT IT DOES: Once hit, an object under state 4 goes to state 4 (Stage 0A's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
HitToState4_101B:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original HitToState11_101B 70:B46C
; WHAT IT DOES: Under state 11, once hit: state 11 and substate 0.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
HitToState11_101B:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$0B
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$0B
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitSoundToState4_101C 70:BAAE
; WHAT IT DOES: Once hit (Stage 0A's overlay): sound $DD and state 4.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: A 4 or 0; X kept.
; The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
HitSoundToState4_101C:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$DD
    CALL VecSoundCommand
    lda #$04
    sta OBJ_STATE,x
@at0:
    rts

; @original HitBoxSizeByFrame101C 70:BAC0
; WHAT IT DOES: Gives the object the hit box size of its frame, from $74 on (Stage 0A's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: A the half height, N and Z from it, Y the size's offset, C from the shift, V from the subtract.
; HitBoxSizeByFrame101CSizes: a size number by frame less $74
; @disc load scene 66
; @disc bytes HitBoxSizeByFrame101CSizes 70:BAD9 40
; HitBoxSizeByFrame101CHalves: half width and half height by size number
; @disc load scene 66
; @disc bytes HitBoxSizeByFrame101CHalves 70:BB01 6
HitBoxSizeByFrame101C:
.a8
.i8
    lda OBJ_FRAME,x
    sec
    sbc #$74
    tay
    lda HitBoxSizeByFrame101CSizes,y
    asl a
    tay
    lda HitBoxSizeByFrame101CHalves,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxSizeByFrame101CHalves+1,y
    sta OBJ_HITBOX_HALF_H,x
    rts

; @original CycleWhileUnderState2_101C 70:BF90
; WHAT IT DOES: The first of its kind (OBJ_START_ARG 0), from state 2 (Stage 0A's overlay): every 224 frames OBJ_WORK_M names the
; next of 14 slots from the table at $BFD2 (at once again when slot $11 plus it is not kind $36), else $FF.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load; X kept.
; CycleWhileUnderState2_101COrder: the slot offsets in turn, 14
; @disc load scene 66
; @disc bytes CycleWhileUnderState2_101COrder 70:BFD2 14
CycleWhileUnderState2_101C:
.a8
.i8
    lda OBJ_START_ARG,x
    bne @at0
    lda OBJ_STATE,x
    cmp #$02
    bcc @at0
    lda #$FF
    sta OBJ_WORK_M,x
    dec OBJ_WORK_I,x
    bne @at0
    lda #$E0
    sta OBJ_WORK_I,x
    ldy OBJ_WORK_L,x
    lda CycleWhileUnderState2_101COrder,y
    sta OBJ_WORK_M,x
    clc
    adc #$11
    tay
    lda OBJ_KIND,y
    cmp #$36
    beq @at1
    lda #$01
    sta OBJ_WORK_I,x
@at1:
    inc OBJ_WORK_L,x
    lda OBJ_WORK_L,x
    cmp #$0E
    bcc @at0
    stz OBJ_WORK_L,x
@at0:
    rts

; @original HitBringDownSlots101C 70:BFE0
; WHAT IT DOES: Under state 4, once hit (Stage 0A's overlay): slot $11 plays sounds $DE and $FE and marks slots $12 to $1D hit
; (OBJ_HIT_TAKEN 5, OBJ_WORK_N 1); the object stops, its hit box off, state 4.
; HOW: The tests and stores in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last test or load; X kept.
; The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
HitBringDownSlots101C:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    cpx #$11
    bne @at1
    lda #$DE
    CALL VecSoundCommand
    lda #$FE
    CALL VecSoundCommand
    ldy #$12
@at2:
    lda #$05
    sta OBJ_HIT_TAKEN,y
    lda #$01
    sta OBJ_WORK_N,y
    iny
    cpy #$1E
    bne @at2
@at1:
    stz OBJ_HITBOX_ON,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original ToState4WhenPlayerClose101D 71:C40F
; WHAT IT DOES: Under state 4, with the player within 8 dots along X and $20 along Y (Stage 0A's overlay): sound $D7, the animation
; restarted, state 4.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last call or compare; X kept.
; The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
ToState4WhenPlayerClose101D:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    CALL VecDistanceXToPlayer
    cmp #$08
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$20
    bcs @at0
    lda #$D7
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitToState5_101D 71:C438
; WHAT IT DOES: Under state 5, once hit (Stage 0A's overlay): the hit box off, OBJ_WORK_G $60, frame 1, state 5, substate 0.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
HitToState5_101D:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_HITBOX_ON,x
    lda #$60
    sta OBJ_WORK_G,x
    lda #$01
    sta OBJ_FRAME,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitToState2Frame101E 71:CE8F
; WHAT IT DOES: Under state 2, once hit: frame $21, no vertical speed, state 2, substate 0 and the hit box off.
; HOW: The tests and stores in turn.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
HitToState2Frame101E:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$02
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$21
    sta OBJ_FRAME,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda #$02
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_ON,x
@at0:
    rts

; @original HitToState4_12DB 70:B43A
; WHAT IT DOES: Under state 4, once hit: state 4 and substate 0.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load left them; C from the state's compare; X and V kept.
HitToState4_12DB:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original DropAndShake12DD 71:C37F
; WHAT IT DOES: While OBJ_WORK_I counts, every fourth frame of OBJ_WORK_D a kind $36 object starts at its place; else a hit of 5
; or more under state 5 starts the count and halves OBJ_WORK_F (Stage 0C's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test, call or shift; X kept.
DropAndShake12DD:
.a8
.i8
    lda OBJ_WORK_I,x
    beq @at0
    dec OBJ_WORK_I,x
    lda OBJ_WORK_D,x
    and #$03
    bne @at1
    CALL VecFindFreeSlotFrom30
    bcc @at1
    lda #$36
    JUMP VecStartObjectAtPlace
@at0:
    lda OBJ_STATE,x
    cmp #$05
    bcs @at1
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at1
    lda #$08
    sta OBJ_WORK_I,x
    lsr OBJ_WORK_F,x
@at1:
    rts

; @original HitStopAll12DD 71:C3AF
; WHAT IT DOES: Under state 5, once hit (Stage 0C's overlay): slot $11 cleared, the raster effect off, the object stopped
; with no hit box, its animation restarted, state 5.
; HOW: The tests and stores in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: A 5 or as the test; Y $11 when taken; X kept.
HitStopAll12DD:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    ldy #$11
    CALL VecClearObjectInY
    stz <zRasterEffect
    stz <zRasterArg
    stz OBJ_HITBOX_ON,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HalveWhenHit12DE 71:CA73
; WHAT IT DOES: Under state 5, a hit of 5 or more halves OBJ_WORK_F (Stage 0C's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last compare or the shift; X and Y kept.
HalveWhenHit12DE:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc @at0
    lsr OBJ_WORK_F,x
@at0:
    rts

; @original HitStopAll12DE 71:CA85
; WHAT IT DOES: Under state 5, once hit (Stage 0C's overlay): slot $11 cleared, the water line off, the object stopped
; with no hit box, its animation restarted, state 5.
; HOW: The tests and stores in turn.
; 16-bit: OBJ_VX, OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: A 5 or as the test; Y $11 when taken; X kept.
HitStopAll12DE:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$05
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    ldy #$11
    CALL VecClearObjectInY
    stz OBJ_HITBOX_ON,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VX,x
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    stz LevelYHi
    stz RasterWaterWanted
    lda #$05
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitSpawn92_161B 70:B341
; WHAT IT DOES: Under state 4, once hit (Stage 0E's overlay): the next slot cleared and started as kind $92 at this place, rising,
; not hit-tested for 22 frames; this object takes frame 9, state 4 and no hit box.
; HOW: The tests and stores in turn.
; 16-bit: OBJ_VY as native words (rep #$20, the slot doubled in Y or X where indexed); no A, N or Z the original left from the high byte is read after the runs.
; Entry: X object. Exit: A 4 or as the test; Y the next slot; X kept.
HitSpawn92_161B:
.a8
.i8
    lda OBJ_STATE,x
    cmp #$04
    bcs @at0
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$92
    CALL VecStartObjectAtPlace
    SLOTY2XF
    rep #$20
.a16
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda #$16
    sta OBJ_INVULN_TIMER,y
    lda #$09
    sta OBJ_FRAME,x
    SLOT2X
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    XKEEP
    lda #$04
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
    stz OBJ_HITBOX_ON,x
@at0:
    rts

; @original HitHold32_161B 70:B625
; WHAT IT DOES: Once hit (Stage 0E's overlay): the hit box off, OBJ_WORK_H 32, frame 0, state 3.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: A 3 or 0; X, Y, C and V kept.
HitHold32_161B:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    stz OBJ_HITBOX_ON,x
    lda #$20
    sta OBJ_WORK_H,x
    stz OBJ_FRAME,x
    lda #$03
    sta OBJ_STATE,x
@at0:
    rts

; @original HitToState7_161C 70:BAEF
; WHAT IT DOES: Once hit, under state 7 (Stage 0E's overlay): the sound OBJ_WORK_K names (table at $BB18) when on the first screen,
; the hit box off, the animation restarted, state 7.
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or load; X kept.
; The Y the sound command pushes and pulls back is given as 0: nothing reads that stack byte.
; HitToState7_161CSounds: the sound by OBJ_WORK_K
; @disc load scene 81
; @disc bytes HitToState7_161CSounds 70:BB18 2
HitToState7_161C:
.a8
.i8
    lda OBJ_HIT_STATUS,x
    and #$80
    beq @at0
    lda OBJ_STATE,x
    cmp #$07
    bcs @at0
    ldy OBJ_WORK_K,x
    lda HitToState7_161CSounds,y
    CALL VecSoundIfOnFirstScreen
    stz OBJ_HITBOX_ON,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$07
    sta OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnAtRandom18DB 70:B6FE
; WHAT IT DOES: One time in 32, starts a kind $32 object at this place in the first empty slot from $40 to $4F (Stage 10's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: A 0 and as the last call, or as the random's mask or the last compare; X kept.
SpawnAtRandom18DB:
.a8
.i8
    CALL VecNextRandom
    and #$1F
    bne @at0
    ldy #$40
@at2:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$50
    bcc @at2
@at0:
    rts
@at1:
    CALL VecClearObjectInY
    lda #$32
    CALL VecStartObjectAtPlace
    rts

; @original HealthByFirstHit18DB 70:B71B
; WHAT IT DOES: The first of slots $11 to $13 with a hit of 5 or more gives this object's OBJ_HURT_TIMER half the table's byte for
; it (Stage 10's overlay).
; HOW: The tests and stores in turn.
; Entry: X object. Exit: as the last test or the shift; X kept.
; HealthByFirstHit18DBHitTimes: a time by the hit
; @disc load scene 87
; @disc bytes HealthByFirstHit18DBHitTimes 70:A27D 16
HealthByFirstHit18DB:
.a8
.i8
    ldy #$11
@at1:
    lda OBJ_HIT_TAKEN,y
    bne @at0
    iny
    cpy #$14
    bcc @at1
    rts
@at0:
    cmp #$05
    bcc @at2
    tay
    lda HealthByFirstHit18DBHitTimes,y
    lsr a
    sta OBJ_HURT_TIMER,x
@at2:
    rts

