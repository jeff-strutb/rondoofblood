; room_m3: the room build of MODE3 (MODE3_NOTES.txt section 7), game code. Every PC Engine map word the room shows gets an 8-bit SNES tile, made from the
; video memory mirror (vram_mirror.s) the first time the word is met, and every palette entry its pixels use gets a CGRAM entry the first time it is met
; (BgPalMap, 256 words in MODE3; its colour is the original's last write to that entry, BgPalOrig). BG1 of mode 3: a pixel is its CGRAM entry, 0 transparent.
; SA-1 code, game conventions (CALL, D = $3000). Assembled only with MODE3 (engine.inc); the exported names return otherwise.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_pal.inc"

.export RmReset, RmXlat, RmFlush, RmEntry, BgPalOrig     ; (one line: the build makes the long entries from it)

BgPalOrig       = $43DC00       ; (moved from $43:3400, + $A800) 256 words: the colour (SNES BGR555) the original last wrote to background entry e (PalPut), whatever the map

.if MODE3

; ---- BW-RAM (ENGINE.md section 2) ----
RM_VARS         = $43DE00       ; 256 bytes of variables (moved from $43:3600, + $A800; DB = $43 code reads them by their low word)
RmNextTile      = RM_VARS + $00 ; word  the next free tile slot
RmCap           = RM_VARS + $02 ; word  the profile's tiles (640 GENERAL, 384 STAGE0)
RmNextEnt       = RM_VARS + $04 ; word  the entries handed out (the place in the order of section 7.1)
RmOver          = RM_VARS + $06 ; word  words met with no slot left (OPEN: the 6 loads of section 7)
RmPendHead      = RM_VARS + $08 ; word  the first pending slot's place in RmPend (bytes)
RmPendEnd       = RM_VARS + $0A ; word  the end of RmPend (bytes)
RmKey           = RM_VARS + $0C ; word  the PC Engine word looked up
RmT             = RM_VARS + $0E ; word  scratch
RmBase          = RM_VARS + $10 ; word  the mirror word address of the tile being made
RmPal16         = RM_VARS + $12 ; word  its palette * 16
RmRow           = RM_VARS + $14 ; word  the row being made
RmIdx           = RM_VARS + $16 ; word  a pixel's colour index
RmRing          = RM_VARS + $18 ; word  the staging buffer the next send takes (0-15)
RmSlot          = RM_VARS + $1A ; word  the slot being made
RmE             = RM_VARS + $1C ; word  an entry being handed out
RmPl            = RM_VARS + $20 ; 4 bytes: the row's PC Engine planes 0-3
RmOut           = RM_VARS + $28 ; 8 bytes: the row's SNES planes 0-7
RmTile          = RM_VARS + $30 ; word  the changed PC Engine tile being looked for (RmScan)
RmByte          = RM_VARS + $32 ; word  the byte of VramMirrorChanged being looked at
RmBits          = RM_VARS + $34 ; word  that byte's bits not yet looked at (RmPush uses RmT)
RmT2            = RM_VARS + $3C ; word  scratch: the SNES word RmInsert puts
RmFull          = RM_VARS + $36 ; word  1: a word met no slot this frame (RmRecycle runs at the next RmFlush)
RmFreeN         = RM_VARS + $38 ; word  slots in RmFree
RmI             = RM_VARS + $3A ; word  scratch: a loop's place
RmFree          = $43D500       ; 640 words: slots RmRecycle freed, taken before new ones
RmMark          = $43DA00       ; 80 bytes: bit (slot & 7) of byte (slot >> 3): a word of the table uses the slot (RmRecycle)
RmPendBits      = RM_VARS + $80 ; 80 bytes: bit (slot & 7) of byte (slot >> 3): the slot is in RmPend
RmPend          = $43F880       ; (moved from $43:3700) 640 words: slots whose tile is still to be sent, in order
RmSlotWord      = $438040       ; 640 words: the PC Engine word each slot was made for
RmStage         = $43D100       ; 16 x 64 bytes: the staging buffers of one frame's sends
RmCache         = $43E880       ; 1,024 x (PC Engine word, SNES word): the word cache, $FFFF an empty key
RM_CACHE_N      = 1024
RM_RING         = 16

.segment "CODE"
.a8
.i8

; WHAT IT DOES: A room's load (screen off): the word cache empty, no tile slot taken (slot 0 blank), no entry handed out (BgPalMap all $FFFF), BgrObjRes 0,
; nothing pending. The profile's tiles from EngSceneKind (1 = STAGE0: 384; else GENERAL: 640; section 2).
; Entry: any. Exit: M = 1, X = 1; A, X, Y changed.
RmReset:
    php
    rep #$30
.a16
.i16
    lda #$FFFF
    ldx #$0000
@c:
    sta f:RmCache,x
    inx
    inx
    inx
    inx
    cpx #RM_CACHE_N * 4
    bcc @c
    ldx #$0000
@m:
    sta f:BgPalMap,x
    inx
    inx
    cpx #$0200
    bcc @m
    lda #$0000
    ldx #$0000
@pb:
    sta f:RmPendBits,x          ; nothing pending
    inx
    inx
    cpx #80
    bcc @pb
    ldx #$0000
@ch:
    sta f:VramMirrorChanged,x   ; no slot holds a tile yet: the changes before this room are the slots' first making
    inx
    inx
    cpx #$0100
    bcc @ch
    lda #$0001
    sta f:RmNextTile
    lda #$0000
    sta f:RmFull
    sta f:RmFreeN
    sta f:RmNextEnt
    sta f:RmOver
    sta f:RmPendHead
    sta f:RmPendEnd
    sta f:RmRing
    lda f:EngSceneKind
    and #$00FF
    cmp #$0001
    bne @gen
    lda #384
    bra @cap
@gen:
    lda #640
@cap:
    sta f:RmCap
    sep #$20
.a8
    lda #$00
    sta f:BgRoom+BgrObjRes
    plp
    rts

; WHAT IT DOES: The SNES map word of PC Engine map word A (section 7.2): the word cache's answer, or, a word met first, the next tile slot (its tile queued to be
; made and sent: RmFlush) and the cache entry. A tile number below $100 or past $7FF, a full cache or no slot left: 0 (blank).
; Entry: M = 0, X = 0; A the PC Engine word. Exit: M = 0, X = 0; A the SNES word; X, Y changed.
RmXlat:
.a16
.i16
    sta f:RmKey
    and #$0FFF
    cmp #$0100
    bcc @blank
    cmp #$0800
    bcs @blank
    lda f:RmKey
    xba
    eor f:RmKey
    and #$03FF                  ; the hash: (high byte ^ low byte) and the low bits of the high byte
    asl a
    asl a
    tax
    ldy #RM_CACHE_N
