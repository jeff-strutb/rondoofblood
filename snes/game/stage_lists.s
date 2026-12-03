; asm/rondo/system/stage_lists.s converted for the SA-1: ExpandStageLists in each of the 22 stage overlays (the same code; each
; overlay's record table and records are its own, read from the disc at build time). Conventions: snes/game/player_input.s's
; head; snes/game/CONVENTIONS.md.
;
; The list buffer (the original's $7D00-$7FFF) is in BW-RAM bank $42 (SaveBuffer, state.inc), reached with long addresses; the
; record's destination words are the original's addresses ($7D00 up), kept as the original has them in zTemp02-03 and
; taken from $7D00 where the buffer is written.

.p816
.include "state.inc"

.export ExpandStageLists16BD, ExpandStageLists
.export ExpandStageLists024D, ExpandStageListsB, ExpandStageListsC, ExpandStageListsD, ExpandStageListsE, ExpandStageListsF, ExpandStageListsG, ExpandStageListsH, ExpandStageListsI, ExpandStageListsJ, ExpandStageListsK, ExpandStageListsL, ExpandStageListsM, ExpandStageListsN, ExpandStageListsO, ExpandStageListsP, ExpandStageListsQ, ExpandStageListsR, ExpandStageListsS, ExpandStageListsT, ExpandStageListsU, ExpandStageListsV

.segment "CODE"
.a8
.i8

; @original ExpandStageLists 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageLists024D:               ; Stage 0's program (024D); ExpandStageLists chooses the loaded program's copy (stage_program_dispatch.s)
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecords,y
    sta <zTemp00
    lda StageListRecords+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsB 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9C28.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsB:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsB,y
    sta <zTemp00
    lda StageListRecordsB+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsC 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9E7F.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsC:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsC,y
    sta <zTemp00
    lda StageListRecordsC+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsD 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9F43.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsD:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsD,y
    sta <zTemp00
    lda StageListRecordsD+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsE 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9CDA.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsE:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsE,y
    sta <zTemp00
    lda StageListRecordsE+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsF 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9E65.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsF:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsF,y
    sta <zTemp00
    lda StageListRecordsF+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsG 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9CD9.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsG:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsG,y
    sta <zTemp00
    lda StageListRecordsG+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsH 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9EAC.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsH:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsH,y
    sta <zTemp00
    lda StageListRecordsH+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsI 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9CB0.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsI:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsI,y
    sta <zTemp00
    lda StageListRecordsI+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsJ 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9E77.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsJ:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsJ,y
    sta <zTemp00
    lda StageListRecordsJ+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsK 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9CC7.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsK:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsK,y
    sta <zTemp00
    lda StageListRecordsK+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsL 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9E7A.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsL:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsL,y
    sta <zTemp00
    lda StageListRecordsL+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsM 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9CEB.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsM:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsM,y
    sta <zTemp00
    lda StageListRecordsM+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsN 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9EA8.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsN:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsN,y
    sta <zTemp00
    lda StageListRecordsN+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsO 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9DFA.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsO:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsO,y
    sta <zTemp00
    lda StageListRecordsO+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsP 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9F1D.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsP:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsP,y
    sta <zTemp00
    lda StageListRecordsP+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsQ 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9C78.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsQ:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsQ,y
    sta <zTemp00
    lda StageListRecordsQ+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsR 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9F07.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsR:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsR,y
    sta <zTemp00
    lda StageListRecordsR+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsS 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9C7D.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsS:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsS,y
    sta <zTemp00
    lda StageListRecordsS+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsT 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9F3D.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsT:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsT,y
    sta <zTemp00
    lda StageListRecordsT+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageListsU 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9CA8.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsU:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsU,y
    sta <zTemp00
    lda StageListRecordsU+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageLists of program 16BD (secret stage 0E) 6B:9277
; WHAT IT DOES: As ExpandStageListsU, with this overlay's table of records at $9F43 (one section: its record at $9E09, 52 bytes to its $FF).
; The original's 16BD program runs its own copy at $9277 with its own table; the decompilation's StartStageListsV calls the name
; ExpandStageListsU, which is only the label of the same address in 160D's program (160D's table is at $9CA8).
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageLists16BD:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecords16BD,y
    sta <zTemp00
    lda StageListRecords16BD+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; @original ExpandStageLists 6B:9277 (every stage program holds it at $9277; each reads its own table of records)
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the current stage section (zField82): the
; record's first eight bytes, then runs of one value stored at the places the record names.
; HOW: As the per-program bodies above (the buffer cleared by a loop, the original's TAI): the stage's table of records is its entry of
; StageListRecordTabs (by slot, StageSlot); its word at twice zField82 is the record. After the first eight bytes a zero byte sets the
; destination (zTemp02-03, the original's address of the buffer) from the word that follows, any other byte is a count of times to
; store the value after it, the destination moving on by the count; $FF ends the record. A run is stored through X, the buffer's place
; being the destination less $7D00.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place; Y the last index used.
; X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageLists:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    CALL StageSlot
    asl a
    tax
    lda StageListRecordTabs,x
    sta <zTemp00
    lda StageListRecordTabs+1,x
    sta <zTemp01                    ; the stage's table of records
    lda <zField82
    asl a
    tay
    lda (<zTemp00),y
    pha
    iny
    lda (<zTemp00),y
    sta <zTemp01
    pla
    sta <zTemp00                    ; the section's record
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; Each stage's table of records, in the slot order of stage_tables.s (13ED's are 12CD's bytes: the table at $9F3D and the records
; at $9E09 are the same in both programs).
StageListRecordTabs:
    .addr StageListRecords, StageListRecordsB, StageListRecordsE, StageListRecordsG, StageListRecordsI, StageListRecordsK
    .addr StageListRecordsM, StageListRecordsO, StageListRecordsQ, StageListRecordsS, StageListRecordsT, StageListRecordsU
    .addr StageListRecordsV, StageListRecordsC, StageListRecordsD, StageListRecordsF, StageListRecordsH, StageListRecordsJ
    .addr StageListRecordsL, StageListRecordsN, StageListRecordsP, StageListRecordsR, StageListRecordsT, StageListRecords16BD

; @original ExpandStageListsV 6B:9277
; WHAT IT DOES: Builds the stage's list buffer ($300 bytes, SaveBuffer) from the record of the
; current stage section (zField82): the record's first eight bytes, then runs of one value
; stored at the places the record names.
; HOW: The buffer is cleared with a loop (the original's TAI of zeros); the record's address comes from the overlay's
; table (its words are the addresses of the records in this file), two bytes per section. After the first eight bytes, a
; zero byte sets the destination (zTemp02-03, the original's address of the buffer) from the word that follows, and any
; other byte is a count of times to store the value after it, the destination moving on by the count; $FF ends the record.
; A run is stored through X, the buffer's place being the destination less $7D00; X is the caller's on return (the
; original's: 0 if a run was stored, else kept).
; The same code as ExpandStageLists; this overlay's table of records is the disc's at $9EA4.
; Entry: zField82 the stage section. Exit: A $FF, N 0, Z 1, C 1, V from the last step added to the record's place;
; Y the last index used. X the caller's, or 0 if a run was stored. Clobbers zTemp00-04.
ExpandStageListsV:
.a8
.i8
    phx
    rep #$10
.i16
    ldx #$0000
    lda #$00
@clear:
    sta f:SaveBuffer,x
    inx
    cpx #$0300
    bne @clear
    sep #$10
.i8
    lda <zField82
    asl a
    tay
    lda StageListRecordsV,y
    sta <zTemp00
    lda StageListRecordsV+1,y
    sta <zTemp01
    ldy #$00
@at0:
    lda (<zTemp00),y
    tyx
    sta f:SaveBuffer,x
    iny
    cpy #$08
    bne @at0
    lda #$08
    bra @at1
@at7:
    lda (<zTemp00)
    bne @at2
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda #$03
    bra @at1
@at2:
    cmp #$FF
    bne @at3
    plx
    cmp #$FF
    rts
@at3:
    sta <zTemp04
    ldy #$01
    lda (<zTemp00),y
    pha
    rep #$30
.a16
.i16
    lda <zTemp02
    sec
    sbc #$7D00
    tax
    lda <zTemp04
    and #$00FF
    tay
    sep #$20
.a8
    pla
@at4:
    sta f:SaveBuffer,x
    inx
    dey
    bne @at4
    sep #$10
.i8
    ldy <zTemp04
    lda #$00
    sta $01,s
    lda <zTemp04
    clc
    adc <zTemp02
    sta <zTemp02
    bcc @at5
    inc <zTemp03
@at5:
    lda #$02
@at1:
    clc
    adc <zTemp00
    sta <zTemp00
    bcc @at6
    inc <zTemp01
@at6:
    bra @at7

; Each overlay's record table: a word per section, the address of the record in this file. The records are the disc's, one
; table of bytes per overlay with a label at each record (the overlays' records share addresses, so the build's pointer
; tables, which look an address up without the overlay, are not used).
StageListRecords:                  ; the disc's table at $6B:9B98, 8 words
    .addr StageListRec0, StageListRec1, StageListRec1, StageListRec0, StageListRec2, StageListRec3, StageListRec4, StageListRec2
; @disc load stage 0
; @disc bytes StageListData 6B:9AF7 203 at=StageListRec0:0,StageListRec1:39,StageListRec2:177,StageListRec3:181,StageListRec4:190
StageListRecordsB:                  ; the disc's table at $6B:9C28, 8 words
    .addr StageListRecB0, StageListRecB0, StageListRecB0, StageListRecB0, StageListRecB1, StageListRecB2, StageListRecB3, StageListRecB1
; @disc load stage 2
; @disc bytes StageListDataB 6B:9AF7 378 at=StageListRecB0:0,StageListRecB1:321,StageListRecB2:333,StageListRecB3:351
StageListRecordsC:                  ; the disc's table at $6B:9E7F, 8 words
    .addr StageListRecC0, StageListRecC1, StageListRecC1, StageListRecC0, StageListRecC2, StageListRecC3, StageListRecC4, StageListRecC2
; @disc load stage 19
; @disc bytes StageListDataC 6B:9E09 164 at=StageListRecC0:0,StageListRecC1:14,StageListRecC2:134,StageListRecC3:142,StageListRecC4:151
StageListRecordsD:                  ; the disc's table at $6B:9F43, 8 words
    .addr StageListRecD0, StageListRecD1, StageListRecD1, StageListRecD0, StageListRecD2, StageListRecD3, StageListRecD4, StageListRecD2
; @disc load stage 20
; @disc bytes StageListDataD 6B:9E09 359 at=StageListRecD0:0,StageListRecD1:38,StageListRecD2:330,StageListRecD3:337,StageListRecD4:346
StageListRecordsE:                  ; the disc's table at $6B:9CDA, 8 words
    .addr StageListRecE0, StageListRecE1, StageListRecE1, StageListRecE2, StageListRecE3, StageListRecE4, StageListRecE5, StageListRecE6
; @disc load stage 4
; @disc bytes StageListDataE 6B:9AF7 774 at=StageListRecE0:0,StageListRecE1:39,StageListRecE2:64,StageListRecE3:499,StageListRecE4:518,StageListRecE5:530,StageListRecE6:550
StageListRecordsF:                  ; the disc's table at $6B:9E65, 2 words
    .addr StageListRecF0, StageListRecF1
; @disc load stage 21
; @disc bytes StageListDataF 6B:9E09 141 at=StageListRecF0:0,StageListRecF1:96
StageListRecordsG:                  ; the disc's table at $6B:9CD9, 6 words
    .addr StageListRecG0, StageListRecG0, StageListRecG1, StageListRecG2, StageListRecG3, StageListRecG4
; @disc load stage 5
; @disc bytes StageListDataG 6B:9AF7 763 at=StageListRecG0:0,StageListRecG1:43,StageListRecG2:494,StageListRecG3:525,StageListRecG4:597
StageListRecordsH:                  ; the disc's table at $6B:9EAC, 2 words
    .addr StageListRecH0, StageListRecH1
; @disc load stage 22
; @disc bytes StageListDataH 6B:9E09 211 at=StageListRecH0:0,StageListRecH1:167
StageListRecordsI:                  ; the disc's table at $6B:9CB0, 8 words
    .addr StageListRecI0, StageListRecI1, StageListRecI2, StageListRecI3, StageListRecI4, StageListRecI5, StageListRecI6, StageListRecI7
; @disc load stage 6
; @disc bytes StageListDataI 6B:9AF7 713 at=StageListRecI0:0,StageListRecI1:20,StageListRecI2:58,StageListRecI3:83,StageListRecI4:457,StageListRecI5:485,StageListRecI6:549,StageListRecI7:585
StageListRecordsJ:                  ; the disc's table at $6B:9E77, 2 words
    .addr StageListRecJ0, StageListRecJ1
; @disc load stage 23
; @disc bytes StageListDataJ 6B:9E09 158 at=StageListRecJ0:0,StageListRecJ1:114
StageListRecordsK:                  ; the disc's table at $6B:9CC7, 6 words
    .addr StageListRecK0, StageListRecK1, StageListRecK2, StageListRecK3, StageListRecK4, StageListRecK5
; @disc load stage 7
; @disc bytes StageListDataK 6B:9AF7 684 at=StageListRecK0:0,StageListRecK1:52,StageListRecK2:109,StageListRecK3:476,StageListRecK4:487,StageListRecK5:511
StageListRecordsL:                  ; the disc's table at $6B:9E7A, 2 words
    .addr StageListRecL0, StageListRecL1
; @disc load stage 24
; @disc bytes StageListDataL 6B:9E09 165 at=StageListRecL0:0,StageListRecL1:117
StageListRecordsM:                  ; the disc's table at $6B:9CEB, 8 words
    .addr StageListRecM0, StageListRecM1, StageListRecM2, StageListRecM0, StageListRecM3, StageListRecM4, StageListRecM6, StageListRecM5
; @disc load stage 8
; @disc bytes StageListDataM 6B:9AF7 700 at=StageListRecM0:0,StageListRecM1:64,StageListRecM2:134,StageListRecM3:516,StageListRecM4:540,StageListRecM5:560,StageListRecM6:568
StageListRecordsN:                  ; the disc's table at $6B:9EA8, 2 words
    .addr StageListRecN0, StageListRecN1
; @disc load stage 25
; @disc bytes StageListDataN 6B:9E09 208 at=StageListRecN0:0,StageListRecN1:163
StageListRecordsO:                  ; the disc's table at $6B:9DFA, 9 words
    .addr StageListRecO0, StageListRecO1, StageListRecO2, StageListRecO1, StageListRecO3, StageListRecO4, StageListRecO5, StageListRecO6, StageListRecO7
; @disc load stage 9
; @disc bytes StageListDataO 6B:9AF7 975 at=StageListRecO0:0,StageListRecO1:112,StageListRecO2:353,StageListRecO3:382,StageListRecO4:789,StageListRecO5:799,StageListRecO6:879,StageListRecO7:888
StageListRecordsP:                  ; the disc's table at $6B:9F1D, 2 words
    .addr StageListRecP0, StageListRecP1
; @disc load stage 26
; @disc bytes StageListDataP 6B:9E09 329 at=StageListRecP0:0,StageListRecP1:280
StageListRecordsQ:                  ; the disc's table at $6B:9C78, 6 words
    .addr StageListRecQ0, StageListRecQ0, StageListRecQ1, StageListRecQ2, StageListRecQ3, StageListRecQ4
; @disc load stage 10
; @disc bytes StageListDataQ 6B:9AF7 561 at=StageListRecQ0:0,StageListRecQ1:37,StageListRecQ2:397,StageListRecQ3:408,StageListRecQ4:437
StageListRecordsR:                  ; the disc's table at $6B:9F07, 2 words
    .addr StageListRecR0, StageListRecR1
; @disc load stage 27
; @disc bytes StageListDataR 6B:9E09 273 at=StageListRecR0:0,StageListRecR1:258
StageListRecordsS:                  ; the disc's table at $6B:9C7D, 12 words
    .addr StageListRecS0, StageListRecS1, StageListRecS2, StageListRecS1, StageListRecS2, StageListRecS1, StageListRecS3, StageListRecS4, StageListRecS5, StageListRecS6, StageListRecS5, StageListRecS7
; @disc load stage 11
; @disc bytes StageListDataS 6B:9AF7 639 at=StageListRecS0:0,StageListRecS1:37,StageListRecS2:65,StageListRecS3:414,StageListRecS4:430,StageListRecS5:448,StageListRecS6:458,StageListRecS7:467
StageListRecordsT:                  ; the disc's table at $6B:9F3D, 8 words
    .addr StageListRecT0, StageListRecT0, StageListRecT0, StageListRecT0, StageListRecT1, StageListRecT2, StageListRecT3, StageListRecT1
; @disc load stage 12
; @disc bytes StageListDataT 6B:9E09 379 at=StageListRecT0:0,StageListRecT1:324,StageListRecT2:331,StageListRecT3:337
StageListRecordsU:                  ; the disc's table at $6B:9CA8, 6 words
    .addr StageListRecU0, StageListRecU2, StageListRecU1, StageListRecU3, StageListRecU4, StageListRecU5
; @disc load stage 14
; @disc bytes StageListDataU 6B:9AF7 495 at=StageListRecU0:0,StageListRecU1:49,StageListRecU2:101,StageListRecU3:445,StageListRecU4:459,StageListRecU5:478
StageListRecordsV:                  ; the disc's table at $6B:9EA4, 2 words
    .addr StageListRecV0, StageListRecV1
; @disc load stage 16
; @disc bytes StageListDataV 6B:9E09 184 at=StageListRecV0:0,StageListRecV1:159
StageListRecords16BD:               ; the disc's table at $6B:9F43 of program 16BD, 1 word
    .addr StageListRec16BD0
; @disc load stage 31
; @disc bytes StageListData16BD 6B:9E09 52 at=StageListRec16BD0:0
