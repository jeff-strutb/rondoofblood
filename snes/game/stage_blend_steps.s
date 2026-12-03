; asm/rondo/system/stage_blend_steps.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export BlendStageStockRows, BlendStageScoreAddRows, BlendStageScoreRows, BlendStageScoreRowsLong
.import BlendStageRowChanges, BlendStageRowPair, RestoreStageBanks, SaveAndMapStageBanks

.segment "CODE"
.a8
.i8

; @original BlendStageStockRows 6B:9151
; WHAT IT DOES: Blends the stock number into the stage: with no blend running, its rows from step 0; with one running, marks the shown stock as done when the game is at mode 1.
; HOW: Saves and maps the stage banks, then by the blend flag either blends the stock's two rows with BlendStageRowPair or checks the stock shown against the stock; RestoreStageBanks ends it.
; The same instructions as 05BF's group's BlendStockRows, calling the bank routines at $933F and $9354: its body,
; blend_stock_rows_with (stock_display.c), with this group's bank routines.
; Entry: X kept on the stack, Y the second row of the first blend. Exit: A the bank restored, N and Z from it, C and V as the steps left them, Y 5 once a blend ran,
; else kept; X kept.
BlendStageStockRows:
.a8
.i8
    CALL SaveAndMapStageBanks
    lda OBJ_WORK_H+87
    beq @at0
    lda OBJ_WORK_G+86
    cmp zStock
    beq @at1
    lda zGameSubMode
    cmp #$01
    bne @at1
    SMB_KEEP 1, <zPaused
    lda #$C0
    sta OBJ_WORK_G+87
    JUMP RestoreStageBanks
@at0:
    phx
    stz OBJ_WORK_H+86
    lda zStock
    sta OBJ_WORK_G+86
    CLX_KEEP
    CALL BlendStageRowPair
    plx
@at1:
BlendStageStockRows_end:
    JUMP RestoreStageBanks; @original BlendStageScoreAddRows 6B:9181
; WHAT IT DOES: Blends the two bytes of the score being added into the stage (steps 3 and 5), when no blend is running.
; HOW: Saves and maps the stage banks, and when no blend is running calls BlendStageRowPair for each of the two bytes of the added score; RestoreStageBanks ends it.
; The same instructions as 05BF's group's BlendStageRowsOfPlayer, calling the bank routines at $933F and $9354: its body,
; blend_rows_of_player_with (stage_blend_long.c), with this group's bank routines.
; Entry: X kept on the stack, Y the second row of the first blend. Exit: A the bank restored, N and Z from it, C and V as the steps left them, Y 5 once a blend ran,
; else kept; X kept.
BlendStageScoreAddRows:
    CALL SaveAndMapStageBanks
    lda OBJ_WORK_H+87
    bne BlendStageStockRows_end
    phx
    stz OBJ_WORK_H+86
    lda zScoreAddLo
    ldx #$03
    CALL BlendStageRowPair
    lda zScoreAddLo+1
    ldx #$05
    CALL BlendStageRowPair
    plx
    JUMP RestoreStageBanks; @original BlendStageScoreRows 6B:91AC
; WHAT IT DOES: Steps the score blend: with one running, blends the three score bytes' rows against the ones shown until six steps are made, when the shown bytes become the score's.
; HOW: Saves and maps the stage banks, steps the blend counter and calls BlendStageRowChanges for each of the three score bytes against the bytes shown; RestoreStageBanks ends it.
; Entry: X kept on the stack. Exit: A the bank restored, N and Z from it, C and V as the steps left them, Y 5 once a blend ran,
; else kept; X kept.
BlendStageScoreRows:
    CALL SaveAndMapStageBanks
    lda OBJ_WORK_H+87
    bne @far1
    jmp BlendStageScoreRows_at0
@far1:
    sta OBJ_WORK_H+86
    lda OBJ_WORK_I+86
    bne BlendStageScoreRows_at1
    lda zGameSubMode
    cmp #$06
    beq BlendStageScoreRows_at2
    BBR_KEEP 1, <zPaused, BlendStageScoreRows_at3
BlendStageScoreRows_at2:
    lda #$05
    sta OBJ_WORK_I+86
