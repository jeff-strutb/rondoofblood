; frame.s -- the kernel's start and its frame interrupt, native. Written from the routines' assembly and C
; (asm/rondo/system/interrupt.s, video.s): every RAM write they make is made, in their order; what they wrote to
; the VDC and VCE becomes the SNES's picture state (native.inc), which the S-CPU sets in vertical blank.
;
; The calls into the game go to the translated copy for the banks the original maps before the call
; (native.py's exports: R_<routine>__<MPR3-6>, E_<disc>_<run>__<MPR3-6>, L_<label>__<MPR3-6>; xx a bank
; codemap does not know there).

.p816
.smart -
.include "native.inc"
.include "ram.inc"

.export NativeFrame, NativeTrapTable, NativeCr
.export Native_KernelStart, Native_FrameInterrupt, Native_IgnoredInterrupt
.export Native_SelectVdcRegister, Native_ResetDisplayControl, Native_ClearVdcControlHigh
.export Native_WaitVblankDisplayOff, Native_WriteBandScroll
.export Bios_E069

.import Native_LoadSceneScript, Native_AdpcmLoad, Native_SoundFrameTick
.import Native_WriteScreenTiming
.import L_ModeEnding_at0__6A6Bxxxx, R_RasterStart__6Axxxxxx, R_FrameModeDispatch__6A6Bxxxx
.import E_128800_8000__6A6C6F74, E_128803_8003__6A6C6F74, R_NextRandom__6A6Cxxxx
.import R_SelectVdcControl__6Axxxxxx

.macro CRUMB n
    php
    pha
    lda #n
    sta f:$400BF0
    pla
    plp
.endmacro
.macro CHKS n
    php
    rep #$20
    .a16
    pha
    tsc
    clc
    adc #3
    cmp f:NativeScratch+$D0
    beq :+
    sta f:NativeScratch+$D2
    jsl NativeTrap
    .word $FFE0 + n
:   pla
    plp
    .a8
.endmacro

.segment "GAME"
.a8
.i8

.a8
.i8
NativeFrame:
    jsr Native_FrameInterrupt
    CRUMB $32
    php                         ; the return into Sa1Irq, in bank $00, else stopped (diagnosis)
    pha
    lda 5,s
    beq :+
    sei
    lda #$ED
    sta f:TrapCode
    lda #$FF
    sta f:TrapCode+1
@bad:
    bra @bad
:   pla
    plp
    rtl

.a8
.i8
NativeTrapTable:
    jsl NativeTrap
    .word $FFFE

; ------------------------------------------------------------------------------------------- the start

; KernelStart (0043:0F9): RAM zeroed, the card's set-up, the display reset, scenes 4 and 6, the title's voice,
; the interrupts; then, in place of KernelIdle, the prototype's way into stage 0 (PLAN.md, section 8): what
; ModeEnding does when the opening is over (ModeEnding_at0), inside a frame as the original runs it (zFrameBusy
; set: the frame interrupts it waits on take LateFrame), with zStage $40 (stage 0, a new run), Richter, no
; character loaded, mode 10, the 64 x 64 map ModeBoot asks of the card.
.a8
.i8
Native_KernelStart:
    lda #$05                    ; the BAT's shape: the prototype's way into stage 0 (below) has the stage's 64 x 64
    sta f:BatShape              ; from the start (the card's boot leaves 32 x 32; ex_scrsiz sets the rest)
    ldx #$00
@zp:
    stz z:$00,x                 ; tai KernelZeros,ZeroPage,zRamBaseBank
    inx
    cpx #<zRamBaseBank
    bne @zp
    rep #$10
    .i16
    ldx #SoundCommandIn
@ram:
    stz a:$0000,x               ; tai KernelZeros,SoundCommandIn,$4000-SoundCommandIn
    inx
    cpx #$4000
    bne @ram
    sep #$10
    .i8
    ; ex_scrmod, ex_dotmod: the card's screen mode and dot clock: the SNES's picture is fixed (scpu.s)
    stz a:BiosScreenLo
    lda #$10
    sta a:BiosScreenHi
    jsr NativeOamClear          ; ex_satclr
    lda #$00
    sta z:zGameMode
    jsr NativeSndInit           ; SoundDrvInit: the sound model's state (snd.s; the SPC700 driver is the S-CPU's)
    jsr Native_ResetDisplayControl
    lda #$0D
    jsr Native_SelectVdcRegister
    lda #$E0                    ; VDS: the display's vertical start: the SNES's is fixed
    lda #$04
    jsr Native_LoadSceneScript
    lda #$06
    jsr Native_LoadSceneScript
    lda #$24
    jsr Native_AdpcmLoad
    lda #$FF
    sta z:zMusicWanted
    ; ex_setvec 1 and 2: the SA-1's interrupt runs Native_FrameInterrupt (sa1.s); the second is unused
    lda #$06
    sta z:BiosIrqDisable
    stz z:zIdleFlag
    ; ---- the prototype's way into stage 0
    sei
    lda #$01
    sta z:zFrameBusy
    cli
    lda #$05
    jsr Bios_E069
    lda #$40
    sta z:zStage
    stz z:zCharacter
    lda #$FF
    sta z:zCharacterLoaded
    lda #$0A
    sta z:zGameMode
    jsr L_ModeEnding_at0__6A6Bxxxx
    sei
    stz z:zFrameBusy
    cli
