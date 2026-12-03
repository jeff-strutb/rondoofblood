; The kernel's SA-1 routines under the original names: the game's start, the display on/off calls, the backup memory and the System Card calls the game
; makes that are not video, loading or sound. SA-1 code, game conventions (CONVENTIONS.md section 3). The routines named here are in HWROUTINES.txt's
; kernel_ part (KernelStart, ResetDisplayControl, WaitVblankDisplayOff, WriteVdcControl, ClearVdcControlHigh, WriteScreenTiming, BackupRead,
; BackupWrite, BackupFormat) or in its BIOS list (BiosEx*).

.p816
.include "state.inc"
.include "engine.inc"

.export KernelStart, ResetDisplayControl, WaitVblankDisplayOff, WriteVdcControl, ClearVdcControlHigh, WriteScreenTiming
.export BackupRead, BackupWrite, BackupFormat
.export BiosExJoysns, BiosExVsync, BiosExDspon, BiosExDspoff, BiosExBgon, BiosExScrmod, BiosExScrSiz, BiosExDotmod
.export BiosExSatclr, BiosExImode, BiosExMemopen, BiosExSetvec

BACKUP_BYTES = $90              ; the original's backup file: three slots of $30 bytes
BACKUP_MAGIC = BACKUP_BYTES     ; "RONDO" and the sum of the $90 bytes (word) follow the data in BackupFile

.segment "CODE"
.a8
.i8

; Zeroes LEN bytes of BW-RAM bank BANK from OFFSET (A = 0, 16-bit X; the loop is two instructions a byte).
.macro CLEAR_BW bank, offset, len
    .local loop
    ldx #$0000
loop:
    sta f:bank*$10000+offset,x
    inx
    cpx #len
    bne loop
.endmacro

; @original KernelStart 69:40F9
; WHAT IT DOES: The game's start: all game RAM and every engine work area of BW-RAM zero (the save file and the sound blocks excepted), the display control as the original sets it, the first scenes' scripts, the music wanted none.
; HOW: the original's order (interrupt.s): the RAM block fills (internal RAM $3000-$36FF and the CLEAR_BW runs below: every non-save claim of ENGINE.md section 2 in banks $40, $42, $43;
; the sound blocks ($40:7200-$74FF: SpcInit, MsuInit) and bank $41 (the S-CPU's reset) are cleared by their owners), zGameMode 0, ResetDisplayControl, LoadSceneScript 4 and 6,
; AdpcmLoad $24, zMusicWanted $FF. Left to others: the sound driver (SpcInit starts it on the S-CPU), the System Card's screen and dot clock
; modes (fixed here: Mode 1, 256 x 224), the interrupt vectors (kernel_boot.s), the idle loop (Sa1GameFrame's caller).
; Entry: once, the SA-1's reset. Exit: A, X, Y changed.
KernelStart:
.a8
.i8
    rep #$10
.i16
    ldx #$0000
    lda #$00
@iram:
    sta $3000,x
    inx
    cpx #$0700
    bne @iram
    ; BW-RAM is battery backed and holds whatever it held at power-off: every claim of ENGINE.md section 2 except the save file ($43:0000-$0FFF) and the blocks the S-CPU's
    ; SpcInit and MsuInit have just set ($40:7200-$74FF) is zeroed, so no subsystem's "init" ever reads a leftover (a magic byte, a ring index, a cache key, a dirty mask).
    CLEAR_BW $40, $0100, $1F00     ; the game's state window (state.map)
    CLEAR_BW $40, $2000, $5100     ; menu_ ($2000-$6CFF: slots, scenepic's SPV, MenuVars, MenuStage, the glyph regions' shadow), PalSaveArea ($6D00-$70FF)
    CLEAR_BW $42, $0000, $2700     ; the game's outside state, bg_load's BgRoom, vlist's variables
    CLEAR_BW $42, $4000, $2300     ; TerrainMap, TerrainList
    CLEAR_BW $42, $A000, $4000     ; the stage's object stream image
    CLEAR_BW $43, $1000, $F000     ; obj2's dynamic cells, bg_map ($4000-$C8FF), bgfx, tally (the save file below $1000 stays)
    sep #$10
.i8
    stz <zGameMode
    jsr ResetDisplayControl
    lda #$04
    CALL LoadSceneScript
    lda #$06
    CALL LoadSceneScript
    lda #$24
    CALL AdpcmLoad
    lda #$FF
    sta <zMusicWanted
    stz <zIdleFlag
    rts

; @original ResetDisplayControl 69:42D4
; WHAT IT DOES: Sets the display to come on: the game's control value becomes sprites and background on with the interrupt enabled, scroll zero, no
; raster effect, and a four-frame delay. The frame's video set-up (bg_raster's FrameVideoSetup) turns the screen on when the delay runs out.
; HOW: the state writes of the original; the chip write is the set-up's.
; Entry: none. Exit: A 4, N 0, Z 0. X and Y kept.
ResetDisplayControl:
.a8
.i8
    lda #$C8
    sta <zVdcCrLo
    lda #$00
    sta <zVdcCrHi
    sta f:ScrollX
    sta f:ScrollX+1
    sta f:ScrollY
    sta f:ScrollY+1
    sta <zRasterEffect
    lda #$04
    sta <zDisplayDelay
    rts

; @original WaitVblankDisplayOff 69:43D8
; WHAT IT DOES: Turns the screen off at the next vertical blank, and with it any raster effect; the game's wanted control value is kept (the next frame's
; video set-up puts the screen back on from it).
; HOW: waits for the S-CPU's next blank (EngNmiCount changes) with EngWait set so the S-CPU does not count the waiting frame late; asks for the forced
; blank (EngDisplayWant bit 7) and waits until the blank has applied it (EngBlankAck).
; Entry: none (the SA-1's frame is running; the S-CPU's blanks go on). Exit: A the value written (zVdcCrLo with the layers off), X and Y kept; EngBudget and EngBudgetObj ENG_UNITS_OFF.
WaitVblankDisplayOff:
.a8
.i8
    lda #$01
    sta f:EngWait
    lda f:EngNmiCount
    sta f:EngTmp+8
    lda f:EngDisplayWant
    ora #$80
    sta f:EngDisplayWant
