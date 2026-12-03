; The boss gauge: asm/rondo/object/stage_gauge.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; Where the gauge is drawn (SetVramAddresses..., AndVramData..., OrVramData...) the video chip is written: those stay CALLs (hw/stage_gauge.txt).

.p816
.include "state.inc"
.include "huc.inc"

.export RunStageGauge, RunStageGaugeFromFrame, GaugeStep, GaugeStepUp, SetGaugeAddress, GaugeTimerCheckB
.export GaugeStepB, GaugeStepUpB, SetGaugeAddressB, RunStageGaugeB, RunStageGaugeFromFrameB

.segment "CODE"
.a8
.i8

; @original RunStageGauge 6B:8C6C
; WHAT IT DOES: The gauge object's frame: spawns row 2 until the object's frame (slot 85) is set, clearing the
; gauge value each time, then goes on into RunStageGaugeFromFrame.
; HOW: SpawnStageObjectLong for row 2 in a loop with RunStageGaugeFromFrame's frame test.
; Ten stage overlays hold this code; the stage's frame code reaches it by a jump.
; Entry: nothing. Exit: as the step the timer check took.
RunStageGauge:
.a8
.i8
    ldx #$02
    CALL SpawnStageObjectLong
    stz BossGaugeShown

; @original RunStageGaugeFromFrame 6B:8C74
; WHAT IT DOES: The gauge's frame where StepStageFrameLong enters it (its tail JMP to $8C74): without the object's
; frame, RunStageGauge; else its X low byte one down unless it is $D8, and the timer check: while slot 85's
; BossGaugeEnding is zero GaugeStep, else the flash at $8D25.
; HOW: A test of the frame, a compare and a DEC, an LDA and the two jumps.
; Entry: nothing. Exit: as the step the timer check took.
; (the original's jump to $8D25 is BossGaugeFlash, stage_boss_flash.s)
RunStageGaugeFromFrame:
.a8
.i8
    lda OBJ_FRAME+85
    beq RunStageGauge
    lda OBJ_X+170
    cmp #$D8
    beq RunStageGaugeFromFrame_at0
    dec OBJ_X+170
RunStageGaugeFromFrame_at0:
    lda BossGaugeEnding
    beq GaugeStep
    JUMP BossGaugeFlash

; @original GaugeStep 6B:8C8B
; WHAT IT DOES: Moves the gauge one step towards its target (slot 16 of the f32a8 column): up when the target
; is above the value, down when below, nothing when equal.
; HOW: Compares the target with Field2742; GaugeStepUp for up; for down SetGaugeAddress, AndVramDataLong with
; $0F and $FF and the value down by one. A negative target is held, the timer check run and the
; target put back (untraced).
; Ten stage overlays hold this code.
; Entry: nothing. Exit: as the step taken.
GaugeStep:
.a8
.i8
    lda OBJ_HEALTH+16
    bmi GaugeStep_at0
    cmp BossGaugeShown
    beq GaugeStepUp_at0
    bcs GaugeStepUp
    lda BossGaugeShown              ; the gauge value, cleared in its sprite cell (SprGaugeClear, snes/native/sprites.s)
    CALL SprGaugeClear
    ldx #$0F
    ldy #$FF
    dec BossGaugeShown
    rts
GaugeStep_at0:
    pha
    stz OBJ_HEALTH+16
    jsr RunStageGaugeFromFrame_at0
    pla
    sta OBJ_HEALTH+16
    ldy BossGaugeShown
    bne GaugeStepUp_at0
    sta OBJ_WORK_D+85
    rts

; @original GaugeStepUp 6B:8CB7
; WHAT IT DOES: Grows the gauge one: its value up by one, its cell found, and its bits set.
; HOW: SetGaugeAddress, then OrVramDataLong with $F0 and 0.
; Ten stage overlays hold this code.
; Entry: nothing. Exit: A the high byte written, N and Z from it, X $F0, Y 0.
GaugeStepUp:
.a8
.i8
    inc BossGaugeShown
    lda BossGaugeShown              ; the gauge value, lit in its sprite cell (SprGaugeSet, snes/native/sprites.s)
    CALL SprGaugeSet
    ldx #$F0
    ldy #$00
GaugeStepUp_at0:
    rts

; @original SetGaugeAddress 6B:8CC4
; WHAT IT DOES: Points the VDC at the gauge's cell for its value (Field2742): none when the value is zero.
; HOW: The offset zTemp08-09 ($0000 or $01C0), the cell's address zTemp00-01 and their sum are 16-bit (the sum's X and Y from its low and high bytes). $5E minus the value gives a cell number; its low nibble plus $40 and its high nibble times eight make
; an offset from $7D00, plus $C0 for the second half; SetVramAddressesLong does the rest.
; Ten stage overlays hold this code, the ones whose VRAM routine is at $968F.
; Entry: nothing. Exit: A 2, X and Y the address, N 0, Z 0, C and V from the high add; with a zero
; value A 0 and the rest kept.
SetGaugeAddress:
.a8
.i8
    lda BossGaugeShown
    beq GaugeStepUp_at0
    cmp #$3F
    rep #$20
.a16
    stz <zTemp08
    sep #$20
.a8
    bcc SetGaugeAddress_at0
    rep #$20
.a16
    lda #$01C0
    sta <zTemp08
    sep #$20
.a8
SetGaugeAddress_at0:
    lda #$5E
    sec
    sbc BossGaugeShown
    pha
    rep #$20
