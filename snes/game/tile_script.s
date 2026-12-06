; asm/rondo/system/tile_script.s for the SA-1: DrawTileScript draws the room's own build-time script (rooms.s RoomRunScript); the original's interpreter
; (attribute ops, ascending/descending writes, RunTileScript, WriteTile) is not in the port.
; Conventions: snes/game/player_input.s head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export DrawTileScript, OverlayTileScriptsCellSet

.segment "CODE"
.a8
.i8

; @original DrawTileScript 6A:644D
; WHAT IT DOES: Draws one of the stage's tile scripts: a group and an item within it.
; HOW: The overlay's pointer at OverlayTileScripts leads to a table of groups, each
; a table of scripts. Clears the VDC's high control byte, takes the address from
; the script and runs it. The item is kept on the stack meanwhile.
; Entry: A item, Y group, stage overlay mapped, zTemp04 the attribute. Exit: as
; RunTileScript. Clobbers zTemp00-03, zTemp08-09.
; The overlay's pointer is read by its old name: it has no record.
; Native (snes/native_plan/format_rooms.md section 5): the stage's tile scripts are the room's build-time streams of (SNES word, original word), attribute ops
; folded (the original's callers leave zTemp04 to the script's own $C0-$FD ops); rooms.s RoomRunScript draws item A of group Y.
DrawTileScript:
.a8
.i8
    JUMP RoomRunScript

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
