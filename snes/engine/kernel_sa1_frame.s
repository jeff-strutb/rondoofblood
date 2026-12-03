; The SA-1's frame (ENGINE.md section 1): what the original's frame interrupt did, in the order that shows every output when the original showed it.
; SA-1 code in the game's conventions (snes/game/CONVENTIONS.md section 3): D = $3000, M = 1, X = 1, reached with `CALL`; every access to the engine's
; BW-RAM is long (`f:`), so the data bank does not matter there.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "overlay_windows.inc"
.include "prof.inc"

.export Sa1GameFrame, Sa1Boot, KernelPad, OverlaySync


; ---- PROFILE: a diagnostic assembled only with `-D PROFILE=1` (RONDO_PROFILE=1 python3 tools/snes/build.py --game builds build/snes/rondo_prof.sfc) ----
; After each step of the frame the SA-1's latched H and V counters (HCR $2302-3, VCR $2304-5; the read of $2302 latches) are written into a BW-RAM ring: 8 frames of 256 bytes at $43:F000 ($F000-$F7FF; the scratch is at $F800-$F807, outside the ring: an earlier ring of 16 frames had the scratch inside slot 8, and the count increment then wrote through a garbage index) (frame number low byte at +0,
; the count of marks at +2, then up to 40 marks of 6 bytes from +4: step id, H word, V word, a spare byte). Scratch at $43:F800. The plain build has none of it.
.ifdef PROFILE
.macro PROF id
    phy
    ldy #id
    jsr ProfMark
    ply
.endmacro
.else
.macro PROF id
.endmacro
.endif

.segment "CODE"
.a8
.i8

; WHAT IT DOES: One video frame of the game on the SA-1: the sound driver's tick, the pad's new presses, the random number, THE GAME FRAME (the mode
; dispatch, game_mode.s), the sprite table for the next picture, then what the original's next frame interrupt did first: the video set-up (scroll,
; display control, raster effect), the colour effects' step and the VRAM list channels, then the map's and the tiles' flushes. The queues and registers
; it fills are the next blank's.
; HOW: the original's order is FrameInterrupt (interrupt.s, 0043:177): video set-up, EffectStep, RunListChannels, SoundFrameTick, joypad, NextRandom,
; FrameModeDispatch, WriteObjectSprites. The cycle is rotated so that the logic of frame k is followed by the set-up, effects and lists of k + 1
; (shown by the blank that follows), as in the original where they run right after it. The subsystems' own frame work is placed by the notes' NEEDS
; (ENGINE.md section 1 lists the final order and what each note asked for). zFrameCount is the interrupt's count of frames.
; Entry: the S-CPU's blank asked for it (EngFrameGo); queues empty. Exit: A, X, Y changed; the caller sets EngFrameDone.
Sa1GameFrame:
.a8
.i8
    inc <zFrameCount
.ifdef PROFILE
    jsr ProfBegin
.endif
    PROF 1
    jsr BudgetReset
    PROF 2
    CALL SoundFrameTick
    PROF 3
    jsr KernelPad
    PROF 4
    CALL NextRandom
    PROF 5
    CALL FrameModeDispatch
    PROF 6
    CALL WriteObjectSprites
    PROF 7
    jmp FrameTail

