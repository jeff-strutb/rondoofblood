; asm/rondo/system/tile_script.s converted for the SA-1: the tile script interpreter's decisions. The routines that write the video
; chip's VRAM (RunTileScript, WriteTile, SetVramFromScript, NextVramLine) are hardware and stay CALLs/JUMPs (snes/game/hw/tile_script.txt).
; Conventions: snes/game/player_input.s head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export TileOpAttributeHigh, TileOpAttributeLow, TileScriptReturn, TileOpAlternateUp, TileOpAlternateDown
.export DrawTileScript, WriteTileAscending, WriteTileDescending, AdvanceTileScript, OverlayTileScriptsCellSet

.segment "CODE"
.a8
.i8

; @original TileOpAttributeHigh 6A:6405
; WHAT IT DOES: Script ops $C0-$CF: sets the high nibble of the tile attribute, the
; palette.
; HOW: The op's low nibble shifted up, ORed with the attribute's low nibble. Then on
; into RunTileScript.
; Entry: A op. Exit: back to the loop, with Y the shifted nibble.
TileOpAttributeHigh:
.a8
.i8
    asl a
    asl a
    asl a
    asl a
    tay
    lda <zTemp04
    and #$0F
TileOpAttributeHigh_at0:
    sta <zTemp04
    tya
    ora <zTemp04
    sta <zTemp04
TileOpAttributeHigh_to_RunTileScript:
    JUMP RunTileScript

; @original TileOpAttributeLow 6A:6417
; WHAT IT DOES: Script ops $D0-$FD not otherwise taken: sets the low nibble of the
; tile attribute, the high bits of the tile number.
; HOW: The op's low nibble ORed with the attribute's high nibble. Then on into
; RunTileScript.
; Entry: A op. Exit: back to the loop, with Y the nibble.
TileOpAttributeLow:
.a8
.i8
    and #$0F
    tay
    lda <zTemp04
    and #$F0
    bra TileOpAttributeHigh_at0

; @original TileScriptReturn 6A:6420
; WHAT IT DOES: Ends a tile script: op $FF.
; HOW: Returns.
; Entry: nothing. Exit: everything kept.
TileScriptReturn:
.a8
.i8
    rts

; @original TileOpAlternateUp 6A:6421
; WHAT IT DOES: Script ops $40-$5F: a run of tiles alternating up and back, for a
; two-tile pattern.
; HOW: Next byte the first tile; WriteTileAscending, WriteTileDescending in turn. Then on
; into RunTileScript.
; @db caller
; Entry: A op. Exit: back to the loop, with Y 0.
TileOpAlternateUp:
.a8
.i8
    and #$1F
    tay
    lda (<zTemp02)
    jsr AdvanceTileScript
TileOpAlternateUp_at0:
    jsr WriteTileAscending
    dey
    beq TileOpAlternateUp_to_RunTileScript
    jsr WriteTileDescending
    dey
    bne TileOpAlternateUp_at0
    bra TileOpAlternateUp_to_RunTileScript
TileOpAlternateUp_to_RunTileScript:
    JUMP RunTileScript

; @original TileOpAlternateDown 6A:6437
; WHAT IT DOES: Script ops $60-$7F: a run of tiles alternating down and back.
; HOW: Next byte the first tile; WriteTileDescending, WriteTileAscending in turn. Then
; on into RunTileScript.
; @db caller
; Entry: A op. Exit: back to the loop, with Y 0.
TileOpAlternateDown:
.a8
.i8
    and #$1F
    tay
    lda (<zTemp02)
    jsr AdvanceTileScript
TileOpAlternateDown_at0:
    jsr WriteTileDescending
    dey
    beq TileOpAlternateDown_to_RunTileScript
    jsr WriteTileAscending
    dey
    bne TileOpAlternateDown_at0
    bra TileOpAlternateDown_to_RunTileScript
TileOpAlternateDown_to_RunTileScript:
    JUMP RunTileScript