@probe:
    lda f:RmCache,x
    cmp f:RmKey
    beq @hit
    cmp #$FFFF
    beq @new
    txa
    clc
    adc #$0004
    and #(RM_CACHE_N * 4 - 1)
    tax
    dey
    bne @probe
@blank:
    lda #$0000
    rts
@hit:
    lda f:RmCache+2,x
    rts
@new:
    lda f:RmFreeN
    beq @fresh
    dec a                       ; a slot RmRecycle freed
    sta f:RmFreeN
    asl a
    phx
    tax
    lda f:RmFree,x
    plx
    pha
    bra @took
@fresh:
    lda f:RmNextTile
    cmp f:RmCap
    bcc @slot
    lda f:RmOver
    inc a
    sta f:RmOver
    lda #$0001
    sta f:RmFull                ; no slot: blank now, not kept in the cache; RmRecycle at the next frame's start
    lda #$0000
    rts
@slot:
    pha
    inc a
    sta f:RmNextTile
@took:
    lda 1,s
    asl a
    tay
    lda f:RmKey
    phx
    tyx
    sta f:RmSlotWord,x          ; the slot's PC Engine word
    lda 3,s
    jsr RmPush                  ; pending
    plx
    pla                         ; the SNES word: the slot, no flips, priority 0 (bits 10-12 do nothing in 8 bits a pixel)
@keep:
    pha
    lda f:RmKey
    sta f:RmCache,x
    pla
    sta f:RmCache+2,x
    rts

