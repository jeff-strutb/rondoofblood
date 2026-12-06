; obj_cells: what is in video memory for the sprites: the profile of a load (sprite sets, cell tables, pinned tables), the pattern directory the VRAM lists rewrite
; (ObjLoadList), the resident cells. The cache's ring and its loads are in obj_sprites.s (ObjCellAlloc, ObjQueueLoads); the formats are in obj_NOTES.txt and
; tools/snes/engine/obj_build.py. SA-1 code in the game's conventions: `CALL`, entry D = $3000, M = 1, X = 1, exit M = 1, X = 1. The direct page bytes $00-$05 the
; routines use are saved and restored (callers may hold zTemp values).

.p816
.include "state.inc"
.include "obj_defs.inc"
.include "bg_load.inc"

.export ObjStageLoad, ObjStageEnsure, ObjSceneLoad, ObjSelectProfile, ObjLoadList, ObjOldCardLoad

.import ObjProfiles, ObjStageProfile, ObjSceneProfile, ObjOldCardProfile

.segment "CODE"
.a8
.i8

; WHAT IT DOES: The sprite side of a stage's load: picks the profile of the loaded stage and character (BgRoom's BgrStage, BgrCharacter), sets it up (ObjSelectProfile).
; Called by bg_load at the end of BgLoadRoom, with the screen still off. Entry: BgRoom valid. Exit: A, X, Y changed.
ObjStageLoad:
.a8
.i8
    lda f:BgRoom+BgrStage
    sta f:OV_TMP0
    lsr a
    lsr a
    and #$20
    sta f:OV_TMP1
    lda f:OV_TMP0
    and #$1F
    ora f:OV_TMP1               ; slot: (stage & $1F) | (stage >> 2 & $20): main stages $00-$10 in 0-$1F, second routes in $20-$3F (obj_build.py)
    asl a
    ora f:BgRoom+BgrCharacter   ; * 2 + character
    and #$7F
    tax
    lda f:ObjStageProfile,x
    jmp ObjSelectProfile

; WHAT IT DOES: The stage's profile put back only when another load (a scene's, ObjSceneLoad) replaced it: when it is still the one in use, nothing changes, so the
; pattern directory keeps what the lists run since the stage's load left in it (ObjLoadList). Called by bg_load's BgEnsureRoom when the room is the loaded one.
; Entry: BgRoom valid. Exit: A, X, Y changed.
ObjStageEnsure:
.a8
.i8
    lda f:BgRoom+BgrStage
    sta f:OV_TMP0
    lsr a
    lsr a
    and #$20
    sta f:OV_TMP1
    lda f:OV_TMP0
    and #$1F
    ora f:OV_TMP1               ; the slot, as ObjStageLoad
    asl a
    ora f:BgRoom+BgrCharacter
    and #$7F
    tax
    lda f:ObjStageProfile,x
    cmp f:OV_PROF
    bne @other
    rts
@other:
    jmp ObjSelectProfile

; WHAT IT DOES: The sprite side of another scene's load (title, story scenes, ending, the mid-play scene $5E of stage $0C): the profile the scene's own load makes.
; Entry: A = the scene number (0-94). Exit: A, X, Y changed.
ObjSceneLoad:
.a8
.i8
    sta f:OV_TMP0
    cmp #$5E
    bne @plain
    lda f:BgRoom+BgrStage
    cmp #$0C
    bne @plain
    lda #95                     ; scene $5E in mid-play of stage $0C
    sta f:OV_TMP0
@plain:
    lda f:OV_TMP0
    cmp #96
    bcc @ok
    lda #$FF
    bra @sel
@ok:
    tax
    lda f:ObjSceneProfile,x
@sel:
    jmp ObjSelectProfile

