; The window at $8000: asm/rondo/include/ram.inc OverlayEntry0-3 ($8000, $8003, $8006, $8009), OverlayTerrainLookup ($800C), OverlayTerrainLookupAlt ($800F).
; In the original these six addresses are the 3-byte JMP vectors at the head of whichever program the last scene load put at $8000. In the port the scene load
; (kernel_sa1_frame.s OverlaySync) sets the byte OverlayWindow8000 to the scene's program (snes/game/overlay_windows.inc), and each entry here goes through that
; program's row of a ROM vector table: six tables (one per vector), each with a long address per program, built below from the program's converted routines.
; Design: the target's long entry (name__L, its data bank set) is entered by an RTL from a frame built on the stack under a return frame to this entry, as a JSL
; through the table would; A, X, Y, D and P reach the target as the caller left them. A program with no converted routine for a vector, or no program (0), has
; OverlayWindowNoTarget in that row (a halt).

.p816
.include "state.inc"
.include "overlay_windows.inc"
.export OverlayEntry0, OverlayEntry1, OverlayEntry2, OverlayEntry3, OverlayTerrainLookup, OverlayTerrainLookupAlt

.segment "CODE"
.a8
.i8

; The programs' rows: 0 (none) to the last id of overlay_windows.inc.
WINDOW_ROWS = OVLWIN_LAST + 1

; Reached for a vector the program at $8000 has no converted routine for (or no program set): halts, so the missing target is found at once.
OverlayWindowNoTarget:
    brk $00                     ; the halt screen (HALT BRK, with the mode, stage and sub-mode: kernel_halt.s), not a silent stop

; The dispatch of one vector: a return frame to `ret` (bank, then the address less one, as JSL pushes it), three bytes for the target's frame, P, A and X
; kept above them; the program's row of the three byte tables written into the target frame (the address less one: RTL adds one to the 16-bit PC only,
; so the bank byte is the target's own); X, A and P back; RTL to the target, whose RTL comes back to `ret` and on to the caller's RTS.
; Stack after PHX (8-bit A and X): 1 X, 2 A, 3 P, 4-6 the target frame (low, high, bank), 7-9 the return frame.
.macro WINDOW_GO lo, hi, bank
.local ret
    phk
    per ret-1
    phk
    phk
    phk
    php
    pha
    phx
    ldx OverlayWindow8000
    lda f:lo,x
    sta 4,s
    lda f:hi,x
    sta 5,s
    lda f:bank,x
    sta 6,s
    plx
    pla
    plp
    rtl
ret:
    rts
.endmacro

; @original OverlayEntry0 6B:8000
; WHAT IT DOES: Vector 0 of the program at $8000 (the mode/frame entry): goes to that program's routine.
; HOW: WINDOW_GO through Window0Lo/Hi/Bank by OverlayWindow8000.
; Entry: A and X 8-bit, the rest as the program's routine takes them. Exit: as its routine.
OverlayEntry0:
.a8
.i8
    WINDOW_GO Window0Lo, Window0Hi, Window0Bank

; @original OverlayEntry1 6B:8003
; WHAT IT DOES: Vector 1 of the program at $8000: goes to that program's routine.
; HOW: WINDOW_GO through Window1Lo/Hi/Bank.
; Entry: A and X 8-bit, the rest as the program's routine takes them. Exit: as its routine.
OverlayEntry1:
.a8
.i8
    WINDOW_GO Window1Lo, Window1Hi, Window1Bank

; @original OverlayEntry2 6B:8006
; WHAT IT DOES: Vector 2 of the program at $8000: goes to that program's routine.
; HOW: WINDOW_GO through Window2Lo/Hi/Bank.
; Entry: A and X 8-bit, the rest as the program's routine takes them. Exit: as its routine.
OverlayEntry2:
.a8
.i8
    WINDOW_GO Window2Lo, Window2Hi, Window2Bank

; @original OverlayEntry3 6B:8009
; WHAT IT DOES: Vector 3 of the program at $8000: goes to that program's routine.
; HOW: WINDOW_GO through Window3Lo/Hi/Bank.
; Entry: A and X 8-bit, the rest as the program's routine takes them. Exit: as its routine.
OverlayEntry3:
.a8
.i8
    WINDOW_GO Window3Lo, Window3Hi, Window3Bank

; @original OverlayTerrainLookup 6B:800C
; WHAT IT DOES: Vector 4 of the program at $8000 (the first terrain lookup): goes to that program's routine.
; HOW: WINDOW_GO through Window4Lo/Hi/Bank.
; Entry: A and X 8-bit, the rest as the program's routine takes them. Exit: as its routine.
OverlayTerrainLookup:
.a8
.i8
    WINDOW_GO Window4Lo, Window4Hi, Window4Bank

