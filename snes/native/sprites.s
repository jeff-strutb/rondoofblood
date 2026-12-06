; sprites: the NATIVE sprite-cell pixel effects (snes/native_plan/format_sprites.md).
; SA-1 code in the game's conventions: entry D = $3000, M = 1, X = 1, reached with `CALL`; exit M = 1, X = 1; X and Y are kept by every routine (A is not).
;
; A cell that an effect edits is a SLOT: dynamic cell d of obj2's OBJDYN store (BW-RAM, 128 bytes: the SNES 4bpp cell, top two 8 x 8 tiles then the bottom two). Which
; cells have slots, and which slot each is, was decided at build time (tools/snes/native/sprites.py: the slot table of each profile, SprProfBase). Every effect is a byte
; operation at a fixed offset of the slot: the offsets are tables the build made from the original's word addresses (SprHudDest, SprHealthOfs, SprRowOff ...). There is
; no PC Engine VRAM address, no word-to-cell search, no pattern-number lookup in any effect below.
;
; Sending: an edit sets obj2's dirty byte of the slot (Obj2DynDirty); the sprite pass sends a dirty cell that has a ring slot again in place (Obj2Reloads), and loads a
; cell that is not in video memory from OBJDYN when a frame first draws it (ObjQueueLoads): obj2_NOTES.txt 2.3. That mechanism is used as it is.
;
; Binding: a slot is bound when the directory names it (OD_DIR[pattern cell] = OBJDYN_ID0 + d, Obj2DynP[d] = the pattern cell). SprProfileLoad binds every slot of a profile;
; an effect finds its slot unbound after a VRAM list has rewritten the directory entry (ObjLoadList), and binds it again from what the directory names then (SprEnsure16).
;
; Not here (the build has no effect to write for them): the tally board and banner, Maria's item copy, the copy lists: see format_sprites.md section 7.
;
; Which profile: ObjSelectProfile (obj_cells.s) calls SprSelectObj with its own profile number once the directory holds the profile's initial pairs; the build's
; SprObjOfs names its slot table (SprProfBase, in that profile's logical cell numbers; none for a profile only scenes use). SprNSlots (obj_defs.inc) tells obj2's Obj2DynBind
; which dynamic cells are the slots, so the two binders never share a cell.
; The scene text's glyph images, pattern cells and rows, the lines' glyph numbers and the continue letters' cells are the FIXED data unit(s) native_sty9NN
; (tools/snes/native/sprites.py write_text_units: only the glyphs the scenes' lines draw, the card's 16 x 16 font as Scene58TextWrite asks it, _DH 0).

.p816
.if .not .definedmacro(CALL)
.include "call.inc"                 ; the game's CALL / JUMP (snes/game/call.inc), when the build has not put it in front
.endif
.include "state.inc"
.include "obj_defs.inc"

.export SprProfileLoad, SprSelectObj
.export SprShift, SprAndPhase, SprAnd4Mask, SprAnd4Col, SprAndWord
.export SprHudRow, SprHudStep, SprHv, SprHealthSet, SprHealthClear, SprGaugeSet, SprGaugeClear
.export SprFadeCell, SprClearCell, SprStoreCell, SprOrCell, SprCopyRow4, SprCopyRowSlot, SprDeathRows4
.export SprOrGlyph, SprTextClear, SprTextGlyph, SprTextPattern, SprTextRows, SprLetterClear, SprLetterRow, SprLetterStore, SprLetterTurnStore

.import ObjGChunks, SCpuIrq

.segment "CODE"
.a8
.i8

; SPR_VARS (64 bytes, ENG_OBJ + $1B00) and SprNSlots (SPR_VARS + $26) are obj_defs.inc's.
SprProf         = SPR_VARS + $00    ; word: the current profile's offset in SprProfBase ($FFFF none)
SprSlot         = SPR_VARS + $02    ; word: the slot being worked on
SprPat          = SPR_VARS + $04    ; word: its pattern cell (the directory key)
SprMode         = SPR_VARS + $06    ; word: its bind mode
SprId           = SPR_VARS + $08    ; word: the directory's id for it
SprMaskTmp      = SPR_VARS + $0A    ; word: colour mask of the cell being bound
SprBase         = SPR_VARS + $0C    ; word: store offset of the slot (slot * 128)
SprB0           = SPR_VARS + $0E    ; words: scratch
SprB1           = SPR_VARS + $10
SprB2           = SPR_VARS + $12
SprB3           = SPR_VARS + $14
SprML           = SPR_VARS + $16    ; byte: left byte's AND mask
SprMR           = SPR_VARS + $17    ; byte: right byte's AND mask
SprCnt          = SPR_VARS + $18    ; word: loop counter
SprRows         = SPR_VARS + $1A    ; word: the fade's row count
SprM1           = SPR_VARS + $1C    ; byte: a mask
SprM2           = SPR_VARS + $1D    ; byte: a mask
SprC1           = SPR_VARS + $1E    ; words: SprBind16's own scratch (an effect's SprB0-SprB3 survive a bind)
SprC2           = SPR_VARS + $20
SprR            = SPR_VARS + $22    ; word: the fade's row
SprK            = SPR_VARS + $24    ; word: the fade's byte of the row
SprHv           = SPR_VARS + $28    ; 10 bytes ($28-$31): SprHudStep's parts, part A then part B of glyph bytes 0-4 (BlendStageTileRows fills them)
SprHRec         = SPR_VARS + $32    ; word: SprHudStep's record offset in SprHudDest
SprHEnd         = SPR_VARS + $34    ; word: the half's first record offset
SprHIdx         = SPR_VARS + $36    ; word: the half (0 part A, 1 part B)

.include "build/snes/native/sprites/sprites_tabs.inc"   ; MADE by tools/snes/native/sprites.py: the offset tables and the per-profile slot tables (the repo root is on the include path)

.macro SPR_ENTER
    phx
    phy
    rep #$30
.a16
.i16
.endmacro
.macro SPR_LEAVE
    sep #$30
.a8
.i8
    ply
    plx
    rts
.endmacro