BlendStageScoreRows_at3:
    lda OBJ_WORK_D+86
    cmp zScore0
    bne BlendStageScoreRows_at1
    lda OBJ_WORK_E+86
    cmp zScore0+1
    bne BlendStageScoreRows_at1
    lda OBJ_WORK_F+86
    cmp zScore0+2
    beq BlendStageScoreRows_at0
    inc OBJ_WORK_I+86
    lda zScore0
    sta OBJ_WORK_J+86
    lda zScore0+1
    sta OBJ_WORK_K+86
    lda zScore0+2
    sta OBJ_WORK_L+86
BlendStageScoreRows_at1:
    phx
    lda OBJ_WORK_D+86
    sta zBiosAl
    lda zScore0
    ldx #$01
    CALL BlendStageRowChanges
    lda OBJ_WORK_E+86
    sta zBiosAl
    lda zScore0+1
    ldx #$03
    CALL BlendStageRowChanges
    lda OBJ_WORK_F+86
    sta zBiosAl
    lda zScore0+2
    ldx #$05
    CALL BlendStageRowChanges
    plx
    inc OBJ_WORK_I+86
    lda OBJ_WORK_I+86
    cmp #$06
    bne BlendStageScoreRows_at0
    stz OBJ_WORK_I+86
    lda zScore0
    sta OBJ_WORK_D+86
    lda zScore0+1
    sta OBJ_WORK_E+86
    lda zScore0+2
    sta OBJ_WORK_F+86
BlendStageScoreRows_at0:
    JUMP RestoreStageBanks

; @original BlendStageScoreRowsLong 6B:91AC
; WHAT IT DOES: BlendStageScoreRows in 05BF's group of stage overlays, which keeps its bank routines at $9651 and $9666.
; HOW: The same instructions, calling SaveAndMapStageBanksLong and RestoreStageBanksLong. The shown score bytes (StageShownScore0 to 2)
; are the work bytes OBJ_WORK_D, E and F of slot 86 (as BlendStageScoreRows reads them); StageBlendOn, StageBlendStep and
; StageBlendScore0 are OBJ_WORK_H+86, OBJ_WORK_I+86 and OBJ_WORK_J+86 (state.map has no stage names for them).
; Entry: X kept on the stack. Exit: A the bank restored, N and Z from it, C and V as the steps left them, Y 5 once a blend ran,
; else kept; X kept.
BlendStageScoreRowsLong:
.a8
.i8
    CALL SaveAndMapStageBanksLong
    lda OBJ_WORK_H+87
    bne @far1
    jmp BlendStageScoreRowsLong_at0
@far1:
    sta OBJ_WORK_H+86
    lda OBJ_WORK_I+86
    bne BlendStageScoreRowsLong_at1
    lda zGameSubMode
    cmp #$06
    beq BlendStageScoreRowsLong_at2
    BBR_KEEP 1, <zPaused, BlendStageScoreRowsLong_at3
BlendStageScoreRowsLong_at2:
    lda #$05
    sta OBJ_WORK_I+86
BlendStageScoreRowsLong_at3:
    lda OBJ_WORK_D+86
    cmp zScore0
    bne BlendStageScoreRowsLong_at1
    lda OBJ_WORK_E+86
    cmp zScore0+1
    bne BlendStageScoreRowsLong_at1
    lda OBJ_WORK_F+86
    cmp zScore0+2
    beq BlendStageScoreRowsLong_at0
    inc OBJ_WORK_I+86
    lda zScore0
    sta OBJ_WORK_J+86
    lda zScore0+1
    sta OBJ_WORK_K+86
    lda zScore0+2
    sta OBJ_WORK_L+86
BlendStageScoreRowsLong_at1:
    phx
    lda OBJ_WORK_D+86
    sta zBiosAl
    lda zScore0
    ldx #$01
    CALL BlendStageRowChanges
    lda OBJ_WORK_E+86
    sta zBiosAl
    lda zScore0+1
    ldx #$03
    CALL BlendStageRowChanges
    lda OBJ_WORK_F+86
    sta zBiosAl
    lda zScore0+2
    ldx #$05
    CALL BlendStageRowChanges
    plx
    inc OBJ_WORK_I+86
    lda OBJ_WORK_I+86
    cmp #$06
    bne BlendStageScoreRowsLong_at0
    stz OBJ_WORK_I+86
    lda zScore0
    sta OBJ_WORK_D+86
    lda zScore0+1
    sta OBJ_WORK_E+86
    lda zScore0+2
    sta OBJ_WORK_F+86
BlendStageScoreRowsLong_at0:
    JUMP RestoreStageBanksLong