; @original OverlayTerrainLookupAlt 6B:800F
; WHAT IT DOES: Vector 5 of the program at $8000 (the second terrain lookup): goes to that program's routine.
; HOW: WINDOW_GO through Window5Lo/Hi/Bank.
; Entry: A and X 8-bit, the rest as the program's routine takes them. Exit: as its routine.
OverlayTerrainLookupAlt:
.a8
.i8
    WINDOW_GO Window5Lo, Window5Hi, Window5Bank

; Each program's vectors: W<vector>_<program id> = the long entry of the converted routine its JMP reaches (the routine itself, or the one its vector jumps to).
; Every stage program's vector 0 (but 024D's) jumps to the one stage frame at $8018, identical code on the disc: StageVec8000_050D.

W0_1  = TitleEntry__L
W0_2  = VecRunListChannels00C5__L
W0_3  = VecRunListChannels0111__L
W0_4  = StageModeStep026D__L
W0_6  = StageModeStep026D__L
W0_8  = StageEntryA3CD__L
W0_11 = StageVec8000_050D__L
W0_12 = StageVec8000_050D__L
W0_15 = StageVec8000_050D__L
W0_16 = StageVec8000_050D__L
W0_17 = StageVec8000_050D__L
W0_18 = StageVec8000_050D__L
W0_19 = StageVec8000_050D__L
W0_20 = StageVec8000_050D__L
W0_21 = StageVec8000_050D__L
W0_22 = StageVec8000_050D__L
W0_23 = StageVec8000_050D__L
W0_24 = StageVec8000_050D__L
W0_25 = StageVec8000_050D__L
W0_26 = StageVec8000_050D__L
W0_27 = StageVec8000_050D__L
W0_28 = StageVec8000_050D__L
W0_29 = StageVec8000_050D__L
W0_31 = StageVec8000_050D__L
W0_34 = StageVec8000_050D__L
W0_35 = StageVec8000_050D__L
W0_38 = StageEntryA152D__L
W0_40 = StageVec8000_050D__L
W0_41 = StageVec8000_050D__L
W0_43 = StageVec8000_050D__L
W0_55 = EndingStep__L
W0_56 = Scene58Step__L
W0_57 = Scene5CStep__L
W0_58 = Scene02Step__L
W0_59 = Scene0AStep__L
W0_60 = Scene0CStep__L
W0_61 = Scene0EStep__L
W0_62 = Scene5AStep__L

W1_1  = TitleScreenEntry__L
W1_2  = VecEffectStep00C5__L
W1_3  = EndingEffectEntry__L
W1_5  = RunScriptSlotsByPause__L
W1_10 = EffectStep0441__L
W1_14 = EffectStep0651__L
W1_33 = EffectStep1231__L
W1_37 = VecEffectStep14E1__L
W1_38 = StageEntryB152D__L
W1_39 = VecEffectStep1531__L
W1_42 = EffectStep1845__L
W1_45 = EffectStep1A31__L
W1_46 = EffectStep1AA0__L
W1_48 = EffectStep1B91__L
W1_49 = EffectStep1C2F__L
W1_51 = EffectStep1CF1__L
W1_52 = EffectStep1DDA__L
W1_53 = EffectStep25F7__L
W1_54 = SceneEffectsVecStep__L

W2_1  = AttractEntry__L
W2_2  = VecVramListRun__L
W2_3  = SceneVec8006_0111__L
W2_4  = StageVecTileRead026D__L
W2_6  = StageVecTileRead026D__L
W2_7  = StageVecTileRead031D__L
W2_8  = StageEntryC3CD__L
W2_11 = StageVec8006_050D__L
W2_12 = StageTileReadVector9991__L
W2_15 = StageVec8006_071D__L
W2_37 = VecVramListRun14E1__L
W2_38 = StageEntryC152D__L
W2_39 = VecVramListRun1531__L

W3_1  = SceneObjectsEntry__L
W3_2  = RunListChannels00C5__L
W3_3  = RunListChannels0111__L
W3_4  = StageVec8009_024D__L
W3_6  = StageVecClearStageBitRows026D__L
W3_7  = StageVecClearStageBitRows031D__L
W3_8  = StageEntryD3CD__L
W3_38 = StageEntryD152D__L

