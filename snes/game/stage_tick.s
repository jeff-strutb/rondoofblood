; asm/rondo/system/stage_tick.s converted for the SA-1 (the routines Stage 0 runs). Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export StepStageFrameIdle, StepStageFrame, StageScriptByWave, SetHealthBarAddress, StepStageFrameLong, SetHealthBarAddressLong
.import AndVramData, BlendStageScoreAddRows, BlendStageScoreRows, BlendStageStockRows, BlendStageTileRows, MapStageBanks, OrVramData, RunStageGaugeFromFrameB, SetVramAddresses, StepStageSequence, VecSoundCommand, VecStartScriptSlotKind4

.import StepStageFrameTables, StageScriptByWaveScripts

.segment "CODE"
.a8
.i8

; @original StepStageFrameIdle 6B:8B6C
; WHAT IT DOES: StepStageFrame's way out when the stage's frame object is off: nothing.
; HOW: One RTS, just before StepStageFrame, which branches back to it.
; Entry: nothing. Exit: everything kept.
StepStageFrameIdle:
.a8
.i8
    rts

; @original StepStageFrame 6B:8B6D
; WHAT IT DOES: One tick of a stage: unless the stage's frame object is off, runs the opening
; sequence (StepStageSequence) or the three number blends, starts the wave's script, picks the
; frame the character shows, moves the health bar one step towards the health (with a sound each
; way), maps the stage banks and blends the two rows of the shown byte zField94 when it changed.
; HOW: The frame object is slot 87 of the frame column. The sequence runs when paused bit 1 is
; set or the count in StageVar3617 runs out; the health bar by SetHealthBarAddress with
; AndVramData or OrVramData; zField94 against zField95 by BlendStageTileRows at steps 8 and 9.
; With zField8E bit 2 set the code runs on into the next piece of the overlay, which has no C.
; Eleven stage overlays hold this code, the ones whose VRAM routines are at $9392 and $93A1.
; Entry: X and Y as the blends take them. Exit: as the last step left it.
StepStageFrame:
.a8
.i8
    lda OBJ_FRAME+87
    beq StepStageFrameIdle
    BBS_KEEP 1, <zPaused, StepStageFrame_at0
    lda OBJ_WORK_G+87
    beq StepStageFrame_at1
    dec OBJ_WORK_G+87
    bne StepStageFrame_at1
    SMB_KEEP 1, <zPaused
StepStageFrame_at0:
    CALL StepStageSequence
    bra StepStageFrame_at2
StepStageFrame_at1:
    CALL BlendStageStockRows
    CALL BlendStageScoreAddRows
    CALL BlendStageScoreRows
StepStageFrame_at2:
    jsr StageScriptByWave
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameTables,x
    ldx zCharacter
    beq StepStageFrame_frame
    cmp #$0D
    beq StepStageFrame_at3
    cmp #$11
    bne StepStageFrame_frame
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrame_frame
StepStageFrame_at3:
    lda #$72
StepStageFrame_frame:           ; $8BB3: the original's source names it ScatterDebris, the label of the title overlay's
    sta OBJ_FRAME+86            ; routine at the same address
    lda <zPlayerHealth
    cmp zField99
    beq StepStageFrame_at4
    bcs StepStageFrame_at5
    lda zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec zField99
    bra StepStageFrame_at6
StepStageFrame_at5:
    BBR_KEEP 5, <zField8E, StepStageFrame_at7
    BBS_KEEP 6, <zField8E, StepStageFrame_at7
    lda #$0F
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrame_at7:
    inc zField99
    lda zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrame_at8
StepStageFrame_at4:
    SMB_KEEP 5, <zField8E
StepStageFrame_at6:
    BBR_KEEP 6, <zField8E, StepStageFrame_at8
    RMB_KEEP 6, <zField8E
    lda #$54
    CALL VecSoundCommand
StepStageFrame_at8:
    CALL MapStageBanks
    stz OBJ_WORK_H+86
    lda <zField94
    cmp zField95
    beq StepStageFrame_at9
    sta zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows
StepStageFrame_at9:
    BBS_KEEP 2, <zField8E, StepStageFrame_at10
    rts
StepStageFrame_at10:
    JUMP RunStageGaugeFromFrameB

; @original StageScriptByWave 6B:8C22
; WHAT IT DOES: Starts the stage's script in slot 1 that the wave counter names, when it is not
; the one already shown.
; HOW: The counter's low three bits, masked with RichterItemReady, index a table of eight script
; numbers at $8C3B; when the one found differs from StageVar3566's second byte, it goes there and
; StartScriptSlotKind4 starts it in slot 1.
; Every stage overlay holds the same code here.
; Entry: nothing. Exit: unchanged script: A the script, X the table index, Z 1, C 1;
; else as StartScriptSlotKind4 with X 1, C as the compare left it.
StageScriptByWave:
.a8
.i8
    lda <zWaveCounter
    and #$07
    and RichterItemReady
    tax
    lda StageScriptByWaveScripts,x
    cmp OBJ_WORK_E+87
    beq @at0
    sta OBJ_WORK_E+87
    ldx #$01
    JUMP VecStartScriptSlotKind4
@at0:
    rts