; WHAT IT DOES: The sprite side of the old System Card mini-game's loads (its own sprite tables, tools/snes/engine/obj_build.py): the profile of its title screen (A = 0) or its player
; screen (A = 1). The mini-game never runs on the SNES (menu_title.s's OldCardMain returns at once); the profile is here for a caller that does run it. Exit: A, X, Y changed.
ObjOldCardLoad:
.a8
.i8
    and #$01
    tax
    lda f:ObjOldCardProfile,x
    jmp ObjSelectProfile

; WHAT IT DOES: Makes profile A (or none, $FF) the one in use: the sets' far addresses, the cell table, the pattern directory from the profile's initial pairs, an empty
; cache, the pinned tables loaded into VRAM (display off only), the OAM shadow hidden.
; Entry: A = the profile ($FF none). Exit: A, X, Y changed.
ObjSelectProfile:
.a8
.i8
    rep #$30
.a16
.i16
    OBJ_AGEN_BUMP               ; a new cache and directory: every load-ahead memo void, and cleared (BW-RAM is not cleared at power on)
    pha
    phx
    lda #0
    ldx #2 * 87
@akey:
    sta f:OV_AKEY,x
    dex
    dex
    bpl @akey
    plx
    pla
    and #$00FF
    sta f:OV_TMP0
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    ; defaults: no pins, a 128-slot ring over the two tables at $6000
    lda #0
    sta f:OV_NPIN
    sta f:OV_RINGPOS
    sta f:OV_OAMPREV
    sta f:OV_NDRAW
    sta f:OV_NLOADQ
    lda #128
    sta f:OV_RINGN
    lda #$6000
    sta f:OV_BASEW
    sep #$20
.a8
    lda #2
    sta f:OV_TABLES
    lda #1
    sta f:OV_PAIRH
    lda #0
    sta f:OV_NLISTS
    lda f:OV_TMP0
    sta f:OV_PROF
    rep #$20
.a16
    lda #0
    sta f:OV_PININ
    sta f:OV_PININ+2
    sta f:OV_CELLSP
    sta f:OV_CELLSP+2
    sta f:OV_LISTSP
    sta f:OV_LISTSP+2
    sta f:OV_PINLOAD
    sta f:OV_PINLOAD+2
    sta f:OV_PSETSP
    sta f:OV_PSETSP+2
    sta f:OV_RES
    ldx #0
@clrset:
    sta f:OV_SETS,x
    inx
    inx
    cpx #28
    bcc @clrset
    ldx #0
@cd:
    sta f:OD_DIR,x
    inx
    inx
    cpx #1024
    bcc @cd
    ldx #0
@co:
    sta f:OD_OWNER,x
    inx
    inx
    cpx #256
    bcc @co
    ldx #0
@cs:
    sta f:OD_STAMP,x
    inx
    inx
    cpx #128
    bcc @cs
    lda #$FFFF
    ldx #0
@cf:
    sta f:OD_SLOT,x
    inx
    inx
    cpx #2048
    bcc @cf
    sep #$30
.a8
.i8
    CALL Obj2DynReset           ; obj2_: no dynamic cell, nothing pending
    rep #$30
.a16
.i16
    ; the OAM shadow hidden: every entry's Y = $E0, X and tile 0, the high table cleared
    ldx #0
@oy:
    lda #$E000
    sta f:EngOam,x
    lda #0
    sta f:EngOam+2,x
    inx
    inx
    inx
    inx
    cpx #512
    bcc @oy
    lda #0
    ldx #0
@oh:
    sta f:EngOam+512,x
    inx
    inx
    cpx #32
    bcc @oh
    lda #$FFFF
    ldx #14
@ps:
    sta f:ObjPalSlot,x          ; no original palette has an OBJ palette yet
    dex
    dex
    bpl @ps
    lda #0
    sta f:ObjPalPending
    sta f:ObjPalOver
    lda f:OV_TMP0
    cmp #$00FF
    bne @have
    jmp @done                   ; no profile for this load
@have:
    sta f:OV_TMP1
    asl a
    clc
    adc f:OV_TMP1               ; * 3
    tax
    lda f:ObjProfiles,x
    sta <$00
    sta f:OV_PHPTR
    sep #$20
.a8
    lda f:ObjProfiles+2,x
    sta <$02
    sta f:OV_PHPTR+2
    rep #$20
.a16
    ; the sprite sets' far addresses: 27 bytes
    ldy #PH_SETS
    ldx #0
@sets:
    lda [$00],y
    sta f:OV_SETS,x
    iny
    iny
    inx
    inx
    cpx #26
    bcc @sets
    sep #$20
.a8
    lda [$00],y
    sta f:OV_SETS+26
    rep #$20
.a16
    ldy #PH_CELLS
    ldx #OV_CELLSP-ENG_OBJ
    jsr ObjCopy3
    ldy #PH_LISTS
    ldx #OV_LISTSP-ENG_OBJ
    jsr ObjCopy3
    ldy #PH_PININFO
    ldx #OV_PININ-ENG_OBJ
    jsr ObjCopy3
    ldy #PH_PINLOAD
    ldx #OV_PINLOAD-ENG_OBJ
    jsr ObjCopy3
    ldy #PH_PSETS
    ldx #OV_PSETSP-ENG_OBJ
    jsr ObjCopy3
    ldy #PH_RES
    lda [$00],y
    and #$00FF
    sta f:OV_RES
    ldy #PH_NLISTS
    lda [$00],y                 ; NLISTS | NPIN << 8
    sep #$20
.a8
    sta f:OV_NLISTS
    rep #$20
.a16
    xba
    and #$00FF
    sta f:OV_NPIN
    ldy #PH_TABLES
    lda [$00],y                 ; TABLES | RING << 8
    sep #$20
.a8
    sta f:OV_TABLES
    rep #$20
.a16
    xba
    and #$00FF
    sta f:OV_RINGN
    lda f:OV_TABLES
    and #$00FF
    cmp #4
    bne @base
    lda #$4000
    sta f:OV_BASEW
@base:
    ; the directory from the initial pairs
    ldy #PH_INIT
    jsr ObjFar3At               ; $03.. = the pairs' far address
    ldy #0
@pair:
    lda [$03],y
    cmp #$FFFF
    beq @pdone
    asl a
    tax
    iny
    iny
    lda [$03],y
    sta f:OD_DIR,x
    iny
    iny
    bra @pair
@pdone:
    lda f:OV_RES
    and #$00FF
    beq @nores
    jsr ObjResidentLoad         ; obj2_: every cell of the profile into its own ring slot, the screen off
@nores:
    ; the pinned tables, with the screen off: their records straight to the bulk queue
    lda f:OV_NPIN
    LBEQ @done
    lda f:EngBlankAck
    and #$00FF
    bne @pins
    ; the screen is on: the pinned cells cannot be loaded; they go through the ring (a 128-slot ring over the first two tables)
    lda #0
    sta f:OV_NPIN
    lda #128
    sta f:OV_RINGN
    jmp @done
@pins:
    lda f:OV_PINLOAD
    sta <$03
    sep #$20
.a8
    lda f:OV_PINLOAD+2
    sta <$05
    rep #$20
.a16
    lda [$03]
    and #$00FF
    sta f:OV_TMP1               ; records
    lda #ENG_UNITS_OFF
    sta f:EngBudget             ; a bulk load has no blank budget (ENGINE.md section 1)
    ldy #1
@rec:
    lda [$03],y
    sta f:EngVqArg              ; VMADD
    iny
    iny
    lda [$03],y
    sta f:EngVqArg+2            ; the source's low word
    iny
    iny
    lda [$03],y
    sta f:EngVqArg+4            ; the bank (and the length's low byte, written again below)
    iny
    lda [$03],y
    sta f:EngVqArg+5            ; the length
    iny
    iny
    tya
    sta f:OV_TMP0
    sep #$30
.a8
.i8
    ldx #VQ_BULK
    CALL VqAdd
    rep #$30
.a16
.i16
    lda f:OV_TMP0
    tay
    lda f:OV_TMP1
    dec a
    sta f:OV_TMP1
    bne @rec
    sep #$30
.a8
.i8
    CALL BulkSubmit
    rep #$30
.a16
.i16
@done:
    ; the native sprite-cell slots of the profile (snes/native/sprites.s, format_sprites.md 7.2): after Obj2DynReset and after the directory holds the profile's
    ; initial pairs, so each slot is made from the cell the directory names for it; the cells below SprNSlots are then the slots' and Obj2DynBind keeps off them
    sep #$30
.a8
.i8
    lda f:OV_PROF
    CALL SprSelectObj
    rep #$30
.a16
.i16
    lda #OBJ_MAGIC
    sta f:OV_MAGIC
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
    sep #$30
.a8
.i8
    rts

; Copies the far address at [$00],y (3 bytes) to ENG_OBJ + X. 16-bit M and X.
ObjCopy3:
.a16
.i16
    lda [$00],y
    sta f:ENG_OBJ,x
    iny
    iny
    sep #$20
.a8
    lda [$00],y
    sta f:ENG_OBJ+2,x
    rep #$20
.a16
    rts

; Puts the far address at [$00],y in $03-$05. 16-bit M and X.
ObjFar3At:
.a16
.i16
    lda [$00],y
    sta <$03
    iny
    iny
    sep #$20
.a8
    lda [$00],y
    sta <$05
    rep #$20
.a16
    rts

; @original (none: the engine's own) VRAM lists that name sprite patterns
; WHAT IT DOES: Runs the sprite part of VRAM list A of the profile in use: for each pattern cell the list rewrites, the directory now names the cell the list leaves there
; (the converted data of tools/snes/engine/obj_build.py: the list's cells as local ids). Cells are not loaded here: a cell is loaded when a frame first draws it.
; Called by bg_load's list runner (VramListFromIndex and the list channels) for every list number it runs, before or after its own part.
; Entry: A = the list number (the number the original passes to VramListFromIndex). Exit: A, X, Y changed.
ObjLoadList:
.a8
.i8
    rep #$30
.a16
.i16
    OBJ_AGEN_BUMP               ; the list may make pattern cells name other ids
    and #$00FF
    sta f:OV_TMP0
    lda f:OV_MAGIC
    cmp #OBJ_MAGIC
    bne @out
    sep #$20
.a8
    lda f:OV_PROF
    cmp #$FF
    rep #$20
.a16
    beq @out
    lda f:OV_TMP0
    sep #$20
.a8
    cmp f:OV_NLISTS
    rep #$20
.a16
    bcs @out
    lda <$00
    pha
    lda <$02
    pha
    lda <$04
    pha
    lda f:OV_TMP0
    asl a
    clc
    adc f:OV_TMP0               ; * 3
    tax
    lda f:OV_LISTSP
    sta <$00
    sep #$20
.a8
    lda f:OV_LISTSP+2
    sta <$02
    rep #$20
.a16
    txa
    tay
    jsr ObjFar3At               ; the list's far address in $03-$05
    sep #$20
.a8
    lda <$05
    rep #$20
.a16
    beq @popout                 ; no sprite cells in this list
    ldy #0
@pair:
    lda [$03],y
    cmp #$FFFF
    beq @popout
    asl a
    tax
    iny
    iny
    lda [$03],y
    sta f:OD_DIR,x
    beq @np                     ; blank: nothing to bring in
    lda f:EngBlankAck
    and #$00FF
    bne @np                     ; the display is off: a load, not play: the cells come with the profile
    jsr ObjPendSet              ; obj2_: the cell is wanted in video memory before an object shows it (Obj2Ahead)
@np:
    iny
    iny
    bra @pair
@popout:
    pla
    sta <$04
    pla
    sta <$02
    pla
    sta <$00
@out:
    sep #$30
.a8
.i8
    rts

; WHAT IT DOES: Sets the load-ahead pending bit (OV_PEND) of the pattern cell whose directory offset is X (= cell * 2). 16-bit M and X; Y kept; A, X changed.
ObjPendSet:
.a16
.i16
    phy
    txa
    and #$000E
    lsr a
    tay
    sep #$20
.a8
    lda ObjBits8,y
    sta f:OV_D5
    rep #$20
.a16
    txa
    lsr a
    lsr a
    lsr a
    lsr a
    tax
    sep #$20
.a8
    lda f:OV_PEND,x
    ora f:OV_D5
    sta f:OV_PEND,x
    rep #$20
.a16
    ply
    rts

ObjBits8:
    .byte 1, 2, 4, 8, $10, $20, $40, $80

; WHAT IT DOES: A resident profile (PH_RES: every cell of the profile fits the ring): cell id n takes ring slot n - 1 for good, loaded now through the bulk queue (the screen is
; off: no blank budget). With the display on it is refused (OV_RES cleared; the ring serves the profile). Entry: the profile header pointer in $00-$02 (ObjSelectProfile), 16-bit
; M and X. Exit: 16-bit M and X; A, X, Y changed; $03-$05 changed.
ObjResidentLoad:
.a16
.i16
    lda f:EngBlankAck
    and #$00FF
    bne @on
    lda #0
    sta f:OV_RES
    rts
@on:
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    ldy #PH_NIDS
    lda [$00],y
    sta f:OV_D6                 ; the ids
    lda #1
    sta f:OV_D0                 ; the id
@id:
    lda f:OV_CELLSP
    sta <$03
    sep #$20
.a8
    lda f:OV_CELLSP+2
    sta <$05
    rep #$20
.a16
    lda f:OV_D0
    dec a
    asl a
    tay
    lda [$03],y                 ; its global id
    GCELL                       ; T_P1 ($03-$05) = its table entry
    lda [T_P1]
    sta f:EngVqArg+2
    ldy #2
    sep #$20
.a8
    lda [T_P1],y
    sta f:EngVqArg+4
    rep #$20
.a16
    ldy #3
    lda [T_P1],y                ; its colour mask, kept by slot (OD_SMASK) for the palette pass
    pha
    lda f:OV_D0
    dec a
    asl a
    tax
    pla
    sta f:OD_SMASK,x
    lda f:OV_D0
    dec a
    sta f:OV_D1                 ; the slot
    and #$0078
    xba
    lsr a
    lsr a
    sta f:OV_D2
    lda f:OV_D1
    and #$0007
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc f:OV_D2
    clc
    adc f:OV_BASEW
    sta f:EngVqArg
    lda #64
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx #VQ_BULK
    CALL VqAdd
    rep #$30
.a16
.i16
    lda f:EngVqArg+2
    clc
    adc #64
    sta f:EngVqArg+2
    lda f:EngVqArg
    clc
    adc #256
    sta f:EngVqArg
    lda #64
    sta f:EngVqArg+5
    sep #$30
.a8
.i8
    ldx #VQ_BULK
    CALL VqAdd
    rep #$30
.a16
.i16
    lda f:OV_D0
    tax
    sep #$20
.a8
    lda f:OV_D1
    sta f:OD_SLOT,x
    rep #$20
.a16
    lda f:OV_D1
    asl a
    tax
    lda f:OV_D0
    sta f:OD_OWNER,x
    lda f:OV_D0
    inc a
    sta f:OV_D0
    cmp f:OV_D6
    LBEQ @id
    LBCC @id
    sep #$30
.a8
.i8
    CALL BulkSubmit
    rep #$30
.a16
.i16
    rts