; WHAT IT DOES: The CGRAM entry of the original's background entry A (palette * 16 + index, index 1-15), handed out the first time (section 7.1): 1-127, then
; 128 + 16p (p 7 down to 0), then 128 + 16p + 1..15 (p 7 down; BgrObjRes the groups taken); its colour BgPalOrig[e] into EngCgram and the palette marked.
; Past the 255 entries (never measured): 0.
; Entry: M = 0, X = 0; A the entry 0-255. Exit: M = 0, X = 0; A the CGRAM entry; X, Y kept.
RmEntry:
.a16
.i16
    phx
    phy
    and #$00FF
    sta f:RmE
    asl a
    tax
    lda f:BgPalMap,x
    cmp #$FFFF
    beq @give
    brl @out
@give:
    lda f:RmNextEnt
    cmp #127
    bcs @n1
    inc a                       ; 1-127
    bra @have
@n1:
    cmp #135
    bcs @n2
    sec
    sbc #127                    ; 0-7
    eor #$0007                  ; p = 7 down to 0
    asl a
    asl a
    asl a
    asl a
    clc
    adc #128                    ; 128 + 16p
    bra @have
@n2:
    sec
    sbc #135                    ; the place among the groups' entries
    ldy #$0000                  ; the group (0 = p 7)
@div:
    cmp #15
    bcc @rem
    sbc #15
    iny
    bra @div
@rem:
    cpy #$0008
    bcc @ingrp
    lda #$0000                  ; past every group
    brl @out
@ingrp:
    sta f:RmT                   ; j, 0-14
    tya
    inc a
    sep #$20
.a8
    cmp f:BgRoom+BgrObjRes
    bcc @taken
    sta f:BgRoom+BgrObjRes      ; the group is the room's now (obj_'s OP_LIM follows)
@taken:
    rep #$20
.a16
    tya
    eor #$0007                  ; p
    asl a
    asl a
    asl a
    asl a
    clc
    adc #129                    ; 128 + 16p + 1
    clc
    adc f:RmT
@have:
    pha
    lda f:RmNextEnt
    inc a
    sta f:RmNextEnt
    lda f:RmE
    asl a
    tax
    lda 1,s
    sta f:BgPalMap,x            ; the map: the original's entry -> the CGRAM entry
    lda f:BgPalOrig,x
    pha
    lda 3,s
    asl a
    tax
    pla
    sta f:EngCgram,x            ; its colour
    lda 1,s
    lsr a
    lsr a
    lsr a
    lsr a                       ; its CGRAM palette
    sta f:RmT
    sep #$30
.a8
.i8
    CALL PalDirty
    bcc @marked
    rep #$30
.a16
.i16
    lda f:RmT
    tax
    lda #$0000
    sec
@bit:
    rol a
    dex
    bpl @bit
    ora f:BgPalPend             ; refused: bg_pal's flush asks again
    sta f:BgPalPend
@marked:
    rep #$30
.a16
.i16
    pla
@out:
    ply
    plx
    rts

; WHAT IT DOES: Makes the 8-bit tile of slot A into staging buffer RmRing (section 7.2): the mirror's 16 words of the PC Engine tile, each pixel's index through
; RmEntry. SNES 8 bits a pixel: byte 16k + 2r + h is plane 2k + h of row r (bsnes fetchCharacter), bit 7 the left pixel.
; Entry: M = 0, X = 0; A the slot. Exit: M = 0, X = 0; A, X, Y changed.
RmMake:
.a16
.i16
    sta f:RmSlot
    asl a
    tax
    lda f:RmSlotWord,x
    pha
    and #$0FFF
    asl a
    asl a
    asl a
    asl a
    sta f:RmBase                ; the tile's first word in the mirror
    pla
    xba
    and #$00F0
    sta f:RmPal16               ; (word >> 12) * 16
    lda #$0000
    sta f:RmRow
@row:
    lda f:RmBase
    clc
    adc f:RmRow
    tax
    CALL VramMirrorRead         ; planes 0 (low) / 1 (high)
    sta f:RmPl
    txa
    clc
    adc #$0008
    tax
    CALL VramMirrorRead         ; planes 2 / 3
    sta f:RmPl+2
    lda #$0000
    sta f:RmOut
    sta f:RmOut+2
    sta f:RmOut+4
    sta f:RmOut+6
    ldy #$0008                  ; eight pixels, the left first