@nmi:
    lda f:EngNmiCount
    cmp f:EngTmp+8
    beq @nmi
@ack:
    lda f:EngBlankAck
    beq @ack
    lda #$00
    sta f:EngWait
    sta f:RasterEffectNow
    rep #$20
.a16
    lda #ENG_UNITS_OFF          ; the screen is off now: this frame's budget is the large off-screen allowance (BudgetReset gives it only at a frame's start), so the loads
    sta f:EngBudget             ; that follow (bulk records, palettes, queue 0) are never refused for budget; the blanks that follow send the queues with the screen still forced off
    sta f:EngBudgetObj
    sep #$20
.a8
    lda <zVdcCrLo
    and #$3F
    sta f:VdcCrShadow
    rts

; @original WriteVdcControl 69:43EE
; WHAT IT DOES: The control value the game wants goes to the video chip: here the frame's video set-up reads zVdcCrLo itself, so nothing is written.
; Entry: none. Exit: A the high byte (zVdcCrHi), N and Z from it. X and Y kept.
WriteVdcControl:
.a8
.i8
    lda <zVdcCrHi
    rts

; @original ClearVdcControlHigh 69:5B6C
; WHAT IT DOES: Zeroes the video chip's control high byte: nothing to write here.
; Entry: none. Exit: A 0, N 0, Z 1. X and Y kept.
ClearVdcControlHigh:
.a8
.i8
    lda #$00
    rts

; @original WriteScreenTiming 69:431C
; WHAT IT DOES: The chip's horizontal timing for a screen width: the SNES picture is always 256 x 224, nothing to write.
; Entry: Y index. Exit: A 0. X and Y kept.
WriteScreenTiming:
.a8
.i8
    lda #$00
    rts

; @original BackupRead 6A:6C24
; WHAT IT DOES: Reads the game's backup file into RAM (SaveBuffer, $90 bytes).
; HOW: the file is BackupFile in the battery-backed BW-RAM; with its "RONDO" mark and sum right, it is copied; else the card's answer for a missing
; file (A 1) is given and nothing is copied, so the game goes on to format.
; Entry: none. Exit: A 0 and Z set when read; A 1 and Z clear when there is no valid file. X, Y changed.
BackupRead:
.a8
.i8
    jsr BackupCheck
    bne @none
    rep #$10
.i16
    ldx #$0000
@copy:
    lda f:BackupFile,x
    sta f:SaveBuffer,x
    inx
    cpx #BACKUP_BYTES
    bne @copy
    sep #$10
.i8
    lda #$00
    rts
@none:
    lda #$01
    rts

; @original BackupWrite 6A:6C43
; WHAT IT DOES: Writes the game's backup file from RAM (SaveBuffer, $90 bytes): there is always room.
; Entry: none. Exit: A 0 and Z set. X, Y changed.
BackupWrite:
.a8
.i8
    rep #$10
.i16
    ldx #$0000
@copy:
    lda f:SaveBuffer,x
    sta f:BackupFile,x
    inx
    cpx #BACKUP_BYTES
    bne @copy
    jsr BackupMark
    sep #$10
.i8
    lda #$00
    rts

