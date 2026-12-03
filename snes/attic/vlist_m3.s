; vlist_m3: the original's VRAM lists run as they are, for MODE3 (MODE3_NOTES.txt 6.6). VramListFromIndex / VramListFromTable*, VramListRun, the command stream
; (VramCommandsFetch, Next, Repeat, Pairs, AddressAdd, Address) and CopyWordsToVdc, converted: every byte they read comes from the Super RAM image through the reader
; (scene_banks.s SceneByte, SR_MPR the original's MPR4-6), and every word they wrote to the video chip's data port goes to the word address the original's write
; address register held: a map word (below $1000) to bg_map, a pattern word ($1000-$7FFF) to the mirror (vram_mirror.s), $8000 and more nowhere (the VDC drops it).
; The original's zero-page variables (zProduct0-2, zTemp08-0A, zTemp11-12, zMultiplierLo/Hi, zBiosAl/Ah) are used as the original uses them.
; SA-1 code, game conventions (CALL, D = $3000). Assembled only with MODE3 (engine.inc).

.p816
.include "state.inc"
.include "engine.inc"
.include "vlist.inc"
.include "gen.inc"

.export VmRunNumber, VmListRun, VmWriteWord, VmReadWord ; (one line: the build makes the long entries from it)

.if MODE3

VR_W            = $43E4EA       ; word  the video chip's write address (MAWR) as the commands set it and each word steps it (moved from $43:32AA, + $B240)
VR_V            = $43E4EC       ; word  the word being written
VR_T            = $43E4EE       ; word  scratch: the table entry's offset
VR_Z04          = $43E4F0       ; byte  zTemp04 kept across WriteTile (its attribute argument)

.segment "CODE"
.a8
.i8

; the overlays' second tables (VramListFromTable* in asm/rondo/system/vram_update.s: "this overlay's second table of lists, at $xxxx"), by the stage id of the profile
; (PF_SID; the stage id each RunListChannel<sector> entry names in vlist_run.s). Each address read from the overlay's own bytes at its $8142 (track02 sector * 2048
; + $142: 0A A8 B9 lo hi, ASL / TAY / LDA abs,Y); every entry checked so. Overlay 12D1 (stage $0C) is not in the asm's list but its bytes carry the same copy.
VmSecond:
    .word $0000, $901F          ; 0251
    .word $0002, $9349          ; 0511
    .word $0082, $8E4B          ; 05C1
    .word $0083, $8E95          ; 0721
    .word $0004, $9236          ; 07D1
    .word $0084, $901E          ; 0881
    .word $0005, $8E90          ; 0931
    .word $0085, $9020          ; 09E1
    .word $0006, $8E5D          ; 0A91
    .word $0086, $8DE0          ; 0B41
    .word $0007, $8CA7          ; 0BF1
    .word $0008, $8D9C          ; 0D51
    .word $0088, $8D36          ; 0E01
    .word $0009, $8FBB          ; 0EB1
    .word $0089, $8D2E          ; 0F61
    .word $000A, $8F58          ; 1011
    .word $008A, $8E56          ; 10C1
    .word $000B, $9089          ; 1171
    .word $000C, $8FBB          ; 12D1 (track02 $12D1 * 2048 + $142; 13F1 holds the same bytes)
    .word $000E, $917E          ; 1611
    .word $008E, $8FEB          ; 16C1
    .word $0010, $92F6          ; 18D1
    .word $FFFF

; @original VramListFromIndex 00C5:151 and VramListFromTable* (the overlay copies at :142), for a stage overlay
; WHAT IT DOES FOR THE GAME: runs VRAM list A of the stage's overlay: its words go where the video chip put them (the map, the patterns).
; HOW: as the original: below $80 the overlay's table (its address at $9802, OverlayListChannelSeqs + 2) gives the list's address; from $80 the overlay's second table
; (VmSecond) does, at the original's 8-bit ASL of A. The overlay runs at $6C:8000 (@run 6C), the relative bank 4: SR_MPR[0] = 4 for every read at $8000-$9FFF.
; Entry: A the list number; VL_V_PROF a stage profile. Exit: M = 1, X = 1; A, X, Y changed (as VramListRun).
VmRunNumber:
.a8
.i8
    sta f:VR_T
    lda #$04
    sta f:SR_MPR
    rep #$30
