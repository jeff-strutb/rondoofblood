; Stage 5's (the overlay of sectors 093A-0940) object handlers: asm/rondo/object/stage05_objects_a.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export BreakPieceByCount093A, PictureByArgument093A, StartScriptAndVanish093A
.export ContactPicture093A, BreakableWall093A, DrawWallWhole093A
.export DrawWallScript093A, BreakableWallBroken093A, BannerSpelledOut093A
.export ExitWhenDoorHit093A, CrumblingColumn093A, DrawColumnWhole093A
.export CrumbleColumnByTile093A, FallingStone093A, FallStone093A
.export WavingBackdrop093A, ByState093AB3D7, ThrowWhenStruck093A
.export CarryChild093A, FallCarryingThenBurst093A, PlatformOnWater093A
.export LoomingPicture093A, SparkOfRow093E, FloatToLine0940

.segment "CODE"
.a8
.i8

; @disc load stage 5
; @disc bytes BreakPieceByCount093AHits 70:B3A7 128
; @disc bytes BreakableWallBroken093AFrames 70:AF3E 7
; @disc ptrs BannerSpelledOut093ATexts 70:AFC3 2
; @disc bytes CrumbleColumnByTile093APlaces 70:B19F 6
; @disc bytes FallingStone093AXOffsets 70:B208 6
; @disc bytes FallingStone093AYOffsets 70:B20E 6
; @disc bytes FallingStone093ASpeeds 70:B214 6
; @disc code ByState093AB3D7States 70:B3E9 3 map=4000:69,6000:6A,8000:6B pick=40D2:VecLoadObjectRecord,B3EF:ThrowWhenStruck093A,B44D:FallCarryingThenBurst093A
; @disc bytes FallCarryingThenBurst093ATimes 70:B470 8
; @disc bytes SparkOfRow093ESpeeds 71:CE70 32
; @disc bytes Text_AFC7 70:AFC7 33
; @disc bytes Text_AFE8 70:AFE8 25

; Mine: SLOT2K, SLOT2XK, SLOT2XF, SLOT2YK, SLOT2YF (the slot doubled in X or Y, old register on the stack; flags kept). SLOT2F and YKEEP (slot.inc) are the same for Y := 2 * X.
; They reach ONE byte of a word (byte data); the words that carry, copy or clear are worked on as 16-bit.
.macro SLOT2K
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
.endmacro
.macro SLOT2XK
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro
.macro SLOT2XF
    phx
    php
    txa
    asl a
    tax
    plp
.endmacro
.macro SLOT2YK
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
.endmacro
.macro SLOT2YF
    phx
    php
    tya
    asl a
    tax
    plp
.endmacro