@px:
    sep #$20
.a8
    lda #$00
    asl RmPlLong+3
    rol a
    asl RmPlLong+2
    rol a
    asl RmPlLong+1
    rol a
    asl RmPlLong+0
    rol a                       ; index: plane 3 the high bit
    rep #$20
.a16
    and #$00FF
    beq @zero
    clc
    adc f:RmPal16
    jsr RmEntryNear             ; the CGRAM entry
@zero:
    sep #$20
.a8
    lsr a
    rol RmOutLong+0
    lsr a
    rol RmOutLong+1
    lsr a
    rol RmOutLong+2
    lsr a
    rol RmOutLong+3
    lsr a
    rol RmOutLong+4
    lsr a
    rol RmOutLong+5
    lsr a
    rol RmOutLong+6
    lsr a
    rol RmOutLong+7
    rep #$20
.a16
    dey
    bne @px
    lda f:RmRing                ; the row's bytes into the buffer
    xba
    lsr a
    lsr a                       ; ring * 64
    clc
    adc f:RmRow
    adc f:RmRow                 ; + 2r
    tax
    lda f:RmOut
    sta f:RmStage,x             ; planes 0 / 1
    lda f:RmOut+2
    sta f:RmStage+16,x          ; planes 2 / 3
    lda f:RmOut+4
    sta f:RmStage+32,x          ; planes 4 / 5
    lda f:RmOut+6
    sta f:RmStage+48,x          ; planes 6 / 7
    lda f:RmRow
    inc a
    sta f:RmRow
    cmp #$0008
    bcs @made
    jmp @row
@made:
    rts

; RmEntry from this file, with the data bank's addressing of RmPl / RmOut avoided: X and Y kept by RmEntry.
RmEntryNear:
.a16
.i16
    CALL RmEntry
    rts

; RmPl and RmOut by absolute address in bank $43 (ASL / ROL have no long form): the routine runs with the data bank set to $43 around the pixel loop.
RmPlLong        = .loword(RmPl)
RmOutLong       = .loword(RmOut)

; WHAT IT DOES: Sends the pending slots' tiles (made now, from the mirror and the entries as they are) through VQ_BG, up to the 16 staging buffers a frame;
; a refused send stays pending for the next frame. Called once a frame (FrameRunListChannels) and, screen off, by the room's load.
; Entry: any. Exit: M = 1, X = 1; A, X, Y changed.
RmFlush:
    php
    rep #$30
.a16
.i16
    jsr RmRecycle               ; the slots ran out last frame: free the ones the map does not use (section 7.2)
    jsr RmScan                  ; the mirror's changed tiles: their slots pending again (section 7.3)
    lda #$0000
    sta f:RmRing
@next:
    lda f:RmPendHead
    cmp f:RmPendEnd
    bcc @more
    brl @empty
@more:
    lda f:RmRing
    cmp #RM_RING
    bcc @room
    brl @out
@room:
    lda f:RmPendHead
    tax
    lda f:RmPend,x
    asl a
    tax
    lda f:RmSlotWord,x
    and #$0FFF
    bne @live
    lda f:RmPendHead            ; a freed slot (RmRecycle): nothing to send; off the list
    tax
    lda f:RmPend,x
    jsr RmBitOf
    eor #$00FF
    sep #$20
.a8
    and f:RmPendBits,x
    sta f:RmPendBits,x
    rep #$20
.a16
    lda f:RmPendHead
    inc a
    inc a
    sta f:RmPendHead
    brl @next
@live:
    lda f:RmPendHead
    tax
    lda f:RmPend,x
    pha
    phb
    sep #$20
.a8
    lda #$43
    pha
    plb                         ; the data bank: RmPl / RmOut
    rep #$20
.a16
    lda 2,s
    jsr RmMake
    plb
    pla                         ; the slot
    asl a
    asl a
    asl a
    asl a
    asl a                       ; its VRAM word address: the tile base 0 + slot * 32 words
    sta f:EngVqArg
    lda f:RmRing
    xba
    lsr a
    lsr a
    clc
    adc #.loword(RmStage)
    sta f:EngVqArg+2
    lda #$0040
    sta f:EngVqArg+5            ; 64 bytes
    sep #$30