; @original DrawTileScript 6A:644D
; WHAT IT DOES: Draws one of the stage's tile scripts: a group and an item within it.
; HOW: The overlay's pointer at OverlayTileScripts leads to a table of groups, each
; a table of scripts. Clears the VDC's high control byte, takes the address from
; the script and runs it. The item is kept on the stack meanwhile.
; Entry: A item, Y group, stage overlay mapped, zTemp04 the attribute. Exit: as
; RunTileScript. Clobbers zTemp00-03, zTemp08-09.
; The overlay's pointer is read by its old name: it has no record.
DrawTileScript:
.a8
.i8
    pha                         ; the item
    phb                         ; the data bank of the overlay's tile scripts, from OverlayTileScriptsBank, for the reads
    lda OverlayTileScriptsBank
    pha
    plb
    lda OverlayTileScripts
    sta <zTemp08
    lda OverlayTileScripts+1
    sta <zTemp09
    tya
    asl a
    tay
    lda (<zTemp08),y
    sta <zTemp00
    iny
    lda (<zTemp08),y
    sta <zTemp01
    lda 2,s                     ; the item
    asl a
    tay
    lda (<zTemp00),y
    sta <zTemp02
    iny
    lda (<zTemp00),y
    sta <zTemp03
    plb
    pla
    CALL VecClearVdcControlHigh
    CALL SetVramFromScript
    JUMP RunTileScript

; @original WriteTileAscending 6A:6509
; WHAT IT DOES: Writes a tile and gives the next one up.
; HOW: WriteTile, then adds one.
; Entry: A tile. Exit: A plus one, N and Z from it. X, Y, C, V kept.
WriteTileAscending:
.a8
.i8
    CALL WriteTile
    inc a
    rts

; @original WriteTileDescending 6A:650E
; WHAT IT DOES: Writes a tile and gives the next one down.
; HOW: WriteTile, then subtracts one.
; Entry: A tile. Exit: A minus one, N and Z from it. X, Y, C, V kept.
WriteTileDescending:
.a8
.i8
    CALL WriteTile
    dec a
    rts

; @original AdvanceTileScript 6A:6550
; WHAT IT DOES: Moves the script pointer on one byte.
; HOW: A 16-bit increment in zero page.
; Entry: zTemp02-03 pointer. Exit: N and Z from the last byte stepped. A, X, Y, C,
; V kept.
AdvanceTileScript:
.a8
.i8
    inc <zTemp02
    bne AdvanceTileScript_at0
    inc <zTemp03
AdvanceTileScript_at0:
    rts

; Not a routine of the original: the load of a stage's program at bank $6B set the word at $8014 (OverlayTileScripts) to the program's table of tile script groups.
; WHAT IT DOES: Sets OverlayTileScripts to the native address of the table of the stage scene that has just been loaded, and OverlayTileScriptsBank to this file's bank
; (DrawTileScript, RunTileScript and SetVramFromScript read the groups, items and scripts through it). A stage scene whose program holds no group table on the disc sets the cell to 0.
; A scene that is no stage scene leaves the cell as it was (the program the cell belongs to stays mapped until another stage scene loads).
; HOW: OverlayTileScriptCellTable is made by tools/snes/logic/overlaycells.py from the disc (`; @cells tilescripts`): per stage scene the scene's byte and the table's native address (3 bytes a row, $FF ends);
; the groups, the items and the scripts are copied next to it, every pointer in them (groups, items, the jump op $E0) a native address of this file's bank.
; Entry: A the scene number. Exit: A, X, Y changed.
; @cells tilescripts
OverlayTileScriptsCellSet:
.a8
.i8
    pha                         ; the scene (1,s)
    ldy #$00
@row:
    lda OverlayTileScriptCellTable,y
    cmp #$FF
    beq @out                    ; not a stage scene
    cmp 1,s
    beq @found
    iny
    iny
    iny
    bra @row
@found:
    lda OverlayTileScriptCellTable+1,y
    sta a:OverlayTileScripts
    lda OverlayTileScriptCellTable+2,y
    sta a:OverlayTileScripts+1
    phb                         ; this file's bank (the long entry sets the data bank to it): where the scripts are
    pla
    sta a:OverlayTileScriptsBank
@out:
    pla
    rts
