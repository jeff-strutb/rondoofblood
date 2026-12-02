; A test cartridge, not the port: plays a film of Stage 0 made at build time from the original's
; recorded frames (tools/snes/assets/objplan.py and tools/snes/assets/filmdata.py), one film frame
; a video frame, so that tools/snes/filmcheck.py can compare every frame with the original's
; picture and time every vertical-blank routine by its marks.
;
; The cartridge's code is only this: the start, which loads the background, the three horse tables
; and the first frame's streamed cells with the screen off, and the vertical-blank routine, which
; sends what the film frame's data says. It does not read a PC Engine sprite table: each frame's
; sprite table (OAM), colours, HDMA table, OBSEL value and list of cell loads were made on the
; host. tools/snes/build.py --film DIR assembles it with snes/boot's header.s, sa1.s and ports.s,
; linked by snes/test/filmshow.cfg, with DIR's film.inc (the constants below) and film.bin (the
; data, at ROM offset $10000 on: HiROM bank $C1 on, as the SA-1 maps the ROM at power on).
;
; A mark is a write to $21FF (snes/test/costs.s): $00 at the vertical-blank routine's first
; instruction (as costs.s marks the blank's start) and $81 at its last write before it returns.

.p816
.include "hardware.inc"
.include "film.inc"

.export Reset, Nmi, Unused
.import ClearPorts

MARK      = $21FF               ; the mark port
HDMAEN    = $420C
DMAP7     = $4370               ; HDMA channel 7: the pattern, the port, the table's address and bank
BBAD7     = $4371
A1T7      = $4372
A1B7      = $4374
HVBJOY    = $4212               ; bit 7 in the vertical blank
DMA0      = $4300               ; channel 0's registers: the direct page while LoadCells runs

TILES_AT  = $0000               ; layer 1's tiles (VRAM words); docs/rondo/SNES_PLAN.md 17, Stage 0
MAP_AT    = $1000               ; its 64 x 64 map
OBJ_AT    = $4000               ; the streamed table; the three horse tables at $5000, $6000, $7000
HORSES_AT = $5000
ENTRY     = 16                  ; a frame's entry in the frame table (filmdata.py)

; direct page
FramePtr  = $00                 ; 3 bytes: the next film frame's entry
FramesLeft = $04                ; word: film frames not yet shown

; WHAT IT DOES: Copies count bytes from a long ROM address to VRAM from the address already set.
.macro TO_VRAM src, count
    lda #^src
    ldx #.loword(src)
    ldy #count
    jsr DmaToVram
.endmacro

.segment "CODE"

; WHAT IT DOES: Runs at power on and reset. With the screen blanked: Mode 1, layer 1's tiles,
; 64 x 64 map and the OBJ tables placed as docs/rondo/SNES_PLAN.md 17 gives for Stage 0; the tiles,
; the map, the three horse tables and the first film frame's streamed cells sent by DMA; HDMA
; channel 7 set to write BG1HOFS and BG1VOFS (pattern 3). Then the vertical-blank NMI is turned on
; at the end of a blank, so that its first run is a whole one, and the main program waits.
; HOW: native mode, 8-bit A and 16-bit X and Y, stack at $1FFF, direct page 0, the ports cleared,
; as bgshow.s. The screen stays blanked until the first NMI has sent the first frame.
; Entry: reset. Exit: never.
.a8
.i16
Reset:
    sei
    clc
    xce
    rep #$18                    ; 16-bit index, decimal off
    sep #$20
    ldx #$1FFF
    txs
    pea $0000
    pld
    lda #$8F
    sta INIDISP
    stz NMITIMEN
    jsr ClearPorts
    stz HDMAEN

    lda #$01
    sta BGMODE                  ; Mode 1, 8 x 8 tiles
    lda #(MAP_AT >> 10) << 2 | $03
    sta BG1SC                   ; 64 x 64 tiles
    lda #TILES_AT >> 12
    sta BG12NBA
    lda #OBJ_AT >> 13
    sta OBSEL
    lda #$80
    sta VMAIN
    ldx #TILES_AT
    stx VMADD
    TO_VRAM FILM_TILES, FILM_TILES_SIZE
    ldx #MAP_AT
    stx VMADD
    TO_VRAM FILM_MAP, 8192
    ldx #OBJ_AT
    stx VMADD
    TO_VRAM FILM_RING0, 8192
    ldx #HORSES_AT
    stx VMADD
    TO_VRAM FILM_HORSES, 24576

    lda #$03
    sta DMAP7                   ; two ports, each written twice, the table in the A bus, direct
    lda #<BG1HOFS
    sta BBAD7
    lda #$11
    sta TM                      ; layer 1 and OBJ

    lda #<FILM_TABLE
    sta FramePtr
    lda #>FILM_TABLE
    sta FramePtr+1
    lda #^FILM_TABLE
    sta FramePtr+2
    ldx #FILM_FRAMES
    stx FramesLeft
@notvblank:
    bit HVBJOY
    bmi @notvblank
@vblank:
    bit HVBJOY
    bpl @vblank                 ; a blank begins: the NMI is turned on after this one's start
@out:
    bit HVBJOY
    bmi @out
    lda RDNMI                   ; any NMI flag left from before is cleared
    lda #$80
    sta NMITIMEN                ; the NMI on; no IRQ, no pad reading
Main:
    wai
    bra Main

; WHAT IT DOES: Copies bytes from ROM to VRAM from the address already set in VMADD.
; HOW: DMA channel 0, pattern 1: each pair of bytes to $2118 and $2119, a word a step.
; Entry: 8-bit A the source bank, 16-bit X the source address, Y the byte count (not 0).
; Exit: A changed.
DmaToVram:
    sta A1B0
    stx A1T0
    sty DAS0
    lda #$01
    sta DMAP0
    lda #<VMDATA
    sta BBAD0
    lda #$01
    sta MDMAEN
    rts

; WHAT IT DOES: The vertical blank: shows the next film frame. Sends its sprite table (544 bytes
; to OAM), its 512 colours (CGRAM 0-511: the background's 128, re-mapped on the host from the
; frame's PC Engine colours, and the sprites' 128), points HDMA channel 7 at its table of the
; layer's scroll by line and enables the channel, writes its OBSEL (which horse table is the
; second OBJ table), turns the screen on, and runs its list of cell loads with LoadCells. After the
; film's last frame it shows the last frame again (nothing is sent). Marks $00 first and $81 last.
; HOW: the frame's entry (FramePtr, 16 bytes in the frame table): OAM source (3 bytes), colour
; source (3), HDMA table (3), OBSEL (1), the list's address (2) and bank (1, a bank of $80-$BF
; where the ROM and the ports are both seen). Each DMA writes every register it uses. LoadCells
; runs as costs.s's CELL_TEST sets it up, with the data bank on the list's bank.
; Entry: interrupt; the main program has 8-bit A and 16-bit X and Y (WAI).
; Exit: RTI; every register as it was.
.a8
.i16
Nmi:
    stz MARK                    ; the routine's first instruction: mark $00
    rep #$30
