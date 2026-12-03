; asm/rondo/system/stage_load.s converted for the SA-1: the start of a stage's load (StageEnter, StageLoad). SaveVramToRam
; is not converted: it only reads the video chip's memory (snes/game/hw/stage_load.txt). Conventions:
; snes/game/player_input.s's head; snes/game/CONVENTIONS.md.
;
; StageLoad's pointer (zTemp0A-0B) is a native address of one of the tables below, in this file's bank.

.p816
.include "state.inc"

.export StageEnter, StageLoad

.segment "CODE"
.a8
.i8

; @original StageEnter 6A:6CA6
; WHAT IT DOES: Starts the stage asked for in zStage. Clears the stage's counters and
; turns the request into the stage to run: a request with bit 6 is a restart; otherwise a
; main stage leads to its secret version, and a secret to the next stage on. Some stages
; go elsewhere when they end, and stage 2 goes back to the title's load. Then StageLoad.
; HOW: Keeps the request in zStageRequested; zField8A says how the stage starts.
; Entry: nothing. Exit: as StageLoad, or as AdpcmLoad back at the title's load.
StageEnter:
.a8
.i8
    stz <zField80
    stz <zField89
    stz <zField85
    stz <zField82
    stz <zField8F
    stz <zField90
    stz <zField91
    stz <zField92
    stz <zField99
    lda #$05
    sta <zField95
    lda <zField8C
    and #$7F
    sta <zField8C
    CALL VecResetGameState
    CALL VecSoundStopAll
    lda <zStage
    sta <zStageRequested
    and #$40
    beq StageEnter_at0
    lda <zStage
    and #$BF
    sta <zStage
    stz <zField8A
    bra StageEnter_at1
StageEnter_at0:
    lda <zStage
    bmi StageEnter_at2
    ora #$80
    and #$FE
    ldx <zField8C
    cpx #$05
    bcc StageEnter_at3
    ora #$01
StageEnter_at3:
    sta <zStage
    lda #$03
    sta <zField8A
    bra StageEnter_at4
StageEnter_at2:
    and #$7F
    inc a
    inc a
    sta <zStage
    lda #$01
    sta <zField8A
StageEnter_at4:
    stz <zField8C
StageEnter_at1:
    lda <zStageRequested
    and #$40
    bne StageEnter_at5
    lda <zStage
    cmp #$80
    beq StageEnter_at6
    cmp #$02
    beq StageEnter_at7
    cmp #$85
    beq StageEnter_at8
    cmp #$0B
    beq StageEnter_at9
    cmp #$8B
    beq StageEnter_at10
    cmp #$8C
    beq StageEnter_at11
StageEnter_at5:
    bra StageEnter_at12
StageEnter_at6:
    lda #$01
    sta <zField8A
    lda #$02
    bra StageEnter_at13
StageEnter_at7:
    lda #$00
    sta <zStage
    lda #$04
    CALL LoadSceneScript
    lda #$06
    CALL LoadSceneScript
    lda #$24
    CALL AdpcmLoad
    rts
StageEnter_at8:
    ldy <zField83
    cpy #$0A
    bne StageEnter_at13
    lda #$01
    sta <zField8A
    lda #$07
    bra StageEnter_at13
StageEnter_at9:
    lda StagesVisited+4
    ora StagesVisited+9
    and #$01
    bne StageEnter_at14
    lda #$4A
    sta <zStageRequested
    lda #$0A
    bra StageEnter_at13
StageEnter_at14:
    lda #$0B
    bra StageEnter_at13
StageEnter_at10:
    lda #$01
    sta <zField8A
    lda #$4C
    sta <zStageRequested
    lda #$0C
    bra StageEnter_at13
StageEnter_at11:
    lda #$01
    sta <zField8A
    lda #$4E
    sta <zStageRequested
    lda #$0E
    bra StageEnter_at13
StageEnter_at13:
    sta <zStage
StageEnter_at12:
    stz <zField83

; @original StageLoad 6A:6D7C
; WHAT IT DOES: Loads the stage in zStage: the character's scene if another is loaded,
; the stage's two scenes, its ADPCM and a seek to its CD track, so the stage can start
; with its music at once. Secret stages and stages $10 and $0C first copy VRAM to RAM.
; HOW: StageScenes or, for bit 7, StageScenesSecret gives the scene by stage, through a pointer
; in zTemp0A-0B; StageAdpcm and StageTrack, or their secret tables, give the ADPCM and the track.
; The loads, the VRAM copy and the track seek are the hardware's (LoadSceneScript, SaveVramToRam, AdpcmLoad, CdSearchTrack).
; Entry: nothing. Exit: as CdSearchTrack, entered with X the stage's index. Clobbers zTemp0A-0B.
StageLoad:
.a8
.i8
    lda <zStage
    bpl StageLoad_at0
    lda #<StageScenesSecret
    sta <zTemp0A
    lda #>StageScenesSecret
    sta <zTemp0B
    lda #$09
    sta <zField8E
    bra StageLoad_at1
StageLoad_at0:
    lda #<StageScenes
    sta <zTemp0A
    lda #>StageScenes
    sta <zTemp0B
    stz <zField8E
    lda <zStage
    bne StageLoad_at1
    inc <zField8E
StageLoad_at1:
    lda <zStage
    and #$7F
    clc
    adc <zTemp0A
    sta <zTemp0A
    lda #$00                    ; CLA: the carry of the add is kept
    adc <zTemp0B
    sta <zTemp0B
    lda <zCharacter
    cmp <zCharacterLoaded
    beq StageLoad_at2
    sta <zCharacterLoaded
    CALL LoadSceneScript
StageLoad_at2:
    lda (<zTemp0A)
    clc
    adc <zCharacter
    CALL LoadSceneScript
    lda (<zTemp0A)
    inc a
    inc a
    CALL LoadSceneScript
    lda <zStage
    bpl StageLoad_at3
    CALL SaveVramToRam
    lda <zStage
    and #$7F
    tax
    lda StageAdpcmSecret,x
    clc
    adc <zCharacter
    CALL AdpcmLoad
    lda <zStage
    and #$7F
    tax
    lda StageTrackSecret,x
    JUMP CdSearchTrack
StageLoad_at3:
    cmp #$10
    beq StageLoad_at4
    cmp #$0C
    bne StageLoad_at5
StageLoad_at4:
    CALL SaveVramToRam
StageLoad_at5:
    lda <zStage
    and #$7F
    tax
    lda StageAdpcm,x
    clc
    adc <zCharacter
    CALL AdpcmLoad
    lda <zStage
    and #$7F
    tax
    lda StageTrack,x
    JUMP CdSearchTrack

; The kernel's tables by stage (17 stages, then 15 secret stages), from the disc.
; @disc load stage 0
; @disc bytes StageScenes 6A:74B1 17
; @disc bytes StageScenesSecret 6A:74C2 15
; @disc bytes StageTrack 6A:7115 17
; @disc bytes StageTrackSecret 6A:7126 15
; @disc bytes StageAdpcm 6A:7230 17
; @disc bytes StageAdpcmSecret 6A:7241 15
