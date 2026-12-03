; The stages' own data, by stage, in ROM (the SNES way: every stage's tables resident at once, read by the stage's number; no program
; window at $8000 and no per-stage copies of the code).
; In the original each stage loads its own program into the window at $8000 and the stage's routines read that program's tables; the
; tables of all 24 stage programs are copied here from the disc, each table as 24 blocks in the stage order below, and one routine per job
; reads the block of the stage in zStage.
; The stage's number N is the index of the original's own table of stage scenes (StageScenes, 6A:74B1): N = zStage for the main stages,
; N = 17 + (zStage AND $7F) for the second route (StageScenesSecret follows StageScenes). StageSlotOf turns N into the block's slot.
;   slot  0 N 0 and 17 program 024D   slot  8 N 10 100D   slot 16 N 22 09DD
;   slot  1 N  2 050D                 slot  9 N 11 116D   slot 17 N 23 0B3D
;   slot  2 N  4 07CD                 slot 10 N 12 12CD   slot 18 N 24 0C9D
;   slot  3 N  5 092D                 slot 11 N 14 160D   slot 19 N 25 0DFD
;   slot  4 N  6 0A8D                 slot 12 N 16 18CD   slot 20 N 26 0F5D
;   slot  5 N  7 0BED                 slot 13 N 19 05BD   slot 21 N 27 10BD
;   slot  6 N  8 0D4D                 slot 14 N 20 071D   slot 22 N 29 13ED
;   slot  7 N  9 0EAD                 slot 15 N 21 087D   slot 23 N 31 16BD
; (N 17, the second route of stage 0, loads stage 0's program 024D. The numbers whose scenes hold no stage program, 1 3 13 15 18 28 30,
; have $FF: a read for them stops on the halt screen)

.p816
.include "state.inc"
.include "huc.inc"

.export StageSlot, StageSectionNext, StartStageLists, ExpandStageVramRuns, SetUpStageObjects
.export StageStart, ResetStageVariables, StageSubModeSix
.export StageCameraFor, ClearScrollSpeedsFor, StageSetUpScrollFor, StageSetUpScrollByEffectFor

.segment "CODE"
.a8
.i8

; The slot of each stage number N (0-31), $FF where the disc has no stage program.
StageSlotOf:
    .byte 0, $FF, 1, $FF, 2, 3, 4, 5, 6, 7, 8, 9, 10, $FF, 11, $FF
    .byte 12, 0, $FF, 13, 14, 15, 16, 17, 18, 19, 20, 21, $FF, 22, $FF, 23

; WHAT IT DOES: The slot (0-23) of the stage in zStage: its number N (zStage, or 17 + zStage AND $7F on the second route) through StageSlotOf.
; A slot of $FF (no stage program for that number) stops on the halt screen.
; Entry: nothing. Exit: A the slot; X, Y kept; N, Z from A; C changed.
StageSlot:
.a8
.i8
    phx
    lda <zStage
    bpl @main
    and #$7F
    clc
    adc #17
@main:
    tax
    lda StageSlotOf,x
    plx
    cmp #$FF
    bne @ok
    brk $00                         ; no stage program for this stage number
@ok:
    ora #$00
    rts

; @original StageSectionNext 6B:866A (every stage program holds it at $866A; each reads its own section order)
; WHAT IT DOES: Moves the stage on to its next section: zField82 counted on and zField83 set from the stage's section order by it.
; HOW: INC zField82, read again as the index; the table read is the stage's block of SectionOrders (slot * 8 + the index); one store.
; Entry: nothing. Exit: A zField83's new value, N and Z from it, Y the index. X, C and V kept.
StageSectionNext:
.a8
.i8
    inc <zField82
    lda <zField82
    tay
    php                             ; C and V kept for the exit
    phx
    jsr StageSlot
    asl a
    asl a
    asl a
    clc
    adc <zField82
    tax
    lda SectionOrders,x
    sta <zField83
    plx
    plp
    lda <zField83                   ; N and Z from zField83's new value
    rts

