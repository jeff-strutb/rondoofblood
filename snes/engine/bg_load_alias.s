; bg_load: the names of the original's overlay copies whose bytes are another routine's (HWROUTINES.txt: "as X", "the same bytes", "copy in the program at ...").
; One native routine, every copy's name an entry to it (ENGINE.md section 4): each entry is a JUMP to the routine the copy repeats. SA-1 code, game conventions.
; (The converters now define ExpandStageLists031F ... 1CEF and ExpandStageVramRuns031E ... 1CEE themselves: not repeated here.)
; Copies of programs the game never loads (codemap.unloaded_programs: 026D, 031D, 043D, ... the programs of sectors 026F, 031F, 043F, 064F, 10DF, 122F, 1A2F, 1B8F,
; 1CEF) read their own table addresses in the original; those tables are dead data and nothing reaches the copy, so the entry stands for the sibling that is converted.

.p816
.include "state.inc"

.export TerrainTileRead026F, TerrainTileRead0320
.export BlendStageTileRows026E, CopyTileBlockToVram10C5, CopyTileBlockToVram12D5, ClearVramRows031F
.export MaskVramRowsRandom026F, MaskVramRowsRandom031F
.export SetVramAddresses026F, SetVramAddresses031F, SetVramAddresses152D, SetVramAddresses3CD
.export SetVramWriteAddress152D, SetVramWriteAddress3CD, StageEntryB3CD
.export VramListFromIndex, VramListFromTable0441, VramListFromTable0651, VramListFromTable1231, VramListFromTable1A31, VramListFromTable1B91
.export VramListFromTable1CF1, VramListFromTable25F7, VramListFromTableA, VramListFromTableB, VramListFromTableC, VramListFromTableD
.export VramListFromTableE, VramListFromTableF, VramListFromTableG, VramListFromTableH, VramListFromTableI, VramListFromTableJ
.export VramListFromTableK, VramListFromTableL, VramListFromTableM, VramListFromTableN, VramListFromTableO, VramListFromTableP
.export VramListFromTableQ, VramListFromTableR, VramListFromTableS, VramListFromTableT, VramListFromTableU, VramListFromTableV
.export VramListFromTableW

.segment "CODE"
.a8
.i8

; @original TerrainTileRead026F 026F:6A1 (and TerrainTileRead0320 0320:123)
; WHAT IT DOES: The terrain read of those stage programs. HOW: TerrainTileRead (terrain.s), the port's terrain read; the programs' own handler tables are the
; ones terrain.s's TerrainTileHandler reads.
TerrainTileRead026F:
TerrainTileRead0320:
    JUMP TerrainTileRead

; The VRAM word routines the overlay copies repeat (their owners' generic routines: bg_map's tile and map edits).
; @original BlendStageTileRows026E 026E:53A
BlendStageTileRows026E:
    JUMP BlendStageTileRows
; @original CopyTileBlockToVram10C5 10C5:390 (and CopyTileBlockToVram12D5 12D5:389)
CopyTileBlockToVram10C5:
CopyTileBlockToVram12D5:
    JUMP CopyTileBlockToVram
; @original ClearVramRows031F 031F:5FE
ClearVramRows031F:
    JUMP ClearVramRows
; @original MaskVramRowsRandom026F 026F:06F (and MaskVramRowsRandom031F 031F:063)
MaskVramRowsRandom026F:
MaskVramRowsRandom031F:
    JUMP MaskVramRowsRandom
; @original SetVramAddresses026F 026F:33B (and SetVramAddresses031F 031F:61C, SetVramAddresses152D 152F:415, SetVramAddresses3CD 03CF:410)
SetVramAddresses026F:
SetVramAddresses031F:
SetVramAddresses152D:
SetVramAddresses3CD:
    JUMP SetVramAddresses
; @original SetVramWriteAddress152D 152F:41E (and SetVramWriteAddress3CD 03CF:419)
SetVramWriteAddress152D:
SetVramWriteAddress3CD:
    JUMP SetVramWriteAddress12CF

; @original VramListFromIndex 0111 and the overlays' VramListFromTable* (A..W, 0441, 0651, 1231, 1A31, 1B91, 1CF1, 25F7)
; WHAT IT DOES FOR THE GAME: starts the VRAM list the overlay's table names by number A (a number of $80 or more picks the overlay's second table): the graphics
; the game loads while it plays (a boss's, an item's, the player's pose cells, a stage's animation frames) or at a section's start.
; HOW: the list is a PC Engine VRAM command stream and is never interpreted. The background's own tiles are the room's (BgLoadRoom loaded them with the screen
; off), so a list of background data needs nothing here; a list that names sprite patterns is the sprite engine's data: `ObjLoadList` (obj_cells) gets the
; original's list number in A, the stage from BgRoom (BgrStage, BgrStep). Entry: A the list number. Exit: as ObjLoadList.
VramListFromIndex:
VramListFromTable0441:
VramListFromTable0651:
VramListFromTable1231:
VramListFromTable1A31:
VramListFromTable1B91:
VramListFromTable1CF1:
VramListFromTable25F7:
VramListFromTableA:
VramListFromTableB:
VramListFromTableC:
VramListFromTableD:
VramListFromTableE:
VramListFromTableF:
VramListFromTableG:
VramListFromTableH:
VramListFromTableI:
VramListFromTableJ:
VramListFromTableK:
VramListFromTableL:
VramListFromTableM:
VramListFromTableN:
VramListFromTableO:
VramListFromTableP:
VramListFromTableQ:
VramListFromTableR:
VramListFromTableS:
VramListFromTableT:
VramListFromTableU:
VramListFromTableV:
VramListFromTableW:
    pha
    CALL ScenePicList           ; scenepic_NOTES NEEDS 5: C clear = a scene picture's list, drawn
    bcs @obj
    cmp #$00
    bne @obj                    ; drawn, and the list names sprite patterns too
    pla
    rts
@obj:
    pla
    JUMP ObjLoadList

; @original StageEntryB3CD 03CD:003 (a jump to $0000, the hardware page, where no code is: the entry of the build that has no routine)
StageEntryB3CD:
    rts
