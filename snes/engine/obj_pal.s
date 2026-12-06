; obj_pal: the 8 OBJ palettes, assigned each frame to the original's 16 sprite palettes in use (snes/engine/obj_NOTES.txt section 0).
; SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): reached with `CALL`, entry M = 1, X = 1, exit M = 1, X = 1.
;
; WHAT IT DOES: After the sprite pass has its draw list (obj_sprites.s), takes for each original sprite palette P the colour indices the frame's cells draw
; with it (ObjPalUsed: the cells' own pixel masks, build time), and puts P in an OBJ palette: the one it had a frame ago when that still agrees, else the first
; that agrees at every index both use (the owner's sharing ruling, SNES_PLAN section 10), else the one it disagrees with at fewest indices (ObjPalOver counts such
; frames). The colours come from bg_pal's sprite colours (ObjPalWork, the game's sprite palettes as SNES words), are written into the OBJ
; half of EngCgram only where they changed, and a changed OBJ palette is sent through PalDirty (a refused send is kept in ObjPalPending and retried).
; ObjPalSlot[P] is where P lives this frame ($FF when no sprite draws with it); bg_pal reads it.

.p816
.include "state.inc"
.include "obj_defs.inc"
.include "bg_pal.inc"
.include "bg_load.inc"          ; MODE3: BgRoom+BgrObjRes, the sprite groups the room's colours take

.export ObjPalAssign

ObjPalSlotOf = ObjPalSlot       ; the long address bg_raster reads (bg_raster_NOTES.txt N1)
.export ObjPalSlotOf

.import ObjGChunks
.import StWorld, StObjRes            ; snes/native/story.s

.segment "CODE"
.a8
.i8

ObjBitTab:
    .word 1, 2, 4, 8, 16, 32, 64, 128

; WHAT IT DOES: See the file head. Entry: the draw list built and made resident (entries left out have id 0), the profile's cell table at OV_CELLSP.
; Exit: ObjPalSlot, ObjPalMembers, ObjPalUsed valid; EngCgram's OBJ half current; A, X, Y changed; M = 1, X = 1.
ObjPalAssign:
.a8
.i8
    rep #$30
.a16
.i16
    ; the usage masks
    lda #0
    ldx #30
@cu:
    sta f:ObjPalUsed,x
    dex
    dex
    bpl @cu
    lda f:OV_MAGIC
    cmp #OBJ_MAGIC
    LBNE @nomasks
    lda f:OV_CELLSP
    sta <T_P0
    sep #$20
.a8
    lda f:OV_CELLSP+2
    sta <T_P0+2
    rep #$20
.a16
    lda f:OV_NDRAW
    asl a
    asl a
    asl a
    sta <T_PCNT                 ; the list's end offset
    lda #0
    sta <T_PO                   ; the entry's offset
@ue:
    ldx <T_PO
    cpx <T_PCNT
    LBCS @nomasks
    lda f:OD_DRAW+DE_FL,x
    xba
    and #$000F
    asl a
    sta <T_F                    ; the palette * 2
    lda f:OD_DRAW+DE_ID,x
    beq @un
    cmp f:OV_NPIN
    beq @romcell
    bcc @romcell                ; a pinned cell: its mask from the cell table
    cmp #OBJDYN_ID0
    bcs @dyn
    tax                         ; a ring cell (in video memory: the pass left out every entry whose cell is not): the mask its load kept by slot
    lda f:OD_SLOT,x
    and #$00FF
    cmp #$00FF
    beq @un
    asl a
    tax
    lda f:OD_SMASK,x
    bra @gotmask
@dyn:
    sec                         ; a dynamic cell (obj2_dyn.s): the mask of the cell it was made from
    sbc #OBJDYN_ID0
    asl a
    tax
    lda f:Obj2DynMask,x
    bra @gotmask
@romcell:
    dec a
    asl a
    tay
    lda [T_P0],y                ; the global cell id
    GCELL
    ldy #3
    lda [T_P1],y                ; its colour mask
@gotmask:
    ldx <T_F
    ora f:ObjPalUsed,x
    sta f:ObjPalUsed,x
@un:
    lda <T_PO
    clc
    adc #8
    sta <T_PO
    brl @ue