; WHAT IT DOES: The video part of a frame, in the order of ENGINE.md section 1 (the original's interrupt order where the notes agree with it):
;   HudSync (the HUD's set-up when a room was just loaded, screen off), FrameVideoSetup (bg_raster), HudFrame + Hud2Frame (stage profiles) or MenuFrame
;   (scene profile), FrameEffectStep (bg_pal: the palettes), then the MAP reserve is given back to the budget and FrameRunListChannels (bg_load/vlist),
;   ObjFrameTail (obj2: the cells the lists just wrote), FrameMapFlush (bg_map) and BgfxFrame (bgfx) spend it.
; Entry/Exit: as Sa1GameFrame.
FrameTail:
.a8
.i8
    jsr HudSync
    PROF 8
    CALL FrameVideoSetup
    PROF 9
    CALL BgRegionFrame          ; room2_NOTES.txt NEEDS 1: the room's palette map of the camera's region
    PROF 10
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    bne @stage
    CALL MenuFrame
    bra @palettes
@stage:
    lda f:EngHudOn
    beq @palettes
    CALL HudFrame
    CALL Hud2Frame
@palettes:
    PROF 11
    CALL FrameEffectStep
    PROF 12
    rep #$20
.a16
    lda f:EngBudget             ; the map's share comes back (BudgetReset kept it off the top)
    clc
    adc #ENG_UNITS_MAP
    sta f:EngBudget
    sep #$20
.a8
    CALL FrameRunListChannels
    PROF 13
    CALL ObjFrameTail
    PROF 14
    CALL FrameMapFlush
    PROF 15
    CALL BgfxFrame
    PROF 16
    rts

.ifdef PROFILE
; WHAT IT DOES: Starts the ring's record for this frame: its number, no marks yet.
; Entry: 8-bit. Exit: all registers and flags kept.
ProfBegin:
.a8
.i8
    php
    rep #$30
.a16
.i16
    pha
    phx
    lda <zFrameCount
    and #$0007
    xba
    tax
    sep #$20
.a8
    lda <zFrameCount
    sta f:$43F000,x
    lda #$00
    sta f:$43F002,x
    lda #$80
    sta f:$002210               ; the SA-1's timer on, linear mode: H and V counters read as one count
    rep #$30
.a16
.i16
    plx
    pla
    plp
    rts

; WHAT IT DOES: Adds a mark to this frame's record: the step id (Y) and the SA-1's latched H and V counters (HCR $2302-3, VCR $2304-5; the read of $2302 latches). At most 40 marks a frame.
; Entry: 8-bit, Y the id. Exit: all registers and flags kept.
ProfMark:
.a8
.i8
    php
    sep #$20
    lda f:$002302               ; reading HCR low latches both counters
    rep #$30
.a16
.i16
    pha
    phx
    phy
    lda <zFrameCount
    and #$0007
    xba
    tax
    lda f:$43F002,x
    and #$00FF
    cmp #40
    bcs @out
    sta f:$43F802               ; the count
    asl a
    asl a
    clc
    adc f:$43F802
    adc f:$43F802               ; count * 6
    sta f:$43F804
    txa
    sta f:$43F806               ; the record's base
    clc
    adc f:$43F804
    tax                         ; base + count * 6
    lda 1,s                     ; the id (Y)
    sep #$20
.a8
    sta f:$43F004,x
    rep #$20
.a16
    lda f:$002302
    sta f:$43F005,x
    lda f:$002304
    sta f:$43F007,x
    lda f:$43F806
    tax
    sep #$20
.a8
    lda f:$43F002,x
    inc a
    sta f:$43F002,x
@out:
    rep #$30
.a16
.i16
    ply
    plx
    pla
    plp
    rts

; The long entry the other engine files' marks call (prof.inc). Declared with .global, so the build's wrapper maker, which reads the .export lines, makes nothing of it.
.global ProfMarkLong
ProfMarkLong:
.a8
.i8
    jsr ProfMark
    rtl
.endif

; WHAT IT DOES: The SA-1's start of the game: the original's KernelStart (state zeroed, the first scenes' scripts), then frame 0's video part, so
; the first blank has something to show.
; Entry: once, from the SA-1's reset, the S-CPU's blank already running (EngWait set). Exit: A, X, Y changed.
Sa1Boot:
.a8
.i8
    jsr BudgetReset
    CALL KernelStart
    jmp FrameTail

; WHAT IT DOES: Gives the blank's budget (ENGINE.md section 1) for the frame about to be built: the vertical blank less the kernel's fixed part and the map's
; reserve, or the large off-screen allowance while the screen is forced off; the OBJ cell loads' cap is what is left after the fixed part, the map, all sixteen
; palettes and the HUD (ENG_UNITS_OBJ, engine.inc).
; Entry: none. Exit: A changed.
BudgetReset:
.a8
.i8
    lda f:EngBlankAck
    bne @off
    rep #$20
.a16
    lda #ENG_UNITS_BLANK - ENG_UNITS_FIXED - ENG_UNITS_MAP
    sta f:EngBudget
    lda #ENG_UNITS_OBJ
    sta f:EngBudgetObj
    sep #$20
.a8
    rts
@off:
    rep #$20
.a16
    lda #ENG_UNITS_OFF
    sta f:EngBudget
    sta f:EngBudgetObj
    sep #$20
.a8
    rts

; WHAT IT DOES: Sets the HUD up when a stage's room has just been loaded: HudInit, Hud2Init and BgPalHudInit (they need the screen forced off and EngSceneKind set,
; which bg_load's load has done), once for each room; in a scene profile the HUD is off (its BW-RAM is the menu's map shadow) and is set up again when a room is next
; loaded with the screen off.
; Entry: none. Exit: A, X, Y changed.
HudSync:
.a8
.i8
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    bne @stage
    lda #$00
    sta f:EngHudOn
    rts
@stage:
.if MODE3
    lda #$00                    ; MODE3_NOTES.txt section 5.5: the HUD is the original's sprites (slots 85-87, drawn by the sprite pass); no BG2 HUD is set up
    sta f:EngHudOn
    rts
.endif
    lda f:BgRoom + BgrValid
    beq @out
    lda f:EngBlankAck
    beq @out                    ; only with the screen forced off
    lda f:EngHudOn
    beq @init
    ldx #$03
@key:
    lda f:BgRoom + BgrStage,x
    cmp f:EngHudKey,x
    bne @init
    dex
    bpl @key
@out:
    rts
@init:
    ldx #$03
@save:
    lda f:BgRoom + BgrStage,x
    sta f:EngHudKey,x
    dex
    bpl @save
    CALL HudInit
    CALL Hud2Init
    CALL BgPalHudInit
    lda #$01
    sta f:EngHudOn
    rts

; WHAT IT DOES: Tells the code that is "at $8000" in the original which programs a scene load has put in the banks the frame maps there: the program of bank $6B (OverlayWindow8000,
; snes/game/overlay_windows.inc: what the window entries OverlayEntry0-3 / OverlayTerrainLookup(Alt) run) and the video overlay of bank $6C (bg_pal's BgPalCtx, through BgPalSetVideoOverlay:
; which EffectStep FrameEffectStep runs, which runners vlist's FrameRunListChannels runs). It is the ONE place that does so, called by LoadSceneScript (bg_load_room.s) after every scene load,
; because in the original the banks change only when a scene is loaded: the title program stays until a stage's scene loads its own, a demo stage's program is there in mode 3, and so on.
; HOW: OvlSceneTable is the truth of the disc (tools/snes/assets/disc.py's replay of every scene's op list: the sector that lands at the start of bank $6B and of bank $6C; a scene that writes
; neither, the picture scenes, leaves both as they were). A program with no window id (OVLWIN 0: its entries have no converted routine) leaves the window 0, which halts (OverlayWindowNoTarget)
; where the original would have run it. The stage programs by zStage are therefore the stage scenes' (StageScenes + 2): every zStage the game can enter has its row.
; The overlay's header cells are set here too, as the original's load set them: SetOverlayEffectCells (the four palette effect cells of the video overlay) and OverlayTileScriptsCellSet (the stage program's tile scripts).
; Entry: A the scene number. Exit: A, X, Y changed.
OverlaySync:
.a8
.i8
    pha
    ldx #$00
@find:
    lda f:OvlSceneTable,x
    cmp #$FF
    beq @none
    cmp 1,s
    beq @got
    inx
    inx
    inx
    inx
    bra @find
@got:
    lda f:OvlSceneTable+1,x
    sta OverlayWindow8000
    lda f:OvlSceneTable+2,x
    pha                         ; the video overlay's disc sector, low byte (2,s)
    lda f:OvlSceneTable+3,x
    pha                         ; and high byte (1,s)
    tax
    lda 2,s
    CALL BgPalSetVideoOverlay
    plx                         ; the sector again: the overlay's header cells (OverlayEffectLists ... ColourLists: effect_slots_census.s) are set from it
    pla
    CALL SetOverlayEffectCells  ; the overlays of effect_slots_census.s: carry set when it is one of them
    bcs @cellsdone
    CALL SetOverlayEffectCellsB ; those of effect_slots_census_b.s; any other sector: the cells are cleared
@cellsdone:
    lda 1,s                     ; the scene: a stage scene's program sets OverlayTileScripts (tile_script.s)
    CALL OverlayTileScriptsCellSet
@none:
    pla
    rts

; scene, OVLWIN of bank $6B's program (0 none), sector of bank $6C's video overlay (low, high)
OvlSceneTable:
    .byte $03, OVLWIN_224B_6B, <$224F, >$224F
    .byte $04, OVLWIN_00C1_6B, <$00C5, >$00C5
    .byte $07, OVLWIN_010D_6B, <$0111, >$0111
    .byte $0B, OVLWIN_23F6_6B, <$23FA, >$23FA
    .byte $0D, OVLWIN_20BC_6B, <$20C0, >$20C0
    .byte $0F, OVLWIN_1E61_6B, <$1E65, >$1E65
    .byte $12, OVLWIN_024D_6B, <$0251, >$0251
    .byte $15, OVLWIN_050D_6B, <$0511, >$0511
    .byte $18, OVLWIN_05BD_6B, <$05C1, >$05C1
    .byte $1B, OVLWIN_071D_6B, <$0721, >$0721
    .byte $1E, OVLWIN_07CD_6B, <$07D1, >$07D1
    .byte $21, OVLWIN_087D_6B, <$0881, >$0881
    .byte $24, OVLWIN_092D_6B, <$0931, >$0931
    .byte $27, OVLWIN_09DD_6B, <$09E1, >$09E1
    .byte $2A, OVLWIN_0A8D_6B, <$0A91, >$0A91
    .byte $2D, OVLWIN_0B3D_6B, <$0B41, >$0B41
    .byte $30, OVLWIN_0BED_6B, <$0BF1, >$0BF1
    .byte $33, OVLWIN_0C9D_6B, <$0CA1, >$0CA1
    .byte $36, OVLWIN_0D4D_6B, <$0D51, >$0D51
    .byte $39, OVLWIN_0DFD_6B, <$0E01, >$0E01
    .byte $3C, OVLWIN_0EAD_6B, <$0EB1, >$0EB1
    .byte $3F, OVLWIN_0F5D_6B, <$0F61, >$0F61
    .byte $42, OVLWIN_100D_6B, <$1011, >$1011
    .byte $45, OVLWIN_10BD_6B, <$10C1, >$10C1
    .byte $48, OVLWIN_116D_6B, <$1171, >$1171
    .byte $4B, OVLWIN_12CD_6B, <$12D1, >$12D1
    .byte $4E, OVLWIN_13ED_6B, <$13F1, >$13F1
    .byte $51, OVLWIN_160D_6B, <$1611, >$1611
    .byte $54, OVLWIN_16BD_6B, <$16C1, >$16C1
    .byte $57, OVLWIN_18CD_6B, <$18D1, >$18D1
    .byte $59, OVLWIN_267B_6B, <$267F, >$267F
    .byte $5B, OVLWIN_2703_6B, <$2707, >$2707
    .byte $5D, OVLWIN_25D3_6B, <$25D7, >$25D7
    .byte $5E, OVLWIN_13ED_6B, <$13F1, >$13F1
    .byte $FF, 0, 0, 0

; @original BiosExJoysns E063
; WHAT IT DOES: The game's pad bytes for the frame: BiosPadState (PadFromCpu: the pad held), BiosJoyTrigger (the new presses of pad 1 since the frame before) and BiosJoyTrigger2 (pad 2's).
; HOW: the blank keeps the raw pads (EngPadRaw, EngPadRaw2); the game's form is made here (see below); new = held and not held a frame ago.
; Entry: none. Exit: A changed.
KernelPad:
.a8
.i8
    ; The S-CPU's ReadPads stores the game's form of the pad to `f:PadFromCpu` as the S-CPU sees it: bank 0 $6F18 is its BW-RAM window (SA1_BMAPS = 3: $40:6F18), not the SA-1's
    ; ($6000 shows block 0: the game's PadFromCpu = BiosPadState is $40:0F18), so the byte the game reads was never written. The raw pads ARE in the engine's block (EngPadRaw, $41:0009,
    ; written by long address): the game's form is made here, on the SA-1, from the same table (kernel_scpu_nmi.s PadMap: $4219's B Y Select Start Up Down Left Right to I II Select Run Up Right Down Left).
    lda f:EngPadRaw+1
    tax
    lda f:PadMap,x
    sta f:PadFromCpu
    lda f:EngPadRaw2+1
    tax
    lda f:PadMap,x
    sta f:EngPad2Held
    lda f:EngPadPrev
    eor #$FF
    and f:PadFromCpu
    sta f:BiosJoyTrigger
    lda f:PadFromCpu
    sta f:EngPadPrev
    lda f:EngPad2Prev
    eor #$FF
    and f:EngPad2Held
    sta f:BiosJoyTrigger2
    lda f:EngPad2Held
    sta f:EngPad2Prev
    rts
