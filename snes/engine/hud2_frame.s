; The rest of the in-game HUD on BG2 (snes/engine/hud2_NOTES.txt): the item box (slot 86), the boss gauge (slot 85) and the gauge's erase.
; The core (hud_frame.s) owns the frame, the digits and the player's health bar; this file follows it: Hud2Init after HudInit (screen off),
; Hud2Frame after HudFrame, once a frame. It reads the objects the game still moves (OBJ_FRAME / OBJ_SPRITE_SET / OBJ_X / OBJ_Y of slots 85 and 86),
; BossGaugeShown and zCharacter, and draws with pixel data built from the disc by tools/snes/engine/hud2_build.py (hud2_data.inc).
; Shadow tiles: ENG_HUD + $1000 (34 extra tiles, HUD tile numbers 64 up), dirty bytes ENG_HUD + $1500, variables ENG_HUD + $1600, map staging $1700.
; The core's own tiles are written in its shadow (ENG_HUD + tile * 32) and flagged in its dirty bytes (ENG_HUD + $0700): documented in hud_frame.s.
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1).

.p816
.include "engine.inc"
.include "state.inc"
.include "bg_pal.inc"           ; BgPalHud, BgPalHudCore (Hud2HudPairs)

.export Hud2Init, Hud2Frame, Hud2AndPatternWord, StageBarErase152D, Hud2BarMaskWord

H2_SHADOW   = ENG_HUD + $1000
H2_DIRTY    = ENG_HUD + $1500
H2_VARS     = ENG_HUD + $1600
H2_ITEM     = H2_VARS + $00         ; byte  the item state shown ($FF none)
H2_READY    = H2_VARS + $01
H2_BOSS_ON  = H2_VARS + $02         ; byte  the gauge's tiles and map are in place
H2_BOSS_LVL = H2_VARS + $03         ; byte  the level shown
H2_BOSS_DX  = H2_VARS + $04         ; byte  the gauge's shift in cells (right)
H2_BOSS_DY  = H2_VARS + $05         ; byte  the gauge's shift in cells (down)
H2_ITEM_PEND = H2_VARS + $06        ; byte  the item's map words are not all queued
H2_BOSS_PEND = H2_VARS + $07        ; byte  the gauge's map rows are not all queued
H2_ROW_LO   = H2_VARS + $08         ; byte  first map row to queue for the gauge
H2_ROW_HI   = H2_VARS + $09         ; byte  last map row (inclusive)
H2_FLASH    = H2_VARS + $0A         ; byte  the flash has begun (the gauge falls)
H2_TMP      = H2_VARS + $10         ; 16 bytes
H2_MASKS    = H2_VARS + $20         ; 8 bytes: the cell's pixel masks
H2_ARG      = H2_VARS + $30         ; word address, byte mask low, byte mask high (Hud2AndPatternWord)
H2_MIRROR_A = H2_VARS + $40         ; word  positions of palette 6 that hold colour-script entries (bg_pal mirrors them there)
H2_MIRROR_B = H2_VARS + $42         ; word  the same for palette 5
H2_REC      = H2_VARS + $50         ; word  the state record's address (0: the empty box)
H2_K        = H2_VARS + $52
H2_TILE     = H2_VARS + $54
H2_CORE     = H2_VARS + $56
H2_DEST     = H2_VARS + $58
H2_DIRT     = H2_VARS + $5A
H2_SRC      = H2_VARS + $5C
H2_PAL      = H2_VARS + $5E
H2_SCR      = H2_VARS + $60
H2_SCR2     = H2_VARS + $62
H2_RC       = H2_VARS + $64
H2_LEN      = H2_VARS + $66
H2_CELL     = H2_VARS + $68
H2_W        = H2_VARS + $6A
H2_PLANE    = H2_VARS + $6C
H2_ROWC     = H2_VARS + $6E
H2_OFS      = H2_VARS + $70
H2_MASK     = H2_VARS + $72
H2_N        = H2_VARS + $74
H2_DXN      = H2_VARS + $76
H2_DYN      = H2_VARS + $78
H2_PAL_PEND = H2_VARS + $7A         ; byte  a palette send was refused
H2_MAPW     = ENG_HUD + $1700       ; 17 words: the item's map words, in region order
H2_STAGE    = ENG_HUD + $1800       ; the gauge's map staging: 28 rows x 6 words
HUD_DIRTY   = ENG_HUD + $0700
HUD_TILEBASE = ENG_HUD + $081A      ; the core's HudBases: HUD tile base (VRAM words) and map base
HUD_MAPBASE  = ENG_HUD + $081C
PRIORITY    = $2000
SLOT_BOSS   = 85
SLOT_ITEM   = 86
H2_COLS     = 6                     ; the staging's columns: 26 .. 31
H2_COL0     = 26
H2_ROWS     = 28