.a16
.i16
    lda f:VR_T
    and #$00FF
    cmp #$0080
    bcs @second
    asl a
    sta f:VR_T                  ; 2 * n: the original's Y
    lda #$9802
    jsr VmWord                  ; the table's address, as the original's zBiosAl/Ah
    sta <zBiosAl
    bra @have
@second:
    and #$007F
    asl a
    sta f:VR_T                  ; the original's ASL drops bit 7: 2 * (n - $80)
    jsr VmSecondTable
    cmp #$0000
    beq @none
@have:
    clc
    adc f:VR_T
    jsr VmWord                  ; the list's address
    sta <zProduct1              ; zProduct1 / zProduct2
    sep #$30
.a8
.i8
    ldy #$00
    jmp VmListRun
@none:
.a16
.i16
    sep #$30
.a8
.i8
    rts

; WHAT IT DOES: A := the second table's address of the profile's overlay (VmSecond by PF_SID), 0 for none. M = 0, X = 0; X changed.
VmSecondTable:
.a16
.i16
    lda f:VL_V_PROF
    and #$00FF
    asl a
    asl a
    asl a
    sta f:VR_V                  ; * 8
    asl a
    clc
    adc f:VR_V                  ; * 24
    clc
    adc #PF_SID
    tax
    lda f:VlProf,x              ; the stage id
    sta f:VR_V
    ldx #$0000
@s:
    lda VmSecond,x
    cmp #$FFFF
    beq @no
    cmp f:VR_V
    beq @f
    inx
    inx
    inx
    inx
    bra @s
@f:
    lda VmSecond+2,x
    rts
@no:
    lda #$0000
    rts

; WHAT IT DOES: A := the word the Super RAM holds at logical address A (low byte first) under SR_MPR. M = 0, X = 0; X, Y kept.
VmWord:
.a16
.i16
    pha
    CALL SceneByte
    sta f:VR_V
    pla
    inc a
    CALL SceneByte
    xba
    ora f:VR_V
    rts

; WHAT IT DOES: A := the byte at (zProduct1),Y (the list), N and Z from it, C kept. M = 1, X = 1; X, Y kept.
VmListByte:
.a8
.i8
    php
    rep #$30
.a16
.i16
    tya
    and #$00FF
    clc
    adc <zProduct1
    CALL SceneByte
    plp
.a8
.i8
    ora #$00
    rts

; WHAT IT DOES: A := the byte at (zTemp12),Y (the source: zTemp12 low, zProduct0 high), N and Z from it, C kept. M = 1, X = 1; X, Y kept.
VmSrcByte:
.a8
.i8
    php
    rep #$30
.a16
.i16
    tya
    and #$00FF
    clc
    adc <zTemp12
    CALL SceneByte
    plp
.a8
.i8
    ora #$00
    rts

