; The list channels' and script slots' starts the player's code calls: asm/rondo/system/channels.s converted
; for the SA-1, with the kernel's vectors to them (asm/rondo/system/vectors.s). What the channels and slots
; then run (video lists, colour scripts) is not converted. Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"

.export VecStartListChannelKind2, VecStartScriptSlotKind1, StartListChannelKind1, StartListChannelKind2
.export StartScriptSlotKind1, SetScriptSlotKindAndScript, ClearScriptSlot

.segment "CODE"
.a8
.i8

; @original VecStartListChannelKind2 69:400F
; WHAT IT DOES: The kernel's vector to StartListChannelKind2. HOW: A jump.
; Entry, exit: as StartListChannelKind2.
VecStartListChannelKind2:
    jmp StartListChannelKind2

; @original VecStartScriptSlotKind1 69:4015
; WHAT IT DOES: The kernel's vector to StartScriptSlotKind1. HOW: A jump.
; Entry, exit: as StartScriptSlotKind1.
VecStartScriptSlotKind1:
    jmp StartScriptSlotKind1

; @original StartListChannelKind1 69:550F
; WHAT IT DOES: Starts a list channel of kind 1 on a list, from its start.
; HOW: ListChannelList, ListChannelKind, ListChannelPlace and ListChannelHold by channel.
; Entry: A list, X channel. Exit: A 1, N 0, Z 0. X and Y kept.
StartListChannelKind1:
    sta ListChannelList,x
    lda #$01
ListChannelKindSet:
    sta ListChannelKind,x
    stz ListChannelPlace,x
    stz ListChannelHold,x
    rts

; @original StartListChannelKind2 69:551F
; WHAT IT DOES: Starts a list channel of kind 2 on a list, from its start. HOW: As StartListChannelKind1.
; Entry: A list, X channel. Exit: A 2, N 0, Z 0. X and Y kept.
StartListChannelKind2:
    sta ListChannelList,x
    lda #$02
    bra ListChannelKindSet

; @original StartScriptSlotKind1 69:552E
; WHAT IT DOES: Starts a script slot of kind 1 on a script, everything else in it cleared (runs on into
; SetScriptSlotKindAndScript).
; HOW: ClearScriptSlot.
; Entry: A script, X slot. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind1:
    tay
    jsr ClearScriptSlot
    lda #$01

; @original SetScriptSlotKindAndScript 69:5533
; WHAT IT DOES: A script slot's kind and script. HOW: ScriptSlotKind and ScriptSlotScript by slot.
; Entry: A kind, Y script, X slot. Exit: A the script, N and Z from it. X and Y kept.
SetScriptSlotKindAndScript:
    sta ScriptSlotKind,x
    tya
    sta ScriptSlotScript,x
    rts

; @original ClearScriptSlot 69:556E
; WHAT IT DOES: Empties a script slot. HOW: STZ of its eight fields.
; Entry: X slot. Exit: all registers and flags kept.
ClearScriptSlot:
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts
