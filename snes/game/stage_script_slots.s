; asm/rondo/system/stage_script_slots.s converted for the SA-1: the script slots' step runner (the copy of the overlay at
; sector 0251, which Stage 0 runs). Conventions: snes/game/CONVENTIONS.md; snes/game/player_input.s's head; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export RunScriptSlotsByPause, RunScriptSlotIfUsed, RunScriptSlot3Flash, RunAllScriptSlots, RunScriptSlotByKind

.segment "CODE"
.a8
.i8

; The script steps by kind less one (the original's table at 6C:82DB, 7 routines). Native (snes/native_plan/format_colours.md section 4): kinds 1, 2 and 4 are
; bg_pal's stage handlers on the stage's build-time colour data (CGRAM entries in the lists), kind 5 the flash below on the stage's K5 runs; kinds 3, 6 and 7 as
; the disc's copy (kind 3 has no stage data: no stage play starts it; 6 and 7 save and restore every colour).
ScriptKindSteps:
    .addr NEAR_StageEffectList, NEAR_StageEffectFade, StageEffectNone, NEAR_StageEffectColour, StageEffectFlash, StageEffectNone, StageEffectNone

; Kinds 3 (shade), 6 and 7 (save and restore of every colour): no stage play starts them (tools/snes/assets/writers.py: kind 3 is started by nothing, 6 and 7 only by menus), so a slot that
; names one is given back. The disc's bodies wrote the colour chip by colour number; they are gone with the colour numbers.
StageEffectNone:
.a8
.i8
ClearScriptSlot:
    stz a:ScriptSlotKind,x
    stz a:ScriptSlotScript,x
    stz a:ScriptSlotField18,x
    stz a:ScriptSlotField24,x
    stz a:ScriptSlotTimer,x
    stz a:ScriptSlotField3C,x
    stz a:ScriptSlotField48,x
    stz a:ScriptSlotField54,x
    rts

; @original EffectFlash25F7 6C:8560 (the stage overlay's kind 5, the routine the disc's table at 6C:82DB names; snes/game/effect_slots_census.s has its PC Engine form)
; WHAT IT DOES: Kind 5, the screen flash: at its first step the colours are saved; each step counts a round, and at round 16 the saved colours come back, the
; fade flag is cleared and the slot given back; otherwise every colour of the flash's palettes is set to the round's colour of the slot's flash (FlashColours,
; 16 colours a flash, SNES words made at build time).
; HOW (native): StageFlashSave / StageFlashFill / StageFlashRestore (bg_pal_core.s) on the stage's K5 runs in place of the VCE block moves and the per-palette writes.
; Entry: X the slot. Exit: X kept; A, Y changed.
StageEffectFlash:
.a8
.i8
    lda #$01
    sta <zFadeActive
    lda a:ScriptSlotField24,x
    bne @at0
    CALL StageFlashSave
@at0:
    inc a:ScriptSlotField24,x
    lda a:ScriptSlotField24,x
    cmp #$10
    bcc @at4
    stz <zFadeActive
    CALL StageFlashRestore
    jmp ClearScriptSlot
@at4:
    lda a:ScriptSlotScript,x
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp04
    lda a:ScriptSlotField24,x
    asl a
    clc
    adc <zTemp04
    tay
    lda FlashColoursStage,y
    sta <zTemp0A
    lda FlashColoursStage+1,y
    sta <zTemp0B
    CALL StageFlashFill
    rts

; The flashes' colours: 4 flashes x 16 rounds, SNES words (the build's fmt=k conversion of the disc's colours).
; @disc bytes FlashColoursStage 6C:8612 128 fmt=k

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
    jmp StageEffectFlash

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