; @original BreakPieceByCount093A 70:A8BC
; WHAT IT DOES: Sound $19 and debris; counts a hit. Under the piece record's hits takes its speeds by count and moves; at them
; sets the piece's zField8F bit and becomes the record's kind, at rest.
; HOW: As BreakPieceByHits051B with the records at $B3A8.
; Entry: X the object. Exit: X kept; no caller reads more (HitTilePiece093A runs on into these bytes at the end of an
; object's handler). Y at SoundCommand and StartDebrisBurst is passed as 0: each only pushes and pulls it back, and
; nothing reads it before the LDY that follows (Jeff, 2026-11-28).
BreakPieceByCount093A:
.a8
.i8
    lda #$19
    CALL VecSoundCommand
    lda #$01
    CALL StartDebrisBurst
    ldy OBJ_PIECE_PLACE,x
    inc OBJ_PIECE_NEXT,x
    lda OBJ_PIECE_NEXT,x
    cmp BreakPieceByCount093AHits,y
    bcs BreakPieceByCount093A_at0
    lda OBJ_PIECE_NEXT,x
    dec a
    asl a
    clc
    adc OBJ_PIECE_PLACE,x
    tay
    SLOT2XF
    lda BreakPieceByCount093AHits+6,y
    sta OBJ_VX+1,x
    lda BreakPieceByCount093AHits+7,y
    sta OBJ_VY+1,x
    XKEEP
    CALL VecApplyVelocity
    rts
BreakPieceByCount093A_at0:
    ldy OBJ_START_ARG,x
    CALL BitMaskFromIndex072A
    ora <zField8F
    sta <zField8F
    ldy OBJ_PIECE_PLACE,x
    lda BreakPieceByCount093AHits+5,y
    sta OBJ_KIND,x
    stz OBJ_STATE,x
    SLOT2XK
    stz OBJ_VX+1,x
    stz OBJ_VY+1,x
    XKEEP
    rts

; @original PictureByArgument093A 70:AE89
; WHAT IT DOES: State 0 loads the record with the frame OBJ_START_ARG, sprite set 6.
; HOW: Stores.
; Entry: X the object. Exit: X kept; LoomingPicture093A reads no register after it.
PictureByArgument093A:
.a8
.i8
    lda OBJ_STATE,x
    bne PictureByArgument093A_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
PictureByArgument093A_at0:
    rts

; @original StartScriptAndVanish093A 70:AE9D
; WHAT IT DOES: Starts script $88 in the slot OBJ_START_ARG names, records the event and clears the object.
; HOW: StartScriptSlotKind1.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartScriptAndVanish093A:
.a8
.i8
    CALL VecLoadObjectRecord
    phx
    lda OBJ_START_ARG,x
    tax
    lda #$88
    CALL VecStartScriptSlotKind1
    plx
    CALL VecRecordObjectEvent
    JUMP VecClearObject

; @original ContactPicture093A 70:AEB1
; WHAT IT DOES: State 0 loads the record as sprite set 6 frame $25; then checks the player against a box $14 by $40.
; HOW: ContactWithPlayer.
; Entry: X the object. Exit: as ContactWithPlayer (a tail jump); no caller reads more (it ends an object's handler).
ContactPicture093A:
.a8
.i8
    lda OBJ_STATE,x
    bne ContactPicture093A_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$25
    sta OBJ_FRAME,x
ContactPicture093A_at0:
    lda #$14
    sta <zTemp08
    lda #$40
    sta <zTemp09
    JUMP ContactWithPlayer

; @original BreakableWall093A 70:AECE
; WHAT IT DOES: State 0 loads the record and draws it ($AED6); later states at $AEE0.
; HOW: A branch by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). State 0 runs on into
; DrawWallWhole093A; other states go to BreakableWallBroken093A with the state.
BreakableWall093A:
.a8
.i8
    lda OBJ_STATE,x
    bne BreakableWallBroken093A
    CALL VecLoadObjectRecord

; @original DrawWallWhole093A 70:AED6
; WHAT IT DOES: The whole wall's tile script, $0F.
; HOW: Into DrawWallScript093A.
; Entry: X the object. Exit: X kept; its callers read no register after it. It runs on into DrawWallScript093A.
DrawWallWhole093A:
.a8
.i8
    lda #$0F

; @original DrawWallScript093A 70:AED8
; WHAT IT DOES: Draws the tile script A plus OBJ_START_ARG.
; HOW: A tail jump to DrawTileScript.
; Entry: A the script's base, X the object. Exit: X kept; its callers read no register after it.
DrawWallScript093A:
.a8
.i8
    clc
    adc OBJ_START_ARG,x
    ldy #$00
    JUMP VecDrawTileScript

; @original BreakableWallBroken093A 70:AEE0
; WHAT IT DOES: State 1: while the tiles beneath are not the wall's, redraws it; a hit of 1 or 2 shows the broken frame and waits
; $20. State 2 counts and draws script $16 plus the argument. Later states fall ($B1E4).
; HOW: A read of VRAM at the wall's column.
; Entry: A the state (not 0), X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BreakableWallBroken093A:
.a8
.i8
    dec a
    bne BreakableWallBroken093A_at1
    lda OBJ_START_ARG,x
    asl a
    sta <zTemp00
    lda #$31
    clc
    adc <zTemp00
    ldy #$03
    CALL ReadVramWord093A       ; the VRAM word at the address A (low), Y (high): A its low byte, Y its high byte
    cmp #$4D
    beq DrawWallWhole093A
    CALL ReadVramNextWord093A   ; the word after it
    cmp #$4D
    beq DrawWallWhole093A
    lda OBJ_HIT_TAKEN,x
    beq BreakableWallBroken093A_at0
    cmp #$03
    bcs BreakableWallBroken093A_at0
    ldy OBJ_START_ARG,x
    lda BreakableWallBroken093AFrames,y
    sta OBJ_FRAME,x
    lda #$20
    sta OBJ_PIECE_NEXT,x
    inc OBJ_STATE,x
BreakableWallBroken093A_at0:
    rts
BreakableWallBroken093A_at1:
    dec a
    bne BreakableWallBroken093A_at2
    dec OBJ_PIECE_NEXT,x
    bne BreakableWallBroken093A_at0
    lda #$16
    jsr DrawWallScript093A
    inc OBJ_STATE,x
BreakableWallBroken093A_at2:
    jmp FallStone093A

; @original BannerSpelledOut093A 70:AF45
; WHAT IT DOES: State 0 loads the record, starts script $86 in slot 5, clears the text area ($B001) and takes the text's address
; by argument. State 1 writes one character every eighth frame until the text's zero, sounding $3B except for
; Shift-JIS $8140. Then counts $40 and clears itself.
; HOW: Shift-JIS pairs read through zTemp00.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed as
; 0: it only pushes and pulls it back, and WriteBannerGlyph093A clears Y first (Jeff, 2026-11-28).
BannerSpelledOut093A:
.a8
.i8
    lda OBJ_STATE,x
    bne BannerSpelledOut093A_at0
    CALL VecLoadObjectRecord
    phx
    lda #$86
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    CALL ClearBannerArea093A
    SLOT2F
    lda #$D0
    sta OBJ_X,y
    lda #$16
    sta OBJ_Y,y
    YKEEP
    lda OBJ_START_ARG,x
    asl a
    tay
    lda BannerSpelledOut093ATexts,y
    sta OBJ_PIECE_PLACE,x
    lda BannerSpelledOut093ATexts+1,y
    sta OBJ_SWOOP_SPEED_LO,x
    rts
BannerSpelledOut093A_at0:
    dec a
    bne BannerSpelledOut093A_at6
    lda <zWaveCounter
    and #$07
    bne BannerSpelledOut093A_at5
    lda OBJ_PIECE_PLACE,x
    sta <zTemp00
    lda OBJ_SWOOP_SPEED_LO,x
    sta <zTemp01
    lda (<zTemp00)
    beq BannerSpelledOut093A_at4
    cmp #$81
    bne BannerSpelledOut093A_at1
    ldy #$01
    lda (<zTemp00),y
    cmp #$40
    beq BannerSpelledOut093A_at2
BannerSpelledOut093A_at1:
    lda #$3B
    CALL VecSoundCommand
BannerSpelledOut093A_at2:
    CALL WriteBannerGlyph093A
    inc OBJ_PIECE_NEXT,x
    lda OBJ_PIECE_PLACE,x
    clc
    adc #$02
    sta OBJ_PIECE_PLACE,x
    bcc BannerSpelledOut093A_at3
    inc OBJ_SWOOP_SPEED_LO,x
BannerSpelledOut093A_at3:
    rts
BannerSpelledOut093A_at4:
    lda #$40
    sta OBJ_SWOOP_SPEED_HI,x
    inc OBJ_STATE,x
BannerSpelledOut093A_at5:
    rts
BannerSpelledOut093A_at6:
    dec OBJ_SWOOP_SPEED_HI,x
    bne BannerSpelledOut093A_at5
    JUMP VecClearObject

; (not converted) ClearBannerArea093A 70:B001: clears the banner's text area in video memory; hardware only, listed in hw/stage05_objects_a.txt;
; its callers here leave CALL ClearBannerArea093A.

; (not converted) WriteBannerGlyph093A 70:B022: fetches the card font's glyph for a Shift-JIS pair and writes it, shifted, with its shadow, into video memory; hardware only, listed in hw/stage05_objects_a.txt;
; its callers here leave CALL WriteBannerGlyph093A.

; @original ExitWhenDoorHit093A 70:B0CF
; WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit of 1 or 2 sets zField8C to $80 plus
; OBJ_START_ARG and sub-step 3.
; HOW: As FadeOutWhenDoorHit051B without the fade.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler; ReadyDoorThenExit0940 runs
; on into it).
ExitWhenDoorHit093A:
.a8
.i8
    lda OBJ_STATE,x
    bne ExitWhenDoorHit093A_at0
    JUMP VecLoadObjectRecord