; @original StartStageLists 6B:88B1 (every stage program holds it at $88B1; each reads its own two tables)
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage lists built into the list buffer, and the
; section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the stage's list for zField82 (StageListsByStep: slot * 8 + zField82),
; builds the section's lists (ExpandStageLists), then starts slot 6 with the stage's script at twice zField82 plus the character
; (StageScriptsByStep: slot * 16 + that, a 16-bit index: 23 * 16 is over 255).
; Entry: nothing. Exit: as StartScriptSlotKind1 entered with A the script, X 6.
StartStageLists:
.a8
.i8
    CALL VecClearListChannels
    jsr StageSlot
    asl a
    asl a
    asl a
    clc
    adc <zField82
    tax
    lda StageListsByStep,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageLists
    jsr StageSlot
    rep #$30
.a16
.i16
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    pha                             ; slot * 16
    sep #$20
.a8
    lda <zField82
    asl a
    clc
    adc <zCharacter                 ; twice the section step plus the character, as the original's index
    rep #$20
.a16
    and #$00FF
    clc
    adc $01,s
    tax
    pla
    sep #$20
.a8
    lda StageScriptsByStep,x
    sep #$10
.i8
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @original ExpandStageVramRuns 6B:8882 (every stage program holds it at $8882; each reads its own table of run lists)
; WHAT IT DOES: Builds the stage's VRAM copy buffer (StageVramBuffer, 255 bytes) from a compressed list: clears it, then fills the runs the
; list for the current stage section (zField82) holds.
; HOW: The original's TAI of zeros is a loop over the 255 bytes ($FE down to 0). The stage's table of run lists is its entry of
; StageVramRunTabs (by slot); its word at twice zField82 is the list. Each run gives its first buffer index, then its bytes with the last
; one marked by bit 7; an $FF byte ends the list.
; Entry: zField82 the stage section. Exit: A $FF, X the buffer index reached, Y the list position, N 0, Z 1, C 1. Clobbers zTemp00-02.
ExpandStageVramRuns:
.a8
.i8
    ldx #$FE
@clear:
    stz StageVramBuffer,x
    dex
    cpx #$FF
    bne @clear                      ; $FE down to 0: the 255 bytes
    jsr StageSlot
    asl a
    tax
    lda StageVramRunTabs,x
    sta <zTemp00
    lda StageVramRunTabs+1,x
    sta <zTemp01                    ; the stage's table of run lists
    lda <zField82
    asl a
    tay
    lda (<zTemp00),y
    pha
    iny
    lda (<zTemp00),y
    sta <zTemp01
    pla
    sta <zTemp00                    ; the section's run list
    ldy #$00
ExpandStageVramRuns_at1:
    lda (<zTemp00),y
    tax
    iny
ExpandStageVramRuns_at2:
    lda (<zTemp00),y
    iny
    cmp #$FF
    bne ExpandStageVramRuns_at0
    rts
ExpandStageVramRuns_at0:
    asl a
    rol <zTemp02
    lsr a
    sta StageVramBuffer,x
    inx
    BBS_KEEP 0, <zTemp02, ExpandStageVramRuns_at1
    bra ExpandStageVramRuns_at2