; WHAT IT DOES: The word VR_V written at the write address VR_W, which then steps on one (the VDC's increment of 1, VecClearVdcControlHigh). Below $1000: a map word
; (bg_map SetVramAddresses + WriteTile, zTemp04 kept); $1000-$7FFF: the mirror; $8000 and more: dropped. M = 1, X = 1; A, X, Y and the flags kept.
VmPut:
.a8
.i8
    php
    pha
    phx
    phy
    rep #$30
.a16
.i16
    lda f:VR_W
    cmp #$8000
    bcs @step
    cmp #$1000
    bcs @mirror
    sep #$30
.a8
.i8
    lda <zTemp04
    sta f:VR_Z04
    lda f:VR_W
    tax
    lda f:VR_W+1
    tay
    CALL SetVramAddresses
    lda f:VR_V+1
    sta <zTemp04
    lda f:VR_V
    CALL WriteTile
    lda f:VR_Z04
    sta <zTemp04
    rep #$30
.a16
.i16
    bra @step
@mirror:
    tax
    lda f:VR_V
    CALL VramMirrorWrite
@step:
    lda f:VR_W
    inc a
    sta f:VR_W
    sep #$30
.a8
.i8
    ply
    plx
    pla
    plp
    rts

; WHAT IT DOES: One word through the video chip's data port as any original routine wrote it: word A at word address X, by VmPut's rule (below $1000 the map,
; $1000-$7FFF the mirror, $8000 and more dropped). The list runner's write address (VR_W) is kept.
; Entry: M = 0, X = 0; A the word, X the address. Exit: M = 0, X = 0; A, X, Y kept.
VmWriteWord:
.a16
.i16
    php
    pha
    phx
    phy
    sta f:VR_V
    lda f:VR_W
    pha
    txa
    sta f:VR_W
    sep #$30
.a8
.i8
    jsr VmPut
    rep #$30
.a16
.i16
    pla
    sta f:VR_W
    ply
    plx
    pla
    plp
    rts

; WHAT IT DOES: The word the original's video memory holds at word address X: below $1000 the map's PC Engine word (TerrainMap, bg_map's table), $1000-$7FFF
; the mirror, $8000 and more 0 (outside the VDC's 32K words).
; Entry: M = 0, X = 0; X the address. Exit: M = 0, X = 0; A the word; X, Y kept.
VmReadWord:
.a16
.i16
    phx
    cpx #$8000
    bcs @none
    cpx #$1000
    bcs @mirror
    txa
    asl a
    tax
    lda f:TerrainMap,x
    plx
    rts
@mirror:
    CALL VramMirrorRead
    plx
    rts
@none:
    lda #$0000
    plx
    rts

; @original VramListRun 00C5:169 (and its copies 0111:169, 14E1:138, 1531:136)
; WHAT IT DOES FOR THE GAME: runs the VRAM list at zProduct1/2 from place Y: each entry its banks, its mode, its write address and its source, then the words, until $FF.
; HOW: as the original, line for line: the bank byte (0 -> $31 when zIdleFlag bit 0; $28-$2F lowered by $18 unless zIdleFlag bit 0) is the bank at $A000 and one more at
; $C000 (SR_MPR[1], [2], relative to zRamBaseBank as SceneBankSrc is), the mode to zTemp11, the write address to zMultiplierLo/Hi and VR_W, the source to zTemp12 /
; zProduct0; mode bit 7: a count of 16-word blocks (VmCopyBlocks), else the command stream (VmCommands).
; Entry: M = 1, X = 1; zProduct1/2 the list, Y the place. Exit: A $FF, C and Z set, N clear; X, Y as the last entry leaves them.
VmListRun:
.a8
.i8
@entry:
    jsr VmListByte
    cmp #$FF
    bne @at0
    rts
@at0:
    cmp #$00
    bne @at1
    pha
    lda <zIdleFlag
    lsr a
    pla
    bcc @at1                    ; bbr0 zIdleFlag
    lda #$31
@at1:
    cmp #$28
    bcc @at2
    cmp #$30
    bcs @at2
    pha
    lda <zIdleFlag
    lsr a
    pla
    bcs @at2                    ; bbs0 zIdleFlag
    sec
    sbc #$18
@at2:
    sta f:SR_MPR+1              ; the original's MPR5 (less zRamBaseBank)
    inc a
    sta f:SR_MPR+2              ; MPR6
    iny
    jsr VmListByte
    sta <zTemp11                ; the mode
    iny
    jsr VmListByte              ; the write address, kept
    iny
    sta <zMultiplierLo
    sta f:VR_W
    jsr VmListByte
    iny
    sta <zMultiplierHi
    sta f:VR_W+1
    jsr VmListByte              ; the source
    sta <zTemp12
    iny
    jsr VmListByte
    sta <zProduct0
    iny
    lda <zTemp11
    bmi @at3
    phy
    jsr VmCommands
    ply
    jmp @entry
@at3:
    jsr VmListByte              ; the count of blocks
    iny
    tax
    phy
    jsr VmCopyBlocks
    ply
    jmp @entry

; @original CopyWordsToVdc 00C5:27F (asm/rondo/system/layers.s)
; WHAT IT DOES: X blocks of sixteen words (0 = 256) from the source zTemp12 / zProduct0 to the write address, the source moving on $20 bytes a block.
; Entry: M = 1, X = 1; X the blocks. Exit: A the source's high byte, X 0, Y $20.
VmCopyBlocks:
.a8
.i8
@blk:
    ldy #$00
@w:
    jsr VmSrcByte
    sta f:VR_V
    iny
    jsr VmSrcByte
    sta f:VR_V+1
    iny
    jsr VmPut
    cpy #$20
    bne @w
    tya
    clc
    adc <zTemp12
    sta <zTemp12
    lda #$00
    adc <zProduct0
    sta <zProduct0
    dex
    bne @blk
    rts

; @original VramCommandsFetch 00C5:1CD, VramCommandsNext 00C5:201, VramCommandsRepeat 00C5:20E, VramCommandsPairs 00C5:22B, VramCommandsAddressAdd 00C5:247,
; VramCommandsAddress 00C5:266 (one loop, as the original's entries are)
; WHAT IT DOES: one command stream from zTemp12 / zProduct0: 0 pairs (a count, a fixed high byte, the low bytes); 1-$7F a word that many times; $80-$FC (n & $7F) words;
; $FE the write address := the kept address + the next two bytes (the high byte & $0F unless zTemp11 bit 0); $FD the write address and the kept one := the next two bytes;
; $FF the end. After a command the source moves past it (Next).
; Entry: M = 1, X = 1. Exit: A $FF, C and Z set, N clear, Y the index of the $FF.
VmCommands:
.a8
.i8
@fetch:
    ldy #$00
    jsr VmSrcByte
    bne @nz
    jmp @pairs
@nz:
    bmi @hi
    jmp @repeat
@hi:
    cmp #$FF
    bne @nff
    rts
@nff:
    cmp #$FE
    bne @nfe
    jmp @addadd
@nfe:
    cmp #$FD
    bne @nfd
    jmp @addr
@nfd:
    and #$7F
    sta <zTemp08
@cw:
    iny
    jsr VmSrcByte
    sta f:VR_V
    iny
    jsr VmSrcByte
    sta f:VR_V+1
    jsr VmPut
    dec <zTemp08
    bne @cw
@next:                          ; VramCommandsNext
    iny
    tya
    clc
    adc <zTemp12
    sta <zTemp12
    bcc @fetch
    inc <zProduct0
    bra @fetch
@repeat:                        ; VramCommandsRepeat: A the count
    iny
    sta <zTemp08
    jsr VmSrcByte
    sta <zTemp09
    iny
    jsr VmSrcByte
    sta <zTemp0A
@rw:
    lda <zTemp09
    sta f:VR_V
    lda <zTemp0A
    sta f:VR_V+1
    jsr VmPut
    dec <zTemp08
    bne @rw
    bra @next
@pairs:                         ; VramCommandsPairs
    iny
    jsr VmSrcByte
    sta <zTemp08
    iny
    jsr VmSrcByte
    sta <zTemp09
@pw:
    iny
    jsr VmSrcByte
    sta f:VR_V
    lda <zTemp09
    sta f:VR_V+1
    jsr VmPut
    dec <zTemp08
    bne @pw
    bra @next
@addadd:                        ; VramCommandsAddressAdd
    iny
    jsr VmSrcByte
    clc
    adc <zMultiplierLo
    sta f:VR_W
    iny
    jsr VmSrcByte               ; (C kept from the low add)
    adc <zMultiplierHi
    pha
    lda <zTemp11
    lsr a
    pla
    bcs @full                   ; bbs0 zTemp11
    and #$0F
@full:
    sta f:VR_W+1
    bra @next
@addr:                          ; VramCommandsAddress
    iny
    jsr VmSrcByte
    sta <zMultiplierLo
    sta f:VR_W
    iny
    jsr VmSrcByte
    sta <zMultiplierHi
    sta f:VR_W+1
    jmp @next

.else
; Without MODE3 nothing calls these (vlist_run.s calls them only under MODE3); the build makes a long entry for every exported name, so they exist and return.
.segment "CODE"
VmRunNumber:
VmListRun:
VmWriteWord:
VmReadWord:
    rts
.endif