ExitWhenDoorHit093A_at0:
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq ExitWhenDoorHit093A_at1
    lda OBJ_HIT_TAKEN,x
    beq ExitWhenDoorHit093A_at1
    cmp #$03
    bcs ExitWhenDoorHit093A_at1
    lda #$80
    ora OBJ_START_ARG,x
    sta <zField8C
    lda #$03
    sta <zSubStep
ExitWhenDoorHit093A_at1:
    rts

; @original CrumblingColumn093A 70:B104
; WHAT IT DOES: State 0 loads the record and draws it whole ($B10C); later states at $B119.
; HOW: A branch by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). State 0 runs on into
; DrawColumnWhole093A; other states go to CrumbleColumnByTile093A with the state.
CrumblingColumn093A:
.a8
.i8
    lda OBJ_STATE,x
    bne CrumbleColumnByTile093A
    CALL VecLoadObjectRecord

; @original DrawColumnWhole093A 70:B10C
; WHAT IT DOES: Four pieces left: draws tile script 4 plus OBJ_START_ARG.
; HOW: A tail jump to DrawTileScript.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DrawColumnWhole093A:
.a8
.i8
    lda #$04
    sta OBJ_PIECE_NEXT,x
    clc
    adc OBJ_START_ARG,x
    ldy #$00
    JUMP VecDrawTileScript