; @original StageStart 6B:802D (every stage program holds it at $802D; asm/rondo/system/stage_flow.s, stage_start_stages.s, stage_start_b.s)
; WHAT IT DOES: A stage's start: the game state wiped, its lists, VRAM runs, set-up, objects and player, then the music by stage: with
; zField8E's bit 0 clear StageStartPlain; else the secret stages StageStartMusicByStage, stage $0C StageStartMusicKeep, stage $10 the boss
; music, others the card's play-again.
; HOW: The calls in turn, each the stage's own through its tables. The stage init is the one of the stage's $A000 bank layout
; (StageInitVariant: 0 InitStage, set-ups at $A94C/$A9B1; 1 InitStageB, $ACDC/$AD41; 2 InitStageC, $ACD5/$AD3A: the operands of the JSRs at
; $8922 and $8942 of each program). The object rows' spawn is one routine: the second family's spawn code at $96C2 is the first family's at
; $93B0 moved by $312 bytes. zField86 is the stage's section order at zField82 (Y zField82, as the original's LDY); then ResetStageVariables.
; Entry: nothing. Exit: as the music routine, or as the play-again.
StageStart:
.a8
.i8
    CALL VecResetGameState
    jsr StartStageLists
    jsr ExpandStageVramRuns
    CALL InitStage                  ; its set-ups and entry load are the stage's own (StageSetUpScrollFor, LoadStageEntry)
    CALL MapOverlayBanks5And6
    CALL MariaVecStart
    CALL SpawnStageObjectsRows01
    CALL SpawnStageObjectsRows34
    jsr SetUpStageObjects
    stz <zPaused
    stz <zFadeActive
    inc <zGameSubMode
    jsr StageSlot
    asl a
    asl a
    asl a
    clc
    adc <zField82
    tax
    lda SectionOrders,x
    sta <zField86
    ldy <zField82
    jsr ResetStageVariables
    BBR_KEEP 0, <zField8E, @plain
    lda <zStage
    bmi @byStage
    cmp #$0C
    beq @keep
    cmp #$10
    beq @boss
    JUMP VecCdPlayAgain
@plain:
    JUMP StageStartPlain
@byStage:
    JUMP StageStartMusicByStage
@keep:
    JUMP StageStartMusicKeep
@boss:
    JUMP StageStartMusicBoss

; The layout of each stage's $A000 bank, in slot order: 0 the code of 0255 (stage 0's bank; 22 programs), 1 the code of 10C5 (10BD), 2 the
; code of 12D5 (12CD). Read from each program's own operands on the disc: the JSRs at $8922/$8942 ($A94C/$A9B1, $ACDC/$AD41, $ACD5/$AD3A) and
; the JMPs at $80C3/$80C9 ($A08D/$A067, $A41D/..., $A416/...); compared routine by routine, the other 21 banks are 0255's code. (The earlier
; per-program copies sent 0A8D, 0BED and 0D4D to InitStageB: the decompilation's label for the same address, not their code.)
StageInitVariant:
    .byte 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0
    .byte 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0

; The routine of the stage's $A000 layout: t0 for layout 0, t1 for 1, t2 for 2; A, X, Y and every flag reach it unchanged.
.macro LAYOUT_PICK t0, t1, t2
    php
    pha
    phx
    jsr StageSlot
    tax
    lda StageInitVariant,x
    plx
    cmp #$01
    beq :+
    cmp #$02
    beq :++
    pla
    plp
    JUMP t0
:   pla
    plp
    JUMP t1
:   pla
    plp
    JUMP t2
.endmacro