@nomasks:
    ; the frame before's assignment is kept to prefer; the new one starts empty
    ldx #0
@oc:
    sep #$20
.a8
    lda f:ObjPalSlot,x
    sta f:ObjPalOld,x
    lda #$FF
    sta f:ObjPalSlot,x
    rep #$20
.a16
    inx
    cpx #16
    bcc @oc
    lda #0
    ldx #14
@mc:
    sta f:ObjPalMembers,x
    sta f:ObjPalHeld,x
    dex
    dex
    bpl @mc
    sta f:OP_CHG
    sta f:OP_N                  ; palette being placed
.if MODE3
    lda f:EngSceneKind          ; a scene's picture (ENG_PROFILE_SCENE) is Mode 1 with its own palettes: no room's colours take sprite groups
    and #$00FF
    cmp #ENG_PROFILE_SCENE
    bcc @room
    lda f:StWorld               ; a story world's mode 3 picture takes StObjRes groups (snes/native/story.s); the front end's mode 1 pictures none
    and #$00FF
    beq @lim
    lda f:StObjRes
    and #$00FF
    bra @lim
@room:
    lda f:BgRoom+BgrObjRes      ; MODE3_NOTES.txt section 3: the room's colours take groups 7 down; the sprites get 0 .. 7 - BgrObjRes
    and #$00FF
    cmp #9
    bcc @lim
    lda #8                      ; (more than 8: all of them)
@lim:
    eor #$FFFF
    sec
    adc #8                      ; 8 - BgrObjRes
.else
    lda #8
.endif
    sta f:OP_LIM
@place:
    lda f:OP_N
    cmp #16
    bcc @pp
    jmp @placed
@pp:
    asl a
    tax
    lda f:ObjPalUsed,x
    bne @used
    jmp @nextp
@used:
    lda f:OP_LIM
    bne @haslim
    jmp @nextp                  ; no OBJ palette left to give (ObjPalSlot[P] stays $FF)