@idle:
    bra @idle                   ; KernelIdle

.a8
.i8
NativeOamClear:
    rep #$10
    .i16
    ldx #$0000
@o:
    lda #$00
    sta f:OamBuf,x              ; X 0
    lda #$E0
    sta f:OamBuf+1,x            ; Y below the picture
    lda #$00
    sta f:OamBuf+2,x
    sta f:OamBuf+3,x
    inx
    inx
    inx
    inx
    cpx #$0200
    bne @o
@hi:
    lda #$00
    sta f:OamBuf,x
    inx
    cpx #$0220
    bne @hi
    sep #$10
    .i8
    lda #$01
    sta f:VOamDirty
    rts

; ------------------------------------------------------------------------------------------- the frame

; FrameInterrupt (0043:177), entered as the VDC's interrupt at the vertical blank (the SA-1's registers saved by
; Sa1Irq). The VDC's status reads as the vertical blank ($20). The MPRs it saves and maps are no more: each call
; below goes to the copy for the banks it maps there.
.a8
.i8
Native_FrameInterrupt:
    lda z:zVdcReg
    pha
    lda #$20
    sta z:zVdcStatus
    cli
    inc z:zFrameCount
    lda z:zFrameBusy
    beq @run
    jmp LateFrame
@run:
    php                         ; the stack's depth here, checked after each call into the game (a call that
    rep #$20                    ; returns with the stack moved stops the SA-1 with its number: diagnosis)
    .a16
    tsc
    inc a
    sta f:NativeScratch+$D0
    plp
    .a8
    inc z:zFrameBusy
    ldy z:zVideoMode
    lda a:VceControlTable,y
    eor #$04                    ; VCE control: the dot clock; the SNES's is fixed
    tya
    asl a
    tay
    jsr Native_WriteScreenTiming
    lda z:zVdcCrLo
    and #$FB
    sta z:zVdcCrLo
    lda z:zRasterEffect
    sta a:RasterEffectNow
    beq @noraster
    lda z:zRasterArg
    sta a:RasterLine
    stz a:RasterStep
    lda #$06
    jsr Native_SelectVdcRegister
    ; RCR: the raster line plus $40 (the raster effects are not native yet)
    jsr R_RasterStart__6Axxxxxx
    lda z:zVdcCrLo
    ora #$04
    sta z:zVdcCrLo
@noraster:
    lda z:zVdcCrLo
    ldx z:zDisplayDelay
    beq @cr
    dec z:zDisplayDelay
    beq @cr
    and #$3F
@cr:
    ora #$08
    tay
    jsr R_SelectVdcControl__6Axxxxxx
    sty a:VdcCrShadow
    tya
    jsr NativeCr
    lda a:ScrollXFrac
    sta a:ScrollBandFirst
    lda a:ScrollXLo
    sta a:ScrollBgxLo
    lda a:ScrollXHi
    sta a:ScrollBgxHi
    lda a:ScrollYFrac
    sta a:ScrollBandFourth
    lda a:ScrollYLo
    sta a:ScrollBgyLo
    lda a:ScrollYHi
    sta a:ScrollBgyHi
    ldx #$00
    jsr Native_WriteBandScroll
    ; MPR4 base+4, MPR5 base+7, MPR6 base+$0C: the frame overlay's two entries
    CRUMB 17
    jsr E_128803_8003__6A6C6F74
    CHKS 1
    CRUMB 18
    jsr E_128800_8000__6A6C6F74
    CHKS 2
    CRUMB 19
    jsr Native_SoundFrameTick
    CHKS 3
    CRUMB 20
    jsr Bios_E063
    CHKS 4
    CRUMB 21
    jsr R_NextRandom__6A6Cxxxx
    CHKS 5
    ; MPR4 base+3: the mode's frame
    CRUMB 22
    jsr R_FrameModeDispatch__6A6Bxxxx
    CHKS 6
