; bg_pal: palettes and colour effects of the SNES engine (ENGINE.md section 4; notes in snes/engine/bg_pal_NOTES.txt).
; SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): D = $3000, M = 1, X = 1 on entry and exit, reached with `CALL`.
; Every access to the engine's BW-RAM is long (`f:`), so the data bank does not matter there.
;
; Colours exist here in SNES form only (BGR555 words) and every colour place is an SNES index. There is no colour chip and no copy of one:
;   - the background colours are the CGRAM shadow (EngCgram 0-127); a colour the game writes goes to every place the context's map says its entry has
;     (bg_load's palette map of the room, BgRoom+BgrPceToSnes, made by the room converter's mixed packing; BgPalRoomEnter makes it BgPalMap; a scene's own map;
;     the HUD's table), and is read from the first of them; colour 0 of palette 0 is the backdrop (CGRAM 0), colour 0 of the others is not drawn;
;   - the sprite colours are ObjPalWork (the game's 16 sprite palettes of 16, SNES words): obj_ lays them into the 8 OBJ palettes each frame (ObjPalSlot), and a
;     colour written while its palette is in a slot also goes to the slot at once; BgPalObjChg tells obj_ which of the game's sprite palettes were written; the HUD's
;     palette (BgPalHud) shows some of them too.
; The game's lists name a colour by its number in the game's own palette set (0-255 background, 256-511 sprite): that is the key into those maps, not a colour value.
; Every colour VALUE in the game's code and data is an SNES word made at build time (tools/snes/logic/colourconv.py); the fades and shades are steps of the SNES's own
; 5-bit levels (ShadeTab, UpTab: tools/snes/engine/bg_pal_build.py) that give the visible sequence of the original's 3-bit steps.
; Argument convention of the routines the game's code calls: the colour number in zTemp08 (low) and zTemp09 (high bit 0 = sprite), a colour in zTemp0A/zTemp0B.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_pal.inc"
.include "bg_load.inc"

.export ColourReadPalette, ColourWritePalette, ColourSet, ColourFadeBuffer, ColourFadeSlotBuffer, ColourShadeWord, ColourShadeBlock, ColourLoadBlock
.export ColourReadPaletteWork, ColourWritePaletteWork, ColourReadSlotPalette, ColourWriteSlotPalette
.export ColourSaveAll, ColourRestoreAll, ColourFadeSaved
.export ColourSaveBackground, ColourSaveSprites, ColourRestoreBackground, ColourRestoreSprites
.export LoadPackedPalette, LoadPackedPaletteB, LoadPackedPaletteC, LoadPackedPalette14E1, LoadPackedPalette1531
.export BiosExColorcmd, TitleCycleColours
.export FrameEffectStep, BgPalSetVideoOverlay, BgPalSetEffectStep
.if MODE3
.export ColourRoomEnter
.export StageEffectList, StageEffectFade, StageEffectColour, StageFlashSave, StageFlashFill, StageFlashRestore
.endif
.export BgPalRoomEnter, BgPalMapSet, BgPalMapIdentity, BgPalMapPalettes, BgPalHudInit, BgPalHudOff, BgPalHudExtra, BgPalFlush

.segment "CODE"
.a8
.i8

; ---- macros ----

; Enter a routine that keeps A, X, Y and every flag: the flags and the three registers on the stack, 16-bit registers inside.
.macro ENTER16
    php
    rep #$30
.a16
.i16
    pha
    phx
    phy
.endmacro

; Leave it: the registers and flags as they were, 8-bit again (the flags' M and X bits come back with the PLP).
.macro LEAVE8
    ply
    plx
    pla
    plp
.a8
.i8
.endmacro

; The 16 colours of the palette whose first colour number is zTemp08/zTemp09, into a 32-byte buffer of the game's (absolute address): each read through the map.
.macro READ16 dest
.local m_rd
    lda <zTemp08
    and #$01FF
    sta f:BgPalNo
    ldx #$0000
m_rd:
    phx
    lda f:BgPalNo
    tay
    inc a
    and #$01FF
    sta f:BgPalNo
    jsr PalGet
    plx
    sta a:dest,x
    inx
    inx
    cpx #$0020
    bcc m_rd
.endmacro

; The 16 colours of a 32-byte buffer of the game's written to the palette whose first colour number is zTemp08/zTemp09, each through the map.
.macro WRITE16 src
.local m_wr
    lda <zTemp08
    and #$01FF
    sta f:BgPalNo
    ldx #$0000
m_wr:
    phx
    lda a:src,x
    jsr PutNext
    plx
    inx
    inx
    cpx #$0020
    bcc m_wr
.endmacro

; The colour in A (SNES word) with each of its three 5-bit channels looked up in the table `tbl` (32 bytes a row; the row's offset in BgPalK32): A the new colour.
; Clobbers X and BgPalTmp, BgPalTmp2. 16-bit registers.
.macro MAPWORD tbl
    sta f:BgPalTmp2
    and #$001F
    clc
    adc f:BgPalK32
    tax
    lda f:tbl,x
    and #$00FF
    sta f:BgPalTmp                  ; red
    lda f:BgPalTmp2
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$001F
    clc
    adc f:BgPalK32
    tax
    lda f:tbl,x
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    ora f:BgPalTmp
    sta f:BgPalTmp                  ; + green
    lda f:BgPalTmp2
    xba
    and #$007C
    lsr a
    lsr a
    clc
    adc f:BgPalK32
    tax
    lda f:tbl,x
    and #$00FF
    asl a
    asl a
    xba
    ora f:BgPalTmp                  ; + blue
.endmacro

; The colour at (zTemp02) (a SNES word, read through the data bank the caller left) shaded by the three tables BgPalShR/G/B that ColourShadeBlock made: A and zTemp0A/0B the
; shaded colour. The tables are indexed by twice the channel value, so each channel is one shift or two, a mask and one load; bit 15 of the source goes unused as in MAPWORD
; (green and blue masks leave it out, red takes bits 0-4). Clobbers X, zTemp0C/0D. 16-bit registers.
; A load with no shade (ColourLoadBlock: bit 15 of zTemp06/07 set for the block) takes the colour as it is, bit 15 cleared: what the identity tables gave, R | G << 5 | B << 10,
; without the three lookups (X and zTemp0C/0D then untouched).
.macro SHADE
    lda (<zTemp02)
    bit <zTemp06
    bpl :+
    and #$7FFF
    sta <zTemp0A                    ; no shade: the colour itself
    bra :++
:   sta <zTemp0C
    asl a
    and #$003E
    tax
    lda f:BgPalShR,x
    sta <zTemp0A                    ; red
    lda <zTemp0C
    lsr a
    lsr a
    lsr a
    lsr a
    and #$003E
    tax
    lda f:BgPalShG,x
    ora <zTemp0A
    sta <zTemp0A                    ; + green
    lda <zTemp0C
    xba
    and #$007C
    lsr a
    tax
    lda f:BgPalShB,x
    ora <zTemp0A
    sta <zTemp0A                    ; + blue
:
.endmacro

; ================================================================================================================================
; The game's colour routines (every colour an SNES word; the number of a colour in zTemp08/zTemp09)
; ================================================================================================================================

; @original EffectVcePaletteRead / EndingFadeReadPalette (the effects' and the ending's fades read a palette), now native
; WHAT IT DOES: The 16 colours of the palette whose first colour number is zTemp08/zTemp09 (a multiple of 16; bit 0 of zTemp09 the sprite palettes) go, as SNES
; words, to SavedColoursLo (32 bytes): each is the colour at the first place the context's map gives its entry (0 where the entry is not drawn), or ObjPalWork.
; Entry: zTemp08/09. Exit: A, X, Y and every flag kept.
ColourReadPalette:
.a8
.i8
    ENTER16
    READ16 SavedColoursLo
    LEAVE8
    rts

; WHAT IT DOES: SavedColoursLo's 16 SNES colours are written to the palette whose first colour number is zTemp08/zTemp09: each to every place of its entry.
; Entry: zTemp08/09. Exit: A, X, Y and every flag kept.
ColourWritePalette:
.a8
.i8
    ENTER16
    WRITE16 SavedColoursLo
    LEAVE8
    rts

; WHAT IT DOES: One colour: the colour number zTemp08/zTemp09 is given the SNES colour zTemp0A (low) and zTemp0B (high), at every place of its entry.
; Entry: zTemp08-0B. Exit: A, X, Y and every flag kept.
ColourSet:
.a8
.i8
    ENTER16
    lda <zTemp08
    and #$01FF
    tay
    lda <zTemp0A
    jsr PalPut
    LEAVE8
    rts

; WHAT IT DOES: The 16 colours of the palette whose first colour number is A (low byte; a background palette) into PaletteWork (the title's palette rotation).
; Entry: A. Exit: A, X, Y and every flag kept.
ColourReadPaletteWork:
.a8
.i8
    ENTER16
    and #$00FF
    sta <zTemp08
    READ16 PaletteWork
    LEAVE8
    rts

; WHAT IT DOES: PaletteWork's 16 SNES colours written to the background palette whose first colour number is A (low byte).
; Entry: A. Exit: A, X, Y and every flag kept.
ColourWritePaletteWork:
.a8
.i8
    ENTER16
    and #$00FF
    sta <zTemp08
    WRITE16 PaletteWork
    LEAVE8
    rts

; WHAT IT DOES: As ColourReadPalette into the 32 bytes at ScriptSlotKind+64 (the 8-slot programs' colour buffer).
ColourReadSlotPalette:
.a8
.i8
    ENTER16
    READ16 ScriptSlotKind+64
    LEAVE8
    rts

; WHAT IT DOES: As ColourWritePalette from the 32 bytes at ScriptSlotKind+64.
ColourWriteSlotPalette:
.a8
.i8
    ENTER16
    WRITE16 ScriptSlotKind+64
    LEAVE8
    rts

; One step down of the 16 SNES colours of a 32-byte buffer of the game's (absolute address): each channel goes to the SNES level of the game's level one lower (0 stays).
.macro FADE16 buf
.local m_f
    lda #$0020
    sta f:BgPalK32                  ; ShadeTab row 1
    ldx #$0000
m_f:
    phx
    lda a:buf,x
    MAPWORD ShadeTab
    plx
    sta a:buf,x
    inx
    inx
    cpx #$0020
    bcc m_f
.endmacro

; @original the colour fade of the effects (kind 2: EffectFade*, 8 rounds), the colour part
; WHAT IT DOES: Takes every one of the 16 colours of SavedColoursLo one step down: each of its three channels goes to the SNES level of the game's level one lower
; (0 stays), the visible step of the original's 3-bit fade.
; HOW: ShadeTab row 1.
; Entry: SavedColoursLo. Exit: A, X, Y kept; flags changed.
ColourFadeBuffer:
.a8
.i8
    ENTER16
    FADE16 SavedColoursLo
    LEAVE8
    rts

; WHAT IT DOES: As ColourFadeBuffer on the 32 bytes at ScriptSlotKind+64 (the 8-slot programs' colour buffer).
ColourFadeSlotBuffer:
.a8
.i8
    ENTER16
    FADE16 ScriptSlotKind+64
    LEAVE8
    rts

; @original the shade of the effects (kind 3: EffectShade*), the colour part
; WHAT IT DOES: Takes the levels zTemp06 (0-7) off each channel of the SNES colour zTemp0A/zTemp0B (not below 0): the game's step of the original's shade.
; HOW: ShadeTab row zTemp06.
; Entry: zTemp06, zTemp0A/0B. Exit: zTemp0A/0B the shaded colour; A, X, Y kept, flags changed.
ColourShadeWord:
.a8
.i8
    ENTER16
    lda <zTemp06
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalK32
    lda <zTemp0A
    MAPWORD ShadeTab
    sta <zTemp0A
    LEAVE8
    rts

; @original the inner loop of the shade effects (kind 3: EffectShade*: per colour ColourShadeWord + ColourSet), whole blocks at a time
; WHAT IT DOES: Every colour of a packed block (the rows of eight SNES words, 16 bytes a row) takes zTemp06 levels off each channel (ColourShadeWord) and is put at its
; colour number (ColourSet: PalPut), the numbers going on from zTemp08/zTemp09: colour for colour what the per-colour calls did, for the whole block in one call.
; HOW: One php/rep for the block, no call per colour. The shade is the ShadeTab row zTemp06 & 7 turned once per block into three tables of 32 words (BgPalShR/G/B: the
; shaded value of each channel already in its place of the colour), so a colour is three loads and two ORs: 3 x (index, load) + 2 ORs touch 6 bytes of table where indexing
; ShadeTab itself touches 3 bytes of table but needs 2 masks, 10 shifts and an OR with the row more per colour (about 20 more instructions); the build of the tables
; (32 steps) is paid back after about 25 colours, and the lists' blocks are 128 and 256 colours. The rest is hoisted out of the colours by rows of eight whose first colour
; number is a multiple of eight (a row then lies in one 16-colour palette): a background row goes to CGRAM with one palette lookup (the menu's palette table, BgPalPalMap
; or the identity: BgPalShBg, decided once per block), each colour stored only when it differs (PutBgCg) and the palette marked once for the row when one did; entry 0 is
; drawn only for colour number 0 (EngCgram+0 stored whatever it holds, palette 0 marked: BgMapPut); a sprite row goes to ObjPalWork, BgPalObjChg gets the palette's bit
; once, and when the palette has an OBJ slot the colours of the row the frame's cells draw (ObjPalUsed) go to the slot's CGRAM colours with the palette marked once
; (SpritePut; its HUD loop does nothing when a menu shows or BgPalHudN is 0: BgPalShSpr, else the row is not done by rows). Every other colour (a room's map, any row not
; aligned to eight, a sprite row with the HUD on) goes through PalPut one by one. BgPalS is left holding the last colour as PalPut would leave it.
; (ColourLoadBlock below is the same routine entered with the identity tables.)
; Entry: zTemp02/03 the first row, zTemp05 the rows less one, zTemp06 the levels off (& 7), zTemp08/09 the number of the first colour (low nine bits), X kept; the caller's
; data bank is the block's (`@db caller`). Exit: X kept; zTemp02/03 past the block, zTemp05 $FF, zTemp08/09 up by eight a row, zTemp0A/0B the last shaded colour,
; A, Y, flags changed (the flags come back from the PLP: 8-bit A, X, Y); zTemp0C-0F and zTemp10/11 kept (saved on the stack), zTemp00/01, zTemp06, zTemp07, zHitSlot untouched.
; @db caller
ColourShadeBlock:
.a8
.i8
    ldy #$00                        ; 0: the shade tables
    bra :+

; @original the inner loop of the palette loaders (LoadPackedPalette: per colour PutNext), whole blocks at a time
; WHAT IT DOES: As ColourShadeBlock with no shade: every colour of the packed block is put as it is (the colours are SNES words already) at its colour number, the
; numbers going on from zTemp08/zTemp09. The same code as ColourShadeBlock, the tables BgPalShR/G/B the identity (R[c] = c, G[c] = c << 5, B[c] = c << 10 for the 32
; levels c, not ShadeTab row 0, which would take a colour that is not at one of the game's 8 levels to one).
; Entry, exit: as ColourShadeBlock, but zTemp06 is not read; zTemp0A/0B are changed as there (the last colour).
; @db caller
ColourLoadBlock:
.a8
.i8
    ldy #$01                        ; 1: the identity tables
:
    php
    rep #$30
.a16
.i16
    phx
    lda <zTemp0C
    pha
    lda <zTemp0E
    pha
    lda <zTemp10
    pha
    lda <zTemp06                    ; kept for the caller: within the block zTemp06/07 is SHADE's mode (bit 15: no shade)
    pha
    cpy #$0001
    bne @shtab
    lda #$8000                      ; no shade: SHADE takes each colour as it is, no tables
    sta <zTemp06
    bra @places
@shtab:
    ; the three tables of the row zTemp06 & 7 of ShadeTab (the pointer in zTemp0C-0E: a long pointer, so the 8-bit values read with Y and the words go out with X)
    lda <zTemp06
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #.loword(ShadeTab)
    sta <zTemp0C
    lda #.bankbyte(ShadeTab)
    sta <zTemp0E
    ldx #$0000
    ldy #$0000
@tab:
    lda [<zTemp0C],y
    and #$00FF
    sta f:BgPalShR,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalShG,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalShB,x
    iny
    inx
    inx
    cpx #$0040
    bcc @tab
    stz <zTemp06                    ; the tables made (zTemp06 read above): SHADE shades through them
@places:
    ; what the places are, decided once (the state PalPut reads)
    lda f:BgPalMenuOn
    and #$00FF
    beq @nomenu
    lda #$0001
    bra @bgkind
@nomenu:
    lda f:BgPalMapOn
    and #$00FF
    beq @ident
    cmp #$0004
    beq @ident
    cmp #$0002
    beq @palmap
    lda #$0000                      ; a room's map (or another): every background colour through PalPut
    bra @bgkind
@ident:
    lda #$0003
    bra @bgkind
@palmap:
    lda #$0002
@bgkind:
    sta f:BgPalShBg
    lda f:BgPalMenuOn
    and #$00FF
    bne @sprfast
    lda f:BgPalHudN
    and #$00FF
    bne @sprslow
@sprfast:
    lda #$0001
    bra @sprset
@sprslow:
    lda #$0000
@sprset:
    sta f:BgPalShSpr
@row:
    lda <zTemp02
    clc
    adc #$0010
    sta f:BgPalShRow                ; the end of this row
    lda <zTemp08
    and #$01FF
    tax
    and #$0007
    bne @slow                       ; a row that does not start at a multiple of eight: colour by colour
    txa
    cmp #$0100
    bcs @spr
    lda f:BgPalShBg
    beq @slow
    txa
    jmp @bg
@spr:
    lda f:BgPalShSpr
    beq @slow
    jmp @sprite
; the colours one by one: exactly ColourShadeWord, ColourSet (PalPut, Y the number, A the colour)
@slow:
    SHADE
    lda <zTemp08
    and #$01FF
    tay
    lda <zTemp0A
    jsr PalPut
    inc <zTemp02
    inc <zTemp02
    inc <zTemp08
    lda <zTemp02
    cmp f:BgPalShRow
    bne @slow
    bra @rowend
@fastend:
    lda <zTemp08                    ; eight colour numbers on (a carry goes into zTemp09, whole)
    clc
    adc #$0008
    sta <zTemp08
@rowend:
    lda f:BgPalShRow
    sta <zTemp02
    sep #$20
.a8
    dec <zTemp05
    rep #$20
.a16
    bmi @done
    jmp @row
@done:
    lda <zTemp0A
    sta f:BgPalS
    pla
    sta <zTemp06                    ; the caller's zTemp06/07
    pla
    sta <zTemp10
    pla
    sta <zTemp0E
    pla
    sta <zTemp0C
    plx
    plp
.a8
.i8
    rts

; (the rows below are reached inside, 16-bit again)
.a16
.i16
; ---- a background row (A the number of its first colour, below $100, a multiple of eight; BgPalShBg 1 menu table, 2 BgPalPalMap, 3 identity) ----
@bg:
    lsr a
    lsr a
    lsr a
    lsr a
    tax                             ; the original's palette P
    lda f:BgPalShBg
    cmp #$0002
    beq @pm
    bcs @idn
    lda f:BgPalMenuPal,x            ; the menu's table
    and #$00FF
    bra @gp
@pm:
    lda f:BgPalPalMap,x
    and #$00FF
    bra @gp
@idn:
    txa                             ; the identity: P itself (not drawn from 8 up: colours $80 and over)
@gp:
    sta f:BgPalShPal                ; the SNES palette
    lda <zTemp08
    and #$0008
    asl a
    sta <zTemp10                    ; the row's first entry (0 or 8) in CGRAM bytes (0 or 16)
    lda <zTemp08
    and #$000F
    bne @e8
    lda <zTemp08                    ; entry 0: drawn only as colour number 0, the backdrop
    and #$01FF
    beq @col0
    jmp @skip0
@col0:
    SHADE
    sta f:EngCgram                  ; stored without the comparison (BgMapPut)
    lda #$0000
    jsr PalMarkPal
@skip0:
    inc <zTemp02
    inc <zTemp02
    lda #$0002
    bra @gy
@e8:
    lda #$0000
@gy:
    sta <zTemp0C                    ; the first colour of the loop, in bytes
    lda f:BgPalShPal
    cmp #$0008
    bcs @bgskip                     ; not drawn
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc <zTemp10                    ; CGRAM byte of the row's first entry
    pha
    clc
    adc <zTemp0C
    tay
    pla
    clc
    adc #$0010
    sta <zTemp10                    ; the end
    stz <zTemp0E                    ; nothing changed yet
@bgl:
    SHADE
    tyx
    cmp f:EngCgram,x
    beq @bgs
    sta f:EngCgram,x
    inc <zTemp0E
@bgs:
    inc <zTemp02
    inc <zTemp02
    iny
    iny
    cpy <zTemp10
    bcc @bgl
    lda <zTemp0E
    beq @bgend
    lda f:BgPalShPal
    jsr PalMarkPal                  ; once for the row
@bgend:
    jmp @fastend
@bgskip:
    lda f:BgPalShRow                ; no colour of the row drawn: only the last one is shaded (the block's last colour is left in zTemp0A/0B)
    sec
    sbc #$0002
    sta <zTemp02
    SHADE
    jmp @fastend

; ---- a sprite row (A not used; the first colour's number is zTemp08, $100 and over, a multiple of eight; SpritePut has no HUD to do) ----
@sprite:
    lda <zTemp08
    and #$00FF
    asl a
    tay                             ; ObjPalWork byte of the row's first colour
    clc
    adc #$0010
    sta <zTemp10                    ; the end
@spl:
    SHADE
    tyx
    sta f:ObjPalWork,x
    inc <zTemp02
    inc <zTemp02
    iny
    iny
    cpy <zTemp10
    bcc @spl
    lda <zTemp08
    lsr a
    lsr a
    lsr a
    lsr a
    and #$000F
    sta <zTemp0C                    ; the game's sprite palette P
    asl a
    tax
    lda f:BgPalBits,x
    ora f:BgPalObjChg
    sta f:BgPalObjChg
    ldx <zTemp0C
    lda f:ObjPalSlot,x
    and #$00FF
    cmp #$0008
    bcs @sprdone                    ; no OBJ palette slot
    sta f:BgPalShPal                ; the slot
    sec
    sbc <zTemp0C
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc #$0100
    sta <zTemp0E                    ; EngCgram byte of a colour less its ObjPalWork byte
    lda <zTemp0C
    asl a
    tax
    lda f:ObjPalUsed,x              ; the colours of palette P the frame's cells draw
    pha
    lda <zTemp08
    and #$0008
    beq @lo
    pla
    xba
    and #$00FF
    bra @mk
@lo:
    pla
    and #$00FF
@mk:
    sta <zTemp0C                    ; this row's colours, bit k the k-th
    beq @sprdone
    lda <zTemp08
    and #$00FF
    asl a
    tay
    lda #$0000
    sta f:BgPalShChg
@s2:
    lsr <zTemp0C
    bcc @s2n
    tyx
    lda f:ObjPalWork,x              ; the colour as PalPut stored it (BgPalS)
    pha
    tya
    clc
    adc <zTemp0E
    tax
    pla
    cmp f:EngCgram,x
    beq @s2n
    sta f:EngCgram,x
    lda #$0001
    sta f:BgPalShChg
@s2n:
    iny
    iny
    cpy <zTemp10
    bcc @s2
    lda f:BgPalShChg
    beq @sprdone
    lda f:BgPalShPal
    clc
    adc #$0008                      ; CGRAM palette 8 + slot
    jsr PalMarkPal
@sprdone:
    jmp @fastend
.a8
.i8

; @original TitleCycleColours (the colour part of TitleCycle, 00C1:111; it read colour 0, added $49 to the nine-bit value and wrote it to colours 0, $10, $20)
; WHAT IT DOES: Colour 0 (the backdrop) goes one level up in each channel, and the new colour is written to colours 0, $10 and $20 (the last two are entry 0 of
; palettes 1 and 2: not drawn); the new SNES colour is left in zTemp00 (low) and zTemp01 (high).
; HOW: UpTab. Established on the original (colour 0 read from the colour chip at each step): colour 0 is $000 when the cycle starts and takes $49, $92, $DB, $124,
; $16D, $1B6, $1FF, one step every fourth frame with no carry between the fields, i.e. one level more in each of the three channels each step. UpTab does that
; step on the SNES colour (the game's levels 0-7 are the SNES levels 0 4 9 13 18 22 27 31), so the visible grey ramp and the stop at blue 7 are the same.
; Entry: nothing. Exit: A, X, Y and every flag kept; zTemp00/01 the new colour.
TitleCycleColours:
.a8
.i8
    ENTER16
    ldy #$0000
    jsr PalGet
    pha
    lda #$0000
    sta f:BgPalK32              ; UpTab is one row
    pla
    MAPWORD UpTab
    sta <zTemp00
    pha
    ldy #$0000
    jsr PalPut
    lda 1,s
    ldy #$0010
    jsr PalPut
    lda 1,s
    ldy #$0020
    jsr PalPut
    pla
    LEAVE8
    rts

; ================================================================================================================================
; The save and restore of the colours (the flash, kinds 6 and 7)
; ================================================================================================================================

; WHAT IT DOES: The flash's save: the background colours (CGRAM 0-127: the eight BG palettes the places of the entries are in) go to BgPalFlashBg.
; Entry: nothing. Exit: A, X, Y and every flag kept.
ColourSaveBackground:
.a8
.i8
    ENTER16
    ldx #$0000
@l:
    lda f:EngCgram,x
    sta f:BgPalFlashBg,x
    inx
    inx
    cpx #$0100
    bcc @l
    LEAVE8
    rts

; WHAT IT DOES: The flash's save of the sprite colours: the game's sprite palettes 8-15 (the original saved the colours from $180) go to BgPalFlashSpr.
ColourSaveSprites:
.a8
.i8
    ENTER16
    ldx #$0000
@l:
    lda f:ObjPalWork+$100,x
    sta f:BgPalFlashSpr,x
    inx
    inx
    cpx #$0100
    bcc @l
    LEAVE8
    rts

; WHAT IT DOES: The saved background colours back in CGRAM 0-127 (the eight BG palettes marked to be sent).
ColourRestoreBackground:
.a8
.i8
    ENTER16
    ldx #$0000
@l:
    lda f:BgPalFlashBg,x
    sta f:EngCgram,x
    inx
    inx
    cpx #$0100
    bcc @l
    jsr MarkAllBg
    LEAVE8
    rts

; WHAT IT DOES: The saved sprite colours back in the game's sprite palettes 8-15 (obj_ sees them: BgPalObjChg; the HUD's copies are made again).
ColourRestoreSprites:
.a8
.i8
    ENTER16
    ldx #$0000
@l:
    lda f:BgPalFlashSpr,x
    sta f:ObjPalWork+$100,x
    inx
    inx
    cpx #$0100
    bcc @l
    jsr SpritesChanged
    LEAVE8
    rts

; @original VceSaveAllColours (kind 6: all 512 colours saved, the area the all-colours fades work on)
; WHAT IT DOES: The background colours (CGRAM 0-127) and the 256 sprite colours go to PalSaveBg and PalSaveSpr, as SNES colours.
; Entry: nothing. Exit: A, X, Y and every flag kept.
ColourSaveAll:
.a8
.i8
    ENTER16
    ldx #$0000
@b:
    lda f:EngCgram,x
    sta f:PalSaveBg,x
    inx
    inx
    cpx #$0100
    bcc @b
    ldx #$0000
@s:
    lda f:ObjPalWork,x
    sta f:PalSaveSpr,x
    inx
    inx
    cpx #$0200
    bcc @s
    LEAVE8
    rts

; @original VceRestoreAllColours (kind 7)
; WHAT IT DOES: PalSaveBg and PalSaveSpr written back: the background colours to CGRAM 0-127 (marked to be sent), the sprite colours to ObjPalWork.
; Entry: nothing. Exit: A, X, Y and every flag kept.
ColourRestoreAll:
.a8
.i8
    ENTER16
    ldx #$0000
@b:
    lda f:PalSaveBg,x
    sta f:EngCgram,x
    inx
    inx
    cpx #$0100
    bcc @b
    ldx #$0000
@s:
    lda f:PalSaveSpr,x
    sta f:ObjPalWork,x
    inx
    inx
    cpx #$0200
    bcc @s
    jsr MarkAllBg
    jsr SpritesChanged
    LEAVE8
    rts

; @original FadeSavedColours (the file menu's leave step, 00DE) and the continue screen's fade step
; WHAT IT DOES: Takes every saved colour (PalSaveBg, PalSaveSpr) one step down in each channel, as ColourFadeBuffer does. A = 1: the sprite colours of the game's
; sprite palette 5 (ObjPalWork 80-95: the continue screen's own, the original's saved words $2A0-$2BF) are left out.
; Entry: A 0 all, 1 without sprite palette 5. Exit: A, X, Y kept; flags changed.
ColourFadeSaved:
.a8
.i8
    ENTER16
    and #$0001
    sta f:BgPalLoop                 ; 1: leave sprite palette 5 out
    lda #$0020
    sta f:BgPalK32
    ldx #$0000
@l:
    lda f:BgPalLoop
    beq @do
    cpx #$01A0
    bcc @do
    cpx #$01C0
    bcc @next                       ; PalSaveSpr + $A0-$BF: ObjPalWork 80-95, the game's sprite palette 5
@do:
    phx
    lda f:PalSaveArea,x
    MAPWORD ShadeTab
    plx
    sta f:PalSaveArea,x
@next:
    inx
    inx
    cpx #$0300
    bcc @l
    LEAVE8
    rts

; ================================================================================================================================
; The palette loaders (the kind 1 effects' lists)
; ================================================================================================================================

; @original LoadPackedPalette 0251:4BF (the copies LoadPackedPaletteB 00C5:580, C 0111:4CE, 14E1 and 1531 have the same bytes)
; WHAT IT DOES: Loads a packed palette from a list: the number of the first colour, a pointer to the block, then the colours, eight a row, each a SNES word, written
; to the colour numbers going on from the first (each to every place of its entry).
; HOW: the list is read as the original does; the block (in the SNES's form: the build converts it: a count byte, then count + 1 rows of eight words, 16 bytes; tools/snes/
; logic/colourconv.py) goes through ColourLoadBlock whole, with the colour number in zTemp08/09 (saved with zTemp0A/0B, which the block routine writes and the original
; left alone) and BgPalNo left on the colour after the block as the original's PutNext left it. The list (zTemp00, Y) and the block (the pointer it holds) are the
; caller's data (`@db caller`: the data bank is the caller's).
; Entry: zTemp00/01 the list, Y its place in it. Exit: X kept (the slot); zTemp02/03 the end of the block, zTemp05 $FF, BgPalNo the number after the block, BgPalS the
; last colour; zTemp08-0B kept; A, Y, flags changed.
; @db caller
LoadPackedPalette:
; @db caller
LoadPackedPaletteB:
; @db caller
LoadPackedPaletteC:
; @db caller
LoadPackedPalette14E1:
; @db caller
LoadPackedPalette1531:
    lda (<zTemp00),y
    sta f:BgPalNo
    iny
    lda (<zTemp00),y
    and #$01
    sta f:BgPalNo+1
    iny
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    lda (<zTemp02)
    sta <zTemp05                    ; the rows less one
    inc <zTemp02                    ; the first row
    bne @at0
    inc <zTemp03
@at0:
    lda <zTemp08
    pha
    lda <zTemp09
    pha
    lda <zTemp0A
    pha
    lda <zTemp0B
    pha
    lda f:BgPalNo
    sta <zTemp08
    lda f:BgPalNo+1
    sta <zTemp09                    ; the first colour number
    jsr ColourLoadBlock
    lda <zTemp08                    ; the number after the block (9 bits), as PutNext left BgPalNo
    sta f:BgPalNo
    lda <zTemp09
    and #$01
    sta f:BgPalNo+1
    pla
    sta <zTemp0B
    pla
    sta <zTemp0A
    pla
    sta <zTemp09
    pla
    sta <zTemp08
    rts

; ================================================================================================================================
; The old card's colour command
; ================================================================================================================================

; @original BiosExColorcmd E0E4 (the System Card's colour command)
; WHAT IT DOES: Command 2 (the only one the game gives): sets background palettes from the table at the address CardArg2220/CardArg2221, CardArg2222
; palettes of 16 colours from colour 0, and sprite palettes from the table at CardArg2222+1/+2, CardArg2225 palettes from colour $100. The tables are the
; old-card program's (original addresses $55DF, $57DF, $59DF: the command's key; their colours SNES words, tools/snes/engine/bg_pal_build.py); an address that is
; none of them does nothing.
; Entry: the arguments. Exit: A, X, Y and every flag kept.
BiosExColorcmd:
.a8
.i8
    ENTER16
    lda f:CardArg221f
    and #$00FF
    cmp #$0002
    bne @out
    lda f:CardArg2220
    ldx #$0000
    sta f:BgPalTmp2
    lda f:CardArg2222
    and #$00FF
    sta f:BgPalLoop2
    lda #$0000
    sta f:BgPalNo
    jsr OldCardPalettes
    lda f:CardArg2222+1
    sta f:BgPalTmp2
    lda f:CardArg2225
    and #$00FF
    sta f:BgPalLoop2
    lda #$0100
    sta f:BgPalNo
    jsr OldCardPalettes
@out:
    LEAVE8
    rts

; Writes BgPalLoop2 palettes (16 colours each) from the old-card table whose original address is BgPalTmp2, from the colour number BgPalNo on.
OldCardPalettes:
.a16
.i16
    lda f:BgPalLoop2
    beq @done
    ldx #$0000
@find:
    lda f:OldCardPal,x
    beq @done                   ; the table's end: no such table
    cmp f:BgPalTmp2
    beq @found
    txa
    clc
    adc #$0202
    tax
    bra @find
@found:
    inx
    inx
    lda f:BgPalLoop2
    asl a
    asl a
    asl a
    asl a                       ; colours: 16 a palette
    cmp #$0101
    bcc @n
    lda #$0100                  ; at most the table's 256
@n:
    sta f:BgPalLoop
@c:
    lda f:OldCardPal,x
    phx
    jsr PutNext
    plx
    inx
    inx
    lda f:BgPalLoop
    dec a
    sta f:BgPalLoop
    bne @c
@done:
    rts
.a8                             ; OldCardPalettes is entered and left 16-bit (its caller's LEAVE8 follows the jsr); the next routine is entered 8-bit
.i8

; ================================================================================================================================
; The frame's colour effects
; ================================================================================================================================

; @original the effect step of the video overlay (OverlayEntry1 of the overlay mapped at bank $6C: FrameInterrupt's first call, interrupt.s)
; WHAT IT DOES: One frame of the script slots' colour effects: runs the EffectStep of the overlay that is loaded (BgPalCtx), then sends the palettes
; that changed (BgPalFlush).
; HOW: a table of the overlays' EffectStep routines by context; BgPalSetVideoOverlay chooses the context from the sector of the overlay.
; Entry: nothing. Exit: A, X, Y changed.
FrameEffectStep:
.a8
.i8
    lda f:BgPalMenuOn
    beq @m0
    lda #$01
@m0:
    cmp f:BgPalMenuSeen
    beq @same
    sta f:BgPalMenuSeen         ; a menu scene began or ended: its palette table (BgPalMenuPal) or the room's is what the colours go through now
@same:
    lda f:BgPalMenuSeen
    bne @nomap                  ; a menu scene shows: no room
    lda f:BgPalMapOn
    cmp #$02
    bcs @nomap                  ; a scene's own map is on
    jsr BgPalRoomEnter
@nomap:
    lda f:BgPalCtx
    asl a
    tax
    jsr (BgPalSteps,x)
    jsr BgPalFlush
    rts

BgPalNoStep:
.a8
.i8
    rts

BgPalSteps:
    .addr NEAR_RunScriptSlotsByPause        ; 0 BGPAL_STEP_STAGE
    .addr BgPalNoStep                       ; 1 BGPAL_STEP_NONE
    .addr NEAR_EffectStep00C5               ; 2
    .addr NEAR_EffectStep14E1               ; 3
    .addr NEAR_EffectStep1531               ; 4
    .addr NEAR_EndingEffectEntry            ; 5

; The disc sector of the overlay read into bank $6C, and the context FrameEffectStep runs for it; any other sector is a stage overlay (context 0).
BgPalSectors:
    .word $00C5
    .byte 2
    .word $0111                 ; the ending's first scenes (scene 7): EndingEffectEntry
    .byte 5
    .word $14E1
    .byte 3
    .word $1551
    .byte 3
    .word $1781
    .byte 3
    .word $1531
    .byte 4
    .word $1E65
    .byte 5
    .word $20C0
    .byte 5
    .word $224F
    .byte 5
    .word $23FA
    .byte 5
    .word $FFFF
    .byte 0

; WHAT IT DOES: Tells FrameEffectStep which overlay is mapped at bank $6C: the loader calls it whenever it reads an overlay into that bank.
; Entry: A the low byte and X the high byte of the overlay's disc sector (as the names of the overlays give it: $0441, $1A31 ...).
; Exit: A, X, Y changed.
BgPalSetVideoOverlay:
.a8
.i8
.if MODE3
    pha
    lda #$00
    sta f:BgPalStOk             ; a new overlay is a new stage: its colour data is chosen again (StSelect)
    pla
.endif
    sta f:BgPalTmp
    txa
    sta f:BgPalTmp+1
    ldx #$00
@s:
    lda f:BgPalSectors,x
    cmp f:BgPalTmp
    bne @n
    lda f:BgPalSectors+1,x
    cmp f:BgPalTmp+1
    bne @n
    lda f:BgPalSectors+2,x
    sta f:BgPalCtx
    rts
@n:
    lda f:BgPalSectors,x
    and f:BgPalSectors+1,x
    cmp #$FF
    beq @none
    inx
    inx
    inx
    bra @s
@none:
    lda #BGPAL_STEP_STAGE
    sta f:BgPalCtx
    rts

; WHAT IT DOES: Sets FrameEffectStep's context by number (BGPAL_STEP_*, or the numbers of BgPalSteps).
; Entry: A. Exit: A changed.
BgPalSetEffectStep:
.a8
.i8
    sta f:BgPalCtx
    rts

; WHAT IT DOES: Sends the palettes whose change PalDirty refused (no budget in that blank): tries each again, clears its bit when it is taken.
; Entry: nothing. Exit: A, X, Y and every flag kept.
BgPalFlush:
.a8
.i8
    ENTER16
    lda f:BgPalPend
    beq @out
    lda #$0000
    sta f:BgPalLoop
@l:
    lda f:BgPalLoop
    asl a
    tax
    lda f:BgPalBits,x
    sta f:BgPalMask
    and f:BgPalPend
    beq @next
    sep #$30
.a8
.i8
    lda f:BgPalLoop
    CALL PalDirty
    rep #$30
.a16
.i16
    bcs @next
    lda f:BgPalPend
    eor f:BgPalMask
    sta f:BgPalPend
@next:
    lda f:BgPalLoop
    inc a
    sta f:BgPalLoop
    cmp #$0010
    bcc @l
@out:
    LEAVE8
    rts


.if MODE3
; ================================================================================================================================
; The stage's colour effects on the native data (MODE3; snes/native_plan/format_colours.md sections 3 and 4)
; ================================================================================================================================
; The lists of a stage's colour effects are data the build made with the CGRAM entry in place of the original's colour number (tools/snes/native/colours.py:
; snes/engine/native_col_SS_C.s, one unit per stage and character); nothing here looks a colour number up. The data is the stage's (ColStageSlotOf / ColStageTab of
; snes/native/colours.s: chosen by zStage and zCharacter as the rooms are) and the background writes are snes/native/colours.s's (ColourLoadRuns, ColourFadeRuns,
; ColourSetRow, ColourFillRuns, ColourSaveRuns, ColourRestoreRuns), which read the lists through the data bank: each handler here sets the data bank to the stage
; data's for the length of the call (every bank $00-$3F and $80-$BF shows $3000-$37FF and $6000-$7FFF, so the slot columns are read with `a:` as the game's own
; handlers read them). The sprite parts of the lists (runs of the original's sprite colour numbers $100-$1FF) go through PalPut's sprite path: obj_pal's, unchanged.
; The game's stage overlays call these in place of their own EffectList / EffectFade / EffectColour bodies and of ColourSaveBackground / ColourSaveSprites,
; the palette write of the flash and ColourRestoreBackground / ColourRestoreSprites (stage play only: scenes and menus keep the routines above).

; The run list's cursor (zTemp02) on by two. 16-bit A.
.macro SPNEXT
    lda <zTemp02
    clc
    adc #$0002
    sta <zTemp02
.endmacro

; WHAT IT DOES: Chooses the colour data of the stage (zStage, zCharacter) unless it is the one already chosen: BgPalStData holds the ColStageTab record, BgPalStOn says
; there is one (a stage id with no data: 0).
; Entry: 8-bit A, X, Y. Exit: A, Y changed, X kept.
StSelect:
.a8
.i8
    lda f:BgPalStOk
    beq @new
    lda <zStage
    cmp f:BgPalStId
    bne @new
    lda <zCharacter
    cmp f:BgPalStCh
    bne @new
    rts
@new:
    phx
    lda <zStage
    sta f:BgPalStId
    lda <zCharacter
    sta f:BgPalStCh
    lda #$01
    sta f:BgPalStOk
    lda #$FF
    sta f:BgPalStStep           ; no room yet: StRoomSync chooses the unit
    lda #$00
    sta f:BgPalStOn
    lda <zStage
    tax
    lda f:ColStageSlotOf,x
    cmp #$FF
    beq @out                    ; no data for this stage
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    sta f:BgPalTmp
    lda <zCharacter
    and #$0001
    ora f:BgPalTmp              ; the slot * 2 + the character
    asl a
    asl a
    asl a
    asl a                       ; 16 bytes a record
    tax
    sep #$20
.a8
    lda f:ColStageTab,x
    sta f:BgPalStUnits+0
    lda f:ColStageTab+1,x
    sta f:BgPalStUnits+1
    lda f:ColStageTab+2,x
    sta f:BgPalStUnits+2
    lda f:ColStageTab+3,x
    sta f:BgPalStUnits+3
    lda f:ColStageTab+4,x
    sta f:BgPalStUnits+4
    lda f:ColStageTab+5,x
    sta f:BgPalStUnits+5
; (ptr3 of the unit records, ptr3 of the room-to-unit table: BgPalStUnits, BgPalStUnitOf)
    sep #$30
.a8
.i8
    lda #$01
    sta f:BgPalStOn
    lda #$00
    jsr StUnitTake              ; the stage unit (or, in a stage of room units, the first) until a room is entered
@out:
    plx
    rts

; WHAT IT DOES: Copies unit record A (16 bytes) of the stage's unit table (BgPalStUnits) into BgPalStData: the colour data of that unit.
; Entry: 8-bit A the unit. Exit: A, Y changed; X kept. Clobbers zTemp04-06.
StUnitTake:
.a8
.i8
    phx
    pha
    lda f:BgPalStUnits
    sta <zTemp04
    lda f:BgPalStUnits+1
    sta <zTemp05
    lda f:BgPalStUnits+2
    sta <zTemp06
    pla
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    asl a
    asl a
    asl a                       ; 16 bytes a unit
    tay
    ldx #$0000
@u:
    lda [<zTemp04],y
    sta f:BgPalStData,x
    iny
    iny
    inx
    inx
    cpx #$0010
    bcc @u
    sep #$30
.a8
.i8
    plx
    rts

; WHAT IT DOES: A room is entered: the colour unit of its load is the one the stage's colour effects (K1, K2, K4, K5 of that unit's CGRAM layout) work on. The room's own
; CGRAM image (rooms.s RoomLoad) must be the one of the same unit (docs/INTERFACE_colours.md 2). A stage of one unit, or a room the table does not list, takes unit 0.
; Entry: none (the room is the game's: zField82 the step, zField83 the entry, as rooms.s RoomFind reads them). Exit: A, X, Y changed. Clobbers zTemp04-06.
ColourRoomEnter:
.a8
.i8
    lda <zField82
    pha
    lda <zField83
    pha
    jsr StSelect
    lda f:BgPalStOn
    beq @none
    lda f:BgPalStUnitOf
    sta <zTemp04
    lda f:BgPalStUnitOf+1
    sta <zTemp05
    lda f:BgPalStUnitOf+2
    sta <zTemp06
    ldy #$00
    lda [<zTemp04],y            ; steps
    beq @zero
    sta f:BgPalTmp
    iny
    lda [<zTemp04],y            ; entries a step
    sta f:BgPalTmp+1
    plx                         ; the entry
    pla                         ; the step
    cmp f:BgPalTmp
    bcs @zero1
    phx
    tax
    lda #$00
    clc
@mul:
    cpx #$00
    beq @cell
    adc f:BgPalTmp+1
    dex
    bra @mul
@cell:
    plx
    sta f:BgPalTmp2
    txa
    clc
    adc f:BgPalTmp2             ; the cell: step * entries + entry (a stage's rooms number at most 255)
    clc
    adc #$02
    tay
    lda [<zTemp04],y
    cmp #$FF
    bne @take
@zero1:
    lda #$00
    bra @take
@zero:
    plx
    pla
    lda #$00
@take:
    jmp StUnitTake
@none:
    plx
    pla
    rts

; WHAT IT DOES: The colour unit follows the room: when the game's room (zField82, zField83) is not the one the unit was chosen for, ColourRoomEnter chooses it again.
; Every colour effect of the stage enters through StEnter, after the room load that set the pair, so an effect always works on the data of the room it shows.
; Entry: 8-bit A, X, Y. Exit: A, Y changed; X kept.
StRoomSync:
.a8
.i8
    lda f:BgPalStOn
    beq @r
    lda <zField82
    cmp f:BgPalStStep
    bne @new
    lda <zField83
    cmp f:BgPalStEnt
    beq @r
@new:
    phx
    jsr ColourRoomEnter
    plx
    lda <zField82
    sta f:BgPalStStep
    lda <zField83
    sta f:BgPalStEnt
@r:
    rts

; WHAT IT DOES: Chooses the stage's data and puts the data bank on it. Entry: the caller has done PHB. Exit: C clear: DB the data's bank; C set: the stage has no data
; (DB kept). X kept; A, Y changed.
StEnter:
.a8
.i8
    jsr StSelect
    jsr StRoomSync
    lda f:BgPalStOn
    beq @none
    lda f:BgPalStData+2         ; the bank of the K1Low pointer: the five tables are one unit
    pha
    plb
    clc
    rts
@none:
    sec
    rts

; Copies the ptr3 at BgPalStData + A (0 K1Low, 3 K1High, 6 K2High, 9 K4, 12 K5) to zTemp04-06. X kept; A changed.
StPtrAt:
.a8
.i8
    phx
    tax
    lda f:BgPalStData,x
    sta <zTemp04
    lda f:BgPalStData+1,x
    sta <zTemp05
    lda f:BgPalStData+2,x
    sta <zTemp06
    plx
    rts

; The slot X given back (the original's ClearEffectSlot: eight columns cleared). Keeps A, X, Y.
StClearSlot:
.a8
.i8
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectList* (kind 1 of the stage overlays: a list of palette loads played one a step; orig menu/effect_slots_census.s kind 1)
; WHAT IT DOES: As the original: once the slot's timer has run down it takes the list's loads one a step (the timer set from the list's first byte), counts a round at the
; list's end and starts again, and gives the slot back when the rounds the list names (bit 7: for ever) have been played. The list is K1Low[n] (n < $80) or K1High[n - $80]
; of the stage's data (ScriptSlotScript n); a load is its background runs (ColourLoadRuns) and its sprite runs. A stage with no data, or a list the build could not read
; (word 0), gives the slot back at once.
; Entry: X the slot. Exit: X kept; A, Y changed. Clobbers zTemp00-06, zTemp0A/0B, zTemp0E/0F.
StageEffectList:
.a8
.i8
    phb
    jsr StEnter
    bcs @gone
    jsr StListBody
    plb
    rts
@gone:
    jsr StClearSlot
    plb
    rts

StListBody:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    lda a:ScriptSlotScript,x
    bmi @hi
    asl a
    pha
    lda #$00
    bra @tab
@hi:
    asl a
    pha
    lda #$03
@tab:
    jsr StPtrAt
    pla
    tay
    lda [<zTemp04],y
    sta <zTemp00
    iny
    lda [<zTemp04],y
    sta <zTemp01
    ora <zTemp00
    bne @have
    jmp StClearSlot             ; the list could not be read
@have:
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
@at4:
    lda a:ScriptSlotField18,x
    asl a
    asl a
    inc a
    inc a
    tay                         ; the entry: 4 bytes, the list's timer and rounds before the first
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    cmp #$FF
    bne @load
    lda <zTemp02
    cmp #$FF
    beq @at3                    ; the end word $FFFF
@load:
    sty <zTemp0E                ; the entry's sprite list pointer
    CALL ColourLoadRuns         ; the background colours of the load by CGRAM entry
    ldy <zTemp0E
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    jsr StSpriteLoad
    inc a:ScriptSlotField18,x
    jmp StListBody              ; the original re-enters its handler: a timer of 0 plays the next load in the same step
@at3:
    inc a:ScriptSlotField24,x
    lda #$00
    sta a:ScriptSlotField18,x
    ldy #$01
    lda (<zTemp00),y
    bmi @at4
    and #$7F
    cmp a:ScriptSlotField24,x
    bcs @at4
    jmp StClearSlot

; @original EffectFade* (kind 2 of the stage overlays: palettes one step down a round, 8 rounds; orig menu/effect_slots_census.s kind 2)
; WHAT IT DOES: As the original: once the timer has run down it counts a round (the slot is given back after the eighth), sets the timer from the list's first byte and
; takes every palette of the list one level down in each channel (ColourFadeRuns for the background, the sprite runs through ObjPalWork). The list is K2High[n - $80]
; of the stage's data; a number below $80 has none (writers.py: no list of the stage's kind 2 below $80 works), so the rounds count and nothing changes.
; Entry: X the slot. Exit: X kept; A, Y changed. Clobbers zTemp00-06, zTemp0E.
StageEffectFade:
.a8
.i8
    lda a:ScriptSlotTimer,x
    beq @at0
    dec a:ScriptSlotTimer,x
    rts
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$08
    bcc @at1
    jmp StClearSlot
@at1:
    phb
    jsr StEnter
    bcs @out
    lda a:ScriptSlotScript,x
    asl a
    bcc @out                    ; below $80: no list
    pha
    lda #$06
    jsr StPtrAt
    pla
    tay
    lda [<zTemp04],y
    sta <zTemp00
    iny
    lda [<zTemp04],y
    sta <zTemp01
    ora <zTemp00
    beq @out
    ldy #$00
    lda (<zTemp00),y
    sta a:ScriptSlotTimer,x
    iny
    sty <zTemp0E
@e:
    ldy <zTemp0E
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    cmp #$FF
    bne @do
    lda <zTemp02
    cmp #$FF
    beq @out                    ; the end word
@do:
    sty <zTemp0E
    CALL ColourFadeRuns         ; the palette's entries one level down
    ldy <zTemp0E
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    iny
    sty <zTemp0E
    jsr StSpriteFade
    bra @e
@out:
    plb
    rts

; @original EffectColour* (kind 4 of the stage overlays: one colour set, the slot given back; orig menu/effect_slots_b.s:8-45)
; WHAT IT DOES: Row n of the stage's K4 table (ScriptSlotScript n: the CGRAM entry and the SNES colour) is put at its entry (ColourSetRow); a row for a sprite colour
; ($81xx: the original's sprite colour number) goes to PalPut's sprite path; a row of $FFFF (the stage draws that colour nowhere) does nothing. The slot is given back.
; Entry: X the slot. Exit: X kept; A, Y changed. Clobbers zTemp02-06, zTemp08-0B.
StageEffectColour:
.a8
.i8
    phb
    jsr StEnter
    bcs @gone
    lda #$09
    jsr StPtrAt
    rep #$20
.a16
    lda a:ScriptSlotScript,x
    and #$00FF
    asl a
    asl a
    clc
    adc <zTemp04                ; K4 + 4 n (K4 is in the data bank: a 16-bit address)
    sta <zTemp02
    sep #$20
.a8
    CALL ColourSetRow
    lda <zTemp09
    cmp #$81
    bne @gone                   ; put (0) or nothing ($FF)
    lda #$01
    sta <zTemp09                ; the sprite colour number $100 + P * 16 + E
    jsr ColourSet
@gone:
    jsr StClearSlot
    plb
    rts

; The flash of the stage overlays (kind 5: orig effect_slots_census.s:2837-2915). The game's handler keeps its own colour table (FlashColours) and its rounds, and calls
; these three where it called ColourSaveBackground + ColourSaveSprites, the fill of the palettes of its list with a colour, and ColourRestoreBackground +
; ColourRestoreSprites. The palettes are the stage's K5: the entries of the layout, in CGRAM order, and the sprite colours the list names.

; Entry: DB the data's. Exit: zTemp02/03 the K5 background runs, zTemp0E/0F its sprite runs. Keeps X.
StK5:
.a8
.i8
    lda #$0C
    jsr StPtrAt
    ldy #$00
    lda [<zTemp04],y
    sta <zTemp02
    iny
    lda [<zTemp04],y
    sta <zTemp03
    iny
    lda [<zTemp04],y
    sta <zTemp0E
    iny
    lda [<zTemp04],y
    sta <zTemp0F
    rts

; WHAT IT DOES: The flash's save: the stage's background entries (ColourSaveRuns) and the sprite colours the original saved (ColourSaveSprites).
; Entry: nothing. Exit: A, X, Y kept, flags changed.
StageFlashSave:
.a8
.i8
    pha
    phx
    phy
    phb
    jsr StEnter
    bcs @out
    jsr StK5
    CALL ColourSaveRuns
@out:
    plb
    jsr ColourSaveSprites
    ply
    plx
    pla
    rts

; WHAT IT DOES: One round of the flash: every entry of the stage's K5 palettes, background and sprite, is given the colour zTemp0A/0B.
; Entry: zTemp0A/0B the SNES colour. Exit: A, X, Y kept, flags changed; zTemp02/03 changed.
StageFlashFill:
.a8
.i8
    pha
    phx
    phy
    phb
    jsr StEnter
    bcs @out
    jsr StK5
    CALL ColourFillRuns
    lda <zTemp0E
    sta <zTemp02
    lda <zTemp0F
    sta <zTemp03
    jsr StSpriteFill
@out:
    plb
    ply
    plx
    pla
    rts

; WHAT IT DOES: The flash's end: the saved colours back (ColourRestoreRuns for the background, ColourRestoreSprites).
; Entry: nothing. Exit: A, X, Y kept, flags changed.
StageFlashRestore:
.a8
.i8
    pha
    phx
    phy
    phb
    jsr StEnter
    bcs @out
    jsr StK5
    CALL ColourRestoreRuns
@out:
    plb
    jsr ColourRestoreSprites
    ply
    plx
    pla
    rts

; The sprite parts of the lists (DB the data's; zTemp02/03 the run list; runs `.word count, first`: first the original's sprite colour number $100-$1FF; `.word 0` ends).
; Each colour goes through PalPut's sprite path: ObjPalWork, BgPalObjChg, obj_'s slot (obj_pal's rules; nothing here chooses a place). Keep X. Clobber A, Y, zTemp04-07.

; With colours: each run's words to the numbers from its first.
StSpriteLoad:
.a8
.i8
    phx
    rep #$30
.a16
.i16
@run:
    lda (<zTemp02)
    beq @end
    sta <zTemp04
    SPNEXT
    lda (<zTemp02)
    and #$01FF
    sta <zTemp06
    SPNEXT
@c:
    lda (<zTemp02)
    ldy <zTemp06
    jsr PalPut
    SPNEXT
    inc <zTemp06
    dec <zTemp04
    bne @c
    bra @run
@end:
    sep #$30
.a8
.i8
    plx
    rts

; Without colours: each number's colour one level down (ShadeTab row 1).
StSpriteFade:
.a8
.i8
    phx
    rep #$30
.a16
.i16
    lda #$0020
    sta f:BgPalK32
@run:
    lda (<zTemp02)
    bne @go
    brl @end                    ; (MAPWORD makes the loop too long for a short branch)
@go:
    sta <zTemp04
    SPNEXT
    lda (<zTemp02)
    and #$01FF
    sta <zTemp06
    SPNEXT
@c:
    ldy <zTemp06
    jsr PalGet
    MAPWORD ShadeTab
    ldy <zTemp06
    jsr PalPut
    inc <zTemp06
    dec <zTemp04
    bne @c
    brl @run
@end:
    sep #$30
.a8
.i8
    plx
    rts

; Without colours: each number given the colour zTemp0A/0B.
StSpriteFill:
.a8
.i8
    phx
    rep #$30
.a16
.i16
@run:
    lda (<zTemp02)
    beq @end
    sta <zTemp04
    SPNEXT
    lda (<zTemp02)
    and #$01FF
    sta <zTemp06
    SPNEXT
@c:
    lda <zTemp0A
    ldy <zTemp06
    jsr PalPut
    inc <zTemp06
    dec <zTemp04
    bne @c
    bra @run
@end:
    sep #$30
.a8
.i8
    plx
    rts
.endif

; ================================================================================================================================
; The room's map, the scenes' maps, the HUD's colours
; ================================================================================================================================

; WHAT IT DOES: Makes the background map of the room the game is in from bg_load's palette map of it (BgRoom+BgrPceToSnes): which CGRAM entries each of the game's
; background entries is. Does nothing when no room is loaded (BgrValid 0) or when the map made is already this room's (mode 1, the same map address). No colour is
; put anywhere by a new room's map: bg_load has put the room's own colours in CGRAM, and the game's writes from then on go through the map. A change of map inside
; one room (a camera region: the same region table, BgRegionFrame moved the map's address) moves the colours: each background entry's colour is read through the
; old map and written through the new one (entries the old map did not draw keep what the new places hold).
; bg_load's BgEnsureRoom calls it after every call (NEEDS); FrameEffectStep asks it every frame unless a scene has its own map on.
; Entry: nothing. Exit: A, X, Y changed; zTemp00-02 kept.
BgPalRoomEnter:
.a8
.i8
.if MODE3
    rts                         ; native rooms (snes/native/rooms.s RoomLoad puts the room's CGRAM image in EngCgram): no map is built for a room, none is in force
.endif
    lda f:BgRoom+BgrValid
    beq @out
    lda f:BgPalMapOn
    cmp #$01
    bne @new
    ldx #$02
@c:
    lda f:BgRoom+BgrPceToSnes,x
    cmp f:BgPalMapSrc,x
    bne @new
    dex
    bpl @c
@out:
    rts
@new:
    lda <zTemp00
    pha
    lda <zTemp01
    pha
    lda <zTemp02
    pha
    lda #$00
    sta f:BgPalTr
    lda f:BgPalMapOn
    cmp #$01
    bne @plain
    lda f:BgRoom+BgrRegion
    ora f:BgRoom+BgrRegion+1
    ora f:BgRoom+BgrRegion+2
    beq @plain                  ; a room without regions
    ldx #$02
@r:
    lda f:BgRoom+BgrRegion,x
    cmp f:BgPalRegSrc,x
    bne @plain
    dex
    bpl @r
    lda #$01                    ; the same region table: the camera moved to another region of the room
    sta f:BgPalTr
@plain:
    ldx #$02
@s:
    lda f:BgRoom+BgrPceToSnes,x
    sta <zTemp00,x
    sta f:BgPalMapSrc,x
    lda f:BgRoom+BgrRegion,x
    sta f:BgPalRegSrc,x
    dex
    bpl @s
    php
    rep #$30
.a16
.i16
    lda f:BgPalTr
    and #$00FF
    beq @nosnap
    jsr MapSnap                 ; the colours by entry, through the map that is still the old one
@nosnap:
    jsr MapBuild
    sep #$20
.a8
    lda #$01
    sta f:BgPalMapOn
    rep #$20
.a16
    lda f:BgPalTr
    and #$00FF
    beq @norelay
    jsr MapRelay
@norelay:
    plp
.a8
.i8
    pla
    sta <zTemp02
    pla
    sta <zTemp01
    pla
    sta <zTemp00
    rts

; WHAT IT DOES: Installs the palette map of a scene that is not a room (a picture the converters packed their own way): a map in bg_load's form (256 words
; by the original's background entry, then the lists; tools/snes/engine/bg_pal_build.py's palette_map makes one) at the 24-bit address in zTemp00-zTemp02. The
; game's colour writes from then on go where it says. It stays until a room is loaded (BgPalRoomEnter) or another map is installed.
; Entry: zTemp00-02 the address. Exit: A, X, Y changed.
BgPalMapSet:
.a8
.i8
    php
    rep #$30
.a16
.i16
    jsr MapBuild
    sep #$20
.a8
    lda #$03
    sta f:BgPalMapOn
    plp
.a8
.i8
    rts

; WHAT IT DOES: Installs the palette-to-palette map of a scene: 16 bytes at the 24-bit address in zTemp00-zTemp02, the original's background palette P
; (0-15) to the SNES palette (0-7; 8 and up: not drawn), the entries keeping their positions.
; Entry: zTemp00-02 the address. Exit: A, X, Y changed.
BgPalMapPalettes:
.a8
.i8
    php
    rep #$30
.a16
.i16
    ldx #$0000
    ldy #$0000
@p:
    lda [<zTemp00],y
    sta f:BgPalPalMap,x
    inx
    inx
    iny
    iny
    cpx #$0010
    bne @p
    sep #$20
.a8
    lda #$02
    sta f:BgPalMapOn
    plp
.a8
.i8
    rts

; WHAT IT DOES: Installs the identity map for a scene whose palettes keep their numbers: original background palette P (0-7) is SNES palette P, entry E
; position E; palettes 8-15 are not drawn. It stays until a room is loaded.
; Entry: nothing. Exit: A, X, Y changed.
BgPalMapIdentity:
.a8
.i8
    lda #$04
    sta f:BgPalMapOn
    rts

; Makes a copy of the colours by the game's background entry E (1-255, not a multiple of 16) in BgPalSnap: the colour at the first place the map in force gives
; the entry, $FFFF where it has none (M = 0, X = 0).
MapSnap:
.a16
.i16
    ldy #$0000
@e:
    tya
    and #$000F
    beq @none
    jsr BgMapFirst              ; A the CGRAM colour number or $FFFF
    cmp #$FFFF
    beq @none
    asl a
    tax
    lda f:EngCgram,x
    bra @st
@none:
    lda #$FFFF
@st:
    pha
    tya
    asl a
    tax
    pla
    sta f:BgPalSnap,x
    iny
    cpy #$0100
    bne @e
    rts

; Puts the colours of BgPalSnap where the map now in force says (M = 0, X = 0).
MapRelay:
.a16
.i16
    ldy #$0001
@e:
    tya
    and #$000F
    beq @skip
    tya
    asl a
    tax
    lda f:BgPalSnap,x
    cmp #$FFFF
    beq @skip
    sta f:BgPalS
    phy
    jsr BgMapPut
    ply
@skip:
    iny
    cpy #$0100
    bne @e
    rts

; Makes BgPalMap from the palette map at the address in zTemp00-02 (M = 0, X = 0). A place in a SNES palette of 8 or more (a room the converter packed into
; more palettes than the PPU has) is left out; a list kept to one place is stored in the index itself, to several in a record.
MapBuild:
.a16
.i16
    lda #$0200
    sta f:BgPalPoolAt
    lda #$0000
    sta f:BgPalN                ; records made
    sta f:BgPalLoop2            ; the entry
@e:
    lda f:BgPalLoop2
    asl a
    tay
    lda [<zTemp00],y            ; the list's offset
    bne @has
    lda #$0000
    brl @put
@has:
    tay
    lda [<zTemp00],y
    and #$00FF
    sta f:BgPalTmp              ; places in the list
    iny
    lda #$0000
    sta f:BgPalTmp2             ; places kept
@g:
    lda f:BgPalTmp
    beq @gd
    lda [<zTemp00],y
    and #$00FF
    iny
    cmp #$0080
    bcs @gs
    pha
    lda f:BgPalTmp2
    cmp #$0010
    bcs @gfull
    tax
    pla
    sta f:BgPalLst,x
    lda f:BgPalTmp2
    inc a
    sta f:BgPalTmp2
    bra @gs
@gfull:
    pla
@gs:
    lda f:BgPalTmp
    dec a
    sta f:BgPalTmp
    bra @g
@gd:
    lda f:BgPalTmp2
    bne @gd2
    brl @put                    ; no place on the PPU: A is 0
@gd2:
    cmp #$0001
    bne @multi
    lda f:BgPalLst
    and #$00FF
    brl @put
@multi:
    lda f:BgPalN
    cmp #$007F
    bcs @degrade
    lda f:BgPalPoolAt
    clc
    adc f:BgPalTmp2
    inc a
    cmp #$0401
    bcs @degrade
    lda f:BgPalN
    asl a
    tax
    lda f:BgPalPoolAt
    sta f:BgPalMap+257,x        ; the record's offset
    lda f:BgPalPoolAt
    tax
    lda f:BgPalTmp2
    sta f:BgPalMap,x            ; its count
    lda f:BgPalPoolAt
    inc a
    sta f:BgPalPoolAt
    lda #$0000
    sta f:BgPalRi
@r:
    lda f:BgPalRi
    tax
    lda f:BgPalLst,x
    and #$00FF
    pha
    lda f:BgPalPoolAt
    tax
    pla
    sta f:BgPalMap,x
    lda f:BgPalPoolAt
    inc a
    sta f:BgPalPoolAt
    lda f:BgPalRi
    inc a
    sta f:BgPalRi
    cmp f:BgPalTmp2
    bcc @r
    lda f:BgPalN
    ora #$0080
    pha
    lda f:BgPalN
    inc a
    sta f:BgPalN
    pla
    brl @put
@degrade:
    lda f:BgPalLst
    and #$00FF
@put:
    pha
    lda f:BgPalLoop2
    tax
    pla
    sta f:BgPalMap,x
    lda f:BgPalLoop2
    inc a
    sta f:BgPalLoop2
    cmp #$0100
    bcs @edone
    brl @e
@edone:
    sep #$20
.a8
    lda f:BgPalN
    sta f:BgPalMap+256
    rep #$20
.a16
    rts

; WHAT IT DOES: The stage's HUD (BG2) shows sprite colours of the game on a BG palette of its own (hud_: palette 7): copies the table built from hud.json
; (bg_pal_hud.inc: a count, then pairs of the sprite colour number P * 16 + E and the CGRAM colour number it is shown at) to BgPalHud, and puts the game's sprite
; colours (ObjPalWork) on those CGRAM entries. From then on every write to one of those sprite colours reaches the HUD too. hud_'s HudInit calls it (the screen off).
; Entry: nothing. Exit: A, X, Y and every flag kept.
BgPalHudInit:
.a8
.i8
.if MODE3
    php                         ; MODE3 (MODE3_NOTES.txt 5 item 5): no BG HUD; the HUD's objects are sprites with obj_'s palettes, and CGRAM 0-127 are the room's
    pha
    lda #$00
    sta f:BgPalHudN
    sta f:BgPalHudCore
    pla
    plp
    rts
.endif
    ENTER16
    lda f:BgPalHudTab
    and #$00FF
    sta f:BgPalLoop
    ldx #$0000
@c:
    lda f:BgPalHudTab+1,x
    sta f:BgPalHud,x
    inx
    inx
    lda f:BgPalLoop
    dec a
    sta f:BgPalLoop
    bne @c
    sep #$20
.a8
    lda f:BgPalHudTab
    sta f:BgPalHudN
    sta f:BgPalHudCore
    rep #$20
.a16
    jsr HudApply
    LEAVE8
    rts

; WHAT IT DOES: hud2_NOTES NEEDS 6 (b): the HUD's other palettes take part in the colour effects as palette 7 does. Hud2 has written its pairs (the gauge's and the
; item box's: the game's sprite colour each of their CGRAM colours shows) into BgPalHud after the core's and their count in A: BgPalHudN becomes the core's
; count plus A, and every pair's colour is put from the game's sprite colours as they stand (a fade or flash already under way included). From then on every
; write to one of those sprite colours (the fades and flashes write them) reaches these palettes too, as for palette 7.
; Entry: A (8-bit) hud2's pairs. Exit: A, X, Y and every flag kept.
BgPalHudExtra:
.a8
.i8
    php
    pha
.if MODE3
    lda #$00                    ; MODE3: no BG HUD palettes (BgPalHudInit)
    sta f:BgPalHudN
    pla
    plp
    rts
.endif
    clc
    adc f:BgPalHudCore
    sta f:BgPalHudN
    ENTER16
    jsr HudApply
    LEAVE8
    pla
    plp
    rts

; WHAT IT DOES: The HUD is not shown (a scene): writes to sprite colours no longer go to a BG palette.
; Entry: nothing. Exit: A and every flag kept.
BgPalHudOff:
.a8
.i8
    php
    pha
    lda #$00
    sta f:BgPalHudN
    pla
    plp
    rts

; hud2_NOTES NEEDS 6 (a): the colour of the HUD's palette 7 entry A (CGRAM number 112 + position, BgPalS the colour) is also written at the same position of palette 6 and of palette 5
; (CGRAM 96 + position, 80 + position) when that position's bit is set in the word hud2 keeps at ENG_HUD + $1640 (palette 6) / + $1642 (palette 5). (b), the fades of
; palettes 4-6, is NOT done: it needs their entries in BgPalHud. Keeps X and Y.
HudCopies:
.a16
.i16
    phx
    phy
    pha                         ; the colour number
    and #$000F
    asl a
    tax
    lda f:BgPalBits,x
    pha                         ; its bit
    lda f:ENG_HUD + $1640
    and 1,s
    beq @n6
    lda 3,s
    sec
    sbc #16
    jsr PutBgCg
@n6:
    lda f:ENG_HUD + $1642
    and 1,s
    beq @n5
    lda 3,s
    sec
    sbc #32
    jsr PutBgCg
@n5:
    pla
    pla
    ply
    plx
    rts

; Puts the logical sprite colours of BgPalHud on their CGRAM entries (M = 0, X = 0).
HudApply:
.a16
.i16
    lda f:BgPalHudN
    and #$00FF
    beq @out
    sta f:BgPalLoop
    ldx #$0000
@h:
    phx
    lda f:BgPalHud,x
    and #$00FF                  ; the sprite colour number less $100
    asl a
    tax
    lda f:ObjPalWork,x
    sta f:BgPalS
    plx
    lda f:BgPalHud,x
    xba
    and #$00FF
    phx
    pha
    jsr PutBgCg
    pla
    jsr HudCopies
    plx
    inx
    inx
    lda f:BgPalLoop
    dec a
    sta f:BgPalLoop
    bne @h
@out:
    rts

; ================================================================================================================================
; The 16-bit core (M = 0, X = 0 inside, every access long)
; ================================================================================================================================

; Puts the colour in A (SNES word) at the colour number BgPalNo and counts BgPalNo on one (a list's colours go on from its first).
PutNext:
.a16
.i16
    pha
    lda f:BgPalNo
    tay
    inc a
    and #$01FF
    sta f:BgPalNo
    pla
    ; falls into PalPut

; The colour in A (SNES word) written to the colour number Y (0-511): to every place the context's map gives its entry (background), or into ObjPalWork and the slot
; of obj_ and the HUD (sprite). Clobbers A, X, Y and the scratch words.
PalPut:
.a16
.i16
    sta f:BgPalS
    cpy #$0100
    bcs @sprite
    jmp BgMapPut
@sprite:
    tya
    and #$00FF
    asl a
    tax
    lda f:BgPalS
    sta f:ObjPalWork,x
    jmp SpritePut

; The colour of the colour number Y (0-511) as SNES word in A: a background entry's first place in CGRAM (0 where the context's map does not draw it), a sprite colour's
; ObjPalWork. Keeps Y; clobbers X.
PalGet:
.a16
.i16
    cpy #$0100
    bcs @sprite
    jsr BgMapFirst
    cmp #$FFFF
    beq @none
    asl a
    tax
    lda f:EngCgram,x
    rts
@none:
    lda #$0000
    rts
@sprite:
    tya
    and #$00FF
    asl a
    tax
    lda f:ObjPalWork,x
    rts

; The first CGRAM colour number (0-127) the context's map gives the background entry Y (0-255), or $FFFF (not drawn). Keeps Y; clobbers X.
BgMapFirst:
.a16
.i16
    tya
    and #$000F
    bne @e
    cpy #$0000
    beq @bd
    lda #$FFFF
    rts                         ; entry 0 of palettes 1-15 is not drawn
@bd:
    lda #$0000                  ; colour 0 of palette 0: the backdrop, CGRAM 0
    rts
@e:
    lda f:BgPalMenuOn
    and #$00FF
    beq @nomenu
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda f:BgPalMenuPal,x
    bra @pal
@nomenu:
    lda f:BgPalMapOn
    and #$00FF
    beq @identity
    cmp #$0004
    beq @identity
    cmp #$0002
    beq @palettes
    tya
    tax
    lda f:BgPalMap,x
    and #$00FF
    beq @none
    cmp #$0080
    bcs @multi
    rts
@identity:
    cpy #$0080
    bcs @none
    tya
    rts
@palettes:
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda f:BgPalPalMap,x
@pal:
    and #$00FF
    cmp #$0008
    bcs @none
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalTmp2
    tya
    and #$000F
    ora f:BgPalTmp2
    rts
@multi:
    and #$007F
    asl a
    tax
    lda f:BgPalMap+257,x
    tax
    lda f:BgPalMap+1,x          ; the record's first place
    and #$00FF
    rts
@none:
    lda #$FFFF
    rts

; The colours of the eight BG palettes are all marked to be sent (M = 0, X = 0).
MarkAllBg:
.a16
.i16
    lda #$0000
    sta f:BgPalLoop2
@m:
    lda f:BgPalLoop2
    jsr PalMarkPal
    lda f:BgPalLoop2
    inc a
    sta f:BgPalLoop2
    cmp #$0008
    bcc @m
    rts

; The game's sprite colours (ObjPalWork) were changed all at once: obj_ is told (BgPalObjChg), and the HUD's copies of them are made again (M = 0, X = 0).
SpritesChanged:
.a16
.i16
    lda #$FFFF
    sta f:BgPalObjChg
    lda f:BgPalMenuOn
    and #$00FF
    bne @out                    ; a menu scene shows: no HUD
    lda f:BgPalHudN
    and #$00FF
    beq @out
    jsr HudApply
@out:
    rts

; The colour BgPalS (SNES form) of the background entry Y (0-255) to its places on the SNES.
BgMapPut:
.a16
.i16
    tya
    and #$000F
    bne @e
    cpy #$0000
    beq @e0
    rts                         ; entry 0 of palettes 1-15 is not drawn
@e0:
    lda f:BgPalS
    sta f:EngCgram              ; colour 0 of palette 0: the backdrop
    lda #$0000
    jmp PalMarkPal
@e:
    lda f:BgPalMenuOn
    and #$00FF
    beq @nomenu
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda f:BgPalMenuPal,x
    bra @pal
@nomenu:
    lda f:BgPalMapOn
    and #$00FF
    beq @identity
    cmp #$0004
    beq @identity
    cmp #$0002
    beq @palettes
    tya
    tax
    lda f:BgPalMap,x
    and #$00FF
    beq @out
    cmp #$0080
    bcs @multi
    jmp PutBgCg
@identity:
    cpy #$0080
    bcs @out
    tya
    jmp PutBgCg
@palettes:
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    lda f:BgPalPalMap,x
@pal:
    and #$00FF
    cmp #$0008
    bcs @out
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalTmp2
    tya
    and #$000F
    ora f:BgPalTmp2
    jmp PutBgCg
@multi:
    and #$007F
    asl a
    tax
    lda f:BgPalMap+257,x
    tax
    lda f:BgPalMap,x
    and #$00FF
    sta f:BgPalN
    inx
@m:
    phx
    lda f:BgPalMap,x
    and #$00FF
    jsr PutBgCg
    plx
    inx
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @m
@out:
    rts

; The colour BgPalS to the CGRAM colour A (0-127), its palette marked.
PutBgCg:
.a16
.i16
    pha
    asl a
    tax
    lda f:BgPalS
    cmp f:EngCgram,x
    bne @put
    pla                         ; the colour the entry already has: nothing to send
    rts
@put:
    sta f:EngCgram,x
    pla
    lsr a
    lsr a
    lsr a
    lsr a
    jmp PalMarkPal

; The colour BgPalS to the sprite colour Y (256-511): obj_'s palette slot for it (when the frame's cells draw this colour: ObjPalUsed), and the HUD's copies.
SpritePut:
.a16
.i16
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    and #$000F
    sta f:BgPalPal
    asl a
    tax
    lda f:BgPalBits,x
    ora f:BgPalObjChg
    sta f:BgPalObjChg
    lda f:BgPalPal
    tax
    lda f:ObjPalSlot,x
    and #$00FF
    cmp #$0008
    bcs @hud
    sta f:BgPalTmp2             ; the slot
    tya
    and #$000F
    asl a
    tax
    lda f:BgPalBits,x           ; the colour's bit in ObjPalUsed
    sta f:BgPalMask
    lda f:BgPalPal
    asl a
    tax
    lda f:ObjPalUsed,x
    and f:BgPalMask
    beq @hud                    ; no cell of the frame draws it: a sharing partner may hold the slot's colour
    lda f:BgPalTmp2
    asl a
    asl a
    asl a
    asl a
    sta f:BgPalTmp2
    tya
    and #$000F
    ora f:BgPalTmp2
    ora #$0080
    jsr PutBgCg                 ; CGRAM 128-255: the OBJ palettes, marked as palettes 8-15
@hud:
    lda f:BgPalMenuOn
    and #$00FF
    bne @out                    ; a menu scene shows: no HUD
    tya
    and #$00FF
    sta f:BgPalTmp2             ; P * 16 + E
    lda f:BgPalHudN
    and #$00FF
    beq @out
    sta f:BgPalN
    ldx #$0000
@h:
    lda f:BgPalHud,x
    and #$00FF
    cmp f:BgPalTmp2
    bne @hn
    lda f:BgPalHud,x
    xba
    and #$00FF
    phx
    pha
    jsr PutBgCg
    pla
    jsr HudCopies
    plx
@hn:
    inx
    inx
    lda f:BgPalN
    dec a
    sta f:BgPalN
    bne @h
@out:
    rts

; The palette A (0-15) changed: marks it to be sent in the next blank (PalDirty charges the blank's budget; refused, BgPalPend keeps it for BgPalFlush).
; Keeps X and Y.
PalMarkPal:
.a16
.i16
    phx
    phy
    and #$000F
    sta f:BgPalPalM
    asl a
    tax
    lda f:BgPalBits,x
    sta f:BgPalMask
    and f:EngCgDirty
    bne @out
    sep #$30
.a8
.i8
    lda f:BgPalPalM
    CALL PalDirty
    rep #$30
.a16
.i16
    bcc @out
    lda f:BgPalPend
    ora f:BgPalMask
    sta f:BgPalPend
@out:
    ply
    plx
    rts

; ================================================================================================================================
; Tables
; ================================================================================================================================

; The colour effects' steps in the SNES's levels (tools/snes/engine/bg_pal_build.py): ShadeTab 8 rows of 32 (k levels off), UpTab 32 (one level up).
.include "bg_pal_levels.inc"

BgPalBits:
.repeat 16, n
    .word 1 << n
.endrepeat

; The old-card program's palette tables (tools/snes/engine/bg_pal_build.py): the original's address, 256 colours (SNES words); a zero word ends the list.
OldCardPal:
.include "bg_pal_oldcard.inc"

; The HUD's colours (tools/snes/engine/bg_pal_build.py from hud.json): a count, then pairs: the sprite colour P * 16 + E (low byte), its CGRAM colour number.
BgPalHudTab:
.include "bg_pal_hud.inc"
