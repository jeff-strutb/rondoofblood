; A test cartridge, not the port: shows one still frame with the HUD on the second background
; layer, so that tools/snes/hudcheck.py can compare the whole picture with the original's. Mode 1:
; the playfield on layer 1 at low priority (tools/snes/assets/room.py's conversion, laid as
; tools/snes/roomcheck.py lays a view), the sprites other than the HUD's as OBJ
; (tools/snes/assets/still.py, priority 2 in front of the playfield and 1 behind it), and the HUD on
; layer 2 with every map word at high priority (tools/snes/assets/hudbg.py): in front of both OBJ
; priorities and of layer 1's low-priority tiles (docs/rondo/SNES_PLAN.md section 8.1).
; tools/snes/hudcheck.py assembles it with its data directory's bg1tiles.bin, bg1map.bin,
; bgpal.bin (CGRAM 0-127: layer 1's palettes, then the HUD's), hudtiles.bin, hudmap.bin, obj.bin,
; oam.bin and objpal.bin, and a generated hudshow.inc that gives layer 1's scroll and the files'
; sizes.
;
; Video memory, in words (the plan's map for a stage section, section 17): layer 1's tiles
; $0000-$2FFF, its 64 x 64 map $3000-$3FFF, the HUD's tiles $4000-$4FFF and its 32 x 32 map
; $5000-$53FF, OBJ's two tables $6000-$7FFF.

.p816
.include "hardware.inc"
.include "hudshow.inc"

.export Reset, Nmi, Unused
.import ClearPorts

BG2SC    = $2108                ; layer 2's tilemap: bits 2-7 its word address / $400, bits 0-1 its size
BG2HOFS  = $210F                ; layer 2's scroll, written twice: low byte, then high
BG2VOFS  = $2110

BG1_TILES_AT = $0000
BG1_MAP_AT   = $3000
HUD_TILES_AT = $4000
HUD_MAP_AT   = $5000
OBJ_AT       = $6000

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

; Sends `count` bytes from ROM at `source` to VRAM from word `at`.
.macro TO_VRAM at, source, count
    ldx #at
    stx VMADD
    lda #^source
    ldx #.loword(source)
    ldy #count
    jsr DmaToVram
.endmacro

.segment "CODE"

; WHAT IT DOES: Runs at power on and reset. Leaves the screen showing layer 1, layer 2 and OBJ at
; full brightness, set up from the data files, then loops forever. The SA-1 stays in reset, the
; MSU-1 is not touched and the NMI stays off.
; HOW: native mode, 8-bit A and 16-bit X and Y, stack at $1FFF, direct page 0, the ports cleared,
; as bgshow.s starts. With the screen blanked: Mode 1 with 8 x 8 tiles (BGMODE bit 3 clear, so
; layer 3's high priority is not raised; layer 3 is off); layer 1's 64 x 64 map at BG1_MAP_AT and
; tiles at BG1_TILES_AT; layer 2's 32 x 32 map at HUD_MAP_AT and tiles at HUD_TILES_AT; OBJ tiles
; at OBJ_AT, the second table right after the first, sizes 8 x 8 and 16 x 16. The eight files
; sent by DMA channel 0: the five VRAM files, OAM, CGRAM 0-127 (the background palettes) and
; CGRAM 128-255 (the sprites'). Layer 1's scroll from hudshow.inc; layer 2's HOFS 0 and VOFS
; $3FF, so that its row 0 is the first line shown (the first line shows row VOFS + 1). TM: layers
; 1 and 2 and OBJ.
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
    lda #(BG1_MAP_AT >> 10) << 2 | $03
    sta BG1SC                   ; 64 x 64 tiles
    lda #(HUD_MAP_AT >> 10) << 2
    sta BG2SC                   ; 32 x 32 tiles
    lda #(HUD_TILES_AT >> 12) << 4 | BG1_TILES_AT >> 12
    sta BG12NBA
    lda #OBJ_AT >> 13
    sta OBSEL                   ; the second table right after the first; sizes 8 x 8 and 16 x 16

    lda #$80
    sta VMAIN                   ; the address steps after each high byte
    TO_VRAM BG1_TILES_AT, Bg1Tiles, HUD_BG1TILES_SIZE
    TO_VRAM BG1_MAP_AT, Bg1Map, HUD_BG1MAP_SIZE
    TO_VRAM HUD_TILES_AT, HudTiles, HUD_HUDTILES_SIZE
    TO_VRAM HUD_MAP_AT, HudMap, HUD_HUDMAP_SIZE
    TO_VRAM OBJ_AT, ObjTiles, HUD_OBJ_SIZE

    ldx #$0000
    stx OAMADD
    DMA_BYTES OAMDATA, Oam, HUD_OAM_SIZE
    stz CGADD
    DMA_BYTES CGDATA, BgPalette, HUD_BGPAL_SIZE
    lda #$80
    sta CGADD
    DMA_BYTES CGDATA, ObjPalette, HUD_OBJPAL_SIZE

    lda #<HUD_BG1_HOFS
    sta BG1HOFS
    lda #>HUD_BG1_HOFS
    sta BG1HOFS
    lda #<HUD_BG1_VOFS
    sta BG1VOFS
    lda #>HUD_BG1_VOFS
    sta BG1VOFS
    stz BG2HOFS
    stz BG2HOFS
    lda #$FF
    sta BG2VOFS
    lda #$03
    sta BG2VOFS                 ; $3FF

    lda #$13
    sta TM                      ; layers 1 and 2 and OBJ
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

.segment "BG1TILES": far
Bg1Tiles:
    .incbin "bg1tiles.bin"

.segment "BGDATA": far
Bg1Map:
    .incbin "bg1map.bin"
BgPalette:
    .incbin "bgpal.bin"
HudMap:
    .incbin "hudmap.bin"
HudTiles:
    .incbin "hudtiles.bin"

.segment "OBJDATA": far
ObjTiles:
    .incbin "obj.bin"
Oam:
    .incbin "oam.bin"
ObjPalette:
    .incbin "objpal.bin"