W4_1  = StageLoadVec800C_00C1__L
W4_4  = StageVecTerrainLookup026D__L
W4_6  = StageVecTerrainLookup026D__L
W4_7  = StageVecTerrainLookup031D__L
W4_8  = StageEntryE3CD__L
W4_9  = TerrainLookup0440__L
W4_11 = StageVec800C_050D__L
W4_12 = ProbeBoxes05C0__L
W4_13 = TerrainLookup064F__L
W4_15 = StageVec800C_071D__L
W4_16 = TerrainLookupC__L
W4_17 = ProbeBoxes0880__L
W4_18 = TerrainLookupD__L
W4_19 = ProbeBoxes09E0__L
W4_20 = TerrainLookupE__L
W4_21 = ProbeBoxes0B40__L
W4_22 = TerrainLookupF__L
W4_23 = ProbeBoxes0CA0__L
W4_24 = TerrainLookupG__L
W4_25 = ProbeBoxes0E00__L
W4_26 = TerrainLookupH__L
W4_27 = ProbeBoxes0F60__L
W4_28 = TerrainLookupI__L
W4_29 = ProbeBoxes10C0__L
W4_30 = TerrainLookup10E0__L
W4_31 = TerrainLookupJ__L
W4_32 = TerrainLookup122F__L
W4_34 = StageVec800C_12CD__L
W4_35 = ProbeBoxes13F0__L
W4_36 = StageProbePoints14DD__L
W4_38 = StageSubModeStep152D__L
W4_40 = TerrainLookupK__L
W4_41 = ProbeBoxes16C0__L
W4_43 = ProbeBoxes18D0__L
W4_44 = TerrainLookup1A2F__L
W4_47 = TerrainLookup1B8F__L
W4_50 = TerrainLookup1CEF__L

W5_1  = TitleStep__L
W5_4  = StageVecTerrainLookupAlt026D__L
W5_6  = StageVecTerrainLookupAlt026D__L
W5_7  = StageVecTerrainLookupAlt031D__L
W5_8  = StageEntryF3CD__L
W5_9  = TerrainLookupAlt0440__L
W5_11 = StageVec800F_050D__L
W5_12 = ProbeBoxesFlagged05C0__L
W5_13 = TerrainLookupAlt064F__L
W5_15 = StageVec800F_071D__L
W5_16 = TerrainLookupAltC__L
W5_17 = ProbeBoxesFlagged0880__L
W5_18 = TerrainLookupAltD__L
W5_19 = ProbeBoxesFlagged09E0__L
W5_20 = TerrainLookupAltE__L
W5_21 = ProbeBoxesFlagged0B40__L
W5_22 = TerrainLookupAltF__L
W5_23 = ProbeBoxesFlagged0CA0__L
W5_24 = TerrainLookupAltG__L
W5_25 = ProbeBoxesFlagged0E00__L
W5_26 = TerrainLookupAltH__L
W5_27 = ProbeBoxesFlagged0F60__L
W5_28 = TerrainLookupAltI__L
W5_29 = ProbeBoxesFlagged10C0__L
W5_30 = TerrainLookupAlt10E0__L
W5_31 = TerrainLookupAltJ__L
W5_32 = TerrainLookupAlt122F__L
W5_34 = StageVec800F_12CD__L
W5_35 = ProbeBoxesFlagged13F0__L
W5_36 = StageProbeAgain14DD__L
W5_40 = TerrainLookupAltK__L
W5_41 = ProbeBoxesFlagged16C0__L
W5_43 = ProbeBoxesFlagged18D0__L
W5_44 = TerrainLookupAlt1A2F__L
W5_47 = TerrainLookupAlt1B8F__L
W5_50 = TerrainLookupAlt1CEF__L

; One byte table of a vector's rows: part 0 the target's address less one, low byte; 1 its high byte; 2 the target's bank.
.macro WINDOW_TABLE vec, part
.repeat WINDOW_ROWS, i
.if .defined(.ident(.sprintf("W%d_%d", vec, i)))
WINDOW_BYTE .ident(.sprintf("W%d_%d", vec, i)), part
.else
WINDOW_BYTE OverlayWindowNoTarget, part
.endif
.endrepeat
.endmacro

.macro WINDOW_BYTE target, part
.if part = 0
    .byte <(target-1)
.elseif part = 1
    .byte >(target-1)
.else
    .byte ^target
.endif
.endmacro

Window0Lo:   WINDOW_TABLE 0, 0
Window0Hi:   WINDOW_TABLE 0, 1
Window0Bank: WINDOW_TABLE 0, 2
Window1Lo:   WINDOW_TABLE 1, 0
Window1Hi:   WINDOW_TABLE 1, 1
Window1Bank: WINDOW_TABLE 1, 2
Window2Lo:   WINDOW_TABLE 2, 0
Window2Hi:   WINDOW_TABLE 2, 1
Window2Bank: WINDOW_TABLE 2, 2
Window3Lo:   WINDOW_TABLE 3, 0
Window3Hi:   WINDOW_TABLE 3, 1
Window3Bank: WINDOW_TABLE 3, 2
Window4Lo:   WINDOW_TABLE 4, 0
Window4Hi:   WINDOW_TABLE 4, 1
Window4Bank: WINDOW_TABLE 4, 2
Window5Lo:   WINDOW_TABLE 5, 0
Window5Hi:   WINDOW_TABLE 5, 1
Window5Bank: WINDOW_TABLE 5, 2