; @original CrumbleColumnByTile093A 70:B119
; WHAT IT DOES: State 1: redraws it whole while the tile beneath is $15 or more; below X $E0 goes on with a wait of $10. State 2
; crumbles one piece per wait with sound $91, then drops five kind $37 stones and records the event. State 3 draws
; the stump and clears itself.
; HOW: A read of VRAM under the column. 16-bit: OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the state (not 0), X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at
; SoundCommand is passed as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
CrumbleColumnByTile093A:
.a8
.i8
    dec a
    bne CrumbleColumnByTile093A_at0
    lda OBJ_START_ARG,x
    lsr a
    and #$06
    tay
    lda CrumbleColumnByTile093APlaces+1,y
    pha
    lda CrumbleColumnByTile093APlaces,y
    ply
    CALL ReadVramWord093A       ; the VRAM word at the address A (low), Y (high): A its low byte, Y its high byte
    cmp #$15
    bcs DrawColumnWhole093A
    SLOT2F
    rep #$20
.a16
    lda OBJ_X,y
    cmp #$00E0                  ; X under $E0: the high byte zero and the low byte under $E0
    sep #$20
.a8
    YKEEP
    bcs CrumbleColumnByTile093A_at5
    inc OBJ_STATE,x
    bra CrumbleColumnByTile093A_at4
CrumbleColumnByTile093A_at0:
    dec a
    bne CrumbleColumnByTile093A_at6
    dec OBJ_PIECE_PLACE,x
    bne CrumbleColumnByTile093A_at5
    dec OBJ_PIECE_NEXT,x
    lda OBJ_PIECE_NEXT,x
    beq CrumbleColumnByTile093A_at1
    clc
    adc OBJ_START_ARG,x
    ldy #$00
    CALL VecDrawTileScript
CrumbleColumnByTile093A_at1:
    lda #$91
    CALL VecSoundCommand
    lda OBJ_PIECE_NEXT,x
    bne CrumbleColumnByTile093A_at4
    lda #$05
    sta <zTemp00