; @original the JMP at $80C3 of the loaded program (to its $A000 bank's CameraStep)
StageCameraFor:
.a8
.i8
    LAYOUT_PICK CameraStep, CameraStep10C5, CameraStep12D5

; @original the JMP at $80C9 of the loaded program (to its $A000 bank's ClearScrollSpeeds)
ClearScrollSpeedsFor:
.a8
.i8
    LAYOUT_PICK ClearScrollSpeeds, ClearScrollSpeedsB, ClearScrollSpeedsC

; @original the JSR at $8922 of the loaded program (and at $85BE, the same target: its $A000 bank's scroll set-up)
StageSetUpScrollFor:
.a8
.i8
    LAYOUT_PICK StageSetUpScroll, StageSetUpScroll10C5, StageSetUpScroll12D5

; @original the JSR at $8942 of the loaded program (its $A000 bank's second set-up, for the effects that have one)
StageSetUpScrollByEffectFor:
.a8
.i8
    LAYOUT_PICK StageSetUpScrollByEffect, StageSetUpScrollByEffect10C5, StageSetUpScrollByEffect12D5

; @original ResetStageVariables 6B:80CB (every stage program holds it at $80CB with its own demo pads' address in the two LDA #)
; WHAT IT DOES: While the game runs, clears the random bytes, the work bytes zWaveCounter and zFrameTick and zDemoPadLast-zDemoPadFrames, and
; points the script pointer at the stage's demo pads.
; HOW: One test of zGameRunning, then the stores; the demo pads are the stage's entry of StageDemoPads (by slot, three bytes: the
; pointer and its bank, the disc's pads read at build time, stage_demo_pads.s).
; Entry: nothing. Exit: A zGameRunning, N and Z from it when it is zero; otherwise A the pointer's high byte and N, Z from it. X, Y, C, V kept.
ResetStageVariables:
.a8
.i8
    lda <zGameRunning
    beq @done
    stz <zRandom0
    stz <zRandom1
    stz <zRandom2
    stz <zRandom3
    stz <zWaveCounter
    stz <zFrameTick
    stz <zDemoPadLast
    stz <zDemoPadFrames
    php                             ; C and V kept
    phx
    jsr StageSlot
    sta <zScriptPtr                 ; slot * 3 (the slot stored a moment in the pointer's low byte, which is written below)
    asl a
    clc
    adc <zScriptPtr
    tax
    lda StageDemoPads+2,x
    sta zScriptPtrBank
    lda StageDemoPads,x
    sta <zScriptPtr
    lda StageDemoPads+1,x
    sta <zScriptPtrHi
    plx
    plp
    lda <zScriptPtrHi               ; A the high byte, N and Z from it
@done:
    rts

; Each stage's demo pads, in slot order (13ED's own, the pads its program's $80CB points at).
StageDemoPads:
    .faraddr DemoPad024D, DemoPad050D, DemoPad07CD, DemoPad092D, DemoPad0A8D, DemoPad0BED, DemoPad0D4D, DemoPad0EAD
    .faraddr DemoPad100D, DemoPad116D, DemoPad12CD, DemoPad160D, DemoPad18CD, DemoPad05BD, DemoPad071D, DemoPad087D
    .faraddr DemoPad09DD, DemoPad0B3D, DemoPad0C9D, DemoPad0DFD, DemoPad0F5D, DemoPad10BD, DemoPad13ED, DemoPad16BD

; @original the routine at $933F, sub-mode 6 of the stage (the word at $802B of every program's table)
; WHAT IT DOES: The first family's programs hold SaveAndMapStageBanks at $933F; the second family's hold the tally there (the same $312 bytes
; in all 13, compared on the disc), converted as StageSubModeTally12CF. StageHasTally says which, by slot.
; Entry, exit: as the routine it goes to; A, X, Y and every flag reach it unchanged.
StageSubModeSix:
.a8
.i8
    php
    pha
    phx
    jsr StageSlot
    tax
    lda StageHasTally,x
    plx
    beq @banks
    pla
    plp
    JUMP StageSubModeTally12CF
@banks:
    pla
    plp
    JUMP SaveAndMapStageBanks

; 1 where the stage's program is of the second family (the tally at $933F), in slot order.
StageHasTally:
    .byte 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0
    .byte 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1

; @original SetUpStageObjects 6B:8A5F (every stage program holds it at $8A5F; each reads its own section records)
; WHAT IT DOES: Sets a stage's objects up: clears the enemy slots, places the object stream and the axis from the section's record, clears
; the event flags when the record says to, walks the whole stream once, and runs the first frame of objects.
; HOW: The stage's four-byte record for zField83 is in StageObjectRecordsAll at slot * 96 + zField83 * 4 (a 16-bit index: 23 * 96 is over
; 255; the block is 96 bytes because stage 8's section order reaches entries 16 and 18 of its 22 records): the stream's place (two bytes), the axis, and a clear-the-flags byte. The original's two bank pairs mapped at $A000/$C000 have no
; SNES counterpart (the stream's bank is the room's, set by the room loader); StreamFullWalk then walks the stream from the scroll, and
; StepScrollAndRunObjects ends it.
; Entry: X the caller's. Exit: as RunObjects.
SetUpStageObjects:
.a8
.i8
    CALL VecClearEnemySlots
    CALL MapOverlayBank7
    jsr StageSlot
    rep #$30
.a16
.i16
    and #$00FF
    pha
    asl a
    clc
    adc $01,s                       ; slot * 3
    plx
    asl a
    asl a
    asl a
    asl a
    asl a
    pha                             ; slot * 96
    sep #$20
.a8
    lda <zField83
    asl a
    asl a
    rep #$20
.a16
    and #$00FF
    clc
    adc $01,s
    tax
    pla
    sep #$20
.a8
    lda StageObjectRecordsAll,x
    sta LevelStreamLo
    lda StageObjectRecordsAll+1,x
    sta LevelStreamHi
    lda StageObjectRecordsAll+2,x
    sta LevelAxis
    lda StageObjectRecordsAll+3,x
    sep #$10                        ; (N and Z stay the flag byte's)
.i8
    beq @at0
    ldx #$1F
@at1:
    stz EventFlags,x
    dex
    bpl @at1
@at0:
    CALL VecStreamFullWalk
    JUMP StepScrollAndRunObjects

; Each stage's table of run lists, in slot order.
StageVramRunTabs:
    .addr VramRuns024D, VramRuns050D, VramRuns07CD, VramRuns092D, VramRuns0A8D, VramRuns0BED, VramRuns0D4D, VramRuns0EAD
    .addr VramRuns100D, VramRuns116D, VramRuns12CD, VramRuns160D, VramRuns18CD, VramRuns05BD, VramRuns071D, VramRuns087D
    .addr VramRuns09DD, VramRuns0B3D, VramRuns0C9D, VramRuns0DFD, VramRuns0F5D, VramRuns10BD, VramRuns13ED, VramRuns16BD

; Every stage's section order (the original's table the LDA at $8670 and $8051 reads, 8 bytes from its address in the stage's program),
; in slot order. Each block is 8 bytes whatever the stage's count of sections: the original reads its byte at the section index from the
; program's image, so for every index 0-7 the same byte is read here.
; @disc load stage 0
; @disc bytes SectionOrders 6B:9B90 8
; @disc load stage 2
; @disc bytes SectionOrder050D 6B:9C20 8
; @disc load stage 4
; @disc bytes SectionOrder07CD 6B:9CD6 8
; @disc load stage 5
; @disc bytes SectionOrder092D 6B:9CD1 8
; @disc load stage 6
; @disc bytes SectionOrder0A8D 6B:9CAC 8
; @disc load stage 7
; @disc bytes SectionOrder0BED 6B:9CC4 8
; @disc load stage 8
; @disc bytes SectionOrder0D4D 6B:9CE7 8
; @disc load stage 9
; @disc bytes SectionOrder0EAD 6B:9DF6 8
; @disc load stage 10
; @disc bytes SectionOrder100D 6B:9C75 8
; @disc load stage 11
; @disc bytes SectionOrder116D 6B:9C77 8
; @disc load stage 12
; @disc bytes SectionOrder12CD 6B:9F35 8
; @disc load stage 14
; @disc bytes SectionOrder160D 6B:9CA5 8
; @disc load stage 16
; @disc bytes SectionOrder18CD 6B:9EA3 8
; @disc load stage 19
; @disc bytes SectionOrder05BD 6B:9E77 8
; @disc load stage 20
; @disc bytes SectionOrder071D 6B:9F3B 8
; @disc load stage 21
; @disc bytes SectionOrder087D 6B:9E64 8
; @disc load stage 22
; @disc bytes SectionOrder09DD 6B:9EAB 8
; @disc load stage 23
; @disc bytes SectionOrder0B3D 6B:9E76 8
; @disc load stage 24
; @disc bytes SectionOrder0C9D 6B:9E79 8
; @disc load stage 25
; @disc bytes SectionOrder0DFD 6B:9EA7 8
; @disc load stage 26
; @disc bytes SectionOrder0F5D 6B:9F1C 8
; @disc load stage 27
; @disc bytes SectionOrder10BD 6B:9F06 8
; @disc load stage 29
; @disc bytes SectionOrder13ED 6B:9F35 8
; @disc load stage 31
; @disc bytes SectionOrder16BD 6B:9F42 8

; Every stage's list by section (the original's table the LDA at $88B7 reads by zField82), 8 bytes a stage, in slot order; the addresses
; are each program's own (asm/rondo/system/stage_start.s, StageListByStep..W).
; @disc load stage 0
; @disc bytes StageListsByStep 6B:9B86 8
; @disc load stage 2
; @disc bytes StageListsByStep050D 6B:9C12 8
; @disc load stage 4
; @disc bytes StageListsByStep07CD 6B:9CC6 8
; @disc load stage 5
; @disc bytes StageListsByStep092D 6B:9CC3 8
; @disc load stage 6
; @disc bytes StageListsByStep0A8D 6B:9C9C 8
; @disc load stage 7
; @disc bytes StageListsByStep0BED 6B:9CBB 8
; @disc load stage 8
; @disc bytes StageListsByStep0D4D 6B:9CDB 8
; @disc load stage 9
; @disc bytes StageListsByStep0EAD 6B:9DEA 8
; @disc load stage 10
; @disc bytes StageListsByStep100D 6B:9C6C 8
; @disc load stage 11
; @disc bytes StageListsByStep116D 6B:9C65 8
; @disc load stage 12
; @disc bytes StageListsByStep12CD 6B:9F27 8
; @disc load stage 14
; @disc bytes StageListsByStep160D 6B:9C9C 8
; @disc load stage 16
; @disc bytes StageListsByStep18CD 6B:9EA0 8
; @disc load stage 19
; @disc bytes StageListsByStep05BD 6B:9E6D 8
; @disc load stage 20
; @disc bytes StageListsByStep071D 6B:9F31 8
; @disc load stage 21
; @disc bytes StageListsByStep087D 6B:9E61 8
; @disc load stage 22
; @disc bytes StageListsByStep09DD 6B:9EA8 8
; @disc load stage 23
; @disc bytes StageListsByStep0B3D 6B:9E73 8
; @disc load stage 24
; @disc bytes StageListsByStep0C9D 6B:9E76 8
; @disc load stage 25
; @disc bytes StageListsByStep0DFD 6B:9EA4 8
; @disc load stage 26
; @disc bytes StageListsByStep0F5D 6B:9F19 8
; @disc load stage 27
; @disc bytes StageListsByStep10BD 6B:9F03 8
; @disc load stage 29
; @disc bytes StageListsByStep13ED 6B:9F27 8
; @disc load stage 31
; @disc bytes StageListsByStep16BD 6B:9F3F 8

; Every stage's script by section and character (the original's table the LDA at $88C7 reads by twice zField82 plus the character),
; 16 bytes a stage, in slot order.
; @disc load stage 0
; @disc bytes StageScriptsByStep 6B:9B8E 16
; @disc load stage 2
; @disc bytes StageScriptsByStep050D 6B:9C1A 16
; @disc load stage 4
; @disc bytes StageScriptsByStep07CD 6B:9CCA 16
; @disc load stage 5
; @disc bytes StageScriptsByStep092D 6B:9CCB 16
; @disc load stage 6
; @disc bytes StageScriptsByStep0A8D 6B:9CA4 16
; @disc load stage 7
; @disc bytes StageScriptsByStep0BED 6B:9CBE 16
; @disc load stage 8
; @disc bytes StageScriptsByStep0D4D 6B:9CDF 16
; @disc load stage 9
; @disc bytes StageScriptsByStep0EAD 6B:9DEE 16
; @disc load stage 10
; @disc bytes StageScriptsByStep100D 6B:9C6F 16
; @disc load stage 11
; @disc bytes StageScriptsByStep116D 6B:9C6B 16
; @disc load stage 12
; @disc bytes StageScriptsByStep12CD 6B:9F2F 16
; @disc load stage 14
; @disc bytes StageScriptsByStep160D 6B:9C9F 16
; @disc load stage 16
; @disc bytes StageScriptsByStep18CD 6B:9EA1 16
; @disc load stage 19
; @disc bytes StageScriptsByStep05BD 6B:9E75 16
; @disc load stage 20
; @disc bytes StageScriptsByStep071D 6B:9F39 16
; @disc load stage 21
; @disc bytes StageScriptsByStep087D 6B:9E62 16
; @disc load stage 22
; @disc bytes StageScriptsByStep09DD 6B:9EA9 16
; @disc load stage 23
; @disc bytes StageScriptsByStep0B3D 6B:9E74 16
; @disc load stage 24
; @disc bytes StageScriptsByStep0C9D 6B:9E77 16
; @disc load stage 25
; @disc bytes StageScriptsByStep0DFD 6B:9EA5 16
; @disc load stage 26
; @disc bytes StageScriptsByStep0F5D 6B:9F1A 16
; @disc load stage 27
; @disc bytes StageScriptsByStep10BD 6B:9F04 16
; @disc load stage 29
; @disc bytes StageScriptsByStep13ED 6B:9F2F 16
; @disc load stage 31
; @disc bytes StageScriptsByStep16BD 6B:9F40 16

; Every stage's table of VRAM run lists (the original's table the LDA at $888D reads by twice zField82) and its lists, from each
; program's image (the extents are those the per-program copies of stage_vram_runs.s read).
; @disc load stage 0
; @disc ptrs VramRuns024D 6B:9BA0 4
; @disc bytes VramRunsData024D 6B:9BA8 26
; @disc load stage 2
; @disc ptrs VramRuns050D 6B:9C30 4
; @disc bytes VramRunsData050D 6B:9C38 57
; @disc load stage 4
; @disc ptrs VramRuns07CD 6B:9CE2 4
; @disc bytes VramRunsData07CD 6B:9CEA 63
; @disc load stage 5
; @disc ptrs VramRuns092D 6B:9CDF 3
; @disc bytes VramRunsData092D 6B:9CE5 135
; @disc load stage 6
; @disc ptrs VramRuns0A8D 6B:9CB8 4
; @disc bytes VramRunsData0A8D 6B:9CC0 144
; @disc load stage 7
; @disc ptrs VramRuns0BED 6B:9CCD 3
; @disc bytes VramRunsData0BED 6B:9CD3 50
; @disc load stage 8
; @disc ptrs VramRuns0D4D 6B:9CF3 4
; @disc bytes VramRunsData0D4D 6B:9CFB 70
; @disc load stage 9
; @disc ptrs VramRuns0EAD 6B:9E04 4
; @disc bytes VramRunsData0EAD 6B:9E0C 106
; @disc load stage 10
; @disc ptrs VramRuns100D 6B:9C7E 3
; @disc bytes VramRunsData100D 6B:9C84 54
; @disc load stage 11
; @disc ptrs VramRuns116D 6B:9C89 6
; @disc bytes VramRunsData116D 6B:9C95 63
; @disc load stage 12
; @disc ptrs VramRuns12CD 6B:9F45 4
; @disc bytes VramRunsData12CD 6B:9F4D 17
; @disc load stage 14
; @disc ptrs VramRuns160D 6B:9CAE 3
; @disc bytes VramRunsData160D 6B:9CB4 50
; @disc load stage 16
; @disc ptrs VramRuns18CD 6B:9EA6 1
; @disc bytes VramRunsData18CD 6B:9EA8 25
; @disc load stage 19
; @disc ptrs VramRuns05BD 6B:9E87 4
; @disc bytes VramRunsData05BD 6B:9E8F 30
; @disc load stage 20
; @disc ptrs VramRuns071D 6B:9F4B 4
; @disc bytes VramRunsData071D 6B:9F53 29
; @disc load stage 21
; @disc ptrs VramRuns087D 6B:9E67 1
; @disc bytes VramRunsData087D 6B:9E69 7
; @disc load stage 22
; @disc ptrs VramRuns09DD 6B:9EAE 1
; @disc bytes VramRunsData09DD 6B:9EB0 6
; @disc load stage 23
; @disc ptrs VramRuns0B3D 6B:9E79 1
; @disc bytes VramRunsData0B3D 6B:9E7B 6
; @disc load stage 24
; @disc ptrs VramRuns0C9D 6B:9E7C 1
; @disc bytes VramRunsData0C9D 6B:9E7E 6
; @disc load stage 25
; @disc ptrs VramRuns0DFD 6B:9EAA 1
; @disc bytes VramRunsData0DFD 6B:9EAC 7
; @disc load stage 26
; @disc ptrs VramRuns0F5D 6B:9F1F 1
; @disc bytes VramRunsData0F5D 6B:9F21 6
; @disc load stage 27
; @disc ptrs VramRuns10BD 6B:9F09 1
; @disc bytes VramRunsData10BD 6B:9F0B 15
; @disc load stage 29
; @disc ptrs VramRuns13ED 6B:9F45 4
; @disc bytes VramRunsData13ED 6B:9F4D 17
; @disc load stage 31
; @disc ptrs VramRuns16BD 6B:9F45 1
; @disc bytes VramRunsData16BD 6B:9F47 6

; Every stage's section records for its objects (the original's table the LDAs at $8A6B-$8A7D read by zField83 * 4), 96 bytes a stage
; (24 sections: stage 8 has 22 section records, stage 14 has 20, and its section order reaches entries 16 and 18), in slot order; the addresses are each program's own (asm/rondo/system/stage_objects.s, StageObjectRecords..W).
; @disc load stage 0
; @disc bytes StageObjectRecordsAll 6B:9BD2 96
; @disc load stage 2
; @disc bytes ObjectRecords050D 6B:9D01 96
; @disc load stage 4
; @disc bytes ObjectRecords07CD 6B:9E19 96
; @disc load stage 5
; @disc bytes ObjectRecords092D 6B:9E00 96
; @disc load stage 6
; @disc bytes ObjectRecords0A8D 6B:9E30 96
; @disc load stage 7
; @disc bytes ObjectRecords0BED 6B:9E05 96
; @disc load stage 8
; @disc bytes ObjectRecords0D4D 6B:9EA1 96
; @disc load stage 9
; @disc bytes ObjectRecords0EAD 6B:9F36 96
; @disc load stage 10
; @disc bytes ObjectRecords100D 6B:9D8A 96
; @disc load stage 11
; @disc bytes ObjectRecords116D 6B:9D54 96
; @disc load stage 12
; @disc bytes ObjectRecords12CD 6B:9F7E 96
; @disc load stage 14
; @disc bytes ObjectRecords160D 6B:9E26 96
; @disc load stage 16
; @disc bytes ObjectRecords18CD 6B:9F31 96
; @disc load stage 19
; @disc bytes ObjectRecords05BD 6B:9EBD 96
; @disc load stage 20
; @disc bytes ObjectRecords071D 6B:9F90 96
; @disc load stage 21
; @disc bytes ObjectRecords087D 6B:9E90 96
; @disc load stage 22
; @disc bytes ObjectRecords09DD 6B:9ED6 96
; @disc load stage 23
; @disc bytes ObjectRecords0B3D 6B:9EA1 96
; @disc load stage 24
; @disc bytes ObjectRecords0C9D 6B:9EA4 96
; @disc load stage 25
; @disc bytes ObjectRecords0DFD 6B:9ED3 96
; @disc load stage 26
; @disc bytes ObjectRecords0F5D 6B:9F47 96
; @disc load stage 27
; @disc bytes ObjectRecords10BD 6B:9F4A 96
; @disc load stage 29
; @disc bytes ObjectRecords13ED 6B:9F7E 96
; @disc load stage 31
; @disc bytes ObjectRecords16BD 6B:9F6D 96
