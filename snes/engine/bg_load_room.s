; bg_load: the stage's room loader and the bank-mapping names. SA-1 code, game conventions (snes/game/CONVENTIONS.md section 3).
; What the original does at a stage, section or room start by reading the disc into its banks and drawing its first screens into the
; video chip's memory is done here from the build's data (tools/snes/engine/bg_load_build.py, formats in bg_load.inc and bg_load_NOTES.txt):
; with the screen forced off, the room's tiles go to VRAM through the kernel's bulk queue, its palettes to EngCgram, its map is cleared (the
; game's own set-up draws it through bg_map), and the game's state and the room's record (BgRoom) are set.
; The hook: the original's InitStage maps the overlay's bank 7 (MapOverlayBank7) after it has loaded the section's entry and before the
; set-up draws; the port's MapOverlayBank7 therefore asks BgEnsureRoom, which loads the room when (stage, step, entry, character) is not the
; one loaded. Every other bank-mapping name is a no-op (the build places code and data; no window exists).

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_pal.inc"

.export BgLoadRoom, BgEnsureRoom, BgXlatPce, LoadSceneScript, MapStageBankPair
.export MapOverlayBank7, MapOverlayBank7At802C, MapOverlayBank7At80A0, MapOverlayBank7At8044
.export MapBankMpr5, MapBankMpr6, MapBankMprN, MapBank9AtC000_0D5A, MapBankThreeBack117A, RestoreBank3At8000_0D5A
.export MapDemoBuffer3CD, MapDemoBuffers3CD, MapOverlayBanks5And6, MapOverlayBanks5And6At, MapOverlayBanks5And6At8021
.export MapOverlayBanks8And9, MapStageBanks, MapStageBanksAt9307, MapStageBanksAt95E8, MapStageBanksLong
.export RestoreStageBanks, RestoreStageBanksLong, SaveAndMapStageBanks, SaveAndMapStageBanksLong
.export ActByState284InBank19_0D5AMapBank, RunBlockInBank4_0D5AMapBank, RunCarrierInBank4_0D5AMapBank, RunKindsInBankC0D5AMapBank
.export RunLeaperInBank4_117AMapBank, RunLiftRoomInBank4_0D5AMapBank, RunOtherStateTableInBank19_0D5AMapBank
.export RunPlatformInBank4_0D5AMapBank, RunStateTableInBank19_0D5AMapBank, RunThrowerInBank4_117AMapBank

BgScene         = $422500       ; byte  the last scene LoadSceneScript was asked for (diagnostic; bg_load's own bytes $42:1100-$42:11FF)

; the frame of direct-page locals the loader works in (D is moved onto the stack; every CALL puts D back to $3000 around the call)
L_room          = $00           ; ptr3  the room's ROM record
L_idx           = $03           ; ptr3  the stage's index
L_stg           = $06           ; ptr3  the stage's record
L_src           = $09           ; ptr3  a source being copied
L_n             = $0C           ; word
L_t             = $0E           ; 4 bytes scratch

.macro FRAME_ENTER
    phd
    rep #$20
.a16
    tsc
    sec
    sbc #BG_FRAME
    tcs
    inc a
    tcd
    sep #$20
.a8
.endmacro

.macro FRAME_LEAVE
    rep #$20
.a16
    tsc
    clc
    adc #BG_FRAME
    tcs
    pld
    sep #$20
.a8
.endmacro

.macro CALLK name               ; a call into the kernel (D = $3000 on entry), the frame's D kept
    phd
    pea $3000
    pld
    CALL name
    pld
.endmacro

.macro RDB src, off, dst        ; byte [src],off -> f:dst
    ldy #off
    lda [src],y
    sta f:dst
.endmacro

.macro RDW src, off, dst        ; word [src],off -> f:dst   (8-bit accumulator)
    ldy #off
    lda [src],y
    sta f:dst
    iny
    lda [src],y
    sta f:dst+1
.endmacro

.macro RDP src, off, dst        ; ptr3 [src],off -> f:dst
    RDW src, off, dst
    iny
    lda [src],y
    sta f:dst+2
.endmacro

.macro LDP src, off, dst        ; ptr3 [src],off -> frame local dst
    ldy #off
    lda [src],y
    sta <dst
    iny
    lda [src],y
    sta <dst+1
    iny
    lda [src],y
    sta <dst+2
.endmacro

.segment "CODE"
.a8
.i8

; The names of the original's bank mapping (the PC Engine's MPR windows and TAM/TMA): no window exists on the port, so each is a return that keeps A, X, Y
; and the flags, exactly as the TAM it stands for did. MapStageBankPair is below (it also tells the stream's bank).
MapBankMpr5:
MapBankMpr6:
MapBankMprN:
MapBank9AtC000_0D5A:
MapBankThreeBack117A:
RestoreBank3At8000_0D5A:
MapDemoBuffer3CD:
MapDemoBuffers3CD:
MapOverlayBanks5And6:
MapOverlayBanks5And6At:
MapOverlayBanks5And6At8021:
MapOverlayBanks8And9:
MapStageBanks:
MapStageBanksAt9307:
MapStageBanksAt95E8:
MapStageBanksLong:
RestoreStageBanks:
RestoreStageBanksLong:
SaveAndMapStageBanks:
SaveAndMapStageBanksLong:
ActByState284InBank19_0D5AMapBank:
RunBlockInBank4_0D5AMapBank:
RunCarrierInBank4_0D5AMapBank:
RunKindsInBankC0D5AMapBank:
RunLeaperInBank4_117AMapBank:
RunLiftRoomInBank4_0D5AMapBank:
RunOtherStateTableInBank19_0D5AMapBank:
RunPlatformInBank4_0D5AMapBank:
RunStateTableInBank19_0D5AMapBank:
RunThrowerInBank4_117AMapBank:
    rts

; @original MapStageBankPair 6B:inline (CLC / ADC zRamBaseBank / TAM #$20 / INC A / TAM #$40, in every StageScrollStep)
; WHAT IT DOES FOR THE GAME: A the offset above the RAM base bank: the stream's tables and code are read through the two banks that offset names.
; HOW: no window exists. When A is the stage's stream offset byte (StageRec SR_STREAM_OFF, the SetUpStageObjects pair), the object stream image is the data the
; stream reads and LevelStreamBank is made the image's ROM bank (the image is laid so its $A000-$DFFF addresses are the original's); any other offset leaves it.
; Entry: A the offset. Exit: A, X, Y and the flags as the TAM left them.
MapStageBankPair:
.a8
.i8
    php
    pha
    phx
    tax
    lda f:BgRoom+BgrValid
    beq @done
    txa
    cmp f:BgRoom+BgrStreamOff
    bne @done
    lda f:BgRoom+BgrStreamBank
    beq @done
    sta LevelStreamBank
@done:
    plx
    pla
    plp
    rts

; @original MapOverlayBank7 6B:inline (the overlay's bank 7 at $A000, mapped by InitStage after LoadStageEntry and before the set-up draws)
; WHAT IT DOES FOR THE GAME: the stage's room is loaded before its first screens are drawn; the original's mapping itself has no meaning on the port.
; HOW: BgEnsureRoom (the room's key against the loaded one: nothing at all when it is loaded), A X Y and the flags kept.
; Entry: none. Exit: A, X, Y, flags kept.
MapOverlayBank7:
MapOverlayBank7At802C:
MapOverlayBank7At80A0:
MapOverlayBank7At8044:
    php
    pha
    phx
    phy
    jsr BgEnsureRoom
    ply
    plx
    pla
    plp
    rts

; @original LoadSceneScript 69:(the kernel's scene loader)
; WHAT IT DOES FOR THE GAME: a scene's data is read from the disc into the banks. Here every table the converted code reads is its own build-time copy, the
; pictures and the stage's graphics are the build's data, loaded by the room loader / the menus / the sprite engine: the scene number is only noted.
; Entry: A the scene. Exit: A kept.
LoadSceneScript:
.a8
.i8
    sta f:BgScene
    pha
    lda #$01
    sta f:EngLoadSeen
    CALL WaitVblankDisplayOff   ; the scene's picture world and sprite profile are set up with the screen forced off (and acknowledged)
    pla
    pha
    CALL ObjSceneLoad           ; obj_NOTES N2: A the scene
    pla
    pha
    CALL MenuSceneLoad          ; scenepic_NOTES NEEDS 4: the scene's picture world
    pla
    pha
    CALL OverlaySync            ; the programs the scene put in banks $6B and $6C (OverlayWindow8000, BgPalCtx): kernel_sa1_frame.s
    pla
    rts

; BgEnsureRoom: loads the room of (zStage, zField82, zField83, zCharacter) unless that room is the loaded one.
; Entry: none. Exit: A 0 loaded (or already), A 1 no such room in the build's data (nothing changed but BgrValid cleared); X, Y changed.
BgEnsureRoom:
.a8
.i8
    lda f:BgRoom+BgrValid
    beq @load
    lda zStage
    cmp f:BgRoom+BgrStage
    bne @load
    lda zField82
    cmp f:BgRoom+BgrStep
    bne @load
    lda zField83
    cmp f:BgRoom+BgrEntry
    bne @load
    lda zCharacter
    cmp f:BgRoom+BgrCharacter
    bne @load
    ; The room is the loaded one, but the stage's own scene loads (StageEnter at a continue: stage 0's scene $12) may have selected those scenes'
    ; sprite profile (ObjSceneLoad): the stage's is put back then, and only then (ObjStageEnsure); when it is still in use the directory keeps what the
    ; section's lists put in it (StartStageLists' list runs before this call in InitStage's set-up). Only with the screen forced off, as BgLoadRoom does it:
    ; the original's bank-7 mapping also stands inside routines run in play.
    lda f:EngBlankAck
    beq @same
    CALL ObjStageEnsure
@same:
    lda #$00
    rts
@load:
    jsr BgLoadRoom
    pha
    CALL BgPalRoomEnter         ; bg_pal NEEDS 3: the map of the new room at once
    pla
    rts

; BgLoadRoom: (re)loads the room of (zStage, zField82, zField83, zCharacter), screen forced off, as bg_load_NOTES.txt section 1 says.
; Entry: none. Exit: A 0 done, A 1 no room (BgrValid 0); the screen is left OFF (FrameVideoSetup turns it on); X, Y changed.
BgLoadRoom:
.a8
.i8
    FRAME_ENTER
    lda #$00
    sta f:BgRoom+BgrValid
    CALLK WaitVblankDisplayOff
.if MODE3
    ; the native room (format_rooms.md): RoomFind (rooms.s) finds the record of (zStage, zField82, zField83, zCharacter); RoomRecPtr holds its address.
    CALLK RoomFind
    cmp #$00
    beq @found
    brl @none
@found:
    lda f:RoomRecPtr
    sta <L_room
    lda f:RoomRecPtr+1
    sta <L_room+1
    lda f:RoomRecPtr+2
    sta <L_room+2
    ; the stage's record (the object stream image, the block tables: stage data, not the room's; the native record holds neither): BgStageRecord[(slot * 2 + character) * 3]
    ldx zStage
    lda f:BgStageSlotOf,x
    cmp #$FF
    bne @sslot
    brl @none
@sslot:
    asl a
    ora zCharacter
    sta <L_t
    asl a
    clc
    adc <L_t
    tax
    lda f:BgStageRecord,x
    sta <L_stg
    lda f:BgStageRecord+1,x
    sta <L_stg+1
    lda f:BgStageRecord+2,x
    sta <L_stg+2
    ora <L_stg
    ora <L_stg+1
    bne @room_common
    brl @none
.else
    ; the stage's index: BgStageIndex[(slot * 2 + character) * 3]
    ldx zStage
    lda f:BgStageSlotOf,x
    cmp #$FF
    bne @slot
    brl @none
@slot:
    asl a
    ora zCharacter              ; zCharacter is 0 or 1
    sta <L_t
    asl a
    clc
    adc <L_t
    tax
    lda f:BgStageIndex,x
    sta <L_idx
    lda f:BgStageIndex+1,x
    sta <L_idx+1
    lda f:BgStageIndex+2,x
    sta <L_idx+2
    ora <L_idx
    ora <L_idx+1
    bne @have
    brl @none
@have:
    ; the room's cell: step * nEntries + entry, three bytes each after the two header bytes
    ldy #$01
    lda [<L_idx],y
    sta <L_t                    ; entries a step
    lda zField82
    ldy #$00
    cmp [<L_idx],y
    bcc @step
    brl @none
@step:
    lda zField83
    cmp <L_t
    bcc @entry
    brl @none
@entry:
    lda zField82
    tax
    lda #$00
    cpx #$00
    beq @m0
@m:
    clc
    adc <L_t
    dex
    bne @m
@m0:
    clc
    adc zField83
    sta <L_n
    lda #$00
    sta <L_n+1
    rep #$30
.a16
.i16
    lda <L_n
    asl a
    clc
    adc <L_n
    clc
    adc #$0002
    tay
    sep #$20
.a8
    lda [<L_idx],y
    sta <L_room
    iny
    lda [<L_idx],y
    sta <L_room+1
    iny
    lda [<L_idx],y
    sta <L_room+2
    sep #$10
.i8
    ora <L_room
    ora <L_room+1
    bne @room
    brl @none
@room:
    LDP <L_room, RR_STAGE, L_stg
.endif
@room_common:
    ; ---- the room's facts into BgRoom ----
    lda zStage
    sta f:BgRoom+BgrStage
    lda zField82
    sta f:BgRoom+BgrStep
    lda zField83
    sta f:BgRoom+BgrEntry
    lda zCharacter
    sta f:BgRoom+BgrCharacter
.if MODE3
    lda #$08                    ; every BG entry is reachable; bg_pal's palette loops cover CGRAM 0-127 (MODE3_NOTES.txt section 3). BgrObjRes is RoomLoad's (RN_OBJRES).
    sta f:BgRoom+BgrPalettes
    RDW <L_room, RN_NTILES, BgRoom+BgrTiles
    RDW <L_room, RN_TILES_LEN, BgRoom+BgrTilesLen
    lda #$00
    sta f:BgRoom+BgrScreens     ; the native record has no screens, translation table, directories, palette map, camera or raster bytes: BgrPairs .. BgrBeyond are 0
    ldx #BgrBeyond-BgrPairs     ; (BgrPairs 14 .. BgrBeyond 33 are contiguous)
@zfacts:
    sta f:BgRoom+BgrPairs,x
    dex
    bpl @zfacts
    sta f:BgRoom+BgrRegion      ; no old camera-region table (the room's own region state is rooms.s RoomRegionFrame's, from RN_REGION)
    sta f:BgRoom+BgrRegion+1
    sta f:BgRoom+BgrRegion+2
.else
    RDB <L_room, RR_NPAL, BgRoom+BgrPalettes
    lda #$00
    sta f:BgRoom+BgrObjRes
    RDB <L_room, RR_NSCREENS, BgRoom+BgrScreens
    RDW <L_room, RR_TILES_N, BgRoom+BgrTiles
    RDW <L_room, RR_PAIRS, BgRoom+BgrPairs
    RDW <L_room, RR_TILES_LEN, BgRoom+BgrTilesLen
    RDP <L_room, RR_XLAT, BgRoom+BgrXlat
    RDP <L_room, RR_SDIR, BgRoom+BgrSnesScreens
    RDP <L_room, RR_PDIR, BgRoom+BgrPceScreens
    RDP <L_room, RR_PAL, BgRoom+BgrPaletteRom
    RDP <L_room, RR_MAP, BgRoom+BgrPceToSnes
    RDP <L_room, RR_REG, BgRoom+BgrRegion
.endif
    lda #$FF
    sta f:BgRoom+BgrRegionKey
    sta f:BgRoom+BgrRegionKey+1
.if !MODE3
    RDB <L_room, RR_CAM, BgRoom+BgrCameraMode
    RDB <L_room, RR_RASTER, BgRoom+BgrRaster
    RDB <L_room, RR_BEYOND, BgRoom+BgrBeyond
.endif
    RDB <L_stg, SR_STREAM_BANK, BgRoom+BgrStreamBank
    RDB <L_stg, SR_STREAM_OFF, BgRoom+BgrStreamOff
    lda <L_stg
    sta f:BgRoom+BgrStageRec
    lda <L_stg+1
    sta f:BgRoom+BgrStageRec+1
    lda <L_stg+2
    sta f:BgRoom+BgrStageRec+2
    lda <L_room
    sta f:BgRoom+BgrRoomRec
    lda <L_room+1
    sta f:BgRoom+BgrRoomRec+1
    lda <L_room+2
    sta f:BgRoom+BgrRoomRec+2
    ; ---- the profile: stage 0 is one screen with the horses resident (SNES_PLAN 12.3, 17) ----
    lda zStage
    bne @general
    lda #ENG_PROFILE_STAGE0
    sta f:EngSceneKind
    sta f:BgRoom+BgrProfile
    rep #$20
.a16
    lda #$0000
    sta f:BgRoom+BgrVramTiles
.if MODE3
    lda #$3000                  ; MODE3_NOTES.txt section 2: tiles $0000-$2FFF (384 of 32 words), map $3000-$3FFF, OBJ $4000-$7FFF
.else
    lda #$1000
.endif
    sta f:BgRoom+BgrVramMap
    sep #$20
.a8
.if MODE3
    lda #$33                    ; BG1SC: ($3000 >> 10) << 2 | 3 (64 x 64)
    sta f:EngPpu+PPU_BG1SC
    lda #$00                    ; BG12NBA: BG1 characters at $0000 (BG2 unused: the HUD is sprites)
    sta f:EngPpu+PPU_BG12NBA
.else
    lda #$13                    ; BG1SC: map at word $1000, 64 x 64
    sta f:EngPpu+PPU_BG1SC
    lda #$30                    ; BG2SC: the HUD's map at word $3000, 32 x 32
    sta f:EngPpu+PPU_BG2SC
    lda #$20                    ; BG12NBA: BG1 characters at $0000, BG2 at $2000
    sta f:EngPpu+PPU_BG12NBA
.endif
    bra @profile
@general:
    lda #ENG_PROFILE_GENERAL
    sta f:EngSceneKind
    sta f:BgRoom+BgrProfile
    rep #$20
.a16
    lda #$0000
    sta f:BgRoom+BgrVramTiles
.if MODE3
    lda #$5000                  ; MODE3_NOTES.txt section 2: tiles $0000-$4FFF (640 of 32 words), map $5000-$5FFF, OBJ $6000-$7FFF
.else
    lda #$3000
.endif
    sta f:BgRoom+BgrVramMap
    sep #$20
.a8
.if MODE3
    lda #$53                    ; BG1SC: ($5000 >> 10) << 2 | 3 (64 x 64)
    sta f:EngPpu+PPU_BG1SC
    lda #$00                    ; BG12NBA: BG1 characters at $0000
    sta f:EngPpu+PPU_BG12NBA
.else
    lda #$33
    sta f:EngPpu+PPU_BG1SC
    lda #$50
    sta f:EngPpu+PPU_BG2SC
    lda #$40
    sta f:EngPpu+PPU_BG12NBA
.endif
@profile:
.if MODE3
    lda #$03                    ; BG mode 3: BG1 8 bits a pixel (ppu/io.cpp updateVideoMode case 3)
.else
    lda #$01
.endif
    sta f:EngPpu+PPU_BGMODE
    lda #$01
    sta f:EngPpuDirty
.if MODE3
    ; ---- the native room: tiles, the BG1 map cleared, the CGRAM image, the block table and collision words, the effect, script and region state (rooms.s RoomLoad) ----
    CALLK RoomLoad
.else
    ; ---- the tiles to VRAM (bulk, the screen is off) ----
    rep #$20
.a16
    lda f:BgRoom+BgrTilesLen
    sta <L_n
    beq @notiles
    sep #$20
.a8
    ldy #RR_TILES
    lda [<L_room],y
    sta f:EngVqArg+2
    iny
    lda [<L_room],y
    sta f:EngVqArg+3
    iny
    lda [<L_room],y
    sta f:EngVqArg+4
    lda <L_n
    sta f:EngVqArg+5
    lda <L_n+1
    sta f:EngVqArg+6
    rep #$20
.a16
    lda f:BgRoom+BgrVramTiles
    ora #$8000                  ; bit 15: the source is rondo.msu (the tiles are an MSU unit: source bank = virtual bank, source word = offset; kernel_scpu_main.s BulkRun)
    sta f:EngVqArg
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    sep #$20
.a8
    ldx #VQ_BULK
    CALLK VqAdd
    CALLK BulkSubmit
    rep #$20                    ; (both paths into @notiles arrive with a 16-bit accumulator: the branch above comes with it)
.a16
@notiles:
    sep #$20
.a8
    ; ---- the BG1 map cleared (tile 0): four records of 2,048 bytes ----
    lda #$00
    sta <L_t                    ; record counter
@clr:
    rep #$20
.a16
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    lda f:BgRoom+BgrVramMap
    ldx <L_t
    beq @clrat
@clradd:
    clc
    adc #$0400
    dex
    bne @clradd
@clrat:
    sta f:EngVqArg
    lda #.loword(BgZero)
    sta f:EngVqArg+2
    lda #$0800
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #.bankbyte(BgZero)
    sta f:EngVqArg+4
    ldx #VQ_BULK
    CALLK VqAdd
    inc <L_t
    lda <L_t
    cmp #$04
    bcc @clr
    CALLK BulkSubmit
    ; ---- the palettes: the room's start colours into EngCgram, marked dirty ----
    lda f:BgRoom+BgrPalettes
    cmp #$09
    bcc @npal
    lda #$08
@npal:
    sta <L_t+1
    rep #$20
.a16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a                       ; 32 bytes a palette
    sta <L_n
    sep #$20
.a8
    LDP <L_room, RR_PAL, L_src  ; the room's start colours are MSU data: the S-CPU copies them into EngCgram (MsuFetch)
    lda <L_src+2
    sta f:EngMsuArg
    lda <L_src
    sta f:EngMsuArg+1
    lda <L_src+1
    sta f:EngMsuArg+2
    rep #$20
.a16
    lda #.loword(EngCgram)
    sta f:EngMsuArg+3
    lda <L_n
    sta f:EngMsuArg+6
    sep #$20
.a8
    lda #.bankbyte(EngCgram)
    sta f:EngMsuArg+5
    CALLK MsuFetch
    lda #$00
    sta <L_t
@dirty:
    lda <L_t
    CALLK PalDirty
    inc <L_t
    lda <L_t
    cmp <L_t+1
    bcc @dirty
.endif
    ; ---- the game's state the original's loader set ----
    ldy #SR_STREAM_BANK         ; the stage's object stream image (16 KB, MSU data) is copied to $42:A000; LevelStreamBank = $42 keeps the original's $A000-$DFFF addresses
    lda [<L_stg],y
    beq @nostream
    sta LevelStreamBank
    LDP <L_stg, SR_STREAM, L_src
    lda <L_src+2
    sta f:EngMsuArg
    lda <L_src
    sta f:EngMsuArg+1
    lda <L_src+1
    sta f:EngMsuArg+2
    lda #$00
    sta f:EngMsuArg+3
    lda #$A0
    sta f:EngMsuArg+4
    lda #$42
    sta f:EngMsuArg+5
    lda #$00
    sta f:EngMsuArg+6
    lda #$40
    sta f:EngMsuArg+7
    CALLK MsuFetch
@nostream:
.ifdef StageBlockTiles
    ldy #SR_BLOCKTAB_LEN        ; the stage's block tables are MSU data: copied into StageBlockTiles by the S-CPU (MsuFetch)
    lda [<L_stg],y
    sta f:EngMsuArg+6
    iny
    lda [<L_stg],y
    sta f:EngMsuArg+7
    ora f:EngMsuArg+6
    beq @btdone
    LDP <L_stg, SR_BLOCKTAB, L_src
    lda <L_src+2
    sta f:EngMsuArg
    lda <L_src
    sta f:EngMsuArg+1
    lda <L_src+1
    sta f:EngMsuArg+2
    rep #$20
.a16
    lda #.loword(StageBlockTiles)
    sta f:EngMsuArg+3
    sep #$20
.a8
    lda #.bankbyte(StageBlockTiles)
    sta f:EngMsuArg+5
    CALLK MsuFetch
@btdone:
.endif
.if !MODE3                      ; (RoomLoad cleared TerrainMap and TerrainList)
    ; ---- the terrain copies start empty: the game's set-up draws, bg_map copies, ExpandStageLists fills the list ----
    rep #$30
.a16
.i16
    ldx #$0000
    lda #$0000
@tm:
    sta f:TerrainMap,x
    inx
    inx
    cpx #$2000
    bne @tm
    ldx #$0000
@tl:
    sta f:TerrainList,x
    inx
    inx
    cpx #$0300
    bne @tl
    sep #$30
.a8
.i8
.endif
    lda #$01
    sta f:BgRoom+BgrValid
    lda #$01
    sta f:EngLoadSeen
    CALLK BgfxRoomLoaded        ; bgfx_NOTES NEEDS 3: every dynamic tile in its start state
    CALLK ObjStageLoad          ; obj_NOTES N2: the sprite profile of (BgrStage, BgrCharacter), screen still off
    FRAME_LEAVE
    lda #$00
    rts
@none:
    lda #$00
    sta f:BgRoom+BgrValid
    FRAME_LEAVE
    lda #$01
    rts

; BgXlatPce: a PCE tilemap word to the SNES map word of the loaded room (binary search of BgrXlat; 0 when the word is not in the room).
; Entry: A the PCE word's low byte, Y its high byte. Exit: A the SNES word's low byte, Y its high byte; X kept; EngTmp+6..7 changed.
BgXlatPce:
.a8
.i8
.if MODE3
    lda #$00                    ; the native rooms hold SNES map words made at build time: no PC Engine word is translated at run time (format_rooms.md section 4)
    tay
    rts
.endif
    phx
    sta f:EngTmp+6              ; the key
    tya
    sta f:EngTmp+7
    FRAME_ENTER
    lda f:BgRoom+BgrValid
    bne @valid
    brl @zero
@valid:
    lda f:BgRoom+BgrXlat
    sta <L_src
    lda f:BgRoom+BgrXlat+1
    sta <L_src+1
    lda f:BgRoom+BgrXlat+2
    sta <L_src+2
    rep #$30
.a16
.i16
    lda f:BgRoom+BgrPairs
    beq @zero16
    sta <L_n                    ; hi, exclusive
    stz <L_t                    ; lo
@search:
    lda <L_t
    cmp <L_n
    bcs @zero16
    clc
    adc <L_n
    lsr a
    sta <L_t+2                  ; mid
    asl a
    asl a                       ; mid * 4
    tay
    lda [<L_src],y
    cmp f:EngTmp+6
    beq @found
    bcc @less
    lda <L_t+2
    sta <L_n
    bra @search
@less:
    lda <L_t+2
    inc a
    sta <L_t
    bra @search
@found:
    iny
    iny
    lda [<L_src],y
    sta f:EngTmp+6
    sep #$30
.a8
.i8
    bra @out
@zero16:
.a16
.i16
    sep #$30
.a8
.i8
@zero:
    lda #$00
    sta f:EngTmp+6
    sta f:EngTmp+7
@out:
    FRAME_LEAVE
    lda f:EngTmp+7
    tay
    lda f:EngTmp+6
    plx
    rts

BgZero:
    .res 2048, 0
