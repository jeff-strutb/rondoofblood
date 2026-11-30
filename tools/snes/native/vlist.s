; vlist.s -- the VRAM lists, native: the frame overlay's list channels (RunListChannel0251, VramListFromIndex and
; VramListFromTableC in sector $251) and the lists the scene loads run (LoadSceneScript's overlay calls, quiet.s).
;
; Each list was run when the cart was built (vlists.py): what it writes is in ROM as the SNES's data, with a
; descriptor of ops (BAT words into MapBuf, tiles to VRAM by the S-CPU's DMA, sprite cells into CellSrc) and the
; RAM the list leaves (its zero page bytes, its exit Y, X and V). The channels' logic is the original's, from
; list_channels_stages.s and front_end_copies.s (the overlay's copies of VramListFromIndex and AddToListWord),
; every RAM write in its order; the tables it reads ($9800, $9802 and $901F of the frame overlay, bank base+4) are
; read from the ROM bank holding the frame's banks at their windows (homes.inc, State_Frame).

.p816
.smart -
.include "native.inc"
.include "ram.inc"
.include "homes.inc"
.include "vlists.inc"

.export Native_RunListChannel0251, NativeVlApply, NativeVlScene, NativeVUpPush
.import MapPut, BatShape

FR      = State_Frame * $10000  ; the frame's banks, read as the frame overlay reads them

; the native direct page (I-RAM $0300): this file's bytes
VDesc   = $40                   ; 3: the descriptor (callers of NativeVlApply set $00:0340-$0342)
VOps    = $44                   ; 2: ops left
VKind   = $46                   ; 2
VAddr   = $48                   ; 2
VLen    = $4A                   ; 2
VSrc    = $4C                   ; 3
VI      = $50                   ; 2
VX      = $52                   ; 1: X on entry
VY      = $54                   ; 2: the descriptor's place
VBytes  = $58                   ; 2
VP      = $5A                   ; 1: P on entry
VRec    = $60                   ; 3: a scene's record
VNum    = $63                   ; 1: its lists left
VAt     = $64                   ; 2: the record's place
VCs     = $66                   ; 2: a sprite cell's top half in its group

.segment "GAME"
.a8
.i8

; ------------------------------------------------------------------------------------------- the channels

; RunListChannel0251 (0251:018). Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves
; them, X the channel.
.a8
.i8
Native_RunListChannel0251:
    dec a
    beq @k1
    dec a
    dec a
    beq @k3
    lda a:ListChannelList,x
    phx
    jsr NativeVlIndex
    plx
    jmp @free
@hold:
    dec a:ListChannelHold,x
    rts
@k1:
    lda a:ListChannelHold,x
    bne @hold
    lda f:FR+OverlayListChannelSeqs
    sta z:zBiosAl
    lda f:FR+OverlayListChannelSeqs+1
    sta z:zBiosAh
    lda a:ListChannelList,x
    asl a
    tay
    jsr RdBios
    sta z:zTemp00
    iny
    jsr RdBios
    sta z:zTemp01
    lda a:ListChannelPlace,x
    asl a
    tay
    jsr Rd00
    cmp #$FF
    beq @free
    cmp #$FE
    beq @again
    sta a:ListChannelHold,x
    inc a:ListChannelPlace,x
    iny
    jsr Rd00
    jmp NativeVlIndex
@free:
    stz a:ListChannelKind,x
    stz a:ListChannelList,x
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
@out:
    rts
@again:
    stz a:ListChannelHold,x
    stz a:ListChannelPlace,x
    bra Native_RunListChannel0251       ; A $FE: the channel's list runs as one list, and the channel is freed
@k3:
    lda z:zPaused                       ; bbs0 zPaused: paused, nothing (A 0, Z 1 as the DECs left them)
    and #$01
    beq :+
    lda #$00
    rts
:   lda a:ListChannelPlace,x
    bne @k3held
    inc a:ListChannelPlace,x
@k3load:
    lda a:ListChannelList,x
    asl a
    tay
    phx
    tyx
    lda f:FR+$9020,x                    ; RunListChannel0251Lists, high byte
    sta f:NativeScratch+63
    lda f:FR+$901F,x
    plx
    sta a:ListWordLo,x
    lda f:NativeScratch+63
    sta a:ListWordHi,x
    bra @k3step
@k3held:
    lda a:ListChannelHold,x
    beq @k3step
    dec a:ListChannelHold,x
    rts
@k3step:
    lda a:ListWordLo,x
    sta z:zTemp00
    lda a:ListWordHi,x
    sta z:zTemp01
    ldy #$00
    jsr Rd00
    bmi @free
    beq @k3wait
    dec a
    beq @k3copy
    dec a
    beq @k3load
@k3copy:
    ; a VRAM-to-VRAM copy (the VDC's read port to its write port). Stage 0's table at $901F holds VRAM lists
    ; (VramListFromTableC's), not copy records, so no kind-3 channel runs in it: this stops rather than guess.
    jsl NativeTrap
    .word $FFFC
@k3wait:
    ldy #$01
    jsr Rd00
    sta a:ListChannelHold,x
    lda #$02
    ; AddToListWord0111 (0251:133)
    clc
    adc a:ListWordLo,x
    sta a:ListWordLo,x
    lda #$00
    adc a:ListWordHi,x
    sta a:ListWordHi,x
    rts

; A = the byte at (zBiosAl),y / (zTemp00),y, read as the frame overlay reads it: below $8000 bank $40, from
; $8000 the frame's banks. N and Z from the byte; C kept.
.a8
.i8
RdBios:
    bit z:zBiosAh
    bmi :+
    lda (zBiosAl),y
    rts
:   phb
    pea State_Frame * $101
    plb
    plb
    lda (zBiosAl),y
    plb
    ora #$00
    rts
.a8
.i8
Rd00:
    bit z:zTemp01
    bmi :+
    lda (zTemp00),y
    rts
:   phb
    pea State_Frame * $101
    plb
    plb
    lda (zTemp00),y
    plb
    ora #$00
    rts

; VramListFromIndex0111 (0251:151) and VramListFromTableC (0251:142): list A; N set (a number from $80) the
; table at $901F, else the table at the pointer at $9802. Their RAM as the original's (zBiosAl-Ah, zProduct1-2),
; then the list. Exit: as VramListRun.
.a8
.i8
NativeVlIndex:
    bmi @c
    asl a
    tay
    lda f:FR+OverlayListChannelSeqs+2
    sta z:zBiosAl
    lda f:FR+OverlayListChannelSeqs+3
    sta z:zBiosAh
    jsr RdBios
    sta z:zProduct1
    iny
    jsr RdBios
    sta z:zProduct2
    tya
    lsr a                               ; the list's number
    cmp #<VlT2Count
    bcc :+
    jsl NativeTrap                      ; a list past the table vlists.py read
    .word $FFFB
:   ldy #$00
    phx
    rep #$30
    .a16
    .i16
    and #$00FF
    sta f:NativeScratch+62
    asl a
    adc f:NativeScratch+62
    tax
    lda f:VlT2,x
    sta f:$000300+VDesc
    sep #$20
    .a8
    lda f:VlT2+2,x
    bra @go
@c:
    asl a
    tay
    phx
    tyx
    lda f:FR+$901F,x                    ; VramListFromTableCProduct1s
    sta z:zProduct1
    lda f:FR+$9020,x
    sta z:zProduct2
    txa
    lsr a
    cmp #<VlTCCount
    bcc :+
    jsl NativeTrap
    .word $FFFB
:   rep #$30
    .a16
    .i16
    and #$00FF
    sta f:NativeScratch+62
    asl a
    adc f:NativeScratch+62
    tax
    lda f:VlTC,x
    sta f:$000300+VDesc
    sep #$20
    .a8
    lda f:VlTC+2,x
@go:
    sta f:$000300+VDesc+2
    sep #$30
    .i8
    plx
    ldy #$00
    jmp NativeVlApply

; ------------------------------------------------------------------------------------------- the scenes

; A scene's lists, as LoadSceneScript runs its overlay calls, and the RAM it leaves (vlists.py, VlScene): zTemp02
; the scene, zTemp00-01 its record, zTemp08-09 its end op, zProduct1-2 the last call's list. Exit: A the end op,
; N and Z from comparing it with $80, C 1.
.a8
.i8
NativeVlScene:
    sta z:zTemp02
    phb
    phd
    pea $0300
    pld
    rep #$30
    .a16
    .i16
    and #$00FF
    sta z:VAt
    asl a
    adc z:VAt
    tax
    lda f:VlScene,x
    sta z:VRec
    sep #$20
    .a8
    lda f:VlScene+2,x
    sta z:VRec+2
    lda [VRec]
    sta z:VNum
    bpl :+
    jsl NativeTrap                      ; a scene whose overlay calls were not built (ncart.py, SCENE_CALLS)
    .word $FFFA
:   ldy #$0009
    sty z:VAt
@list:
    lda z:VNum
    beq @done
    dec z:VNum
    rep #$20
    .a16
    ldy z:VAt
    lda [VRec],y
    sta z:VDesc
    iny
    iny
    sep #$20
    .a8
    lda [VRec],y
    sta z:VDesc+2
    iny
    sty z:VAt
    pld
    pea $4040
    plb
    plb
    sep #$30
    .i8
    jsr NativeVlApply
    rep #$10
    .i16
    phd
    pea $0300
    pld
    bra @list
@done:
    ldy #$0001
    lda [VRec],y
    sta f:zTemp00
    iny
    lda [VRec],y
    sta f:zTemp01
    iny
    lda [VRec],y
    sta f:zTemp08
    iny
    lda [VRec],y
    sta f:zTemp09
    ldy #$0008
    lda [VRec],y
    beq :+
    ldy #$0006
    lda [VRec],y
    sta f:zProduct1
    iny
    lda [VRec],y
    sta f:zProduct2
:   ldy #$0005
    lda [VRec],y
    pld
    plb
    sep #$10
    .i8
    cmp #$80
    rts

; ------------------------------------------------------------------------------------------- one list

; The list at the descriptor in $00:0340-$0342, as VramListRun runs it: its ops, then its RAM. Entry: X as the
; list is entered with; 8-bit A, X and Y; D 0, the data bank $40. Exit: as VramListRun: A $FF, N 0, Z 1, C 1; Y,
; X (0 after a block copy, else kept) and V as the list leaves them; its zero page bytes written.
.a8
.i8
NativeVlApply:
    php
    phb
    phd
    pea $0300
    pld
    stx z:VX
    sep #$20
    .a8
    lda 4,s                             ; P on entry (the stack: D 1-2, B 3, P 4)
    sta z:VP
    lda z:VDesc+2
    bne :+
    jsl NativeTrap                      ; no list there (vlists.py could not run it)
    .word $FFFD
:   rep #$30
    .a16
    .i16
    lda [VDesc]
    and #$00FF
    sta z:VOps
    ldy #13
@op:
    lda z:VOps
    bne :+
    jmp @ram
:   dec z:VOps
    lda [VDesc],y
    and #$00FF
    sta z:VKind
    iny
    lda [VDesc],y
    sta z:VAddr
    iny
    iny
    lda [VDesc],y
    sta z:VLen
    iny
    iny
    lda [VDesc],y
    sta z:VSrc
    iny
    iny
    lda [VDesc],y
    and #$00FF
    sta z:VSrc+2
    iny
    sty z:VY
    lda z:VKind
    bne :+
    jmp @bat
:   cmp #$0001
    bne :+
    jmp @tiles
:
    ; sprite cells: each one's graphics in ROM, its slot to be uploaded again. The lists' cells are in ROM in groups
    ; of four by cell number (vlists.py, quad_rows): cells 0 and 1's top halves (64 bytes each), their bottom halves,
    ; then cells 2 and 3's; VSrc is the first cell's group and CellSrc a cell's top half (its bottom 128 bytes on).
    lda z:VAddr
    asl a
    adc z:VAddr
    tax
    ldy z:VAddr
@cell:
    tya
    and #$0002
    xba
    lsr a                               ; (c AND 2) x 128
    sta z:VCs
    tya
    and #$0001
    xba
    lsr a
    lsr a                               ; (c AND 1) x 64
    ora z:VCs
    clc
    adc z:VSrc
    sta z:VCs
    cmp f:CellSrc,x                     ; the same graphics as the cell has (the same place in ROM): no upload
    bne @newsrc
    lda f:CellSrc+2,x
    eor z:VSrc+2
    and #$00FF
    bne @newsrc
    bra @samesrc
@newsrc:
    lda z:VCs
    sta f:CellSrc,x
    sep #$20
    .a8
    lda z:VSrc+2
    sta f:CellSrc+2,x
    rep #$30                            ; its fixed places (Richter's, the streamed ones) given the graphics
    .a16
    phy
    lda z:VSrc+2
    and #$00FF
    tax
    phx
    tyx
    ply
    lda z:VCs
    jsl SprHomeUpload                   ; objsprites.s
    ply
    sep #$20
    .a8
@samesrc:
    rep #$21
    .a16
    tya
    and #$0003
    cmp #$0003
    bne :+
    lda z:VSrc                          ; the group's last cell: the next group
    clc
    adc #512
    sta z:VSrc
:   iny
    tya
    asl a
    sty z:VI
    clc
    adc z:VI
    tax
    dec z:VLen
    bne @cell
    bra @next
@tiles:
    lda z:VLen
    asl a
    jsr NativeVUpPush
    bra @next
@bat:
    lda f:BatShape              ; the stage's BAT is 64 x 64: a BAT place is the SNES map's (MapPut)
    and #$0007
    cmp #$0005
    beq :+
    jsl NativeTrap
    .word $FFC2
:   ldy #$0000
@word:
    lda [VSrc],y                ; the SNES entry (vlists.py converted it)
    sta f:NativeScratch+14
    tya
    lsr a
    clc
    adc z:VAddr
    and #$0FFF
    tax
    jsr MapPut
    iny
    iny
    dec z:VLen
    bne @word
@next:
    ldy z:VY
    jmp @op
@ram:
    ; the list's zero page bytes, as its mask says (vlists.py DESC_ZP: $08 $09 $0A $11 $12 $13 $16 $17)
    sep #$30
    .a8
    .i8
    ldy #$01
    lda [VDesc],y
    sta z:VI
    iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000008
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000009
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$00000A
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000011
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000012
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000013
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000016
:   iny
    lsr z:VI
    bcc :+
    lda [VDesc],y
    sta f:$000017
:   ldy #12
    lda [VDesc],y                       ; V: $40 set, 0 clear, $80 as on entry
    bpl :+
    lda z:VP
    and #$40
:   sta f:NativeScratch+60
    ldy #11
    lda [VDesc],y
    beq :+
    stz z:VX
:   ldy #10
    lda [VDesc],y
    tay
    ldx z:VX
    pld
    plb
    plp
    lda f:NativeScratch+60
    beq :+
    sep #$40
    bra :++
:   clv
:   lda #$FF
    cmp #$FF
    rts

; One tile upload into the S-CPU's ring (native.inc VUpQueue): source VSrc, VRAM word address VAddr, A the bytes.
; Waits while the ring is full. 16-bit A, X and Y; D $0300.
.a8
.i8
NativeVUpPush:
    .a16
    .i16
    sta z:VBytes
    sep #$20
    .a8
@wait:
    lda f:VUpTail
    inc a
    and #VUpSize-1
    cmp f:VUpHead
    beq @wait
    rep #$20
    .a16
    lda f:VUpTail
    and #$00FF
    asl a
    asl a
    asl a
    tax
    lda z:VSrc
    sta f:VUpQueue,x
    lda z:VSrc+2
    sta f:VUpQueue+2,x                  ; the bank, and the address's low byte rewritten next
    lda z:VAddr
    sta f:VUpQueue+3,x
    lda z:VBytes
    sta f:VUpQueue+5,x
    sep #$20
    .a8
    lda f:VUpTail
    inc a
    and #VUpSize-1
    sta f:VUpTail
    rep #$20
    .a16
    rts
