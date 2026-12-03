; The list channels' and script slots' starts the player's code calls: asm/rondo/system/channels.s converted
; for the SA-1, with the kernel's vectors to them (asm/rondo/system/vectors.s). What the channels and slots
; then run (video lists, colour scripts) is not converted. Conventions: snes/game/player_input.s's head.

.p816
.include "state.inc"

.export VecStartListChannelKind2, VecStartScriptSlotKind1, StartListChannelKind1, StartListChannelKind2
.export StartScriptSlotKind1, SetScriptSlotKindAndScript, ClearScriptSlot
.export ClearListChannels, StartListChannel0Kind1, StartListChannel0Kind2, StartListChannelKind3
.export StartScriptSlot0Kind1, StartScriptSlot0Kind2, StartScriptSlot0Kind3, StartScriptSlotKind3
.export StartSoleScriptSlot, StartScriptSlotKind6, StartScriptSlotKind7

.segment "CODE"
.a8
.i8

; @original VecStartListChannelKind2 69:400F
; WHAT IT DOES: The kernel's vector to StartListChannelKind2. HOW: A jump.
; Entry, exit: as StartListChannelKind2.
VecStartListChannelKind2:
.a8
.i8
    jmp StartListChannelKind2

; @original VecStartScriptSlotKind1 69:4015
; WHAT IT DOES: The kernel's vector to StartScriptSlotKind1. HOW: A jump.
; Entry, exit: as StartScriptSlotKind1.
VecStartScriptSlotKind1:
.a8
.i8
    jmp StartScriptSlotKind1

; @original StartListChannelKind1 69:550F
; WHAT IT DOES: Starts a list channel of kind 1 on a list, from its start.
; HOW: ListChannelList, ListChannelKind, ListChannelPlace and ListChannelHold by channel.
; Entry: A list, X channel. Exit: A 1, N 0, Z 0. X and Y kept.
StartListChannelKind1:
.a8
.i8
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
.a8
.i8
    sta ListChannelList,x
    lda #$02
    bra ListChannelKindSet

; @original StartScriptSlotKind1 69:552E
; WHAT IT DOES: Starts a script slot of kind 1 on a script, everything else in it cleared (runs on into
; SetScriptSlotKindAndScript).
; HOW: ClearScriptSlot.
; Entry: A script, X slot. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind1:
.a8
.i8
    tay
    jsr ClearScriptSlot
    lda #$01

; @original SetScriptSlotKindAndScript 69:5533
; WHAT IT DOES: A script slot's kind and script. HOW: ScriptSlotKind and ScriptSlotScript by slot.
; Entry: A kind, Y script, X slot. Exit: A the script, N and Z from it. X and Y kept.
SetScriptSlotKindAndScript:
.a8
.i8
    sta ScriptSlotKind,x
    tya
    sta ScriptSlotScript,x
    rts

; @original ClearScriptSlot 69:556E
; WHAT IT DOES: Empties a script slot. HOW: STZ of its eight fields.
; Entry: X slot. Exit: all registers and flags kept.
ClearScriptSlot:
.a8
.i8
    stz ScriptSlotKind,x
    stz ScriptSlotScript,x
    stz ScriptSlotField18,x
    stz ScriptSlotField24,x
    stz ScriptSlotTimer,x
    stz ScriptSlotField3C,x
    stz ScriptSlotField48,x
    stz ScriptSlotField54,x
    rts