; @original BackupFormat 6A:6C7A
; WHAT IT DOES: Formats the backup memory: a file of zeros with the mark.
; Entry: none. Exit: A 0, X 0, N and Z from it (never fails). Y changed.
BackupFormat:
.a8
.i8
    rep #$10
.i16
    ldx #$0000
    lda #$00
@zero:
    sta f:BackupFile,x
    inx
    cpx #BACKUP_BYTES
    bne @zero
    jsr BackupMark
    sep #$10
.i8
    lda #$00
    ldx #$00
    rts

; WHAT IT DOES: Writes the mark after the file's bytes: "RONDO", then the sum of the $90 bytes (word).
; Entry: 8-bit A, 16-bit X. Exit: A, X changed.
.i16
BackupMark:
.a8
.i16
    ldx #$0000
@name:
    lda f:BackupName,x
    sta f:BackupFile+BACKUP_MAGIC,x
    inx
    cpx #$0005
    bne @name
    jsr BackupSum
    sta f:BackupFile+BACKUP_MAGIC+5
    xba
    sta f:BackupFile+BACKUP_MAGIC+6
    rts

; WHAT IT DOES: Says whether the backup file's mark and sum are right.
; Entry: 8-bit A, 8-bit X. Exit: Z set when valid; A, X changed.
.i8
BackupCheck:
.a8
.i8
    rep #$10
.i16
    ldx #$0000
@name:
    lda f:BackupFile+BACKUP_MAGIC,x
    cmp f:BackupName,x
    bne @bad
    inx
    cpx #$0005
    bne @name
    jsr BackupSum
    cmp f:BackupFile+BACKUP_MAGIC+5
    bne @bad
    xba
    cmp f:BackupFile+BACKUP_MAGIC+6
    bne @bad
    sep #$10
.i8
    lda #$00
    rts
@bad:
.a8
.i16
    sep #$10
.i8
    lda #$01
    rts

; WHAT IT DOES: The sum of the file's $90 bytes, 16 bits: A its low byte, the high byte in B.
; Entry: 8-bit A, 16-bit X. Exit: A the low byte, B the high byte; X changed.
.i16
BackupSum:
.a8
.i16
    lda #$00
    sta f:EngTmp+6
    sta f:EngTmp+7
    ldx #$0000
@add:
    lda f:BackupFile,x
    clc
    adc f:EngTmp+6
    sta f:EngTmp+6
    bcc @next
    lda f:EngTmp+7
    inc a
    sta f:EngTmp+7
@next:
    inx
    cpx #BACKUP_BYTES
    bne @add
    lda f:EngTmp+7
    xba
    lda f:EngTmp+6
    rts

BackupName:
    .byte "RONDO"

; ---- the System Card calls that need nothing on the SNES, or are the S-CPU's job already ----
; @original BiosExJoysns E063
; WHAT IT DOES: The pad read: the S-CPU reads the pads in every blank; the new presses are made by KernelPad in the frame. Nothing to do.
; Entry: none. Exit: A 0.
BiosExJoysns:
.a8
.i8
    lda #$00
    rts

; @original BiosExVsync E07B
; WHAT IT DOES: Waits for the next vertical blank (only the old-card screen, which runs outside the frame, calls it).
; HOW: EngWait set so the blank does not count the wait late.
; Entry: none. Exit: A 0.
BiosExVsync:
.a8
.i8
    lda f:EngNmiCount
    sta f:EngTmp+8
    lda #$01
    sta f:EngWait
@wait:
    lda f:EngNmiCount
    cmp f:EngTmp+8
    beq @wait
    lda #$00
    sta f:EngWait
    rts

; @original BiosExDspon E096
; WHAT IT DOES: The display on: the screen's forced blank released at the next blank.
; Entry: none. Exit: A 0.
BiosExDspon:
.a8
.i8
    lda f:EngDisplayWant
    and #$7F
    sta f:EngDisplayWant
    lda #$00
    rts

; @original BiosExDspoff E099
; WHAT IT DOES: The display off: the screen forced blank at the next blank (the caller does not wait).
; Entry: none. Exit: A 0.
BiosExDspoff:
.a8
.i8
    lda f:EngDisplayWant
    ora #$80
    sta f:EngDisplayWant
    lda #$00
    rts

; WHAT IT DOES: The calls that only set the PC Engine's video chip or its vectors up (background on, screen and dot-clock modes, sprite table clear,
; interrupt mode, backup RAM open, vector set): nothing to do on the SNES (Mode 1, 256 x 224, the table is built by the sprite engine every frame).
; Entry: none. Exit: A 0.
BiosExBgon:
BiosExScrmod:
BiosExScrSiz:
BiosExDotmod:
BiosExSatclr:
BiosExImode:
BiosExMemopen:
BiosExSetvec:
    lda #$00
    rts