.ifndef NO_RASTER
    lda a:RasterEffectNow       ; the frame's raster effect: on the PC Engine its raster interrupts come after the
    beq :+                      ; vertical blank's video part and the frame's logic (measured on Beetle, stage $10's
    jsr NativeRasterFrame       ; effect 24), and before the sprite writer, which reads RasterFlatLine (raster.s)
:
.endif
    ; MPR3 base+0, MPR4 base+$0A, MPR5 base+7: the sprite overlay's entry 0 (WriteObjectSprites), the sprite table
    CRUMB 23
    jsr Native_WriteObjectSprites   ; the sprite writer, hand-ported (objsprites.s): OAM, handed to the S-CPU
    CHKS 7
    lda #$13
    jsr Native_SelectVdcRegister
    stz z:zFrameBusy
    stz z:zSoundBusy
    lda a:ScreenWideFlag
    beq FrameInterruptExit
    ldy #$02
    jsr Native_WriteScreenTiming
.a8
.i8
FrameInterruptExit:
    CRUMB $30
    pla
    jsr Native_SelectVdcRegister
    CRUMB $31
    rts

.a8
.i8
Native_IgnoredInterrupt:
    rts

; LateFrame (0043:298): the last frame is still running: the raster line, the display control and the first
; band's scroll again, and the sound.
.a8
.i8
LateFrame:
    CRUMB $40
    lda z:zVdcCrLo
    and #$FB
    sta z:zVdcCrLo
    lda a:RasterEffectNow
    beq @cr
    stz a:RasterStep
    lda #$06
    jsr Native_SelectVdcRegister
    lda z:zVdcCrLo
    ora #$04
    sta z:zVdcCrLo
@cr:
    jsr R_SelectVdcControl__6Axxxxxx
    lda a:VdcCrShadow
    ora #$08
    jsr NativeCr
    ldx #$00
    jsr Native_WriteBandScroll
.ifndef NO_RASTER
    lda a:RasterEffectNow       ; LateFrame zeroed RasterStep and set the raster line again: the steps run again
    beq :+
    jsr NativeRasterFrame
:
.endif
    jsr Native_SoundFrameTick
    bra FrameInterruptExit

; ------------------------------------------------------------------------------------------- video.s

; The VDC's control register's low byte, as the SNES's: bit 7 the background on, bit 6 the sprites on; both
; off is the PC Engine's blank screen, the SNES's forced blank. A kept; flags kept.
.a8
.i8
NativeCr:
    php
    pha
    and #$C0
    bne @on
    lda #$80
    sta f:VInidisp
    pla
    plp
    rts
@on:
    lsr a                       ; bit 7 (BG) -> bit 0 BG1, bit 6 (sprites) -> bit 4 OBJ
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    pha
    and #$02
    beq :+
    lda #$01                    ; BG1
:   sta f:NativeScratch
    pla
    and #$01
    beq :+
    lda #$10                    ; OBJ
:   ora f:NativeScratch
    sta f:VTm
    lda #$0F
    sta f:VInidisp
    pla
    plp
    rts

; SelectVdcRegister (0046:366): the register number to zVdcReg. A kept, flags kept.
.a8
.i8
Native_SelectVdcRegister:
    sta z:zVdcReg
    rts

; ResetDisplayControl (0046:308): CR $C8 (its low four bits written: display off), zero high byte, the scroll
; zero, no raster effect, four frames before the display.
.a8
.i8
Native_ResetDisplayControl:
    jsr R_SelectVdcControl__6Axxxxxx
    lda #$C8
    sta z:zVdcCrLo
    and #$0F
    jsr NativeCr
    lda #$00
    sta z:zVdcCrHi
    stz a:ScrollXLo
    stz a:ScrollXHi
    stz a:ScrollYLo
    stz a:ScrollYHi
    stz z:zRasterEffect
    lda #$04
    sta z:zDisplayDelay
    rts