; One row of the item copy: [ENG_HUD + off + X] = (that and mask word) or (image word [off + Y] and not mask word); M = 16, X dest, Y source.
.macro MWORD off, moff
    lda f:H2_MASKS + moff
    sta f:H2_SCR
    lda f:ENG_HUD + off,x
    and f:H2_SCR
    sta f:H2_SCR2
    lda f:H2_SCR
    eor #$FFFF
    and a:off,y
    ora f:H2_SCR2
    sta f:ENG_HUD + off,x
.endmacro

.segment "CODE"
.a8
.i8

.include "hud2_data.inc"

REC_PALA   = 0
REC_PALB   = 32
REC_MASKS  = 64
REC_PALS   = 68
REC_IMAGES = REC_PALS + HUD2_REGION_N
REC_SIZE   = REC_IMAGES + 32 * HUD2_REGION_N
RC_SIZE    = 12                     ; Hud2RegionCells entry: tile, col, row, core flag, 8 masks

; -------------------------------------------------------------------------------------------------------------------------------
; Hud2Init: with the screen forced off, after HudInit. Clears this file's state, lays the gauge's tiles and palette (palette 4) and sends the
; tiles. The item box starts empty (the core's base picture).
; @original (new) the BG2 half of the original's item box and boss gauge sprites (slots 86 and 85)
Hud2Init:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$0000
    lda #$0000
@clear:
    sta f:H2_SHADOW,x
    inx
    inx
    cpx #$0A00
    bcc @clear
    ldx #$0000
@tiles:
    lda a:Hud2BossTiles,x
    sta f:H2_SHADOW,x
    inx
    inx
    cpx #HUD2_BOSS_CELLS * 32
    bcc @tiles
    ldx #$0000
@pal:
    lda a:Hud2BossPalette,x
    sta f:EngCgram + HUD2_PAL_BOSS * 32,x
    inx
    inx
    cpx #32
    bcc @pal
    sep #$30
.a8
.i8
    lda #HUD2_PAL_BOSS
    CALL PalDirty
    lda #$FF
    sta f:H2_ITEM
    jsr Hud2HudPairs            ; the gauge's colours take the effects from now on (NEEDS 6 b)
    ldx #HUD2_EXTRA_TILES - 1
    lda #$01
@dirty:
    sta f:H2_DIRTY,x
    dex
    bpl @dirty
    jsr Hud2Flush
    lda #$01
    sta f:H2_READY
    rts

; hud2_NOTES NEEDS 6 (b): the gauge's palette (4) and the item box's (5, 6) take the colour effects as the core's palette 7 does. Writes into bg_pal's
; BgPalHud, after the core's pairs, the gauge's pairs (Hud2BossPairs) and those of the item state H2_ITEM (Hud2StatePairs: per state a count word and
; 30 pair words, 62 bytes; none for the empty box), each pair the game's sprite colour a CGRAM colour shows, then BgPalHudExtra with their count.
; Entry: H2_ITEM. Exit: A, X, Y changed; 8-bit A, X, Y.
Hud2HudPairs:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:BgPalHudCore
    and #$00FF
    asl a
    tax                         ; BgPalHud's byte of hud2's first pair
    lda a:Hud2BossPairs
    pha                         ; the count so far (1,s)
    beq @bdone
    sta f:H2_TMP
    ldy #$0000
@b:
    lda a:Hud2BossPairs+2,y
    sta f:BgPalHud,x
    inx
    inx
    iny
    iny
    lda f:H2_TMP
    dec a
    sta f:H2_TMP
    bne @b
@bdone:
    lda f:H2_ITEM
    and #$00FF
    cmp #$00FF
    beq @done                   ; the empty box: no pairs
    sta f:H2_TMP
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                       ; state * 64
    sec
    sbc f:H2_TMP
    sec
    sbc f:H2_TMP                ; state * 62: its record
    tay
    lda a:Hud2StatePairs,y
    beq @done
    sta f:H2_TMP
    clc
    adc 1,s
    sta 1,s
@s:
    lda a:Hud2StatePairs+2,y
    sta f:BgPalHud,x
    inx
    inx
    iny
    iny
    lda f:H2_TMP
    dec a
    sta f:H2_TMP
    bne @s
@done:
    pla
    sep #$30
.a8
.i8
    CALL BgPalHudExtra          ; A the count (at most 10 + 30, after the core's 14: within BGPAL_HUD_MAX)
    rts

; Sends every dirty extra tile; a refused one stays dirty for the next blank.
Hud2Flush:
.a8
.i8
    ldx #$00
@c:
    lda f:H2_DIRTY,x
    beq @n
    phx
    rep #$30
.a16
.i16
    txa
    and #$00FF
    sta f:H2_TMP
    clc
    adc #HUD2_EXTRA0
    asl a
    asl a
    asl a
    asl a                       ; tile * 16 words
    clc
    adc f:HUD_TILEBASE
    sta f:EngVqArg
    lda f:H2_TMP
    asl a
    asl a
    asl a
    asl a
    asl a                       ; extra tile * 32 bytes
    clc
    adc #.loword(H2_SHADOW)
    sta f:EngVqArg+2
    lda #32
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    lda #^H2_SHADOW
    sta f:EngVqArg+4
    ldx #VQ_BG
    CALL VqAdd
    plx
    bcs @stop
    lda #$00
    sta f:H2_DIRTY,x
@n:
    inx
    cpx #HUD2_EXTRA_TILES
    bcc @c
@stop:
    rts

; -------------------------------------------------------------------------------------------------------------------------------
; Hud2Frame: once a frame, after HudFrame. Follows slot 86's frame (the item), slot 85's gauge and BossGaugeShown.
Hud2Frame:
.a8
.i8
    lda f:H2_READY
    bne @go
    rts
@go:
    lda f:H2_PAL_PEND
    beq @np
    jsr Hud2SendPals
@np:
    jsr Hud2Item
    jsr Hud2Boss
    jmp Hud2Flush

; ------------------------------------------------------------------ the item box --------------------------------------------------
; WHAT IT DOES: The item box shows the sub-weapon of slot 86's frame (set 3, the character's art): the frame table maps zField93 to frame 13-19
; (Maria's 13 and 17 to 114 and 113); a frame with no state (0, or 113 of Maria, which needs more than two palettes) shows the empty box.
Hud2Item:
.a8
.i8
    lda f:H2_ITEM_PEND
    beq @fresh
    jsr Hud2ItemMap             ; the words of the last change that were not queued
@fresh:
    lda OBJ_FRAME + SLOT_ITEM
    beq @none
    sta f:H2_TMP
    lda <zCharacter
    sta f:H2_TMP+1
    ldx #$00
@s:
    lda a:Hud2StateKey,x
    cmp f:H2_TMP+1
    bne @nx
    lda a:Hud2StateKey+1,x
    cmp f:H2_TMP
    beq @found
@nx:
    inx
    inx
    cpx #HUD2_STATES * 2
    bcc @s
@none:
    lda #$FF
    bra @set
@found:
    txa
    lsr a
@set:
    cmp f:H2_ITEM
    bne @change
    rts
@change:
    sta f:H2_ITEM
    jsr Hud2HudPairs            ; the new item's colours take the effects (NEEDS 6 b)
    ; falls into Hud2ItemSet

; Entry: H2_ITEM the new state ($FF the empty box). Lays the region's tiles (masked by the pixels the core's patches own), the palettes and the map
; words, and queues the words.
Hud2ItemSet:
    rep #$30
.a16
.i16
    lda f:H2_ITEM
    and #$00FF
    cmp #$00FF
    bne @st
    lda #$0000
    sta f:H2_REC
    bra @cells
@st:
    asl a
    tax
    lda a:Hud2StatePtr,x
    sta f:H2_REC
@cells:
    lda #$0000
    sta f:H2_K
@cell:
    lda f:H2_K
    asl a
    asl a
    sta f:H2_SCR
    asl a
    clc
    adc f:H2_SCR                ; k * 12
    tay
    lda a:Hud2RegionCells,y
    and #$00FF
    sta f:H2_TILE
    lda a:Hud2RegionCells+3,y
    and #$00FF
    sta f:H2_CORE
    ldx #$0000
@m:
    lda a:Hud2RegionCells+4,y   ; the row's mask byte in the low half, doubled into both bytes of the word
    and #$00FF
    sta f:H2_SCR
    xba
    ora f:H2_SCR
    sta f:H2_MASKS,x
    iny
    inx
    inx
    cpx #16
    bcc @m
    lda f:H2_CORE
    bne @core
    lda f:H2_TILE
    sec
    sbc #HUD2_EXTRA0
    sta f:H2_SCR
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$1000
    sta f:H2_DEST
    lda f:H2_SCR
    clc
    adc #$1500
    sta f:H2_DIRT
    bra @src
@core:
    lda f:H2_TILE
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:H2_DEST
    lda f:H2_TILE
    clc
    adc #$0700
    sta f:H2_DIRT
@src:
    lda f:H2_REC
    beq @none
    lda f:H2_K
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:H2_REC
    clc
    adc #REC_IMAGES
    sta f:H2_SRC
    lda f:H2_K
    clc
    adc f:H2_REC
    tax
    lda a:REC_PALS,x
    and #$00FF
    sta f:H2_PAL
    bra @copy
@none:
    lda f:H2_K
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(Hud2NoneImages)
    sta f:H2_SRC
    lda #$0007
    sta f:H2_PAL
@copy:
    lda f:H2_DEST
    tax
    lda f:H2_SRC
    tay
    MWORD 0, 0
    MWORD 16, 0
    MWORD 2, 2
    MWORD 18, 2
    MWORD 4, 4
    MWORD 20, 4
    MWORD 6, 6
    MWORD 22, 6
    MWORD 8, 8
    MWORD 24, 8
    MWORD 10, 10
    MWORD 26, 10
    MWORD 12, 12
    MWORD 28, 12
    MWORD 14, 14
    MWORD 30, 14
    lda f:H2_DIRT
    tax
    sep #$20
.a8
    lda #$01
    sta f:ENG_HUD,x
    rep #$20
.a16
    ; the map word: tile | palette << 10 | priority; a blank for an extra cell of the empty box
    lda f:H2_PAL
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    ora f:H2_TILE
    ora #PRIORITY
    sta f:H2_SCR
    lda f:H2_CORE
    bne @store
    lda f:H2_REC
    bne @store
    lda #$0000
    sta f:H2_SCR
@store:
    lda f:H2_K
    asl a
    tax
    lda f:H2_SCR
    sta f:H2_MAPW,x
    lda f:H2_K
    inc a
    sta f:H2_K
    cmp #HUD2_REGION_N
    bcs @done
    brl @cell
@done:
    ; the palettes and the masks bg_pal reads
    lda f:H2_REC
    bne @pals
    lda #$0000
    sta f:H2_MIRROR_A
    sta f:H2_MIRROR_B
    sep #$30                    ; (both paths into @map arrive 8-bit)
.a8
.i8
    bra @map
@pals:
.a16
.i16
    tay
    ldx #$0000
@pa:
    lda a:REC_PALA,y
    sta f:EngCgram + HUD2_PAL_A * 32,x
    lda a:REC_PALB,y
    sta f:EngCgram + HUD2_PAL_B * 32,x
    inx
    inx
    iny
    iny
    cpx #32
    bcc @pa
    lda f:H2_REC
    tax
    lda a:REC_MASKS,x
    sta f:H2_MIRROR_A
    lda a:REC_MASKS+2,x
    sta f:H2_MIRROR_B
    sep #$30
.a8
.i8
    jsr Hud2SendPals
@map:
.a8
.i8
    lda #$00
    sta f:H2_ITEM_PEND
    jmp Hud2ItemMap

; Marks the item palettes (6, 5) to be sent; a refusal is remembered and tried again next frame (Hud2Frame).
Hud2SendPals:
.a8
.i8
    lda #$00
    sta f:H2_PAL_PEND
    lda #HUD2_PAL_A
    CALL PalDirty
    bcc @b
    lda #$01
    sta f:H2_PAL_PEND
@b:
    lda #HUD2_PAL_B
    CALL PalDirty
    bcc @e
    lda #$01
    sta f:H2_PAL_PEND
@e:
    rts

; Queues the item's map words: one record per run of consecutive cells of a row (the region is in row order). Sets H2_ITEM_PEND when one is refused.
Hud2ItemMap:
.a8
.i8
    rep #$30
.a16
.i16
    sep #$20
.a8
    lda #$00
    sta f:H2_ITEM_PEND
    rep #$20
.a16
    lda #$0000
    sta f:H2_K
@next:
    lda f:H2_K
    cmp #HUD2_REGION_N
    bcc @run
    brl @end
@run:
    asl a
    asl a
    sta f:H2_SCR
    asl a
    clc
    adc f:H2_SCR                ; k * 12
    tay
    lda a:Hud2RegionCells+1,y   ; column | row << 8
    sta f:H2_RC
    lda #$0001
    sta f:H2_LEN
@ext:
    lda f:H2_K
    clc
    adc f:H2_LEN
    cmp #HUD2_REGION_N
    bcs @emit
    asl a
    asl a
    sta f:H2_SCR
    asl a
    clc
    adc f:H2_SCR
    tay
    lda f:H2_RC
    clc
    adc f:H2_LEN
    cmp a:Hud2RegionCells+1,y
    bne @emit
    lda f:H2_LEN
    inc a
    sta f:H2_LEN
    bra @ext
@emit:
    lda f:H2_RC
    xba
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a                       ; row * 32
    sta f:H2_SCR
    lda f:H2_RC
    and #$00FF
    clc
    adc f:H2_SCR
    clc
    adc f:HUD_MAPBASE
    sta f:EngVqArg
    lda f:H2_K
    asl a
    clc
    adc #.loword(H2_MAPW)
    sta f:EngVqArg+2
    lda f:H2_LEN
    asl a
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    lda #^H2_MAPW
    sta f:EngVqArg+4
    ldx #VQ_BG
    CALL VqAdd
    bcc @ok
    lda #$01
    sta f:H2_ITEM_PEND
@ok:
    rep #$30
.a16
.i16
    lda f:H2_K
    clc
    adc f:H2_LEN
    sta f:H2_K
    brl @next
@end:
    sep #$30
.a8
.i8
    rts


; ------------------------------------------------------------------ the boss gauge --------------------------------------------------
; WHAT IT DOES: While slot 85 holds the gauge (set 5, frame 21) the gauge's cells are on BG2 at the object's place (8-pixel steps: BG2 cannot be
; scrolled alone), its fill follows BossGaugeShown one level a frame (as the game moves it), and when the flash makes the object fall
; (OBJ_Y grows) the cells follow down a cell at a time. When the object is gone the cells are cleared and the next gauge starts at 0.
Hud2Boss:
.a8
.i8
    lda f:H2_BOSS_PEND
    beq @t
    jsr Hud2BossMap
@t:
    lda OBJ_FRAME + SLOT_BOSS
    cmp #21
    bne @goff
    lda OBJ_SPRITE_SET + SLOT_BOSS
    cmp #$05
    beq @yes
@goff:
    brl @off
@yes:
    lda f:H2_BOSS_ON
    bne @on
    jsr Hud2BossReset
@on:
    ; the place in cells: X 216 .. 255 right of the resting place, Y 16 .. down
    rep #$30
.a16
.i16
    lda OBJ_X + SLOT_BOSS * 2
    sec
    sbc #HUD2_BOSS_X
    bpl @xok
    lda #$0000
@xok:
    clc
    adc #$0004
    lsr a
    lsr a
    lsr a
    cmp #$0020
    bcc @xc
    lda #$001F
@xc:
    sta f:H2_DXN
    lda OBJ_Y + SLOT_BOSS * 2
    sec
    sbc #HUD2_BOSS_Y
    bpl @yok
    lda #$0000
@yok:
    clc
    adc #$0004
    lsr a
    lsr a
    lsr a
    cmp #$0020
    bcc @yc
    lda #$001F
@yc:
    sta f:H2_DYN
    sep #$30
.a8
.i8
    lda f:H2_DXN
    cmp f:H2_BOSS_DX
    bne @moved
    lda f:H2_DYN
    cmp f:H2_BOSS_DY
    beq @fill
@moved:
    ; rows: from the smaller top to the larger bottom of the old and the new place
    lda #HUD2_BOSS_ROW0
    clc
    adc f:H2_BOSS_DY
    sta f:H2_TMP+4              ; old top
    lda #HUD2_BOSS_ROW0
    clc
    adc f:H2_DYN
    sta f:H2_TMP+5              ; new top
    lda f:H2_TMP+4
    cmp f:H2_TMP+5
    bcc @lo
    lda f:H2_TMP+5
@lo:
    sta f:H2_ROW_LO
    lda f:H2_TMP+4
    cmp f:H2_TMP+5
    bcs @hi
    lda f:H2_TMP+5
    sta f:H2_TMP+4
@hi:
    lda f:H2_TMP+4
    clc
    adc #HUD2_BOSS_H - 1
    cmp #H2_ROWS
    bcc @hiok
    lda #H2_ROWS - 1
@hiok:
    sta f:H2_ROW_HI
    lda f:H2_DXN
    sta f:H2_BOSS_DX
    lda f:H2_DYN
    sta f:H2_BOSS_DY
    jsr Hud2BossBuild
    jsr Hud2BossMap
@fill:
    ; the fill: one level a frame towards BossGaugeShown
    lda f:BossGaugeShown
    cmp #HUD2_BOSS_LEVELS + 1
    bcc @lv
    lda #HUD2_BOSS_LEVELS
@lv:
    sta f:H2_TMP+6
    rep #$10
.i16
@step:
    lda f:H2_BOSS_LVL
    cmp f:H2_TMP+6
    beq @fdone
    bcs @down
    inc a
    sta f:H2_BOSS_LVL
    rep #$20
.a16
    and #$00FF
    asl a
    tax
    ldy a:Hud2BossSetPtr,x
    sep #$20
.a8
    jsr Hud2BossApply
    bra @step
@down:
    rep #$20
.a16
    and #$00FF
    asl a
    tax
    ldy a:Hud2BossClearPtr,x
    sep #$20
.a8
    jsr Hud2BossApply
    lda f:H2_BOSS_LVL
    dec a
    sta f:H2_BOSS_LVL
    bra @step
@fdone:
    sep #$10
.i8
    rts
@off:
    lda f:H2_BOSS_ON
    beq @rts
    ; the gauge is gone: clear its cells' words
    lda #$00
    sta f:H2_BOSS_ON
    lda #HUD2_BOSS_ROW0
    clc
    adc f:H2_BOSS_DY
    sta f:H2_ROW_LO
    clc
    adc #HUD2_BOSS_H - 1
    cmp #H2_ROWS
    bcc @offhi
    lda #H2_ROWS - 1
@offhi:
    sta f:H2_ROW_HI
    lda #$FF
    sta f:H2_BOSS_DX                ; "no place": the build puts no cell
    jsr Hud2BossBuild
    jsr Hud2BossMap
    lda #$00
    sta f:H2_BOSS_DX
    sta f:H2_BOSS_DY
@rts:
    rts

; The gauge appears: tiles blank (the gauge empty), level 0, place at its start.
Hud2BossReset:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$0000
@t:
    lda a:Hud2BossTiles,x
    sta f:H2_SHADOW,x
    inx
    inx
    cpx #HUD2_BOSS_CELLS * 32
    bcc @t
    sep #$30
.a8
.i8
    ldx #HUD2_BOSS_CELLS - 1
    lda #$01
@d:
    sta f:H2_DIRTY,x
    dex
    bpl @d
    lda #$00
    sta f:H2_BOSS_LVL
    sta f:H2_BOSS_PEND
    sta f:H2_BOSS_DY
    lda #$01
    sta f:H2_BOSS_ON
    lda #$FE                    ; a place that is not any: the first frame writes the rows
    sta f:H2_BOSS_DX
    rts

; Entry: Y the patch list (a count, then 7 bytes each: gauge cell, row, mask, planes 0-3), in this file's bank. M = 8, X = 16.
Hud2BossApply:
.a8
.i16
    lda a:0,y
    bne @some
    rts
@some:
    sta f:H2_TMP+8
    iny
@next:
    rep #$20
.a16
    lda a:0,y                   ; cell | row << 8
    sta f:H2_SCR
    and #$00FF
    sta f:H2_SCR2
    tax
    sep #$20
.a8
    lda #$01
    sta f:H2_DIRTY,x
    rep #$20
.a16
    lda f:H2_SCR2
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:H2_SCR2
    lda f:H2_SCR
    xba
    and #$00FF
    asl a
    clc
    adc f:H2_SCR2
    tax
    sep #$20
.a8
    lda a:2,y
    eor #$FF
    sta f:H2_TMP+14
    lda f:H2_SHADOW,x
    and f:H2_TMP+14
    ora a:3,y
    sta f:H2_SHADOW,x
    lda f:H2_SHADOW+1,x
    and f:H2_TMP+14
    ora a:4,y
    sta f:H2_SHADOW+1,x
    lda f:H2_SHADOW+16,x
    and f:H2_TMP+14
    ora a:5,y
    sta f:H2_SHADOW+16,x
    lda f:H2_SHADOW+17,x
    and f:H2_TMP+14
    ora a:6,y
    sta f:H2_SHADOW+17,x
    iny
    iny
    iny
    iny
    iny
    iny
    iny
    lda f:H2_TMP+8
    dec a
    sta f:H2_TMP+8
    beq @fin
    brl @next
@fin:
    rts

; The gauge's map words (H2_COLS x H2_ROWS, columns 26 .. 31) for the place H2_BOSS_DX / H2_BOSS_DY (DX $FF: none): the cells' words, 0 elsewhere.
Hud2BossBuild:
.a8
.i8
    rep #$30
.a16
.i16
    ldx #$0000
    lda #$0000
@z:
    sta f:H2_STAGE,x
    inx
    inx
    cpx #H2_COLS * H2_ROWS * 2
    bcc @z
    sep #$20
.a8
    lda f:H2_BOSS_DX
    cmp #$FF
    bne @place
    sep #$30
.a8
.i8
    rts
@place:
.a8
.i16
    rep #$30
.a16
.i16
    lda #$0000
    sta f:H2_N
@n:
    lda f:H2_N
    asl a
    clc
    adc f:H2_N                  ; n * 3
    tay
    sep #$20
.a8
    lda a:Hud2BossCellPos,y     ; relative column
    clc
    adc #HUD2_BOSS_COL0
    clc
    adc f:H2_BOSS_DX
    sec
    sbc #H2_COL0
    bcc @skip
    cmp #H2_COLS
    bcs @skip
    sta f:H2_TMP+9              ; staging column
    lda a:Hud2BossCellPos+1,y   ; relative row
    clc
    adc #HUD2_BOSS_ROW0
    clc
    adc f:H2_BOSS_DY
    cmp #H2_ROWS
    bcs @skip
    sta f:H2_TMP+10             ; row
    asl a
    sta f:H2_TMP+12
    asl a
    clc
    adc f:H2_TMP+12             ; row * 6
    clc
    adc f:H2_TMP+9              ; + column
    rep #$20
.a16
    and #$00FF
    asl a
    tax
    sep #$20
.a8
    lda a:Hud2BossCellPos+2,y   ; the tile
    sta f:H2_STAGE,x
    lda #<(((HUD2_PAL_BOSS << 10) | PRIORITY) >> 8)
    sta f:H2_STAGE+1,x
@skip:
    rep #$20
.a16
    lda f:H2_N
    inc a
    sta f:H2_N
    cmp #HUD2_BOSS_CELLS
    bcs @end
    brl @n
@end:
    sep #$30
.a8
.i8
    rts

; Queues the staged rows H2_ROW_LO .. H2_ROW_HI as records of H2_COLS words. A refused row sets H2_BOSS_PEND (the whole range is sent again).
Hud2BossMap:
.a8
.i8
    lda #$00
    sta f:H2_BOSS_PEND
    lda f:H2_ROW_LO
    sta f:H2_TMP+13
@row:
    lda f:H2_TMP+13
    cmp f:H2_ROW_HI
    beq @go
    bcs @end
@go:
    rep #$30
.a16
.i16
    lda f:H2_TMP+13
    and #$00FF
    sta f:H2_SCR
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #H2_COL0
    clc
    adc f:HUD_MAPBASE
    sta f:EngVqArg
    lda f:H2_SCR
    asl a
    sta f:H2_SCR2
    asl a
    clc
    adc f:H2_SCR2               ; row * 6
    asl a                       ; bytes
    clc
    adc #.loword(H2_STAGE)
    sta f:EngVqArg+2
    lda #H2_COLS * 2
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    lda #^H2_STAGE
    sta f:EngVqArg+4
    ldx #VQ_BG
    CALL VqAdd
    bcc @ok
    lda #$01
    sta f:H2_BOSS_PEND
@ok:
    lda f:H2_TMP+13
    inc a
    sta f:H2_TMP+13
    bra @row
@end:
    rts

; -------------------------------------------------------------------------------------------------------------------------------
; The erase of the gauge's pieces. The original ANDs 64 words of a gauge cell (VRAM word address in X, Y) with a random mask (the kernel's random
; piece, zRandom2, zRandom1 and a row of the flash step's table): a pattern cell of 16 x 16 pixels, i.e. four BG2 tiles.
; Hud2AndPatternWord does one word: H2_ARG the word's VRAM address (cell * 64 + plane * 16 + row), the mask's low and high bytes at H2_ARG + 2 and +3.
; The pattern word holds one row of one bit plane of 16 pixels: the high byte the left eight, the low byte the right eight.
Hud2AndPatternWord:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:H2_ARG
    sta f:H2_SCR
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; the pattern cell
    sta f:H2_CELL
    lda f:H2_SCR
    and #$003F
    sta f:H2_W
    ldx #$0000
@f:
    lda a:Hud2BossCellMap,x
    cmp f:H2_CELL
    beq @have
    txa
    clc
    adc #$0006
    tax
    cpx #HUD2_BOSS_CELLMAP_N * 6
    bcc @f
    sep #$30
.a8
.i8
    rts
@have:
.a16
.i16
    lda f:H2_W
    lsr a
    lsr a
    lsr a
    lsr a
    sta f:H2_PLANE
    lda f:H2_W
    and #$000F
    sta f:H2_ROWC
    cmp #$0008
    bcc @top
    inx
    inx                         ; the bottom row of the cell's tiles
@top:
    lda f:H2_ROWC
    and #$0007
    asl a
    sta f:H2_OFS                ; 2 * row in the tile
    lda f:H2_PLANE
    cmp #$0002
    bcc @lp
    lda f:H2_OFS
    clc
    adc #$0010
    sta f:H2_OFS
@lp:
    lda f:H2_PLANE
    and #$0001
    clc
    adc f:H2_OFS
    sta f:H2_OFS
    sep #$20
.a8
    lda f:H2_ARG+3              ; the high byte: the left tile
    sta f:H2_MASK
    lda a:Hud2BossCellMap+2,x
    jsr Hud2AndOne
    lda f:H2_ARG+2              ; the low byte: the right tile
    sta f:H2_MASK
    lda a:Hud2BossCellMap+3,x
    jsr Hud2AndOne
    sep #$30
.a8
.i8
    rts

; A the gauge cell's index ($FF none), H2_MASK the mask, H2_OFS the byte in the tile; M = 8, X = 16 (kept).
Hud2AndOne:
.a8
.i16
    cmp #$FF
    beq @none
    phx
    sta f:H2_SCR2
    rep #$20
.a16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:H2_OFS
    tax
    sep #$20
.a8
    lda f:H2_SHADOW,x
    and f:H2_MASK
    sta f:H2_SHADOW,x
    lda f:H2_SCR2
    rep #$20
.a16
    and #$00FF
    tax
    sep #$20
.a8
    lda #$01
    sta f:H2_DIRTY,x
    plx
@none:
    rts

; @original StageBarErase152D 152E:1BE
; WHAT IT DOES: Blanks a gauge piece (a 16 x 16 cell of the gauge, 64 words at the VRAM word address in X low / Y high) with random bits: every word is
; ANDed with a mask made of the next random number, zRandom2, zRandom1 and a row of the table at $8975 picked by the flash step (OBJ_WORK_C + 69), the
; same mask for the word's two bytes. Here the 64 words are the four BG2 tiles of the cell's pixels.
; HOW: the table is the live overlays' flash table (BossFlashMasks, eight bytes; the 152D program is never in memory); each word goes through
; Hud2AndPatternWord.
; Entry: X, Y the original's address (pattern cell * 64). Exit: X 0.
StageBarErase152D:
.a8
.i8
    txa
    sta f:H2_ARG
    tya
    sta f:H2_ARG+1
    ldx #$40
@w:
    phx
    lda OBJ_WORK_C + 69
    and #$07
    tay
    CALL VecNextRandom
    ora <zRandom2
    ora <zRandom1
    ora a:Hud2BarMasks,y
    sta f:H2_ARG+2
    sta f:H2_ARG+3
    jsr Hud2AndPatternWord
    rep #$20
.a16
    lda f:H2_ARG
    inc a
    sta f:H2_ARG
    sep #$20
.a8
    plx
    dex
    bne @w
    rts

; The same for the flash of the converted routines: BossFlashMaskCell (snes/game/stage_boss_flash.s) calls SetVramAddresses and AndVramData per word;
; bg_map's AndVramData, when its write cursor is in $7E00-$7FFF, stores the cursor and the two masks at H2_ARG and calls this (hud2_NOTES.txt, NEEDS).
Hud2BarMaskWord:
.a8
.i8
    jmp Hud2AndPatternWord

Hud2BarMasks:                   ; BossFlashMasks, the live overlays' table at $8D1D (eight bytes, the same in every stage)
    .byte 126,24,0,0,126,60,0,0
