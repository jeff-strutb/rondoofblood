; asm/rondo/system/stage_script_slots.s converted for the SA-1: the script slots' step runner (the copy of the overlay at
; sector 0251, which Stage 0 runs). Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RunScriptSlotsByPause, RunScriptSlotIfUsed, RunScriptSlot3Flash, RunAllScriptSlots, RunScriptSlotByKind

.segment "CODE"
.a8
.i8

; The script steps by kind less one, as the disc's table at 6C:82DB holds them (the 7 routines the kinds run).
; @disc code ScriptKindSteps 6C:82DB 7

; @original RunScriptSlotsByPause 6C:829F
; WHAT IT DOES: Runs the script slots: every slot from $0B down, or with zPaused's bit 0 set only slots 2 and $0B.
; HOW: BBR0 of zPaused to the full walk; else BSR for slot 2 and into the same for slot $0B.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
RunScriptSlotsByPause:
.a8
.i8
    BBR_KEEP 0, <zPaused, RunAllScriptSlots
    ldx #$02
    jsr RunScriptSlotIfUsed
    ldx #$0B

; @original RunScriptSlotIfUsed 6C:82A8
; WHAT IT DOES: Runs script slot X's step when the slot is in use.
; HOW: A test of ScriptSlotKind.
; Entry: X the script slot. Exit: as the step, or A zero.
RunScriptSlotIfUsed:
.a8
.i8
    lda ScriptSlotKind,x
    bne RunScriptSlotByKind
    rts

; @original RunScriptSlot3Flash 6C:82AE
; WHAT IT DOES: Runs slot 3's flash step.
; HOW: LDX #3 and a jump to the flash.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
RunScriptSlot3Flash:
.a8
.i8
    ldx #$03
    JUMP EffectFlash1A31

; @original RunAllScriptSlots 6C:82B3
; WHAT IT DOES: Runs every used script slot from $0B down; with kind 5 in slot 3 only that slot's flash.
; HOW: The slot kept in zClimbStepBefore across each step.
; Entry: nothing. Exit: as the last instruction, call or jump left them.
RunAllScriptSlots:
.a8
.i8
    lda ScriptSlotKind+3
    cmp #$05
    beq RunScriptSlot3Flash
    ldx #$0B
RunAllScriptSlots_at0:
    lda ScriptSlotKind,x
    beq RunAllScriptSlots_at1
    stx <zClimbStepBefore
    jsr RunScriptSlotByKind
    ldx <zClimbStepBefore
RunAllScriptSlots_at1:
    dex
    bpl RunAllScriptSlots_at0
    rts

; @original RunScriptSlotByKind 6C:82CB
; WHAT IT DOES: Goes to the step of script kind A.
; HOW: A jump through the table at $82DB by kind less one.
; Entry: A the slot's kind, X the slot. Exit: as the step.
RunScriptSlotByKind:
.a8
.i8
    dec a
    asl a
    tay
    lda ScriptKindSteps,y
    sta <zTemp00
    lda ScriptKindSteps+1,y
    sta <zTemp01
    jmp (zTemp00)
