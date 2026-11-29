; save.s -- the game's backup file, native (PLAN.md 5.2). Written from BackupRead, BackupWrite and BackupFormat
; (asm/rondo/system/disc_load.s) and the System Card calls they make (syscard/src/backup.c: bm_read, bm_delete,
; bm_free, bm_write, bm_format).
;
; The game keeps one file of $90 bytes, named "X DRACULA X " (12 bytes at $6C9A), read to and written from
; SaveBuffer ($7D00). Natively it is kept in the cart's battery-backed BW-RAM: the bytes at $43:F000, a check word
; after them, and two marks standing for what the game can learn from the card: whether the backup memory is formatted
; (the card's signature) and whether the file is there. Nothing of the card's file system (header, directory, free
; count) exists; each call gives the game the answer and the RAM the card's call gives it:
;
;   bm_read  A 0 read; 1 no such file; 2 a bad checksum (the bytes are still copied); $FF not formatted.
;   bm_write A 0 written; $FF not formatted (no room cannot happen: the store holds the file).
;   bm_free  _CX the bytes free for another file once the old one is deleted: $0092 (the file and the closing
;            zero length the game asks room for).
;   bm_format with the password at _AX ("!BM FORMAT!"): A 0, or 1 for a wrong password.
;
; The checksum keeps the card's rule: the file's check word plus the 16-bit sum of its name and data is zero.
; Every call ends as the card's do: interrupts on (bm_close), A the result, N and Z from it. The card's own work
; bytes (zp $EC-$F1, $22B3-$22B4) are not written: the game never reads them.

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export Native_BackupRead, Native_BackupWrite, Native_BackupFormat

; The save region: $43:F000-$43:F0FF, battery-backed BW-RAM outside every work area (PLAN.md 5.2); only these
; routines touch it.
SaveData    = $43F000           ; $90: the file's bytes
SaveCheck   = $43F090           ; 2: the check word
SaveFormed  = $43F092           ; 4: "RNDO" once formatted (the card's signature stands for this)
SavePresent = $43F096           ; 1: $5A when the file is there
SAVE_BYTES  = $90
SAVE_ROOM   = $92               ; bm_free's answer: the file's $90 bytes and the closing zero length
PRESENT     = $5A

.segment "GAME"

; The arguments BackupRead and BackupWrite give the card: _AX the name ($6C9A), _BX SaveBuffer, _CX $90, _DX 0.
.a8
.i8
SaveArgs:
    lda #$9A
    sta z:zBiosAl
    lda #$6C
    sta z:zBiosAh
    lda #$00
    sta z:zBiosBl
    lda #$7D
    sta z:zBiosBh
    lda #SAVE_BYTES
    sta z:zBiosCl
    stz z:zBiosCh
    stz z:zBiosDl
    stz z:zBiosDh
    rts

; C set if formatted (the four mark bytes).
.a8
.i8
Formatted:
    lda f:SaveFormed
    cmp #'R'
    bne @no
    lda f:SaveFormed+1
    cmp #'N'
    bne @no
    lda f:SaveFormed+2
    cmp #'D'
    bne @no
    lda f:SaveFormed+3
    cmp #'O'
    bne @no
    sec
    rts
@no:
    clc
    rts

; A (16-bit) the 16-bit sum of the name (12 bytes at $6C9A) and the stored data. Exit with A 16-bit, X 8-bit.
.a8
.i8
SaveSum:
    rep #$20
    .a16
    lda #$0000
    pha
    ldx #$00
@name:
    lda a:$6C9A,x
    and #$00FF
    clc
    adc 1,s
    sta 1,s
    inx
    cpx #12
    bne @name
    ldx #$00
@data:
    lda f:SaveData,x
    and #$00FF
    clc
    adc 1,s
    sta 1,s
    inx
    cpx #SAVE_BYTES
    bne @data
    pla
    rts

; BackupRead (0048:424): the file to SaveBuffer. Exit: A the card's answer (0, 1, 2, $FF), N and Z from it, I clear.
.a8
.i8
Native_BackupRead:
    jsr SaveArgs
    jsr Formatted
    bcs :+
    lda #$FF                    ; not formatted
    bra SaveEnd
:   lda f:SavePresent
    cmp #PRESENT
    beq :+
    lda #$01                    ; no such file
    bra SaveEnd
:   ldx #$00
@copy:
    lda f:SaveData,x
    sta a:SaveBuffer,x
    inx
    cpx #SAVE_BYTES
    bne @copy
    jsr SaveSum
    .a16
    clc
    adc f:SaveCheck
    sep #$20
    .a8
    beq SaveEnd                 ; A 0: read
    lda #$02                    ; a bad checksum, the bytes copied
.a8
.i8
SaveEnd:
    cli
    ora #$00                    ; N and Z from A
    rts

; BackupWrite (0048:443): the old file deleted, bm_free's room compared with $92, then SaveBuffer written with its
; check word. Exit: A 0 (written), 1 (no room), $FF (not formatted); N and Z from it; I clear.
.a8
.i8
Native_BackupWrite:
    lda #$9A
    sta z:zBiosAl
    lda #$6C
    sta z:zBiosAh
    jsr Formatted
    bcc @free                   ; not formatted: bm_delete and bm_free leave _CX as it was
    lda #$00
    sta f:SavePresent           ; bm_delete
    lda #<SAVE_ROOM             ; bm_free
    sta z:zBiosCl
    lda #>SAVE_ROOM
    sta z:zBiosCh
@free:
    lda z:zBiosCl               ; cmp #$92, sbc #0, bmi: no room
    cmp #$92
    lda z:zBiosCh
    sbc #$00
    bpl :+
    cli                         ; I as bm_free's close left it
    lda #$01
    rts
:   jsr SaveArgs
    jsr Formatted
    bcs :+
    lda #$FF                    ; bm_write: not formatted
    bra SaveEnd
:   ldx #$00
@copy:
    lda a:SaveBuffer,x
    sta f:SaveData,x
    inx
    cpx #SAVE_BYTES
    bne @copy
    jsr SaveSum
    .a16
    eor #$FFFF
    inc a
    sta f:SaveCheck             ; the sum's negative
    sep #$20
    .a8
    lda #PRESENT
    sta f:SavePresent
    lda #$00
    bra SaveEnd

; BackupFormat (0048:47A): the card's bm_format with the password at $6C8F; a wrong password stops the game in
; BackupFailed. Exit: A and X 0, N 0, Z 1, I clear.
.a8
.i8
Native_BackupFormat:
    lda #$8F
    sta z:zBiosAl
    lda #$6C
    sta z:zBiosAh
    ldx #10
@pw:
    lda a:$6C8F,x
    cmp f:Password,x
    bne @failed
    dex
    bpl @pw
    lda #'R'
    sta f:SaveFormed
    lda #'N'
    sta f:SaveFormed+1
    lda #'D'
    sta f:SaveFormed+2
    lda #'O'
    sta f:SaveFormed+3
    lda #$00
    sta f:SavePresent           ; no files
    cli
    tax
    rts
@failed:
    cli                         ; BackupFailed: spins with interrupts on
@spin:
    bra @spin

Password:
    .byte "!BM FORMAT!"