CrumbleColumnByTile093A_at2:
    CALL VecFindFreeSlotFrom30
    bcc CrumbleColumnByTile093A_at3
    lda #$37
    CALL VecStartObjectAtPlace
    lda <zTemp00
    sta OBJ_START_ARG,y
    dec <zTemp00
    bpl CrumbleColumnByTile093A_at2
CrumbleColumnByTile093A_at3:
    inc OBJ_STATE,x
    JUMP VecRecordObjectEvent
CrumbleColumnByTile093A_at4:
    lda #$10
    sta OBJ_PIECE_PLACE,x
CrumbleColumnByTile093A_at5:
    rts
CrumbleColumnByTile093A_at6:
    lda OBJ_START_ARG,x
    ldy #$00
    CALL VecDrawTileScript
    JUMP VecClearObject

; @original FallingStone093A 70:B1A5
; WHAT IT DOES: State 0 loads the record as sprite set 6, its frame and place offsets and Y speed by argument; later falls.
; HOW: Tables by argument. 16-bit: OBJ_X, OBJ_Y handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallingStone093A:
.a8
.i8
    lda OBJ_STATE,x
    bne FallStone093A
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda OBJ_START_ARG,x
    tay
    clc
    adc #$14
    sta OBJ_FRAME,x
    lda FallingStone093AXOffsets,y
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    and #$00FF
    ora #$FF00                  ; the offset with the high byte $FF
    clc
    adc OBJ_X,x
    sta OBJ_X,x
    sep #$20
.a8
    lda FallingStone093AYOffsets,y
    rep #$20