@haslim:
    lda f:OP_N
    sta f:OP_P
    ; the candidate: the slot it had
    tax
    lda f:ObjPalOld,x
    and #$00FF
    cmp f:OP_LIM
    bcs @first                  ; none (or garbage, or a slot the room's colours now hold)
    sta f:OP_K
    jsr ObjPalCompat
    cmp #0
    bne @first
    lda f:OP_K
    sta f:OP_BEST
    jmp @commit
@first:
    lda #0
    sta f:OP_K
    lda #$7FFF
    sta f:OP_BESTN
    lda #0
    sta f:OP_BEST
@scan:
    jsr ObjPalCompat
    cmp #0
    bne @notok
    lda f:OP_K
    sta f:OP_BEST
    jmp @commit
@notok:
    cmp f:OP_BESTN
    bcs @nb
    sta f:OP_BESTN
    lda f:OP_K
    sta f:OP_BEST
@nb:
    lda f:OP_K
    inc a
    sta f:OP_K
    cmp f:OP_LIM
    bcc @scan
    ; no slot agrees: the best one, wrong at those indices only
    sep #$20
.a8
    lda f:ObjPalOver
    cmp #$FF
    beq @ovr
    inc a
    sta f:ObjPalOver
@ovr:
    rep #$20
.a16
@commit:
    lda f:OP_BEST
    sta f:OP_K
    ; ObjPalSlot[P] = K, K's members, and the colours at the indices K does not hold yet
    lda f:OP_P
    tax
    sep #$20
.a8
    lda f:OP_K
    sta f:ObjPalSlot,x
    rep #$20
.a16
    lda f:OP_K
    asl a
    tax
    lda f:OP_P
    asl a
    tay
    lda ObjBitTab,y
    ora f:ObjPalMembers,x
    sta f:ObjPalMembers,x
    ; the indices to write: used[P] and not held[K]
    lda f:OP_P
    asl a
    tax
    lda f:ObjPalUsed,x
    sta f:OP_M
    lda f:OP_K
    asl a
    tax
    lda f:ObjPalHeld,x
    eor #$FFFF
    and f:OP_M
    sta f:OP_BITS
    lda f:OP_M
    ora f:ObjPalHeld,x
    sta f:ObjPalHeld,x
    jsr ObjPalWrite
@nextp:
    lda f:OP_N
    inc a
    sta f:OP_N
    jmp @place
@placed:
    ; the send: the palettes that changed and those whose send was refused before
    lda f:OP_CHG
    ora f:ObjPalPending
    sta f:ObjPalPending
    lda #0
    sta f:OP_I
@send:
    lda f:OP_I
    cmp #8
    bcs @sent
    tax
    lda f:ObjPalPending
@sb:
    cpx #0
    beq @sbd
    lsr a
    dex
    bra @sb
@sbd:
    and #$0001
    beq @sn
    lda f:OP_I
    clc
    adc #8
    sep #$30
.a8
.i8
    CALL PalDirty
    rep #$30
.a16
.i16
    bcs @sn
    lda f:OP_I
    asl a
    tax
    lda ObjBitTab,x
    eor #$FFFF
    and f:ObjPalPending
    sta f:ObjPalPending
@sn:
    lda f:OP_I
    inc a
    sta f:OP_I
    bra @send
@sent:
    lda #0
    sta f:BgPalObjChg           ; every written colour has been seen
    sep #$30
.a8
.i8
    rts

; WHAT IT DOES: How many of the colour indices palette P (OP_P) uses that slot K (OP_K) already holds differ from the slot's colour: 0 = P can share the slot.
; Entry: OP_P, OP_K, ObjPalUsed, ObjPalHeld. Exit: A = the count. 16-bit M and X.
ObjPalCompat:
.a16
.i16
    lda f:OP_P
    asl a
    tax
    lda f:ObjPalUsed,x
    sta f:OP_M
    lda f:OP_K
    asl a
    tax
    lda f:ObjPalHeld,x
    and f:OP_M
.if MODE3
    and #$FFFE                  ; colour 0 is not the sprites' (ObjPalWrite)
.endif
    sta f:OP_BITS               ; the indices both use
    lda #0
    sta f:OP_T
    lda f:OP_BITS
    beq @out
    lda f:OP_P
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:OP_B                  ; P * 32
    lda f:OP_K
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:OP_C                  ; K * 32
    ldx #0
@bit:
    lda f:OP_BITS
    beq @out
    lsr a
    sta f:OP_BITS
    bcc @skip
    phx
    txa
    clc
    adc f:OP_B
    tax
    lda f:ObjPalWork,x
    sta f:OP_T2
    plx
    phx
    txa
    clc
    adc f:OP_C
    tax
    lda f:EngCgram+$100,x
    cmp f:OP_T2
    beq @same
    lda f:OP_T
    inc a
    sta f:OP_T
@same:
    plx
@skip:
    inx
    inx
    bra @bit
@out:
    lda f:OP_T
    rts

; WHAT IT DOES: Writes palette P's (OP_P) colours at the indices of OP_BITS into slot K's (OP_K) place in EngCgram, and marks K changed when one differs.
ObjPalWrite:
.a16
.i16
    lda f:OP_BITS
.if MODE3
    and #$FFFE                  ; colour 0 (entry 128 + 16K) is never written: no sprite shows it, the room's colours may hold it (MODE3_NOTES.txt section 3)
    sta f:OP_BITS
.endif
    bne @some
    rts
@some:
    lda f:OP_P
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:OP_B
    lda f:OP_K
    asl a
    asl a
    asl a
    asl a
    asl a
    sta f:OP_C
    lda #0
    sta f:OP_CF
    tax
@bit:
    lda f:OP_BITS
    beq @done
    lsr a
    sta f:OP_BITS
    bcc @skip
    phx
    txa
    clc
    adc f:OP_B
    tax
    lda f:ObjPalWork,x
    sta f:OP_T2
    plx
    phx
    txa
    clc
    adc f:OP_C
    tax
    lda f:EngCgram+$100,x
    cmp f:OP_T2
    beq @same
    lda f:OP_T2
    sta f:EngCgram+$100,x
    lda #1
    sta f:OP_CF
@same:
    plx
@skip:
    inx
    inx
    bra @bit
@done:
    lda f:OP_CF
    beq @out
    lda f:OP_K
    asl a
    tax
    lda ObjBitTab,x
    ora f:OP_CHG
    sta f:OP_CHG
@out:
    rts
