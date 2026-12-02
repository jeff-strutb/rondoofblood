; A test cartridge, not the port: Richter under the pad, run by the game's own converted logic (snes/game/) on
; the SA-1, over Stage 0's background, from the original's state at a frame end of a film
; (tools/snes/assets/playdata.py). tools/snes/build.py --playshow DIR assembles it with snes/boot's header.s and
; ports.s and every snes/game/*.s, linked by snes/test/playshow.cfg, with build/snes/logic/gen/ and DIR (play.inc,
; tables.inc, play.bin) on the include paths; tools/snes/playcheck.py runs it.
;
; The SA-1 runs the game's frame: once a video frame, when the S-CPU's vertical blank routine asks, the player's
; frame in the order and on the conditions of the original's play sub-step (StageSubStepPlay, stage_play.s), its
; converted routines only (PlayFrame below). It starts by laying the state at the start into its memory (internal
; RAM $3000-$36FF and BW-RAM $6100-$7FFF, through snes/game/state.map, made on the host) and the terrain read's
; two tables (TerrainMap and TerrainList, snes/game/terrain.s).
;
; The S-CPU does the frame's housekeeping, written fresh for the SNES. At the start, with the screen off: Stage
; 0's background (Mode 1, layer 1's tiles at VRAM $0000, its 64 x 64 map at $1000), its colours and the sprite
; colours, the OBJ table's first two rows of cells at $4000 (16 x 16 OBJ, docs/rondo/SNES_PLAN.md 10), and HDMA
; channel 7 on the layer's scroll by line (the bands of raster effect $0C as the start's state gives them,
; docs/rondo/SNES_PLAN.md 19). In each vertical blank (Nmi): the sprite table built for the frame before, the
; cells of the player's VRAM list if one is waiting on list channel 7 (the work the original's list channel does
; for it, by DMA, the run lists made on the host), the pad read and handed to the game in its own form, and the
; SA-1 asked for the next frame. When the SA-1 has run it (its interrupt, Irq), the sprite table for Richter is
; built from slot 0's state through his sprite frames (BuildOam), for the next blank.
;
; Marks (writes to $21FF, snes/test/costs.s): $00 at the vertical blank routine's first instruction, $81 at its
; last write (the SA-1 has just been asked for a frame), $82 at the first instruction of the interrupt the SA-1
; sends when its frame is done, $83 when the sprite table for the next blank is built.
;
; The mailbox, BW-RAM's first page (not state, snes/game/state.map), read by the harness from snesbox's `state`:
;   FrameGo     1 while the SA-1 is asked to run a frame; the SA-1 clears it when the frame is done
;   Sa1Ready    1 once the SA-1 has laid the start's state
;   GameFrames  word: the frames the SA-1 has run
;   StubHit     the number of the pending routine (snes/game/pending.inc, from 1) the SA-1 stopped in; 0 none
;   LateCount   word: vertical blanks that found the frame asked for in the one before, or its sprite table,
;               not done (nothing is then sent and no frame is asked for)
;   NmiCount    word: vertical blanks taken
;   PadSnes     word: the pad's two bytes as the automatic read left them ($4218, $4219) in the last blank
;   ChannelOdd  vertical blanks that found list channel 7 with a kind other than 0 and 2, or a list number with no
;               run list (nothing is loaded then)
;   OamCount    the OBJ entries the last sprite table built holds

.p816
.include "hardware.inc"
.include "state.inc"
.include "play.inc"

.export Reset, Nmi, Unused
.import ClearPorts
.import RichterVecFrame, VecPlayerAndCameraFrame, RichterVecC3A7, RichterApplyMoveAndPushGoTo
.import VecStartScriptSlotKind1
.import TerrainMap: far, TerrainList: far

MARK      = $21FF               ; the mark port
HDMAEN    = $420C
HVBJOY    = $4212               ; bit 0: the automatic pad read is running
JOY1L     = $4218
DMAP7     = $4370
BBAD7     = $4371
A1T7      = $4372
A1B7      = $4374
DMA0      = $4300
SA1_SIV   = $220E               ; the S-CPU's IRQ vector while SCNT bit 6 is set; written by the SA-1

TILES_AT  = $0000
MAP_AT    = $1000
OBJ_AT    = $4000

; the mailbox (BW-RAM block 0, as both processors see it at $6000-$7FFF)
FrameGo    = $6080
Sa1Ready   = $6081
GameFrames = $6082
StubHit    = $6084
LateCount  = $6085
NmiCount   = $6087
PadSnes    = $6089
ChannelOdd = $608B
OamCount   = $608C

; S-CPU work RAM (direct page 0)
OamReady  = $00                 ; 1: OamBuf holds the sprite table for the next blank
Sa1Done   = $01                 ; set by Irq
PrevCount = $02                 ; word: OBJ entries the table before held
Ptr       = $04                 ; word: the frame record being read
X0        = $06                 ; word: slot 0's X plus $20 (EmitObjectSprites' origin)
Y0        = $08                 ; word: its Y plus $40
Parts     = $0A                 ; parts left
Cells     = $0B                 ; cells left in the part
Flags     = $0C                 ; the part's flags, the facing applied
Attr      = $0D                 ; the OBJ attribute byte for the part's cells
PX        = $0E                 ; word: the part's left edge on the picture
PY        = $10                 ; word: its top
XX        = $12                 ; word: scratch
Count     = $14                 ; word: OBJ entries written
OamBuf    = $0200               ; 544 bytes: the sprite table for the next blank

.segment "CODE"

; WHAT IT DOES: Runs at power on. With the screen blanked: the SA-1 started on PlaySa1; the background, colours,
; the OBJ table's first two rows and HDMA channel 7 set (see the head); the sprite table built from the start's
; state once the SA-1 has laid it; then the vertical blank NMI and the pad's automatic read turned on at the end
; of a blank (so that the first NMI runs a whole blank), and the main program waits for interrupts.
; HOW: native mode, 8-bit A and 16-bit X and Y, stack at $1FFF, direct page 0, the ports cleared (as
; filmshow.s); the SA-1's registers as snes/test/proof.s sets them, with its interrupt to the S-CPU enabled (the
; SA-1 gives the S-CPU's IRQ vector through SIV: header.s's own IRQ vector stays Unused).
; Entry: reset. Exit: never.
.a8
.i16
Reset:
    sei
    clc
    xce
    rep #$18
    sep #$20
    ldx #$1FFF
    txs
    pea $0000
    pld
    pea $0000
    plb
    plb
    lda #$8F
    sta INIDISP
    stz NMITIMEN
    jsr ClearPorts
    stz HDMAEN

    lda #$20
    sta SA1_CCNT                ; the SA-1 held in reset
    ldx #PlaySa1
    stx SA1_CRV
    ldx #Sa1Stop
    stx SA1_CNV
    stx SA1_CIV
    stz SA1_CXB
    lda #$01
    sta SA1_DXB
    inc a
    sta SA1_EXB
    inc a
    sta SA1_FXB
    stz SA1_BMAPS
    lda #$80
    sta SA1_SWBE
    stz SA1_BWPA
    lda #$FF
    sta SA1_SIWP
    lda #$80
    sta SA1_SIC                 ; any interrupt from the SA-1 cleared
    sta SA1_SIE                 ; the SA-1's interrupt to the S-CPU on
    ldx #$0000
@mail:
    stz FrameGo,x               ; BW-RAM powers on as $FF
    inx
    cpx #$0080
    bne @mail
    stz OamReady
    stz Sa1Done
    stz SA1_CCNT                ; the SA-1 runs

    lda #$01
    sta BGMODE
    lda #(MAP_AT >> 10) << 2 | $03
    sta BG1SC
    lda #TILES_AT >> 12
    sta BG12NBA
    lda #OBJ_AT >> 13
    sta OBSEL                   ; 8 x 8 and 16 x 16; every OBJ the large size
    lda #$80
    sta VMAIN
    ldx #TILES_AT
    stx VMADD
    lda #^PLAY_TILES
    ldx #.loword(PLAY_TILES)
    ldy #PLAY_TILES_SIZE
    jsr DmaToVram
    ldx #MAP_AT
    stx VMADD
    lda #^PLAY_MAP
    ldx #.loword(PLAY_MAP)
    ldy #8192
    jsr DmaToVram
    ldx #OBJ_AT
    stx VMADD
    lda #^PLAY_OBJ
    ldx #.loword(PLAY_OBJ)
    ldy #PLAY_OBJ_SIZE
    jsr DmaToVram
    stz CGADD
    stz DMAP0
    lda #<CGDATA
    sta BBAD0
    ldx #.loword(PLAY_COLOURS)
    stx A1T0
    lda #^PLAY_COLOURS
    sta A1B0
    ldx #512
    stx DAS0
    lda #$01
    sta MDMAEN
    lda #$03
    sta DMAP7                   ; two ports, each written twice, the table in the A bus, direct
    lda #<BG1HOFS
    sta BBAD7
    ldx #.loword(PLAY_HDMA)
    stx A1T7
    lda #^PLAY_HDMA
    sta A1B7
    lda #$11
    sta TM                      ; layer 1 and OBJ

    ldx #$0000                  ; every OBJ hidden: below the picture, the small size
@hide:
    stz OamBuf,x
    lda #$E0
    sta OamBuf+1,x
    stz OamBuf+2,x
    stz OamBuf+3,x
    inx
    inx
    inx
    inx
    cpx #512
    bne @hide
@high:
    stz OamBuf,x
    inx
    cpx #544
    bne @high
    stz PrevCount
    stz PrevCount+1

@ready:
    lda Sa1Ready
    beq @ready
    jsr BuildOam
    lda #$01
    sta OamReady

@notvblank:
    bit HVBJOY
    bmi @notvblank
@vblank:
    bit HVBJOY
    bpl @vblank
@out:
    bit HVBJOY
    bmi @out
    lda RDNMI
    lda #$81
    sta NMITIMEN                ; the NMI and the pad's automatic read
    cli
Main:
    wai
    lda Sa1Done
    beq Main
    stz Sa1Done
    jsr BuildOam
    lda #$01
    sta OamReady
    lda #$83
    sta MARK
    bra Main

; WHAT IT DOES: Copies bytes from ROM to VRAM from the address already set in VMADD.
; HOW: DMA channel 0, pattern 1. Entry: 8-bit A the source bank, X the address, Y the count. Exit: A changed.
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

; WHAT IT DOES: The vertical blank. If the frame the blank before asked for has run and its sprite table is
; built: the table sent (544 bytes to OAM), the player's VRAM list run if one waits on list channel 7, the
; layer's scroll by line from the next line on (HDMA channel 7) and the screen on, the pad read and put in the
; game's form in PadFromCpu (the original's BiosPadState), and the SA-1 asked for the next frame. If not, the
; blank is late: counted, nothing sent, no frame asked. Marks $00 first and $81 last.
; HOW: the list: ListChannelKind + 7 of 2 (one list, StartListChannelKind2) has its number at ListChannelList + 7;
; PlayLists gives its run list, which LoadCells (snes/test/filmshow.s's) sends; then the channel's four bytes are
; cleared, as the original's channel does when its one list has run (RunListChannel..., list_channels_b.s). The
; pad: the automatic read waited out, the high byte ($4219: B Y Select Start Up Down Left Right) turned by PadMap
; into the PC Engine's (I II Select Run Up Right Down Left, bit 0 up; syscard/asm/pad.s): B is I (jump), Y is II
; (the whip), Select and Start are Select and Run.
; Entry: interrupt, from Main's WAI or BuildOam (8-bit A, 16-bit X and Y). Exit: RTI; every register as it was.
.a8
.i16
Nmi:
    stz MARK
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
    pha
    plb                         ; the data bank 0
    lda RDNMI
    rep #$20
.a16
    inc NmiCount
    sep #$20
.a8
    lda OamReady
    bne @send
    rep #$20
.a16
    inc LateCount
    sep #$20
.a8
    jmp @done
@send:
    stz OamReady
    ldx #$0000
    stx OAMADD
    stz DMAP0
    lda #<OAMDATA
    sta BBAD0
    ldx #OamBuf
    stx A1T0
    stz A1B0
    ldx #544
    stx DAS0
    lda #$01
    sta MDMAEN
    lda ListChannelKind+7
    beq @nolist
    cmp #$02
    bne @odd
    rep #$20
.a16
    lda ListChannelList+7
    and #$00FF
    cmp #PLAY_LISTS
    bcs @odd16
    asl a
    tax
    lda PlayLists,x
    beq @odd16
    tax
    sep #$20
.a8
    pea DMA0
    pld
    lda #$80
    sta VMAIN
    lda #$01
    sta z:DMAP0 - DMA0
    lda #<VMDATA
    sta z:BBAD0 - DMA0
    ldy #$8001                  ; channel 0; the high byte is HDMAEN: channel 7 on
    jsr LoadCells
    pea $0000
    pld
    stz ListChannelKind+7
    stz ListChannelList+7
    stz ListChannelPlace+7
    stz ListChannelHold+7
    bra @nolist
@odd16:
    sep #$20
.a8
@odd:
    inc ChannelOdd
@nolist:
    lda #$80
    sta HDMAEN
    lda #$0F
    sta INIDISP
@joy:
    lda HVBJOY
    and #$01
    bne @joy
    ldx JOY1L
    stx PadSnes
    rep #$20
.a16
    txa
    xba
    and #$00FF
    tax
    sep #$20
.a8
    lda PadMap,x
    sta PadFromCpu
    lda #$01
    sta FrameGo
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

; WHAT IT DOES: The SA-1's interrupt: its frame is done. Marks $82, acknowledges it and tells Main.
; Entry: interrupt (8-bit A at Main's WAI). Exit: RTI; every register as it was.
.a8
.i16
Irq:
    rep #$20
.a16
    pha
    sep #$20
.a8
    lda #$82
    sta f:MARK
    lda #$80
    sta f:SA1_SIC
    lda #$01
    sta f:Sa1Done
    rep #$20
.a16
    pla
    rti
.a8

; WHAT IT DOES: Loads a list of runs into VRAM by DMA (snes/test/filmshow.s's LoadCells, the measured loader).
; Entry: 8-bit A, 16-bit X the list's address in bank 0; the direct page at DMA0; channel 0's mode and port and
; VMAIN set; Y = $01 and the HDMA channels in the high byte. Exit: 8-bit A; A, X changed.
LoadCells:
    rep #$20
.a16
    lda a:$0000,x
    bmi @done
@run:
    sta VMADD
    lda a:$0002,x
    sta z:A1T0 - DMA0
    lda a:$0004,x
    sta z:A1B0 - DMA0
    lda a:$0005,x
    sta z:DAS0 - DMA0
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

; WHAT IT DOES: Builds the sprite table for Richter from slot 0's state, as the original's sprite pass
; (WriteObjectSprites and EmitObjectSprites, sprites.py) draws him, each part's 16 x 16 cells as OBJ (objplan.py's
; rule): not drawn with frame 0; drawn with sprite set 0's frames only; with attribute bit 4, drawn only when
; zFrameTick is odd (slot 0's alternate frames). For each part: Y = OBJ_Y + $40 + dy, left out at $130 and over;
; facing left, the flip bit 3 of its flags turned and dx the left-facing one; X = OBJ_X + $20 + dx, left out
; below X_MIN or at $120 and over; its attribute byte as the original makes it (OBJ_SPRITE_ATTR bit 7: the part's
; priority with the object's palette; bit 6: the part's palette plus the object's; else the part's own) with
; OBJ_SPRITE_FLIP's bit 7 turning the priority. Each cell at (X - 32, Y - 64) plus its offset in the part (the
; flipped one where the part is flipped), left out unless it touches the 256 x 224 picture. An OBJ: its X (9
; bits), Y, tile, and attribute: Y flip from flags bit 7, X flip from flags bit 3, priority 2 where the attribute
; byte's bit 7 is set and 1 where not, palette the attribute byte's low three bits (the PC Engine's sprite
; palettes 0-7 are SNES sprite palettes 0-7). The entries in the order the parts and their cells come, the first
; in front, as the PC Engine's table; the large size; entries the table before used and this one does not, hidden.
; HOW: 16-bit index registers; PlayFrames' records (tools/snes/assets/playdata.py).
; Entry: 8-bit A, 16-bit X and Y. Exit: A, X and Y changed; OamCount and PrevCount the entries written.
.a8
.i16
BuildOam:
    ldx #$0000
    stx Count
@clearhigh:
    stz OamBuf+512,x            ; the high table: every entry's X bit 8 and size cleared
    inx
    cpx #$0020
    bne @clearhigh
    lda OBJ_FRAME
    bne @frame
    jmp @finish
@frame:
    lda OBJ_SPRITE_SET
    beq @set
    jmp @finish
@set:
    lda OBJ_SPRITE_ATTR
    and #$10
    beq @shown
    lda zFrameTick
    and #$01
    bne @shown
    jmp @finish
@shown:
    rep #$20
.a16
    lda OBJ_FRAME
    and #$00FF
    cmp #PLAY_FRAMES
    bcc @known
    jmp @finish
@known:
    asl a
    tax
    lda PlayFrames,x
    sta Ptr
    lda OBJ_Y
    clc
    adc #$0040
    sta Y0
    lda OBJ_X
    clc
    adc #$0020
    sta X0
    sep #$20
.a8
    lda (Ptr)
    sta Parts
    rep #$20
.a16
    inc Ptr
    sep #$20
.a8
@part:
    lda Parts
    bne @more
    jmp @finish
@more:
    dec Parts
    ldy #$0009
    lda (Ptr),y
    sta Cells
    rep #$20
.a16
    lda (Ptr)                   ; dy
    clc
    adc Y0
    cmp #$0130
    bcc @ywithin
    jmp @skippart
@ywithin:
    sec
    sbc #$0040
    sta PY
    sep #$20
.a8
    ldy #$0006
    lda (Ptr),y
    sta Flags
    lda OBJ_FACING_LEFT
    beq @right
    lda Flags
    eor #$08
    sta Flags
    ldy #$0004                  ; dx facing left
    bra @dx
@right:
    ldy #$0002                  ; dx facing right
@dx:
    rep #$20
.a16
    lda (Ptr),y
    clc
    adc X0
    cmp #$0120
    bcc @xbelow
    jmp @skippart
@xbelow:
    sta XX
    ldy #$0007
    lda (Ptr),y                 ; the part's attribute byte, and X_MIN
    xba
    and #$00FF
    cmp XX
    beq @xok
    bcc @xok
    jmp @skippart
@xok:
    lda XX
    sec
    sbc #$0020
    sta PX
    sep #$20
.a8
    ldy #$0007
    lda (Ptr),y                 ; the part's attribute byte
    tax                         ; X: the part's attribute byte (16-bit X, high byte 0)
    lda OBJ_SPRITE_ATTR
    bit #$80
    beq @not80
    txa
    and #$80
    sta Attr
    lda OBJ_SPRITE_ATTR
    and #$0F
    ora Attr
    bra @low
@not80:
    bit #$40
    beq @own
    and #$0F
    sta Attr
    txa
    clc
    adc Attr
    and #$8F
    bra @low
@own:
    txa
    and #$8F
@low:
    sta Attr                    ; the PC Engine's attribute low byte
    lda OBJ_SPRITE_FLIP
    and #$80
    eor Attr
    sta Attr
    and #$07                    ; the palette
    asl a
    ora #$10                    ; priority 1
    bit Attr
    bpl @prio
    ora #$30                    ; priority 2
    and #$EF
    ora #$20
@prio:
    bit Flags
    bpl @noyflip
    ora #$80
@noyflip:
    xba
    lda Flags
    and #$08
    beq @noxflip
    xba
    ora #$40
    bra @attr
@noxflip:
    xba
@attr:
    sta Attr                    ; the OBJ attribute byte (tile bit 8 is 0)
    rep #$20
.a16
    lda Ptr
    clc
    adc #$000A
    sta Ptr
    sep #$20
.a8
@cell:
    lda Cells
    bne @cellmore
    jmp @part
@cellmore:
    dec Cells
    ldy #$0001                  ; X offset unflipped
    lda Flags
    and #$08
    beq @xoff
    iny                         ; flipped
@xoff:
    lda (Ptr),y
    rep #$20
.a16
    and #$00FF
    clc
    adc PX
    sta XX                      ; the cell's X on the picture
    clc
    adc #$000F
    cmp #$010F                  ; X from -15 to 255
    bcs @nextcell16
    sep #$20
.a8
    ldy #$0003                  ; Y offset unflipped
    bit Flags
    bpl @yoff
    iny
@yoff:
    lda (Ptr),y
    rep #$20
.a16
    and #$00FF
    clc
    adc PY
    tay                         ; the cell's Y on the picture
    clc
    adc #$000F
    cmp #$00EF                  ; Y from -15 to 223
    bcs @nextcell16
    ldx Count
    cpx #$0080
    bcs @nextcell16
    txa
    asl a
    asl a
    tax
    sep #$20
.a8
    lda XX
    sta OamBuf,x
    tya
    sta OamBuf+1,x
    lda (Ptr)                   ; the tile
    sta OamBuf+2,x
    lda Attr
    sta OamBuf+3,x
    rep #$20
.a16
    lda Count
    lsr a
    lsr a
    tax                         ; the high table's byte
    lda Count
    and #$0003
    asl a
    tay                         ; the pair's place
    lda XX
    xba
    and #$0001                  ; X's bit 8
    ora #$0002                  ; the large size
@shift:
    dey
    bmi @shifted
    asl a
    bra @shift
@shifted:
    sep #$20
.a8
    ora OamBuf+512,x
    sta OamBuf+512,x
    rep #$20
.a16
    inc Count
@nextcell16:
    lda Ptr
    clc
    adc #$0005
    sta Ptr
    sep #$20
.a8
    jmp @cell
@skippart:
.a16
    sep #$20
.a8
    lda Cells                   ; past the part's 10 bytes and its cells
    rep #$20
.a16
    and #$00FF
    sta XX
    asl a
    asl a
    clc
    adc XX
    clc
    adc #$000A
    clc
    adc Ptr
    sta Ptr
    sep #$20
.a8
    jmp @part
@finish:
    rep #$20
.a16
    ldx Count                   ; the entries left over from the table before: hidden
@hideold:
    cpx PrevCount
    bcs @hidden
    txa
    asl a
    asl a
    tay
    sep #$20
.a8
    lda #$E0
    sta OamBuf+1,y
    rep #$20
.a16
    inx
    bra @hideold
@hidden:
    lda Count
    sta PrevCount
    sep #$20
.a8
    sta OamCount
    rts

; The pad's high byte (B Y Select Start Up Down Left Right) as the PC Engine's (I II Select Run Up Right Down Left).
PadMap:
.repeat 256, i
    .byte (i >> 7 & 1) | (i >> 6 & 1) << 1 | (i >> 5 & 1) << 2 | (i >> 4 & 1) << 3 | (i >> 3 & 1) << 4 | (i & 1) << 5 | (i >> 2 & 1) << 6 | (i >> 1 & 1) << 7
.endrepeat

; WHAT IT DOES: The SA-1's start and loop. Opens its RAM, lays the start's state and the terrain read's tables
; (block moves from ROM), gives the S-CPU's IRQ vector (SIV: Irq), says it is ready; then, each time the S-CPU asks (FrameGo), runs one game frame
; (PlayFrame), counts it, clears FrameGo and interrupts the S-CPU through its IRQ vector (SCNT $C0).
; HOW: native mode; the stack at $37FF, the direct page $3000 and the data bank 0, the converted routines'
; conventions (snes/game/player_input.s's head); MVN leaves the data bank at its destination's, so it is set
; again after.
; Entry: the SA-1's reset. Exit: never.
.a8
.i16
PlaySa1:
    sei
    clc
    xce
    rep #$18
    sep #$20
    lda #$FF
    sta SA1_CIWP
    lda #$80
    sta SA1_CBWE
    stz SA1_BMAP
    ldx #$37FF
    txs
    rep #$30
.a16
    lda #PLAY_IRAM_SIZE - 1
    ldx #.loword(PLAY_IRAM)
    ldy #$3000
    mvn #^PLAY_IRAM, #$00
    lda #PLAY_BWRAM_SIZE - 1
    ldx #.loword(PLAY_BWRAM)
    ldy #$6100
    mvn #^PLAY_BWRAM, #$00
    lda #$2000 - 1
    ldx #.loword(PLAY_TERRAIN_MAP)
    ldy #.loword(TerrainMap)
    mvn #^PLAY_TERRAIN_MAP, #^TerrainMap
    lda #PLAY_TERRAIN_LIST_SIZE - 1
    ldx #.loword(PLAY_TERRAIN_LIST)
    ldy #.loword(TerrainList)
    mvn #^PLAY_TERRAIN_LIST, #^TerrainList
    pea $3000
    pld
    pea $0000
    plb
    plb                         ; the data bank 0 again (MVN left it at its destination's)
    ldx #Irq
    stx SA1_SIV                 ; the S-CPU's IRQ vector while SCNT bit 6 is set (an SA-1 register)
    sep #$30
.a8
.i8
    lda #$01
    sta Sa1Ready
@idle:
    lda FrameGo
    beq @idle
    jsr PlayFrame
    rep #$20
.a16
    inc GameFrames
    sep #$20
.a8
    stz FrameGo
    lda #$C0
    sta SA1_SCNT
    bra @idle

; WHAT IT DOES: One game frame of the player: StageSubStepPlay's run (stage_play.s, 6B:81BA), in its order and on
; its conditions, with its converted routines only. Paused (zPaused bit 0), nothing (the original runs its paused
; step, not converted). Else: the wave counter counted on; the player's slow timer counted down as the original
; does (its low byte, and the high byte when the low reaches 0; at 0 script 9 started in slot 7) and, while it
; runs, the scroll steps of layer 0 cleared and the player's frame run on even counts of its low byte only; his
; frame (StagePlayerFrame: RichterFrame); unless a sub-step is asked for (zSubStep), the player and the camera
; (PlayerAndCameraFrame), then: with zField8E bit 7 the walk to the middle (StagePlayerToCentre, not converted);
; else the camera step (StageCameraStep, not converted) and, on even counts, his objects (StagePlayerObjects:
; RichterObjects); then the scroll and the objects, the hit tests and the stage's frame (StepScrollAndRunObjects,
; HitTestAllObjects, StepStageFrame: not converted) and his move and push (PlayerProgramMoveAndPush:
; RichterApplyMoveAndPush). Last zSubStep is cleared (its handler from StagePlayHandlers is not converted).
; Not run here, before it: the demo's pad (StageDemoPadStep), the fade's countdown (StageFadeTimer) and the pause
; button (StagePauseToggle).
; Entry: 8-bit A, X and Y; the direct page $3000, the data bank 0. Exit: A, X and Y changed.
.a8
.i8
PlayFrame:
    lda zPaused
    and #$01
    bne @end
    inc zWaveCounter
    lda PlayerSlowTimer
    ora PlayerSlowTimer+1
    beq @at0
    dec PlayerSlowTimer
    bne @at1
    dec PlayerSlowTimer+1
    bne @at1
    lda #$09
    ldx #$07
    jsr VecStartScriptSlotKind1
@at1:
    stz ScrollStepX+1
    stz ScrollStepX
    stz ScrollStepY+1
    stz ScrollStepY
    lda PlayerSlowTimer
    and #$01
    bne @at2
@at0:
    jsr RichterVecFrame
    lda zSubStep
    bne @next
    jsr VecPlayerAndCameraFrame
@at2:
    lda zField8E
    bmi @at4
    lda PlayerSlowTimer
    and #$01
    bne @at4
    jsr RichterVecC3A7
@at4:
    jsr RichterApplyMoveAndPushGoTo
@next:
    stz zSubStep
@end:
    rts

; WHAT IT DOES: Where the SA-1's vectors nothing should take point: stops there.
Sa1Stop:
    stp

; WHAT IT DOES: Where the S-CPU's vectors nothing should take point: stops there.
Unused:
    bra Unused

; Every pending routine (snes/game/pending.inc): VecSoundCommand returns at once (the port's sound is written
; fresh, and this cartridge has none); any other stops the SA-1 there with its number (from 1, pending.inc's
; order) in StubHit, so that a call to something not converted can never pass unnoticed. pending.inc's hook for
; a cartridge that gives its pending names a body of its own is PROOF_STUBS with the macro ProofStub.
STUB_COUNT .set 0
.macro ProofStub name
STUB_COUNT .set STUB_COUNT + 1
.export name
name:
.if .xmatch({name}, {VecSoundCommand})
    rts
.else
    lda #STUB_COUNT
    sta StubHit
    stp
.endif
.endmacro
PROOF_STUBS = 1
.include "pending_all.inc"

.include "tables.inc"

.segment "PLAYDATA": far
    .incbin "play.bin"