.a8
.i8
    lda #.bankbyte(RmStage)
    sta f:EngVqArg+4
    ldx #VQ_BG
    CALL VqAdd
    rep #$30
.a16
.i16
    bcs @out                    ; refused: the same slot first next frame
    lda f:RmPendHead
    tax
    lda f:RmPend,x
    jsr RmBitOf                 ; sent: no longer pending
    eor #$00FF
    sep #$20
.a8
    and f:RmPendBits,x
    sta f:RmPendBits,x
    rep #$20
.a16
    lda f:RmPendHead
    inc a
    inc a
    sta f:RmPendHead
    lda f:RmRing
    inc a
    sta f:RmRing
    brl @next
@empty:
    lda #$0000
    sta f:RmPendHead
    sta f:RmPendEnd
@out:
    plp
    rts

; WHAT IT DOES: X := the word cache's first place for PC Engine word A (RmXlat's hash). M = 0, X = 0; A changed.
RmHash:
.a16
.i16
    sta f:RmT
    xba
    eor f:RmT
    and #$03FF
    asl a
    asl a
    tax
    rts

; WHAT IT DOES: The word cache's answer for PC Engine word A, without handing out a slot: C set and A the SNES word, or C clear (not in the cache).
; Entry: M = 0, X = 0. Exit: M = 0, X = 0; X, Y changed.
RmFind:
.a16
.i16
    sta f:RmKey
    jsr RmHash
    ldy #RM_CACHE_N
@p:
    lda f:RmCache,x
    cmp f:RmKey
    beq @hit
    cmp #$FFFF
    beq @no
    txa
    clc
    adc #$0004
    and #(RM_CACHE_N * 4 - 1)
    tax
    dey
    bne @p
@no:
    clc
    rts
@hit:
    lda f:RmCache+2,x
    sec
    rts