; The rest of asm/rondo/system/channels.s. StartScriptSlotKind2 and StartScriptSlotKind4 are in snes/game/channels_b.s
; (converted before this file's rest), so they are not repeated here. The original's runs-on-into pairs (a routine
; that sets X to 0 and falls into the next) are a load of X and a branch, the next routine being above in this file.

; @original ClearListChannels 69:5506
; WHAT IT DOES: Stops every list channel and everything kept after them.
; HOW: A loop of STZ over the 127 bytes from ListChannelKind (the original's block fill from the kernel's zeros);
; the flags and X kept on the stack.
; Entry: nothing. Exit: all registers and flags kept.
ClearListChannels:
.a8
.i8
    php
    phx
    CLEAR_ORIG_3C80_127                 ; the 127 bytes from ListChannelKind, by the original's addresses
    plx
    plp
    rts

; @original StartListChannel0Kind1 69:550E
; WHAT IT DOES: Starts list channel 0 as kind 1. HOW: X to 0 and on into StartListChannelKind1.
; Entry: A list. Exit: A 1, N 0, Z 0, X 0. Y kept.
StartListChannel0Kind1:
.a8
.i8
    ldx #$00
    bra StartListChannelKind1

; @original StartListChannel0Kind2 69:551E
; WHAT IT DOES: Starts list channel 0 as kind 2. HOW: X to 0 and on into StartListChannelKind2.
; Entry: A list. Exit: A 2, N 0, Z 0, X 0. Y kept.
StartListChannel0Kind2:
.a8
.i8
    ldx #$00
    bra StartListChannelKind2

; @original StartListChannelKind3 69:5526
; WHAT IT DOES: Starts a list channel of kind 3 on a list, from its start. HOW: As StartListChannelKind1.
; Entry: A list, X channel. Exit: A 3, N 0, Z 0. X and Y kept.
StartListChannelKind3:
.a8
.i8
    sta ListChannelList,x
    lda #$03
    bra ListChannelKindSet

; @original StartScriptSlot0Kind1 69:552D
; WHAT IT DOES: Starts script slot 0 as kind 1. HOW: X to 0 and on into StartScriptSlotKind1.
; Entry: A script. Exit: A and Y the script, X 0, N and Z from it.
StartScriptSlot0Kind1:
.a8
.i8
    ldx #$00
    bra StartScriptSlotKind1

; @original StartScriptSlot0Kind2 69:553B
; WHAT IT DOES: Starts script slot 0 as kind 2. HOW: X to 0 and on into StartScriptSlotKind2 (snes/game/channels_b.s).
; Entry: A script. Exit: A and Y the script, X 0, N and Z from it.
StartScriptSlot0Kind2:
.a8
.i8
    ldx #$00
    JUMP StartScriptSlotKind2

; @original StartScriptSlot0Kind3 69:5543
; WHAT IT DOES: Starts script slot 0 as kind 3. HOW: X to 0 and on into StartScriptSlotKind3.
; Entry: A script. Exit: A and Y the script, X 0, N and Z from it.
StartScriptSlot0Kind3:
.a8
.i8
    ldx #$00

; @original StartScriptSlotKind3 69:5544
; WHAT IT DOES: Starts a script slot as kind 3: keeps the script in Y, empties the slot, stores the kind and the script.
; HOW: ClearScriptSlot, then SetScriptSlotKindAndScript (the original's branch is a jump here).
; Entry: A script, X slot. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind3:
.a8
.i8
    tay
    jsr ClearScriptSlot
    lda #$03
    jmp SetScriptSlotKindAndScript

; @original StartSoleScriptSlot 69:5552
; WHAT IT DOES: Starts a script slot as kind 5, unless slot 3 is in use: says which.
; HOW: Keeps the script in Y. Slot 3's kind nonzero refuses. Otherwise empties the slot, stores the kind and the script.
; Entry: A script, X slot. Exit, started: A the script, N and Z from it, C 1.
; Refused: A slot 3's kind, N and Z from it, C 0. Y the script, X kept, either way.
StartSoleScriptSlot:
.a8
.i8
    tay
    lda ScriptSlotKind+3
    bne @refused
    jsr ClearScriptSlot
    lda #$05
    jsr SetScriptSlotKindAndScript
    sec
    rts
@refused:
    clc
    rts

; @original StartScriptSlotKind6 69:5562
; WHAT IT DOES: Starts a script slot as kind 6, keeping Y: empties it, then the kind and the script from Y.
; Entry: X slot, Y script. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind6:
.a8
.i8
    jsr ClearScriptSlot
    lda #$06
    jmp SetScriptSlotKindAndScript

; @original StartScriptSlotKind7 69:5568
; WHAT IT DOES: Starts a script slot as kind 7, keeping Y: empties it, then the kind and the script from Y.
; Entry: X slot, Y script. Exit: A and Y the script, N and Z from it. X kept.
StartScriptSlotKind7:
.a8
.i8
    jsr ClearScriptSlot
    lda #$07
    jmp SetScriptSlotKindAndScript