.a16
    and #$00FF
    clc
    adc OBJ_Y,x                 ; one 16-bit add (the original's carry into the high byte)
    sta OBJ_Y,x
    sep #$20
.a8
    plx
FallingStone093A_at0:
    lda FallingStone093ASpeeds,y
    SLOT2K
    sta OBJ_VY,y
    YKEEP
FallingStone093A_at1:
    rts

; @original FallStone093A 70:B1E4
; WHAT IT DOES: Checks the player (box $0C by $1D), falls a little faster, and is cleared past the first screen.
; HOW: ContactWithPlayer, ApplyVelocity. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallStone093A:
.a8
.i8
    lda #$0C
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    CALL ContactWithPlayer
    SLOT2F
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0014                  ; one 16-bit add (the original's carry into the high byte)
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
FallStone093A_at0:
    CALL VecApplyVelocity
    SLOT2F
    lda OBJ_Y+1,y
    YKEEP
    beq FallingStone093A_at1
    JUMP VecClearObject

; @original WavingBackdrop093A 70:B21A
; WHAT IT DOES: State 0 with argument 0 starts list channel 3 with list 0; loads the record. Then draws the wave of rows by the
; second plane's scroll ($B24C).
; HOW: The scroll of plane 1 doubled, plus 8, as the phase.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
WavingBackdrop093A:
.a8
.i8
    lda OBJ_STATE,x
    bne WavingBackdrop093A_at1
    lda OBJ_START_ARG,x
    bne WavingBackdrop093A_at0
    phx
    lda #$00
    ldx #$05
    CALL VecStartListChannelKind3
    plx
WavingBackdrop093A_at0:
    CALL VecLoadObjectRecord
WavingBackdrop093A_at1:
    lda ScrollXFrac+1
    sec
    sbc ScrollStepX+2
    sta <zTemp00
    lda ScrollX+2
    sbc ScrollStepX+3
    sta <zTemp01
    asl <zTemp00
    lda <zTemp01
    adc #$08
    and #$1F
    CALL CopyWaveColumns093A
    rts

; (not converted) CopyWaveColumns093A 70:B24C: copies twelve eight-word runs of the wave backdrop between video memory addresses; hardware only, listed in hw/stage05_objects_a.txt;
; its callers here leave CALL CopyWaveColumns093A.

; @original ByState093AB3D7 70:B3D7
; WHAT IT DOES: Goes to the state's handler.
; HOW: A table of handlers at $B3E9. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: X the object. Exit: as the handler leaves them.
ByState093AB3D7:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda ByState093AB3D7States,y
    sta <zTemp00
    sep #$20
.a8
    xba
    jmp (zTemp00)

; @original ThrowWhenStruck093A 70:B3EF
; WHAT IT DOES: Holds the object it carries ($B423); five hits throw a kind $8B object, record the event, sound $91 and wait $40.
; HOW: FindFreeSlotFrom30 and StartObjectAtPlace.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). Y at SoundCommand is passed
; as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
ThrowWhenStruck093A:
.a8
.i8
    jsr CarryChild093A
    lda OBJ_START_ARG,x
    bmi ThrowWhenStruck093A_at0
    lda OBJ_HIT_TAKEN,x
    cmp #$05
    bcc ThrowWhenStruck093A_at0
    CALL VecFindFreeSlotFrom30
    bcc ThrowWhenStruck093A_at0
    lda #$8B
    CALL VecStartObjectAtPlace
    SLOT2YF
    lda #$FB
    sta OBJ_VY+1,x
    XKEEP
    lda #$16
    sta OBJ_INVULN_TIMER,y
    CALL VecRecordObjectEvent
    lda #$91
    CALL VecSoundCommand
    lda #$40
    sta OBJ_PIECE_NEXT,x
    inc OBJ_STATE,x
ThrowWhenStruck093A_at0:
    rts

; @original CarryChild093A 70:B423
; WHAT IT DOES: While the object OBJ_START_ARG names is kind $2E under state 3: places it here, clears it off the first screen,
; else lifts it at -$1A00.
; HOW: CopyObjectPlace into that slot.
; Entry: X the object. Exit: X kept; its callers read no other register after it.
CarryChild093A:
.a8
.i8
    lda OBJ_START_ARG,x
    and #$7F
    tay
    lda OBJ_KIND,y
    cmp #$2E
    bne CarryChild093A_at1
    lda OBJ_STATE,y
    cmp #$03
    bcs CarryChild093A_at1
    CALL VecCopyObjectPlace
    SLOT2YF
    lda OBJ_Y+1,x
    XKEEP
    beq CarryChild093A_at0
    JUMP VecClearObjectInY
CarryChild093A_at0:
    SLOT2YF
    lda #$E6
    sta OBJ_VY+1,x
    XKEEP
    SXY_KEEP
    CALL VecApplyVelocityY
    SXY_KEEP
CarryChild093A_at1:
    rts

; @original FallCarryingThenBurst093A 70:B44D
; WHAT IT DOES: Holds the child, falls, and counts out; at eight counts on the way sparks ($CE43).
; HOW: A search of the counts.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). At a count it goes on to
; SparkOfRow093E with the row.
FallCarryingThenBurst093A:
.a8
.i8
    jsr CarryChild093A
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocityY
    dec OBJ_PIECE_NEXT,x
    bne FallCarryingThenBurst093A_at0
    JUMP VecClearObject
FallCarryingThenBurst093A_at0:
    ldy #$00
FallCarryingThenBurst093A_at1:
    lda OBJ_PIECE_NEXT,x
    cmp FallCarryingThenBurst093ATimes,y
    bne FallCarryingThenBurst093A_at2
    jmp SparkOfRow093E
FallCarryingThenBurst093A_at2:
    iny
    cpy #$08
    bcc FallCarryingThenBurst093A_at1
    rts

; @original PlatformOnWater093A 70:B478
; WHAT IT DOES: State 0 loads the record as sprite set 6 frame $1B and keeps its Y. Then floats toward Y $A0 ($DA9A) with the
; player's weight (box $18 by $1D), dipping once as they step on.
; HOW: FloatToLine093F, ContactWithPlayer. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
PlatformOnWater093A:
.a8
.i8
    lda OBJ_STATE,x
    bne PlatformOnWater093A_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$1B
    sta OBJ_FRAME,x
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    sta OBJ_PIECE_PLACE,x
    rts
PlatformOnWater093A_at0:
    lda #$A0
    jsr FloatToLine0940
    lda #$18
    sta <zTemp08
    lda #$1D
    sta <zTemp09
    CALL ContactWithPlayer
    bcc PlatformOnWater093A_at2
    lda OBJ_PIECE_NEXT,x
    bne PlatformOnWater093A_at1
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    cmp #$A0
    bne PlatformOnWater093A_at1
    SLOT2F
    rep #$20
.a16
    lda #$01C0
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
PlatformOnWater093A_at1:
    lda #$01
    sta OBJ_PIECE_NEXT,x
    rts
PlatformOnWater093A_at2:
    stz OBJ_PIECE_NEXT,x
    rts

; @original LoomingPicture093A 70:B525
; WHAT IT DOES: State as PictureByArgument093A, drawn with attribute $87 and loop flag bit 1; at X $01xx past $17F wraps to the
; left.
; HOW: A call and stores. 16-bit: OBJ_X handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoomingPicture093A:
.a8
.i8
    jsr PictureByArgument093A
    lda #$87
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_LOOP_FLAGS,x
    ora #$02
    sta OBJ_LOOP_FLAGS,x
    phy
    txa
    asl a
    tay
    rep #$20
.a16
    lda OBJ_X,y
    and #$FF80
    cmp #$0180                  ; X from $180 to $1FF: the high byte 1 and bit 7 of the low byte
    bne LoomingPicture093A_at1
    lda OBJ_X,y
    ora #$FF00                  ; wraps to the left: the high byte $FF
    sta OBJ_X,y
LoomingPicture093A_at1:
    sep #$20
.a8
    ply
LoomingPicture093A_at0:
    rts

; @original SparkOfRow093E 71:CE43
; WHAT IT DOES: Starts a kind $9C spark in a free slot with sound $18 and the row's X speed, and moves it.
; HOW: As SparkByCount07DB for row Y.
; Entry: X the object, Y the row. Exit: X kept (read back from zClimbStepBefore when a spark started); no caller reads
; more (FallCarryingThenBurst093A and DieWithSparks093E go to it at the end of an object's handler). Y at
; SoundCommand is passed as 0: it only pushes and pulls it back, and nothing reads it after (Jeff, 2026-11-28).
SparkOfRow093E:
.a8
.i8
    stx <zClimbStepBefore
    sty <zBurstCount
    CALL VecFindFreeSlotFrom30
    bcc SparkOfRow093E_at0
    lda #$9C
    CALL VecStartObjectAtPlace
    lda #$18
    CALL VecSoundCommand
    lda <zBurstCount
    asl a
    tax
    lda SparkOfRow093ESpeeds,x
    SLOT2YK
    sta OBJ_VX+1,x
    XKEEP
    SXY_KEEP
    CALL VecApplyVelocity
    SXY_KEEP
    ldx <zClimbStepBefore
SparkOfRow093E_at0:
    rts

; @original FloatToLine0940 71:DA9A
; WHAT IT DOES: Moves down the Y speed; at or past the line in A stops there, else eases the speed upward by $40.
; HOW: ApplyVelocityY and a compare. 16-bit: OBJ_VY handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the line, X the object. Exit: X kept; its callers read no other register after it.
FloatToLine0940:
.a8
.i8
    sta <zTemp00
    CALL VecApplyVelocityY
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    cmp <zTemp00
    beq FloatToLine0940_at0
    bcc FloatToLine0940_at0
    SLOT2F
    rep #$20
.a16
    lda OBJ_VY,y
    sec
    sbc #$0040                  ; one 16-bit subtract
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    rts
FloatToLine0940_at0:
    phx
    txa
    asl a
    tax
    lda <zTemp00
    sta OBJ_Y,x                 ; the low byte alone (byte data)
    rep #$20
.a16
    stz OBJ_VY,x
    sep #$20
.a8
    plx
    rts