; WHAT IT DOES: The word cache gets (PC Engine word A, SNES word RmT2) at the first empty place from its hash (the cache holds at most 640 slots' words of 1,024).
; Entry: M = 0, X = 0. Exit: M = 0, X = 0; A, X, Y changed.
RmInsert:
.a16
.i16
    sta f:RmKey
    jsr RmHash
@p:
    lda f:RmCache,x
    cmp #$FFFF
    beq @put
    txa
    clc
    adc #$0004
    and #(RM_CACHE_N * 4 - 1)
    tax
    bra @p
@put:
    lda f:RmKey
    sta f:RmCache,x
    lda f:RmT2
    sta f:RmCache+2,x
    rts

; WHAT IT DOES: Section 7.2, the slots ran out (RmFull): every slot a word of the table (TerrainMap, the original's 64 x 64 map as PC Engine words) uses is kept with
; its number (the map's SNES words and the VRAM tiles stay right), every other slot is freed (RmFree, its word 0 so RmScan and RmFlush pass it by), the cache is made
; again from the kept slots, and bg_map drops its translated blocks and translates the cells that met no slot (BgmRefill). At a frame's start (RmFlush).
; Entry: M = 0, X = 0. Exit: M = 0, X = 0; A, X, Y changed.
RmRecycle:
.a16
.i16
    lda f:RmFull
    bne @go
    rts
@go:
    lda #$0000
    ldx #$0000
@cm:
    sta f:RmMark,x
    inx
    inx
    cpx #80
    bcc @cm
    lda #$0000
    sta f:RmI
@cell:                          ; the table's words: their slots marked
    lda f:RmI
    asl a
    tax
    lda f:TerrainMap,x
    pha
    and #$0FFF
    cmp #$0100
    bcc @cskip
    cmp #$0800
    bcs @cskip
    pla
    jsr RmFind
    bcc @cnext
    cmp #$0000
    beq @cnext
    jsr RmBitOf
    sep #$20
.a8
    ora f:RmMark,x
    sta f:RmMark,x
    rep #$20
.a16
    bra @cnext
@cskip:
    pla
@cnext:
    lda f:RmI
    inc a
    sta f:RmI
    cmp #$1000
    bcc @cell
    lda #$FFFF                  ; the cache made again
    ldx #$0000
@cc:
    sta f:RmCache,x
    inx
    inx
    cpx #RM_CACHE_N * 4
    bcc @cc
    lda #$0000
    sta f:RmFreeN
    lda #$0001
    sta f:RmI
@slot:
    lda f:RmI
    cmp f:RmNextTile
    bcs @done
    jsr RmBitOf
    sep #$20
.a8
    and f:RmMark,x
    rep #$20
.a16
    beq @free
    lda f:RmI
    sta f:RmT2
    asl a
    tax
    lda f:RmSlotWord,x
    jsr RmInsert                ; kept: the same slot
    bra @snext
@free:
    lda f:RmI
    asl a
    tax
    lda #$0000
    sta f:RmSlotWord,x
    lda f:RmFreeN
    asl a
    tax
    lda f:RmI
    sta f:RmFree,x
    lda f:RmFreeN
    inc a
    sta f:RmFreeN
@snext:
    lda f:RmI
    inc a
    sta f:RmI
    bra @slot
@done:
    lda #$0000
    sta f:RmFull
    CALL BgmRefill
    rep #$30
    rts

; WHAT IT DOES: A := the bit of slot A in its byte of RmPendBits (1 << (slot & 7)), X := the byte (slot >> 3). M = 0, X = 0; Y kept.
RmBitOf:
.a16
.i16
    pha
    lsr a
    lsr a
    lsr a
    tax
    pla
    and #$0007
    phx
    tax
    lda #$0001
@sh:
    dex
    bmi @done
    asl a
    bra @sh
@done:
    plx
    rts

; WHAT IT DOES: Slot A pending (its tile made and sent by RmFlush), once: a slot already in RmPend is not put there again.
; Entry: M = 0, X = 0; A the slot. Exit: M = 0, X = 0; A, X changed; Y kept.
RmPush:
.a16
.i16
    pha
    jsr RmBitOf
    sep #$20
.a8
    sta f:RmT
    and f:RmPendBits,x
    bne @already
    lda f:RmT
    ora f:RmPendBits,x
    sta f:RmPendBits,x
    rep #$20
.a16
    lda f:RmPendEnd
    tax
    pla
    sta f:RmPend,x
    inx
    inx
    txa
    sta f:RmPendEnd
    rts
@already:
    rep #$20
.a16
    pla
    rts

; WHAT IT DOES: Section 7.3: every tile the mirror marks changed (VramMirrorChanged: a list's pattern words in play, as the VDC took them) clears its bit, and
; every slot made from that PC Engine tile (any palette: RmSlotWord & $FFF) is pending again, so its 8-bit tile is made anew from the mirror.
; Entry: M = 0, X = 0. Exit: M = 0, X = 0; A, X, Y changed.
RmScan:
.a16
.i16
    lda #$0000
    sta f:RmByte
@byte:
    lda f:RmByte
    tax
    lda f:VramMirrorChanged,x
    and #$00FF
    beq @nextb
    sta f:RmBits                ; its bits
    sep #$20
.a8
    lda #$00
    sta f:VramMirrorChanged,x   ; seen
    rep #$20
.a16
    lda f:RmByte
    asl a
    asl a
    asl a
    sta f:RmTile                ; the byte's first tile
@bit:
    lda f:RmBits
    beq @nextb
    lsr a
    sta f:RmBits
    bcc @tnext
    ldy #$0001                  ; the slots made so far
@slot:
    tya
    cmp f:RmNextTile
    bcs @tnext
    asl a
    tax
    lda f:RmSlotWord,x
    and #$0FFF
    cmp f:RmTile
    bne @snext
    tya
    phy
    jsr RmPush
    ply
@snext:
    iny
    bra @slot
@tnext:
    lda f:RmTile
    inc a
    sta f:RmTile
    bra @bit
@nextb:
    lda f:RmByte
    inc a
    sta f:RmByte
    cmp #$0100
    bcc @byte
    rts

.else
.segment "CODE"
RmReset:
RmXlat:
RmFlush:
RmEntry:
    rts
.endif