; ---- binding ------------------------------------------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: The slots of obj_'s profile A (the number ObjSelectProfile takes; $FF none): the build's SprObjOfs names its slot table, which SprProfileLoad
; binds; a profile with none ($FF) leaves no slots (SprNSlots 0: every dynamic cell is Obj2DynBind's).
; Entry: A obj_'s profile. Exit: A changed; X, Y kept. Called by ObjSelectProfile after Obj2DynReset and the directory's initial pairs (the screen off).
SprSelectObj:
.a8
.i8
    cmp #SPR_NOBJPROF
    bcs @none
    phx
    tax
    lda f:SprObjProf,x
    plx
    cmp #$FF
    beq @none
    jmp SprProfileLoad
@none:
    lda #$FF
    jmp SprProfileLoad

; WHAT IT DOES: Makes profile A (0-50; the stage's (stage & $1F) | (stage >> 2 & $20); 48 scene $58, 49 scene $5A, 50 the continue screen) the one the effects work on and binds all
; its slots (each from what the directory names for the slot's pattern cell now, or zeroed: the profile's mode byte). A profile with no table (offset $FFFF) leaves no slots.
; Entry: A the profile id. Exit: A changed; X, Y kept. Cost: the S-CPU's cell fetch (about 0.4 ms) for each slot made from a ROM cell: call with the display off.
SprProfileLoad:
.a8
.i8
    SPR_ENTER
    and #$00FF
    cmp #51
    bcc @id
    lda #$FFFF                  ; none ($FF)
    bra @set
@id:
    asl a
    tax
    lda f:SprProfOfs,x
@set:
    sta f:SprProf
    lda #0
    sta f:SprNSlots
    lda f:SprProf
    cmp #$FFFF
    beq @out
    tax
    lda #0
    sep #$20
.a8
    lda f:SprProfBase,x         ; the slot count
    rep #$20
.a16
    and #$00FF
    sta f:SprCnt
    sta f:SprNSlots             ; the dynamic cells 0 .. count-1 are the slots (Obj2DynBind keeps off them)
    lda #0
    sta f:SprB3                 ; the next slot
@next:
    lda f:SprB3
    cmp f:SprCnt
    bcs @out
    jsr SprBindSlot16
    lda f:SprB3
    inc a
    sta f:SprB3
    bra @next
@out:
    SPR_LEAVE

; WHAT IT DOES: Reads the profile's record of slot A: SprSlot, SprBase, SprPat, SprMode. Entry: A the slot (16-bit M, X). Exit: X = the record's offset in SprProfBase.
SprRecord16:
.a16
.i16
    and #$00FF
    sta f:SprSlot
    xba
    lsr a
    sta f:SprBase
    lda f:SprSlot
    asl a
    clc
    adc f:SprSlot               ; slot * 3
    clc
    adc f:SprProf
    inc a                       ; past the slot count
    tax
    lda f:SprProfBase,x
    and #$01FF
    sta f:SprPat
    sep #$20
.a8
    lda f:SprProfBase+2,x
    rep #$20
.a16
    and #$00FF
    sta f:SprMode
    rts

; WHAT IT DOES: Binds the slot in SprB3 (the profile's table gives its cell and mode). 16-bit M, X.
SprBindSlot16:
.a16
.i16
    lda f:SprB3
    jsr SprRecord16
    ; falls on into SprBind16

; WHAT IT DOES: Makes slot SprSlot hold the pattern cell SprPat: its 128 bytes copied from the cell the directory names (a ROM cell through the S-CPU's fetch, or another dynamic cell),
; or zeroed (mode 2, or a blank directory entry); the directory names the slot, the cell is dirty. Mode 1 and 2 open the colour mask ($FFFE: the effect adds pixels).
; The direct page bytes $00-$05 are saved (the cell fetch uses T_P0, T_P1).
SprBind16:
.a16
.i16
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda f:SprPat
    asl a
    tax
    lda f:OD_DIR,x
    sta f:SprId
    lda f:SprMode
    cmp #2
    LBEQ @zero
    lda f:SprId
    LBEQ @zero
    cmp #OBJDYN_ID0
    LBCS @fromdyn
    ; a ROM cell: local id -> global id -> its entry in the global cell table
    lda f:OV_CELLSP
    sta <T_P0
    sep #$20
.a8
    lda f:OV_CELLSP+2
    sta <T_P0+2
    rep #$20
.a16
    lda f:SprId
    dec a
    asl a
    tay
    lda [T_P0],y                ; the global id
    GCELL                       ; T_P1 = its table entry
    ldy #3
    lda [T_P1],y
    sta f:SprMaskTmp            ; the colour mask
    lda [T_P1]
    sta <T_P0
    ldy #2
    sep #$20
.a8
    lda [T_P1],y
    sta <T_P0+2
    rep #$20
.a16
    lda f:SprBase
    clc
    adc #OBJDYN & $FFFF
    jsr SprCellFetch            ; the cell is PAGED: the S-CPU copies its 128 bytes to OBJDYN + slot * 128
    bra @mask
@fromdyn:                       ; the directory names another dynamic cell: take its 128 bytes and its mask
    sec
    sbc #OBJDYN_ID0
    pha
    asl a
    tax
    lda f:Obj2DynMask,x
    sta f:SprMaskTmp
    pla
    xba
    lsr a
    sta f:SprC1                 ; the source's store offset
    lda #0
    sta f:SprC2
@cw:
    lda f:SprC1
    clc
    adc f:SprC2
    tax
    lda f:OBJDYN,x
    pha
    lda f:SprBase
    clc
    adc f:SprC2
    tax
    pla
    sta f:OBJDYN,x
    lda f:SprC2
    inc a
    inc a
    sta f:SprC2
    cmp #128
    bcc @cw
    bra @mask
@zero:
    lda #$FFFE
    sta f:SprMaskTmp
    lda f:SprBase
    tax
    ldy #0
    lda #0
@zl:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @zl
@mask:
    lda f:SprMode
    beq @keep
    lda #$FFFE
    sta f:SprMaskTmp
@keep:
    ; bind it: the cell remembers its pattern cell, the directory names the cell, the cell is dirty
    lda f:SprSlot
    asl a
    tax
    lda f:SprMaskTmp
    sta f:Obj2DynMask,x
    lda f:SprPat
    sta f:Obj2DynP,x
    lda f:SprPat
    asl a
    tax
    lda f:SprSlot
    clc
    adc #OBJDYN_ID0
    sta f:OD_DIR,x
    OBJ_AGEN_BUMP
    lda f:SprSlot
    tax
    sep #$20
.a8
    lda #1
    sta f:Obj2DynDirty,x
    rep #$20
.a16
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    rts

; WHAT IT DOES: Has the S-CPU copy the 128 bytes of a PAGED ROM cell into BW-RAM and waits until it has (kernel_scpu_main.s SCpuIrq, ENGINE.md section 6: the SA-1 never reads paged ROM).
; Entry: 16-bit M and X; T_P0 the cell's far address (from ObjGCells); A the destination's low word in bank $43. Exit: A changed; X, Y kept.
SprCellFetch:
.a16
.i16
    sta f:EngCellDst
    lda <T_P0
    sta f:EngCellSrc
    sep #$20
.a8
    lda <T_P0+2
    sta f:EngCellSrc+2
    lda #^OBJDYN
    sta f:EngCellDst+2
    lda #1
    sta f:EngCellReq
    rep #$20
.a16
    lda #.loword(SCpuIrq)
    sta f:$00220E               ; SIV: the S-CPU's IRQ vector while SCNT bit 6 is set
    sep #$20
.a8
    lda #$C0
    sta f:$002209               ; SCNT: bit 7 interrupts the S-CPU, bit 6 takes SIV as its vector
@wait:
    lda f:EngCellReq
    bne @wait
    rep #$20
.a16
    rts

; WHAT IT DOES: Makes sure slot A is bound (the directory still names it for its pattern cell); binds it again when a list has rewritten the entry. 16-bit M, X.
; Entry: A the slot. Exit: SprSlot, SprBase set; A, X, Y changed.
SprEnsure16:
.a16
.i16
    jsr SprRecord16
    lda f:SprPat
    asl a
    tax
    lda f:OD_DIR,x
    sec
    sbc #OBJDYN_ID0
    cmp f:SprSlot
    bne @bind
    lda f:SprSlot
    asl a
    tax
    lda f:Obj2DynP,x
    cmp f:SprPat
    beq @ok
@bind:
    jsr SprBind16
@ok:
    rts

; WHAT IT DOES: Slot A bound and marked dirty; X = its store offset (slot * 128). 16-bit M, X. Exit: C clear; A, Y changed.
; A slot the profile does not have (A >= SprNSlots: no profile, or a profile with fewer slots) is not touched: C set, X changed (the caller leaves, SprLeave16).
SprPrep16:
.a16
.i16
    cmp f:SprNSlots
    bcs @no
    jsr SprEnsure16
    lda f:SprSlot
    tax
    sep #$20
.a8
    lda #1
    sta f:Obj2DynDirty,x
    rep #$20
.a16
    lda f:SprBase
    tax
    clc
@no:
    rts

; The common exit of the entries (SPR_LEAVE) for a slot SprPrep16 refused: X and Y as the entry's SPR_ENTER saved them.
SprLeave16:
.a16
.i16
    SPR_LEAVE

; WHAT IT DOES: The read-modify-write of one byte: byte at store offset SprB0 = (byte & SprB1 low) | SprB2 low; its slot is bound and dirty first. 16-bit M, X.
SprRmw16:
.a16
.i16
    lda f:SprB0
    asl a
    xba
    and #$00FF                  ; slot = offset >> 7
    jsr SprPrep16
    bcs @r                      ; not a slot of the profile: nothing written
    lda f:SprB0
    tax
    sep #$20
.a8
    lda f:OBJDYN,x
    and f:SprB1
    ora f:SprB2
    sta f:OBJDYN,x
    rep #$20
.a16
@r:
    rts

; ---- the effects --------------------------------------------------------------------------------------------------------------------------------------------------
; @original ErodeVramWords05CA43C (and its 11 copies that shift) asm/rondo/object/pickup_b.s; obj2_dyn.s Obj2WordsShift
; WHAT IT DOES: Erodes the cell in slot A: the left tile bytes (offsets 0-31 and 64-95) shifted right one, the right tile bytes (32-63, 96-127) left one, a 0 shifting in.
; Entry: A the slot. Exit: A changed; X, Y kept.
SprShift:
.a8
.i8
    SPR_ENTER
    and #$00FF
    jsr SprPrep16
    LBCS SprLeave16
    ldy #0
@w:
    tya
    and #$0010
    bne @right
    lda f:OBJDYN,x
    lsr a
    and #$7F7F
    bra @st
@right:
    lda f:OBJDYN,x
    asl a
    and #$FEFE
@st:
    sta f:OBJDYN,x
    inx
    inx
    iny
    cpy #64
    bcc @w
    SPR_LEAVE

; @original DissolveWords0E0A260 70:AA60 (asm/rondo/object/dissolve_b.s) and its copies; ErodeVramWords05CC09F, 072C541, 0B4D1BD; MaskVramWords0AA0; DissolveWords093F
; WHAT IT DOES: In the cell of slot A, the rows r with r & 3 = the phase, in each of the four planes (16 words of the original): the right byte ANDed with zTemp01, the left byte with zTemp02.
; A phase of 4 or more masks nothing (the original: no word has that row).
; Entry: A the slot, zTemp00 the phase, zTemp01 the right byte's mask, zTemp02 the left byte's. Exit: A changed; X, Y, zTemp00-02 kept.
SprAndPhase:
.a8
.i8
    SPR_ENTER
    and #$00FF
    pha
    sep #$20
.a8
    lda <zTemp01
    sta f:SprMR
    lda <zTemp02
    sta f:SprML
    rep #$20
.a16
    lda <zTemp00
    and #$00FF
    cmp #4
    bcs @none
    asl a
    asl a
    asl a
    asl a
    sta f:SprB2                 ; phase * 16: the table index
    pla
    jsr SprPrep16               ; X = the slot's store offset (SprBase)
    LBCS SprLeave16
    lda #0
    sta f:SprB3                 ; n
@l:
    lda f:SprB2
    clc
    adc f:SprB3
    tax
    sep #$20
.a8
    lda f:SprPhaseOff,x
    rep #$20
.a16
    and #$00FF
    clc
    adc f:SprBase
    tax
    sep #$20
.a8
    lda f:OBJDYN,x
    and f:SprML
    sta f:OBJDYN,x
    lda f:OBJDYN+32,x
    and f:SprMR
    sta f:OBJDYN+32,x
    rep #$20
.a16
    lda f:SprB3
    inc a
    sta f:SprB3
    cmp #16
    bcc @l
    SPR_LEAVE
@none:
    pla
    SPR_LEAVE

; @original MaskVramWords0D6C asm/rondo/object/stage08_calls_c.s (74:DF18), StageClearBitRows152D 152E:678 / ClearStageBitRows 024F:2DF, AndVramWithMask088C 088C:4DB (four words $10 apart)
; WHAT IT DOES: In the cell of slot A, pixel row X (0-15), all four planes: the left byte ANDed with zTemp00, the right byte with zTemp01.
; Entry: A the slot, X the row 0-15, zTemp00 the left mask, zTemp01 the right mask. Exit: A changed; X, Y, zTemp00-01 kept.
SprAnd4Mask:
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0                 ; the slot
    txa
    sta f:SprB2                 ; the row
    sep #$20
.a8
    lda <zTemp00
    sta f:SprML
    lda <zTemp01
    sta f:SprMR
    rep #$20
.a16
    bra SprAnd4Core

; WHAT IT DOES: SprAnd4Mask with the masks of column index Y (0-15) from the build's tables (SprMaskL16, SprMaskR16: the original's MaskVramWords0D6C / StageClearBit tables): the one
; pixel column Y is cleared (right byte for Y < 8, left byte from 8). Entry: A the slot, X the row 0-15, Y the column index 0-15. Exit: A changed; X, Y kept.
SprAnd4Col:
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0                 ; the slot
    txa
    sta f:SprB2                 ; the row
    tyx
    sep #$20
.a8
    lda f:SprMaskL16,x
    sta f:SprML
    lda f:SprMaskR16,x
    sta f:SprMR
    rep #$20
.a16
SprAnd4Core:                    ; SprB0 the slot, SprB2 the row, SprML / SprMR the masks (16-bit M, X; ends like SPR_LEAVE)
    lda f:SprB0
    jsr SprPrep16               ; (SprBase = X = the slot's store offset)
    LBCS SprLeave16
    lda f:SprB2
    asl a
    asl a
    sta f:SprB2                 ; row * 4: the table index
    lda #0
    sta f:SprB3
@l:
    lda f:SprB2
    clc
    adc f:SprB3
    tax
    sep #$20
.a8
    lda f:SprRowOff,x
    rep #$20
.a16
    and #$00FF
    clc
    adc f:SprBase
    tax
    sep #$20
.a8
    lda f:OBJDYN,x
    and f:SprML
    sta f:OBJDYN,x
    lda f:OBJDYN+32,x
    and f:SprMR
    sta f:OBJDYN+32,x
    rep #$20
.a16
    lda f:SprB3
    inc a
    sta f:SprB3
    cmp #4
    bcc @l
    SPR_LEAVE

; @original BossFlashMaskCell 6B:8D64 (asm/rondo/object/stage_boss_flash.s): one word masked by AndVramData with X = Y = the same byte
; WHAT IT DOES: In the cell of slot A, word X (0-63, the original's order: plane = X >> 4, row = X & 15) both bytes ANDed with zTemp00.
; Entry: A the slot, X the word index, zTemp00 the mask. Exit: A changed; X, Y, zTemp00 kept.
SprAndWord:
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0                 ; the slot
    txa
    sta f:SprB2                 ; the word
    sep #$20
.a8
    lda <zTemp00
    sta f:SprML
    rep #$20
.a16
    lda f:SprB0
    jsr SprPrep16               ; (SprBase = X = the slot's store offset)
    LBCS SprLeave16
    lda f:SprB2
    tax
    sep #$20
.a8
    lda f:SprWordOff,x
    rep #$20
.a16
    and #$00FF
    clc
    adc f:SprBase
    tax
    sep #$20
.a8
    lda f:OBJDYN,x
    and f:SprML
    sta f:OBJDYN,x
    lda f:OBJDYN+32,x
    and f:SprML
    sta f:OBJDYN+32,x
    rep #$20
.a16
    SPR_LEAVE

; @original BlendStageTileRows 024E:584 / StageDrawDigit152D 152E:1E9 and StageDrawDigit3CD 03CE:47A (asm/rondo/system/stage_blend_steps.s, stage_blend_long.s)
; WHAT IT DOES: One byte of a number's glyph at the HUD step A (0-10), row byte X (0-4): the two bytes of the HUD cells that hold it are changed to (byte & keep) | part,
; parts A and B in zTemp02 and zTemp03: the glyph byte v's v << 2 (low 8 bits) and v >> 6, as the original's asl / rol pair makes them into its zTemp02 / zTemp03
; (an even step: A into the word's low byte, B into its high; an odd step: A into the high byte, B into the next step's word's low byte: SprHudDest says which).
; Entry: A the step, X the byte 0-4, zTemp02 part A, zTemp03 part B. Exit: A changed; X, Y, zTemp00-03 kept.
SprHudRow:
.a8
.i8
    SPR_ENTER
    and #$00FF
    cmp #11
    LBCS SprLeave16             ; no step past 10 (SprHudDest: StageTileVramAddress's six words cover steps 0-10 with an odd step's next)
    sta f:SprB3
    asl a
    asl a
    clc
    adc f:SprB3                 ; step * 5
    sta f:SprB3
    txa
    clc
    adc f:SprB3                 ; + the byte
    sta f:SprB3
    asl a
    clc
    adc f:SprB3                 ; * 3
    asl a                       ; * 6: the record
    tax
    lda f:SprHudDest,x
    sta f:SprB0                 ; offset A
    lda f:SprHudDest+3,x
    sta f:SprCnt                ; offset B
    sep #$20
.a8
    lda f:SprHudDest+2,x
    sta f:SprB1                 ; keep A
    lda f:SprHudDest+5,x
    sta f:SprM1                 ; keep B
    lda <zTemp02
    sta f:SprB2                 ; part A
    lda <zTemp03
    sta f:SprM2                 ; part B
    rep #$20
.a16
    jsr SprRmw16                ; SprB0 offset, SprB1 keep, SprB2 part: (byte & keep) | part
    lda f:SprCnt
    sta f:SprB0
    sep #$20
.a8
    lda f:SprM1
    sta f:SprB1
    lda f:SprM2
    sta f:SprB2
    rep #$20
.a16
    jsr SprRmw16
    SPR_LEAVE

; @original BlendStageTileRows 024E:584 (its five-byte loop: the glyph bytes of one HUD step)
; WHAT IT DOES: SprHudRow for glyph bytes 0-4 of HUD step A, with the parts BlendStageTileRows put in SprHv (part A, part B of byte 0, then byte 1 ...).
; HOW: by halves: the five part-A writes, then the five part-B writes. In SprHudDest every part-A offset of a step lies in one slot and every part-B offset
; in one slot (the same slot on an even step, the next cell on an odd one), and no step has an offset in both halves (checked over all 11 steps), so the
; order of the ten writes does not change a byte; each half's slot is made ready (bound, dirty: SprPrep16) once. A refused slot writes nothing of its half.
; Entry: A the step (0-10; past 10 nothing), SprHv the ten parts. Exit: A changed; X, Y, zTemp kept.
SprHudStep:
.a8
.i8
    SPR_ENTER
    and #$00FF
    cmp #11
    bcc :+
    jmp SprLeave16
:   sta f:SprB3
    asl a
    asl a
    asl a
    asl a                       ; * 16
    sec
    sbc f:SprB3                 ; * 15
    asl a                       ; * 30: the step's first record (5 records of 6 bytes)
    sta f:SprHRec               ; half A: records + 0; half B: + 3
    lda #0
    sta f:SprHIdx               ; the half: 0 = A, 1 = B
@half:
    lda f:SprHRec
    clc
    adc f:SprHIdx
    adc f:SprHIdx
    adc f:SprHIdx               ; + 3 for half B
    sta f:SprHEnd               ; this half's first record offset
    tax
    lda f:SprHudDest,x
    asl a
    xba
    and #$00FF                  ; the half's slot = offset >> 7
    jsr SprPrep16               ; bound and dirty; C set: not a slot of the profile
    bcs @nexthalf
    lda f:SprHEnd
    tax                         ; X = the record
    lda f:SprHIdx
    tay                         ; Y = the part's index in SprHv (byte * 2 + half)
    sep #$20
.a8
@b:
    phx
    tyx
    lda f:SprHv,x               ; the part
    plx
    pha
    lda f:SprHudDest+2,x        ; the keep mask
    pha
    phx                         ; stack: 1-2 the record, 3 the keep mask, 4 the part
    rep #$20
.a16
    lda f:SprHudDest,x
    tax                         ; the store offset
    sep #$20
.a8
    lda f:OBJDYN,x
    and 3,s
    ora 4,s
    sta f:OBJDYN,x
    plx
    pla
    pla
    rep #$20
.a16
    txa
    clc
    adc #6                      ; the next byte's record
    tax
    sep #$20
.a8
    iny
    iny
    cpy #10
    bcc @b
    rep #$20
.a16
@nexthalf:
    lda f:SprHIdx
    inc a
    sta f:SprHIdx
    cmp #2
    bcs :+
    jmp @half
:   SPR_LEAVE

; @original StepStageFrame 6B:8B6D (asm/rondo/object/stage_frame.s): SetHealthBarAddress 6B:8C43, then AndVramData X=$FF Y=$F0 (a level lost) or OrVramData X=$00 Y=$0F (a level gained)
; WHAT IT DOES: The health bar's level A (1-$5C) lit (left byte, plane 0 row, |= $0F) or cleared (&= $F0). Level 0: nothing.
; Entry: A the level. Exit: A changed; X, Y kept.
SprHealthSet:
.a8
.i8
    SPR_ENTER
    ldx #$FF                    ; and mask
    ldy #$0F                    ; or mask
    bra SprHealthOp16
SprHealthClear:
.a8
.i8
    SPR_ENTER
    ldx #$F0
    ldy #$00
SprHealthOp16:
.a16
.i16
    and #$00FF
    beq @out
    cmp #$5D
    bcs @out
    pha
    txa
    sta f:SprB1
    tya
    sta f:SprB2
    pla
    asl a
    tax
    lda f:SprHealthOfs,x
    sta f:SprB0
    jsr SprRmw16
@out:
    SPR_LEAVE

; @original GaugeStepUp / GaugeStep 6B:8CB7 / 6B:8C8B (asm/rondo/object/stage_gauge.s): SetGaugeAddress 6B:8CC4, then OrVramData X=$F0 Y=$00 (up) or AndVramData X=$0F Y=$FF (down)
; WHAT IT DOES: The boss gauge's value A (1-$5E) lit (right byte, plane 0 row, |= $F0) or cleared (&= $0F). Value 0: nothing.
; Entry: A the value. Exit: A changed; X, Y kept.
SprGaugeSet:
.a8
.i8
    SPR_ENTER
    ldx #$FF
    ldy #$F0
    bra SprGaugeOp16
SprGaugeClear:
.a8
.i8
    SPR_ENTER
    ldx #$0F
    ldy #$00
SprGaugeOp16:
.a16
.i16
    and #$00FF
    beq @out
    cmp #$5F
    bcs @out
    pha
    txa
    sta f:SprB1
    tya
    sta f:SprB2
    pla
    asl a
    tax
    lda f:SprGaugeOfs,x
    sta f:SprB0
    jsr SprRmw16
@out:
    SPR_LEAVE

; @original MaskVramRowsRandom 024F:0B1 (asm/rondo/system/stage_vram_mask.s) with MaskStageRowCopy 024F:113 / MaskStageRow 024F:12E (stage_mask.s), run by StepStageEndingFade 024E:866
; WHAT IT DOES: One column of the stage/ending fade on the cell of slot A, rows X (the original's SpritesLeft, 1-$10): X >= $10 clears the cell; else X-1 rows are taken from the row
; below ANDed with (zRandom2 >> 1 | $80) | zRandom2, then X rows ANDed in place with zRandom2 | zRandom3. The cell's bytes are the original's mask-buffer bytes by the build's table
; (SprFadeWordOps, 4 lane words of 16 bits a row): row r covers the buffer bytes StageMaskOffsets[k] + 2r.
; Entry: A the slot, X the row count. Exit: A changed; X, Y kept.
SprFadeCell:
.assert .bankbyte(SprFadeWordOps) = .bankbyte(SprFadeCell), error, "SprFadeWordOps must share SprFadeCell's bank (absolute,Y loads under DB = PB)"
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0
    txa
    sta f:SprRows
    lda f:SprB0
    jsr SprPrep16               ; (SprBase = X = the slot's store offset)
    LBCS SprLeave16
    lda f:SprRows
    cmp #$10
    bcc @rows
    ldy #0                      ; the cell cleared
    lda #0
@clr:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @clr
    SPR_LEAVE
@rows:
    sep #$20
.a8
    lda <zRandom2
    sec
    ror a
    ora <zRandom2
    sta f:SprM1                 ; the copy rows' mask
    lda <zRandom2
    ora <zRandom3
    sta f:SprM2                 ; the in-place rows' mask
    rep #$20
.a16
.i16                            ; the assembler last saw SPR_LEAVE's .i8 above (the clear path); the index registers are 16 bits here
    lda f:SprM1
    and #$00FF
    sta f:SprB0
    xba
    ora f:SprB0
    sta f:SprB2                 ; the copy rows' mask in both bytes of a word (the lane words are 16 bits)
    lda f:SprM2
    and #$00FF
    sta f:SprB0
    xba
    ora f:SprB0
    sta f:SprB3                 ; the in-place rows' mask, both bytes
    phb
    phk
    plb                         ; the table is in this segment's bank: the indexed loads below are absolute,Y
    lda f:SprRows
    dec a
    beq @inplace                ; one row: no copy pass
    asl a
    asl a
    asl a
    asl a                       ; (rows - 1) rows x 4 lane words x 4 bytes (destination, source) of SprFadeWordOps, walked in order
    sta f:SprCnt
    ldy #0
@c:
    lda SprFadeWordOps+2,y      ; the source word's offset in the cell
    clc
    adc f:SprBase
    tax
    lda f:OBJDYN,x
    and f:SprB2
    pha
    lda SprFadeWordOps,y        ; the destination word's
    clc
    adc f:SprBase
    tax
    pla
    sta f:OBJDYN,x
    iny
    iny
    iny
    iny
    tya
    cmp f:SprCnt
    bcc @c
@inplace:
    lda f:SprRows
    asl a
    asl a
    asl a
    asl a
    sta f:SprCnt                ; rows x 4 lane words x 4 bytes
    ldy #0
@i:
    lda SprFadeWordOps,y
    clc
    adc f:SprBase
    tax
    lda f:OBJDYN,x
    and f:SprB3
    sta f:OBJDYN,x
    iny
    iny
    iny
    iny
    tya
    cmp f:SprCnt
    bcc @i
    plb
    SPR_LEAVE

; ---- cell-level writes ----------------------------------------------------------------------------------------------------------------------------------------------
; WHAT IT DOES: Zeroes the cell of slot A (the scene text's TextStart clear, ClearCells). Entry: A the slot. Exit: A changed; X, Y kept.
SprClearCell:
.a8
.i8
    SPR_ENTER
    and #$00FF
    jsr SprPrep16
    LBCS SprLeave16
    ldy #0
    lda #0
@z:
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @z
    SPR_LEAVE

; WHAT IT DOES: Stores 128 bytes (the SNES cell image, top two tiles then bottom two) from the far pointer zTemp00-02 into the cell of slot A (the text's five pattern rows; Maria's letter reveal).
; Entry: A the slot, zTemp00-02 the image's far address. Exit: A changed; X, Y, zTemp00-02 kept.
SprStoreCell:
.a8
.i8
    SPR_ENTER
    and #$00FF
    jsr SprPrep16
    LBCS SprLeave16
    ldy #0
@c:
    lda [<zTemp00],y
    sta f:OBJDYN,x
    inx
    inx
    iny
    iny
    cpy #128
    bcc @c
    SPR_LEAVE

; WHAT IT DOES: ORs 64 bytes (planes 0 and 1 of the four tiles: byte t * 16 + row * 2 + plane) from the far pointer zTemp00-02 into the cell of slot A (Scene58TextDrawGlyph's four ORed quarters).
; Entry: A the slot, zTemp00-02 the glyph image's far address. Exit: A changed; X, Y, zTemp00-02 kept.
SprOrCell:
.a8
.i8
    SPR_ENTER
    and #$00FF
    jsr SprPrep16
    LBCS SprLeave16
    ldy #0
    sep #$20
.a8
@t:
    lda [<zTemp00],y
    ora f:OBJDYN,x
    sta f:OBJDYN,x
    inx
    iny
    tya
    and #$0F
    bne @t
    rep #$20
.a16
    txa
    clc
    adc #16                     ; the next tile: 32 bytes on from the last tile's start
    tax
    sep #$20
.a8
    cpy #64
    bcc @t
    rep #$20
.a16
    SPR_LEAVE

; @original Scene58TextDrawGlyph 267C:0E6 / Scene5ATextDrawGlyph 2703:7F8
; WHAT IT DOES: SprOrCell with the glyph's image: glyph image number zTemp00-01 (the build's: SprTextGlyphNo holds it per line and code), image SprGlyphImg + number * 64
; (a 24-bit address).
; Entry: A the slot, zTemp00-01 the glyph number. Exit: A changed; X, Y kept; zTemp00-02 changed (they become the far pointer).
SprOrGlyph:
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0                 ; the slot
    lda <zTemp00
    sta f:SprB1                 ; the glyph number
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a                       ; (number * 64) & $FFFF
    clc
    adc #.loword(SprGlyphImg)
    sta <zTemp00
    sep #$20
.a8
    lda #0
    rol a                       ; the carry of that add
    sta f:SprB2
    lda f:SprB1+1
    lsr a
    lsr a                       ; number >> 10: the bank part of number * 64
    clc
    adc f:SprB2
    clc
    adc #^SprGlyphImg
    sta <zTemp02
    rep #$20
.a16
    lda f:SprB0
    sep #$30
.a8
.i8
    jsr SprOrCell
    rep #$30
.a16
.i16
    SPR_LEAVE

; ---- the scene text (scene $58: Y/A 0, scene $5A: 1; story world 6/7's obj_ profiles select this file's profiles 48/49: slot = line place * 16 + glyph column) ----

; @original Scene58TextStart 267B:7C7 / Scene5ATextStart 2703:6D9 (their $400 zero words at the line place: 16 cells)
; WHAT IT DOES: Clears the sixteen cells of line place A (0-5, the object's OBJ_START_ARG): slots A * 16 .. A * 16 + 15.
; Entry: A the line place. Exit: A changed; X, Y kept.
SprTextClear:
.a8
.i8
    phx
    phy
    asl a
    asl a
    asl a
    asl a
    sta f:SprM1
    ldy #16
@c:
    lda f:SprM1
    jsr SprClearCell
    lda f:SprM1
    inc a
    sta f:SprM1
    dey
    bne @c
    ply
    plx
    rts

; @original Scene58TextWrite 267C:059 + Scene58TextNextGlyph's Scene58TextDrawGlyph 267C:0E6 (and the $5A copies 2703:76B, 2703:7F8)
; WHAT IT DOES: Draws the glyph of the object's line (OBJ_WORK_D) and code (OBJ_WORK_G) into its cell (line place OBJ_START_ARG, column OBJ_WORK_G): the build made the
; glyph image of the line's Shift-JIS pair from the card's font (ex_getfnt, _DH 0) and of a code $E0 from the overlay's blank glyph, and drew it as DrawGlyph does
; (plane 0 the glyph, plane 1 its shadow one row down and one pixel right): SprTextGlyphNo by SprTextLineOfs[scene * 80 + line] + code, ORed into the cleared cell.
; Entry: A the scene (0 $58, 1 $5A), X the object. Exit: A changed; X, Y kept; zTemp00-02 changed.
SprTextGlyph:
.a8
.i8
    phx
    phy
    sta f:SprR                  ; the scene
    lda OBJ_WORK_G,x
    sta f:SprM2                 ; the code's column
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:SprM2
    sta f:SprM1                 ; the slot
    lda OBJ_WORK_D,x
    rep #$30
.a16
.i16
    and #$00FF
    sta f:SprCnt
    lda f:SprR
    and #$00FF
    beq :+
    lda #TEXT_LINES             ; scene $5A: its lines after $58's
:   clc
    adc f:SprCnt
    asl a
    tax
    lda f:SprTextLineOfs,x
    cmp #$FFFF
    beq @none
    sta f:SprCnt
    lda f:SprM2
    and #$00FF
    clc
    adc f:SprCnt
    asl a
    tax
    lda f:SprTextGlyphNo,x
    sta <zTemp00
    sep #$30
.a8
.i8
    lda f:SprM1
    jsr SprOrGlyph
    ply
    plx
    rts
@none:
    sep #$30
.a8
.i8
    ply
    plx
    rts
TEXT_LINES = 80                 ; lines per scene in SprTextLineOfs (sprites.py TEXT_LINES)

; @original Scene58TextPatterns 267C:01D / Scene5ATextPatterns 2703:72F: the overlay's pattern (bank at $A000, $B000 + code * $80) to the glyph's place
; WHAT IT DOES: Stores the pattern cell of code Y (0-$1F, the build's SNES cell of the original's 64 words) into the object's cell (line place OBJ_START_ARG, column
; OBJ_WORK_G). Entry: A the scene (0 $58, 1 $5A), X the object, Y the code. Exit: A changed; X, Y kept; zTemp00-02 changed.
SprTextPattern:
.a8
.i8
    phx
    phy
    pha
    lda OBJ_START_ARG,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc OBJ_WORK_G,x
    sta f:SprM1                 ; the slot
    tya
    and #$1F
    sta f:SprM2                 ; the code
    pla
    rep #$30
.a16
.i16
    and #$0001
    xba
    lsr a
    lsr a
    lsr a                       ; scene * 32 cells * 128 bytes = scene << 12
    sta f:SprCnt
    lda f:SprM2
    and #$00FF
    xba
    lsr a                       ; code * 128
    clc
    adc f:SprCnt
    clc
    adc #.loword(SprPatImg)
    sta <zTemp00
    sep #$20
.a8
    lda #^SprPatImg
    adc #0
    sta <zTemp02
    sep #$30
.a8
.i8
    lda f:SprM1
    jsr SprStoreCell
    ply
    plx
    rts

; @original Scene58LoadPatterns 267B:389 (and the $5A overlay's copy): five rows of $80 bytes to $7000 on = line place 0, cells 0-4
; WHAT IT DOES: Stores the scene's five pattern rows (the build's cells of $B980 $B380 $B200 $B680 $B180 of the bank at $A000) into slots 0-4.
; Entry: A the scene (0 $58, 1 $5A). Exit: A changed; X, Y kept; zTemp00-02 changed.
SprTextRows:
.a8
.i8
    phx
    phy
    and #$01
    beq :+
    lda #5
:   sta f:SprM2                 ; the scene's first row cell (5 a scene)
    lda #0
    sta f:SprM1                 ; the slot
@r:
    rep #$20
.a16
    lda f:SprM2
    and #$00FF
    xba
    lsr a                       ; * 128
    clc
    adc #.loword(SprTextRowImg)
    sta <zTemp00
    sep #$20
.a8
    lda #^SprTextRowImg
    adc #0
    sta <zTemp02
    lda f:SprM1
    jsr SprStoreCell
    lda f:SprM2
    inc a
    sta f:SprM2
    lda f:SprM1
    inc a
    sta f:SprM1
    cmp #5
    bcc @r
    ply
    plx
    rts

; ---- the continue screen's letters (cells $1B8 + n: the stage profile's slots SprLetterSlot[n], the HUD group's) ----

; @original ClearVramRows 004D:4C8 (ContinueBegin: eight rows of $40 words from $6E00 = the eight letters' cells)
; WHAT IT DOES: Clears A cells from VRAM word Y:X (the original's place): each cell $1B8-$1BF among them is its letter's slot, cleared; other cells are none of the
; screen's (the original clears only the letters' $6E00 rows). Entry: A the rows (cells), X the place's low byte, Y its high byte. Exit: A changed; X, Y kept.
SprLetterClear:
.a8
.i8
    phx
    phy
    sta f:SprM2
    tya
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; the cell (Y:X) >> 6: high byte Y >> 6
    sta f:SprM1
    tya
    asl a
    asl a
    sta f:SprCnt                ; low byte (Y << 2) & $FF | X >> 6
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    ora f:SprCnt
    sta f:SprCnt                ; the cell's low byte (cells $1B8-$1BF: high byte 1)
@c:
    lda f:SprM1
    cmp #$01
    bne @next                   ; cells $1B8-$1BF: high byte 1
    lda f:SprCnt
    sec
    sbc #$B8
    cmp #8
    bcs @next
    tax
    lda f:SprLetterSlot,x
    jsr SprClearCell
@next:
    lda f:SprCnt
    inc a
    sta f:SprCnt
    bne :+
    lda f:SprM1
    inc a
    sta f:SprM1
:   lda f:SprM2
    dec a
    sta f:SprM2
    bne @c
    ply
    plx
    rts

; @original WriteLetterColumn 004D:0F2 x 4 (RichterLetterStep 004D:0A9: columns $0F $1F $2F $3F less the step = pixel row 15 - step of the four planes)
; WHAT IT DOES: Copies pixel row A of Richter's letter X (SprLetterImg + X * 128, the build's cell of 78:B754 + X * $80) into the letter's slot.
; Entry: A the row (0-15), X the letter (0-7). Exit: A changed; X, Y kept; zTemp00-02 changed.
SprLetterRow:
.a8
.i8
    phx
    phy
    sta f:SprM2
    jsr SprLetterPtr            ; zTemp00-02 = SprLetterImg + X * 128
    lda f:SprM2
    pha
    lda f:SprLetterSlot,x
    plx
    jsr SprCopyRow4
    ply
    plx
    rts

; @original ContinueWaitMaria 004D:187 (RUN: each of Maria's letters written whole) / the pattern a letter starts from
; WHAT IT DOES: Stores letter A's whole cell (A 0-7 Richter's, 8-15 Maria's: SprLetterImg + A * 128) into the slot of letter X.
; Entry: A the image (0-15), X the letter (0-7). Exit: A changed; X, Y kept; zTemp00-02 changed.
SprLetterStore:
.a8
.i8
    phx
    phy
    phx
    tax
    jsr SprLetterPtr
    plx
    lda f:SprLetterSlot,x
    jsr SprStoreCell
    ply
    plx
    rts

; zTemp00-02 := SprLetterImg + X * 128 (X 0-15). A changed.
SprLetterPtr:
.a8
.i8
    rep #$20
.a16
    txa
    and #$00FF
    xba
    lsr a
    clc
    adc #.loword(SprLetterImg)
    sta <zTemp00
    sep #$20
.a8
    lda #^SprLetterImg
    adc #0
    sta <zTemp02
    rts

; @original MariaLetterReveal 004D:208's last part (the letter's planes written to its VRAM): the turned letter, in the cell's own byte order in StageMaskBuffer
; (continue_screen.s's StretchLetterPlanes / TurnLetterPlanes work on it through SprLetterBufOff), stored into the slot of letter X.
; Entry: X the letter. Exit: A changed; X, Y kept; zTemp00-02 changed.
SprLetterTurnStore:
.a8
.i8
    lda #<StageMaskBuffer
    sta <zTemp00
    lda #>StageMaskBuffer
    sta <zTemp01
    lda #$00
    sta <zTemp02
    lda f:SprLetterSlot,x
    jmp SprStoreCell

; @original WriteLetterColumn 004D:0F2 (asm/rondo/menu/continue_screen.s): one word of each plane, row 15 - step
; WHAT IT DOES: Copies pixel row X (0-15) of all four planes (8 bytes: left and right byte of each plane's word) from the 128-byte cell image at the far pointer zTemp00-02 into the cell of slot A.
; Entry: A the slot, X the row, zTemp00-02 the image's far address. Exit: A changed; X, Y kept.
SprCopyRow4:
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0
    txa
    sta f:SprB2
    lda f:SprB0
    jsr SprPrep16               ; (SprBase = X = the slot's store offset)
    LBCS SprLeave16
    lda f:SprB2
    asl a
    asl a
    sta f:SprB2
    lda #0
    sta f:SprB3
@l:
    lda f:SprB2
    clc
    adc f:SprB3
    tax
    sep #$20
.a8
    lda f:SprRowOff,x
    rep #$20
.a16
    and #$00FF
    tay                         ; the byte's offset in the cell
    clc
    adc f:SprBase
    tax
    sep #$20
.a8
    lda [<zTemp00],y            ; the image's left byte
    sta f:OBJDYN,x
    tya
    clc
    adc #32
    tay
    lda [<zTemp00],y            ; the right byte
    sta f:OBJDYN+32,x
    rep #$20
.a16
    lda f:SprB3
    inc a
    sta f:SprB3
    cmp #4
    bcc @l
    SPR_LEAVE

; @original MariaItem4CopyTiles 6D:B6FA (snes/game/maria_item4.s) with MariaCopyVramWord 01DF:728: four words $10 apart (one pixel row, the four planes) copied from cell $6F00 / $6F40
; to $6C00 / $6C40
; WHAT IT DOES: Copies pixel row X (0-15) of all four planes (8 bytes: left and right byte of each plane) from the cell of slot Y into the cell of slot A (both bound first).
; The build's SprMariaSrc / SprMariaDst name the slots by the frame's half (frame >> 4); the row is frame & 15.
; Entry: A the destination slot, X the row, Y the source slot. Exit: A changed; X, Y kept.
SprCopyRowSlot:
.a8
.i8
    SPR_ENTER
    and #$00FF
    sta f:SprB0                 ; the destination
    txa
    asl a
    asl a
    sta f:SprB2                 ; row * 4: SprRowOff's index
    tya
    and #$00FF
    jsr SprPrep16               ; the source bound (X = its store offset)
    LBCS SprLeave16
    txa
    sta f:SprB1                 ; the source's store offset
    lda f:SprB0
    jsr SprPrep16               ; the destination bound and dirty (SprBase = its store offset)
    LBCS SprLeave16
    lda #0
    sta f:SprB3
@l:
    lda f:SprB2
    clc
    adc f:SprB3
    tax
    sep #$20
.a8
    lda f:SprRowOff,x
    rep #$20
.a16
    and #$00FF
    sta f:SprCnt                ; the byte's offset in a cell
    clc
    adc f:SprB1
    tax
    sep #$20
.a8
    lda f:OBJDYN,x              ; the source's left byte
    xba
    lda f:OBJDYN+32,x           ; and its right byte
    rep #$20
.a16
    pha
    lda f:SprCnt
    clc
    adc f:SprBase
    tax
    pla
    sep #$20
.a8
    sta f:OBJDYN+32,x
    xba
    sta f:OBJDYN,x
    rep #$20
.a16
    lda f:SprB3
    inc a
    sta f:SprB3
    cmp #4
    bcc @l
    SPR_LEAVE

; @original ClearStageBitRowsFour 024F:2D9 (StageVecClearBitRows 6B:8009; ClearStageBitRows 024F:2DF four times) as Richter's and Maria's death sweep call it
; (RichterDeathPointRow 6E:C100 / MariaStagePointRow 6E:C456: zTemp08-09 = $6080 + $40 j, j = 0-5, the player's cells $182-$187; measure_addresses.md 1.5)
; WHAT IT DOES: Four steps of zTemp0F: each clears pixel column (zTemp0F & $F) of pixel row (zTemp0F >> 4), all four planes, of point j's cell, then zTemp0F += $23.
; The original's word address is zTemp08-09 + (zTemp0F >> 4), then +$10 three times, on the low byte only: with the cell-aligned points ($80 $C0 $00 $40 ... low bytes)
; the largest sum is $C0 + $0F + $30 = $FF, so the four words are the four planes of row zTemp0F >> 4 of the point's cell (SprAnd4Col; the masks StageClearBitLo/Hi,
; whose two 16-byte reads at $9327 and $932F overlap, are the build's SprMaskR16 / SprMaskL16 read from the disc the same way).
; Which cell: the point j is not taken from zTemp08-09 (that would decode a PC Engine address at run time): both callers enter with X = the points left (6 down to 1,
; their loop count, which the original's routine keeps), so j = 6 - X and the slot is the build's SprDeathSlot[j]. X outside 1-6: no cell is changed.
; Entry: X the points left (1-6), zTemp0F the entry. Exit: A the new zTemp0F, Y the last step's column index, C and V from the last add; X kept (the original's).
; zTemp0A changed (0), zTemp0E the slot (the original leaves its own values there: no caller reads them).
SprDeathRows4:
.a8
.i8
    phx
    txa
    eor #$FF
    sec
    adc #$06                    ; 6 - X
    cmp #$06
    bcs @none
    tax
    lda f:SprDeathSlot,x
    bra @slot
@none:
    lda #$FF                    ; no slot: SprAnd4Col changes nothing
@slot:
    sta <zTemp0E
    lda #$04
    sta <zTemp0A
@s:
    lda <zTemp0F
    and #$0F
    tay                         ; the column index
    lda <zTemp0F
    lsr a
    lsr a
    lsr a
    lsr a
    tax                         ; the row
    lda <zTemp0E
    jsr SprAnd4Col
    lda <zTemp0F
    clc
    adc #$23
    sta <zTemp0F
    dec <zTemp0A
    bne @s
    plx
    lda <zTemp0F
    rts
