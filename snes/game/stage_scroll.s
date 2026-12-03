; asm/rondo/system/stage_scroll.s converted for the SA-1: the stage's scroll step in each of the 23 stage overlays. Conventions:
; snes/game/CONVENTIONS.md; snes/game/player_input.s head.
;
; Each overlay's step maps two pairs of the stage's RAM banks (the video-and-bank hardware: MapStageBankPair, the original's
; inline CLC / ADC zRamBaseBank / TAM / INC / TAM, listed in hw/stage_scroll.txt) and then steps the stream with the scroll
; (VecStreamScrollStep). The second pair's offset is the byte each overlay keeps in its own bank  data; the build
; copies it from the disc (the scene of the overlay).

.p816
.include "state.inc"

.export StageScrollStep, StageScrollStepB, StageScrollStepC, StageScrollStepD, StageScrollStepE, StageScrollStepF, StageScrollStepG, StageScrollStepH, StageScrollStepI, StageScrollStepJ, StageScrollStepK, StageScrollStepL, StageScrollStepM, StageScrollStepN, StageScrollStepO, StageScrollStepP, StageScrollStepQ, StageScrollStepR, StageScrollStepS, StageScrollStepT, StageScrollStepU, StageScrollStepV, StageScrollStepW

.segment "CODE"
.a8
.i8

; @disc load scene 18
; @disc bytes StageStreamBankOffset 70:AC95 1
; @original StageScrollStep 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStep:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffset
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 21
; @disc bytes StageStreamBankOffsetB 70:ACCA 1
; @original StageScrollStepB 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ACCA.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepB:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetB
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 24
; @disc bytes StageStreamBankOffsetC 70:AC0E 1
; @original StageScrollStepC 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC0E.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepC:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetC
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 27
; @disc bytes StageStreamBankOffsetD 70:AC16 1
; @original StageScrollStepD 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC16.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepD:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetD
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 30
; @disc bytes StageStreamBankOffsetE 70:ABDC 1
; @original StageScrollStepE 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ABDC.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepE:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetE
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 33
; @disc bytes StageStreamBankOffsetF 70:AB03 1
; @original StageScrollStepF 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AB03.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepF:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetF
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 36
; @disc bytes StageStreamBankOffsetG 70:AC8E 1
; @original StageScrollStepG 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC8E.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepG:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetG
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 39
; @disc bytes StageStreamBankOffsetH 70:AC5E 1
; @original StageScrollStepH 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC5E.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepH:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetH
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 42
; @disc bytes StageStreamBankOffsetI 70:ACE3 1
; @original StageScrollStepI 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ACE3.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepI:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetI
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 45
; @disc bytes StageStreamBankOffsetJ 70:AB27 1
; @original StageScrollStepJ 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AB27.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepJ:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetJ
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 48
; @disc bytes StageStreamBankOffsetK 70:ACA7 1
; @original StageScrollStepK 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ACA7.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepK:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetK
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 51
; @disc bytes StageStreamBankOffsetL 70:AC8B 1
; @original StageScrollStepL 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC8B.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepL:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetL
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 54
; @disc bytes StageStreamBankOffsetM 70:AD91 1
; @original StageScrollStepM 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AD91.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepM:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetM
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 57
; @disc bytes StageStreamBankOffsetN 70:AB70 1
; @original StageScrollStepN 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AB70.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepN:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetN
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 60
; @disc bytes StageStreamBankOffsetO 70:AD3F 1
; @original StageScrollStepO 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AD3F.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepO:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetO
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 63
; @disc bytes StageStreamBankOffsetP 70:ABA7 1
; @original StageScrollStepP 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ABA7.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepP:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetP
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 66
; @disc bytes StageStreamBankOffsetQ 70:AD1B 1
; @original StageScrollStepQ 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AD1B.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepQ:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetQ
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 69
; @disc bytes StageStreamBankOffsetR 70:ACC9 1
; @original StageScrollStepR 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ACC9.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepR:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetR
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 72
; @disc bytes StageStreamBankOffsetS 70:AD36 1
; @original StageScrollStepS 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AD36.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepS:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetS
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 75
; @disc bytes StageStreamBankOffsetT 70:ACF7 1
; @original StageScrollStepT 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $ACF7.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepT:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetT
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 81
; @disc bytes StageStreamBankOffsetU 70:AD31 1
; @original StageScrollStepU 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AD31.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepU:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetU
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 84
; @disc bytes StageStreamBankOffsetV 70:AC65 1
; @original StageScrollStepV 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC65.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepV:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetV
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts

; @disc load scene 87
; @disc bytes StageStreamBankOffsetW 70:AC49 1
; @original StageScrollStepW 6B:8A36
; WHAT IT DOES: Maps the stage's two bank pairs, the first at offset 8 above the RAM base
; bank and the second at the offset the overlay keeps, into MPR5 and MPR6, then steps the
; stream with the scroll.
; HOW: Each pair is the base bank plus an offset into MPR5 and the next bank into MPR6. The
; step is StreamScrollStep, called through its vector.
; The same code as StageScrollStep; this overlay's second bank offset is the byte at $AC49.
; Entry: X the caller's. Exit: as StreamScrollStep.
StageScrollStepW:
.a8
.i8
    lda #$08
    CALL MapStageBankPair
    lda StageStreamBankOffsetW
    CALL MapStageBankPair
    CALL VecStreamScrollStep
    rts