.a16
    pha
    phx
    phy
    phb
    phd
    lda #$0000
    tcd
    sep #$20
.a8
    lda RDNMI
    ldx FramesLeft
    bne @frame
    jmp @done
@frame:
    dex
    stx FramesLeft
    ; OAM
    ldx #$0000
    stx OAMADD
    stz DMAP0                   ; every byte to one port
    lda #<OAMDATA
    sta BBAD0
    ldy #0
    rep #$20
.a16
    lda [FramePtr],y
    sta A1T0
    sep #$20
.a8
    ldy #2
    lda [FramePtr],y
    sta A1B0
    ldx #544
    stx DAS0
    lda #$01
    sta MDMAEN
    ; colours
    stz CGADD
    lda #<CGDATA
    sta BBAD0
    ldy #3
    rep #$20
.a16
    lda [FramePtr],y
    sta A1T0
    sep #$20
.a8
    ldy #5
    lda [FramePtr],y
    sta A1B0
    ldx #512
    stx DAS0
    lda #$01
    sta MDMAEN
    ; HDMA table, OBSEL, the screen on
    ldy #6
    rep #$20
.a16
    lda [FramePtr],y
    sta A1T7
    sep #$20
.a8
    ldy #8
    lda [FramePtr],y
    sta A1B7
    lda #$80
    sta HDMAEN                  ; channel 7, from the next frame's first line
    ldy #9
    lda [FramePtr],y
    sta OBSEL
    lda #$0F
    sta INIDISP
    ; the cell loads
    ldy #12
    lda [FramePtr],y
    pha                         ; the list's bank
    ldy #10
    rep #$20
.a16
    lda [FramePtr],y
    tax                         ; the list's address
    lda FramePtr
    clc
    adc #ENTRY
    sta FramePtr
    sep #$20
.a8
    lda FramePtr+2
    adc #$00
    sta FramePtr+2
    plb                         ; the data bank: the list's
    pea DMA0
    pld
    lda #$80
    sta VMAIN
    lda #$01
    sta z:DMAP0 - DMA0          ; mode 1: each pair of bytes to $2118 and $2119
    lda #<VMDATA
    sta z:BBAD0 - DMA0
    ldy #$8001                  ; channel 0; the high byte is HDMAEN: channel 7 stays on
    jsr LoadCells
@done:
    rep #$30
.a16
    pld
    plb
    ply
    plx
    sep #$20
.a8
    lda #$81
    sta MARK
    rep #$20
.a16
    pla
    rti
.a8

; WHAT IT DOES: Loads a list of runs into VRAM by DMA, one run after another, until the list's
; end (costs.s's LoadCells, the measured loader, reading its list through the data bank).
; HOW: 16-bit A. For each run: its VRAM address to VMADD; its source's low and high bytes to
; A1T0, its bank (with the count's low byte after it) to A1B0, its count to DAS0, all through the
; direct page; Y to MDMAEN, which starts channel 0 (Y's high byte goes to HDMAEN); then the next
; run, 7 bytes on. The list's end is a VRAM address with bit 15 set.
; Entry: 8-bit A, 16-bit X: the list's address in the data bank (a bank where the ports are seen).
; The direct page at DMA0; channel 0's mode and port, and VMAIN, set; Y = $01 and the HDMA
; channels in the high byte.
; Exit: 8-bit A; A, X changed.
LoadCells:
    rep #$20
.a16
    lda a:$0000,x
    bmi @done
@run:
    sta VMADD
    lda a:$0002,x
    sta z:A1T0 - DMA0           ; the source's low and high bytes
    lda a:$0004,x
    sta z:A1B0 - DMA0           ; its bank, and the count's low byte
    lda a:$0005,x
    sta z:DAS0 - DMA0           ; the count
    sty MDMAEN
    txa
    clc
    adc #7
    tax
    lda a:$0000,x
    bpl @run
@done:
    sep #$20
.a8
    rts

; WHAT IT DOES: Where the vectors nothing should take point: stops there.
Unused:
    bra Unused

.segment "FILMDATA": far
    .incbin "film.bin"