; ClearVdcControlHigh (0046:36C): CR's high byte zero. Exit A 0.
.a8
.i8
Native_ClearVdcControlHigh:
    lda #$00
    pha
    jsr R_SelectVdcControl__6Axxxxxx
    pla
    rts

; WaitVblankDisplayOff (0043:3D8): waits for the frame interrupt's vertical blank, then the raster effect off
; and the display off.
.a8
.i8
Native_WaitVblankDisplayOff:
    stz z:zVdcStatus
@wait:
    lda z:zVdcStatus
    and #$20
    beq @wait
    stz a:RasterEffectNow
    jsr R_SelectVdcControl__6Axxxxxx
    lda z:zVdcCrLo
    and #$3F
    sta a:VdcCrShadow
    jsr NativeCr
    rts

; WriteBandScroll (0043:2F9): band X's scroll into BXR and BYR: BG1's scroll. Exit A BYR's high byte.
.a8
.i8
Native_WriteBandScroll:
    lda #$07
    jsr Native_SelectVdcRegister
    lda #$08
    jsr Native_SelectVdcRegister
    lda a:ScrollBgyLo,x         ; BXR, BYR: BG1's scroll, as the SNES's map holds the BAT (map.s NativeFoldHV)
    sta f:NativeScratch+20
    lda a:ScrollBgyHi,x
    sta f:NativeScratch+21
    lda a:ScrollBgxLo,x
    sta f:NativeScratch+22
    lda a:ScrollBgxHi,x
    sta f:NativeScratch+23
    phx
    rep #$30
    .a16
    .i16
    lda f:NativeScratch+20
    tax
    lda f:BatShape              ; the stage's 64 x 64 BAT is BG1's map as it is: BXR and BYR are its scroll
    and #$0007
    cmp #$0005
    lda f:NativeScratch+22
    bcc :+                      ; (another shape, the front end's: placed as map.s holds it)
    beq :++
:   jsr NativeFoldHV
:   sta f:VBg1H
    txa
    sta f:VBg1V
    sep #$30
    .a8
    .i8
    plx
    lda a:ScrollBgyHi,x         ; exit: A BYR's high byte, N and Z from it
    rts

; ------------------------------------------------------------------------------------------- the card

; cd_pause, cd_fade: snd.s (posted to the S-CPU's MSU-1 side).

; ex_scrsiz (0000:E069, syscard video.c): the BAT's size, MWR bits 4-6: the shape the SNES's map holds the BAT in
; (map.s BatShape, MapFold); a new shape places the whole BAT again from what the game wrote. Exit as the card's: A the
; register (its dot bits, kept by the card from its boot, not kept here: 0), Y the bits, N and Z from A, C clear; X
; and V kept.
.a8
.i8
Bios_E069:
    and #$07
    pha
    phx
    cmp f:BatShape
    beq :+
    sta f:BatShape
    php
    rep #$30
    .a16
    .i16
    jsr NativeMapRebuild
    plp
    .a8
    .i8
:   plx
    pla
    asl a
    asl a
    asl a
    asl a
    tay
    clc
    ora #$00
    rts

; ex_joysns (0000:E063): the pad. The SNES's buttons as the PC Engine's: B is I, Y is II, SELECT, START is
; RUN; the card keeps the pad, the presses new since the last read, and the last.
.a8
.i8
Bios_E063:
    lda f:PadNow+1              ; B Y SELECT START UP DOWN LEFT RIGHT
    sta f:NativeScratch+1
    lda #$00
    sta f:NativeScratch
    lda f:NativeScratch+1
    bit #$80
    beq :+
    lda #$01
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$40
    beq :+
    lda #$02
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$20
    beq :+
    lda #$04
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$10
    beq :+
    lda #$08
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$08
    beq :+
    lda #$10
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$01
    beq :+
    lda #$20
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$04
    beq :+
    lda #$40
    ora f:NativeScratch
    sta f:NativeScratch
    lda f:NativeScratch+1
:   bit #$02
    beq :+
    lda #$80
    ora f:NativeScratch
    sta f:NativeScratch
:   lda a:BiosPadState
    eor #$FF
    and f:NativeScratch
    sta a:BiosJoyTrigger
    lda f:NativeScratch
    sta a:BiosPadState
    rts