.a16
    and #$000F
    clc
    adc #$0040
    sta <zTemp00
    sep #$20
.a8
    pla
    rep #$20
.a16
    and #$00F0
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    adc #$7D00
    sta <zTemp00
    clc
    lda <zTemp08
    adc <zTemp00
    sep #$20
.a8
    tax
    xba
    tay
    CALL SetVramAddressesLong
    rts

; @original GaugeTimerCheckB 6B:8C83
; WHAT IT DOES: While the life timer of slot 85 is zero, the gauge steps (GaugeStepB); else the flash at $8D25.
; HOW: The shared body with the VRAM routines at $937D, $9392 and $93A1.
; Entry: nothing. Exit: as the step or the flash taken.
GaugeTimerCheckB:
.a8
.i8
    lda BossGaugeEnding
    beq GaugeStepB
    JUMP BossGaugeFlash

; @original GaugeStepB 6B:8C8B
; WHAT IT DOES: Moves the gauge one step towards its target, as GaugeStep with the VRAM routines at $937D to $93A1.
; HOW: The shared body with the VRAM routines at $937D, $9392 and $93A1.
; Entry: nothing. Exit: as GaugeStep.
GaugeStepB:
.a8
.i8
    lda OBJ_HEALTH+16
    bmi GaugeStepB_at0
    cmp BossGaugeShown
    beq GaugeStepUpB_at0
    bcs GaugeStepUpB
    lda BossGaugeShown              ; the gauge value, cleared in its sprite cell (SprGaugeClear, snes/native/sprites.s)
    CALL SprGaugeClear
    ldx #$0F
    ldy #$FF
    dec BossGaugeShown
    rts
GaugeStepB_at0:
    pha
    stz OBJ_HEALTH+16
    jsr GaugeTimerCheckB
    pla
    sta OBJ_HEALTH+16
    ldy BossGaugeShown
    bne GaugeStepUpB_at0
    sta BossGaugeEnding
    rts

; @original GaugeStepUpB 6B:8CB7
; WHAT IT DOES: Grows the gauge one, as GaugeStepUp with the VRAM routines at $937D to $93A1.
; HOW: The shared body with the VRAM routines at $937D, $9392 and $93A1.
; Entry: nothing. Exit: as GaugeStepUp.
GaugeStepUpB:
.a8
.i8
    inc BossGaugeShown
    lda BossGaugeShown              ; the gauge value, lit in its sprite cell (SprGaugeSet, snes/native/sprites.s)
    CALL SprGaugeSet
    ldx #$F0
    ldy #$00
GaugeStepUpB_at0:
    rts

; @original SetGaugeAddressB 6B:8CC4
; WHAT IT DOES: Points the VDC at the gauge's cell for its value, as SetGaugeAddress with the VRAM routine at $937D.
; HOW: The shared body with the VRAM routines at $937D, $9392 and $93A1.
; 16-bit: zTemp08, zTemp00 as native words (rep #$20, the slot doubled in Y or X where indexed); A, N and Z the original left from the high byte are rebuilt with XBA where read; no other flag or register is read after the runs.
; Entry: nothing. Exit: as SetGaugeAddress.
SetGaugeAddressB:
.a8
.i8
    lda BossGaugeShown
    beq GaugeStepUpB_at0
    cmp #$3F
    rep #$20
.a16
    stz <zTemp08
    sep #$20
.a8
    bcc SetGaugeAddressB_at0
    rep #$20
.a16
    lda #$01C0
    sta <zTemp08
    sep #$20
.a8
SetGaugeAddressB_at0:
    lda #$5E
    sec
    sbc BossGaugeShown
    pha
    rep #$20
.a16
    and #$000F
    clc
    adc #$0040
    sta <zTemp00
    sep #$20
.a8
    pla
    rep #$20
.a16
    and #$00F0
    asl a
    asl a
    asl a
    clc
    adc <zTemp00
    adc #$7D00
    sta <zTemp00
    clc
    lda <zTemp08
    adc <zTemp00
    sep #$20
.a8
    tax
    xba
    tay
    CALL SetVramAddresses
SetGaugeAddressB_ret:
    rts

; @original RunStageGaugeB 6B:8C6C
; WHAT IT DOES: The gauge object's frame, as RunStageGauge in the build whose spawn is SpawnStageObject.
; HOW: SpawnStageObject for row 2, the gauge value cleared, running into RunStageGaugeFromFrameB.
; Entry: nothing. Exit: as the step the timer check took.
RunStageGaugeB:
.a8
.i8
    ldx #$02
    CALL SpawnStageObject
    stz BossGaugeShown

; @original RunStageGaugeFromFrameB 6B:8C74
; WHAT IT DOES: The gauge's frame where StepStageFrame enters it: without the object's frame, RunStageGaugeB; else
; its X low byte one down unless it is $D8, and the timer check (GaugeTimerCheckB).
; HOW: A test of the frame, a compare and a DEC, running into GaugeTimerCheckB.
; Entry: nothing. Exit: as the step the timer check took.
RunStageGaugeFromFrameB:
.a8
.i8
    lda OBJ_FRAME+85
    beq RunStageGaugeB
    lda OBJ_X+170
    cmp #$D8
    bne RunStageGaugeFromFrameB_at0
    jmp GaugeTimerCheckB
RunStageGaugeFromFrameB_at0:
    dec OBJ_X+170
    jmp GaugeTimerCheckB          ; the original runs on into $8C83
