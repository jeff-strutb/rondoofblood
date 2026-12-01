; A test cartridge, not the port: shows one background made by tools/snes/assets/background.py,
; still, and with it the sprites made by tools/snes/assets/still.py when they are given, so that
; tools/snes/bgcheck.py and tools/snes/stillcheck.py can compare it with the original's picture.
; tools/snes/build.py --show DIR assembles it with DIR's tiles.bin, map.bin and palette.bin (and
; obj.bin, oam.bin and objpal.bin when DIR has them) and a generated show.inc that gives the
; scroll and the files' sizes, and defines SHOW_OBJ when there are sprites.

.p816
.include "hardware.inc"
.include "show.inc"

.export Reset, Nmi, Unused
.import ClearPorts

TILES_AT = $0000                ; layer 1's tiles, VRAM word address
MAP_AT   = $7000                ; layer 1's 64 x 64 tilemap, VRAM word address
OBJ_AT   = $4000                ; OBJ memory: two tables of 256 tiles, one after the other

; DMA channel 0 copies `count` bytes from ROM at `source` to the port $21xx, a byte at a time.
.macro DMA_BYTES port, source, count
    stz DMAP0                   ; one port, a byte at a time
    lda #<port
    sta BBAD0
    lda #^source
    sta A1B0
    ldx #.loword(source)
    stx A1T0
    ldy #count
    sty DAS0
    lda #$01
    sta MDMAEN
.endmacro

.segment "CODE"

; WHAT IT DOES: Runs at power on and reset. Leaves the screen showing layer 1 at full
; brightness: the converted tiles, tilemap and palette, scrolled as the converter says; with
; SHOW_OBJ, the OBJ over it too; then loops forever. The SA-1 stays in reset and the MSU-1 is
; not touched.
; HOW: native mode, 8-bit A and 16-bit X and Y, stack at $1FFF, direct page 0, the ports
; cleared, as the port's own start does. With the screen blanked: Mode 1 with 8 x 8 tiles;
; layer 1's tiles at TILES_AT and its 64 x 64 tilemap at MAP_AT; the three files sent from ROM
; by DMA channel 0; the scroll written. With SHOW_OBJ also: OBJ tiles at OBJ_AT with 8 x 8 and
; 16 x 16 sizes, OAM and CGRAM 128-255 sent by DMA, and OBJ on the main screen. The NMI stays off.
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

    lda #$01
    sta BGMODE                  ; Mode 1, 8 x 8 tiles
    lda #(MAP_AT >> 10) << 2 | $03
    sta BG1SC                   ; 64 x 64 tiles
    lda #TILES_AT >> 12
    sta BG12NBA

    lda #$80
    sta VMAIN                   ; the address steps after each high byte
    ldx #TILES_AT
    stx VMADD
    lda #^Tiles
    ldx #.loword(Tiles)
    ldy #SHOW_TILES_SIZE
    jsr DmaToVram
    ldx #MAP_AT
    stx VMADD
    lda #^Map
    ldx #.loword(Map)
    ldy #SHOW_MAP_SIZE
    jsr DmaToVram

    stz CGADD
    DMA_BYTES CGDATA, Palette, SHOW_PALETTE_SIZE

.ifdef SHOW_OBJ
    lda #OBJ_AT >> 13
    sta OBSEL                   ; the second table right after the first; sizes 8 x 8 and 16 x 16
    ldx #OBJ_AT
    stx VMADD
    lda #^ObjTiles
    ldx #.loword(ObjTiles)
    ldy #SHOW_OBJ_SIZE
    jsr DmaToVram
    ldx #$0000
    stx OAMADD
    DMA_BYTES OAMDATA, Oam, SHOW_OAM_SIZE
    lda #$80
    sta CGADD
    DMA_BYTES CGDATA, ObjPalette, SHOW_OBJPAL_SIZE
.endif

    lda #<SHOW_HOFS
    sta BG1HOFS
    lda #>SHOW_HOFS
    sta BG1HOFS
    lda #<SHOW_VOFS
    sta BG1VOFS
    lda #>SHOW_VOFS
    sta BG1VOFS
.ifdef SHOW_OBJ
    lda #$11
    sta TM                      ; layer 1 and OBJ
.else
    lda #$01
    sta TM                      ; layer 1 alone
.endif
    lda #$0F
    sta INIDISP                 ; the screen on, full brightness
@show:
    bra @show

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

; WHAT IT DOES: The vblank interrupt, which this cartridge leaves off: returns.
; Entry: interrupt. Exit: RTI.
Nmi:
    rti

; WHAT IT DOES: Where the vectors nothing should take point: stops there.
Unused:
    bra Unused

.segment "TILES": far
Tiles:
    .incbin "tiles.bin"

.segment "SHOWDATA": far
Map:
    .incbin "map.bin"
Palette:
    .incbin "palette.bin"
.ifdef SHOW_OBJ
ObjTiles:
    .incbin "obj.bin"
Oam:
    .incbin "oam.bin"
ObjPalette:
    .incbin "objpal.bin"
.endif
