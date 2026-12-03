; asm/rondo/menu/attract_objects.s converted for the SA-1: the title overlay's entries and the scene objects' dispatch by kind.
; Conventions: snes/game/player_input.s head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export TitleScreenEntry, AttractEntry, SceneObjectsEntry, StepSceneObjects, DispatchSceneObject

.segment "CODE"
.a8
.i8

; The scene objects' handlers by kind (kind 1 first): the overlay's table at 6B:898A. Kind 1's word ($A000) is GlyphObjectByState: the attract
; step maps RAM bank zRamBaseBank + 7 (6F) at $A000 (AttractStep, title_steps.s), and 6F:A000 there is the glyph objects' state dispatch
; (asm/rondo/menu/glyph_reveal.s), not the player's program; the others are attract.s's routines, written by the build as the routines' own addresses.
; @disc load scene
; @disc code KindTable 6B:898A 19 map=8000:6B,A000:6F,C000:6E pick=A000:GlyphObjectByState

; @original TitleScreenEntry 6B:8003
; WHAT IT DOES: The title overlay's entry for the logo mode's frame: runs TitleScreenStep.
; HOW: One jump (CALL, then return).
; Entry: Y kept. Exit: as TitleScreenStep.
TitleScreenEntry:
.a8
.i8
    JUMP TitleScreenStep

; @original AttractEntry 6B:8006
; WHAT IT DOES: The overlay's entry for the attract mode's frame: runs AttractStep.
; HOW: One jump (CALL, then return).
; Entry: Y kept. Exit: as AttractStep.
AttractEntry:
.a8
.i8
    JUMP AttractStep

; @original SceneObjectsEntry 6B:8009
; WHAT IT DOES: The overlay's entry for a frame of the scene's objects: runs StepSceneObjects.
; HOW: One jump, here in this file.
; Entry: nothing. Exit: as StepSceneObjects.
SceneObjectsEntry:
.a8
.i8
    jmp StepSceneObjects

; @original StepSceneObjects 6B:896B
; WHAT IT DOES: Runs every scene object that has a kind: a loop over the 88 slots, each with a kind sent to its handler.
; HOW: X from 0 to $58, as the original.
; Entry: nothing. Exit: X $58, Z and C set, N clear (the loop's last compare); A the last slot's kind or what its handler left;
; Y and V as the last handler left them.
StepSceneObjects:
.a8
.i8
    ldx #$00
StepSceneObjects_at1:
    lda OBJ_KIND,x
    beq StepSceneObjects_at0
    jsr DispatchSceneObject
StepSceneObjects_at0:
    inx
    cpx #$58
    bne StepSceneObjects_at1
    rts

; @original DispatchSceneObject 6B:897A
; WHAT IT DOES: Sends a scene object to the handler its kind names: the table holds one address per kind, kind 1 first.
; HOW: The table's word into zTemp00-01 and a jump through them, as the original (a table of this file's near stubs, so the jump stays in the bank).
; Y the index, X the object. A handler this overlay's C does not hold runs as the original code.
; Entry: A the kind (not zero), X the object. Exit: as the handler leaves them.
DispatchSceneObject:
.a8
.i8
    dec a
    asl a
    tay
    lda KindTable,y
    sta <zTemp00
    lda KindTable+1,y
    sta <zTemp01
    jmp (zTemp00)