; @original SetHealthBarAddress 6B:8C43
; WHAT IT DOES: Points the VDC's VRAM addresses at the health bar's cell for the health shown
; (zField99); nothing when none is shown.
; HOW: $5E minus the health shown gives a cell number; its high nibble times eight plus its low
; nibble plus $6500 is the address, one 16-bit sum (zTemp00/zTemp01 as the word of the shift); X the low and Y the high byte
; (N, Z from the high byte as before; C and V of the one add equal the high byte's: both 0); SetVramAddresses does the rest.
; Eleven stage overlays hold this code, the ones whose VRAM routine is at $937D.
; Entry: nothing. Exit: A 2, X and Y the address, N 0, Z 0, C and V from the high byte's add;
; with none shown A 0 and the rest kept.
SetHealthBarAddress:
.a8
.i8
    lda zField99
    beq @at0
    lda #$5E
    sec
    sbc zField99
    tax
    rep #$20
    .a16
    and #$00F0
    asl a
    asl a
    asl a
    sta <zTemp00
    txa
    and #$000F
    clc
    adc <zTemp00
    adc #$6500
    sep #$20
    .a8
    tax
    xba
    tay
    CALL SetVramAddresses
@at0:
    rts

; The nine bytes at 6B:8C19 in the other stage group's overlay (a secret stage's load: scene 5, character 0, scenes $16 and $18).
; @disc load scene 5 0 22 24
; @disc bytes StepStageFrameLongLimits 6B:8C19 9

; @original StepStageFrameLong 05BE:036D (run at 6B:8B6D)
; WHAT IT DOES: StepStageFrame for the other stage group, whose VRAM routines are at $96A4 and $96B3 and whose bank mapping is at $965B.
; HOW: The same body as StepStageFrame with SetVramAddressesLong for the health bar (through SetHealthBarAddressLong's twin); its blends,
; VRAM masks and bank mapping are the Long copies. The source's label ScatterDebris (a title-overlay name for $8BB3) is the
; frame store, StepStageFrameLong_frame.
; Entry, exit: as StepStageFrame.
StepStageFrameLong:
.a8
.i8
    lda OBJ_FRAME+87
    bne StepStageFrameLong_go
    jmp StepStageFrameIdle
StepStageFrameLong_go:
    BBS_KEEP 1, <zPaused, StepStageFrameLong_at0
    lda StageSequenceDelay
    beq StepStageFrameLong_at1
    dec StageSequenceDelay
    bne StepStageFrameLong_at1
    SMB_KEEP 1, <zPaused
StepStageFrameLong_at0:
    CALL StepStageSequence
    bra StepStageFrameLong_at2
StepStageFrameLong_at1:
    CALL BlendStockRows
    CALL BlendStageRowsOfPlayer
    CALL BlendStageScoreRowsLong
StepStageFrameLong_at2:
    jsr StageScriptByWave
    lda #$24
    sta OBJ_Y+172
    ldx <zField93
    lda StepStageFrameLongLimits,x
    ldx zCharacter
    beq StepStageFrameLong_frame
    cmp #$0D
    beq StepStageFrameLong_at3
    cmp #$11
    bne StepStageFrameLong_frame
    ldx #$28
    stx OBJ_Y+172
    lda #$71
    bra StepStageFrameLong_frame
StepStageFrameLong_at3:
    lda #$72
StepStageFrameLong_frame:
    sta OBJ_FRAME+86
    lda <zPlayerHealth
    cmp zField99
    beq StepStageFrameLong_at4
    bcs StepStageFrameLong_at5
    lda zField99                    ; the health bar's level, cleared in its sprite cell (SprHealthClear, snes/native/sprites.s)
    CALL SprHealthClear
    dec zField99
    bra StepStageFrameLong_at6
StepStageFrameLong_at5:
    BBR_KEEP 5, <zField8E, StepStageFrameLong_at7
    BBS_KEEP 6, <zField8E, StepStageFrameLong_at7
    lda #$0F
    CALL VecSoundCommand
    SMB_KEEP 6, <zField8E
StepStageFrameLong_at7:
    inc zField99
    lda zField99                    ; the health bar's level, lit in its sprite cell (SprHealthSet, snes/native/sprites.s)
    CALL SprHealthSet
    bra StepStageFrameLong_at8
StepStageFrameLong_at4:
    SMB_KEEP 5, <zField8E
StepStageFrameLong_at6:
    BBR_KEEP 6, <zField8E, StepStageFrameLong_at8
    RMB_KEEP 6, <zField8E
    lda #$54
    CALL VecSoundCommand
StepStageFrameLong_at8:
    CALL MapStageBanksLong
    stz StageBlendOn
    lda <zField94
    cmp zField95
    beq StepStageFrameLong_at9
    sta zField95
    and #$0F
    ldx #$08
    CALL BlendStageTileRows
    lda <zField94
    lsr a
    lsr a
    lsr a
    lsr a
    ldx #$09
    CALL BlendStageTileRows
StepStageFrameLong_at9:
    BBS_KEEP 2, <zField8E, StepStageFrameLong_at10
    rts
StepStageFrameLong_at10:
    JUMP RunStageGaugeFromFrameB

; @original SetHealthBarAddressLong 09DE:0443 (run at 6B:8C43)
; WHAT IT DOES: SetHealthBarAddress for the other stage group, whose VRAM routine is at $968F.
; HOW: The same code, calling SetVramAddressesLong.
; Entry, exit: as SetHealthBarAddress.
SetHealthBarAddressLong:
.a8
.i8
    lda zField99
    beq SetHealthBarAddressLong_at0
    lda #$5E
    sec
    sbc zField99
    tax
    rep #$20
    .a16
    and #$00F0
    asl a
    asl a
    asl a
    sta <zTemp00
    txa
    and #$000F
    clc
    adc <zTemp00
    adc #$6500
    sep #$20
    .a8
    tax
    xba
    tay
    CALL SetVramAddressesLong
SetHealthBarAddressLong_at0:
    rts
