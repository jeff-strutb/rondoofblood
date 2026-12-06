; driver.asm -- the native SPC700 sound driver for Rondo of Blood on the SNES.
;
; It plays the game's PSG sound effects and jingles, and the in-game voices. It is the game's own sound driver
; ported to the SPC700 (src/rondo/audio/sound_driver.c, the typed C of asm/rondo/audio/sound_driver.s): the same
; sequence commands, notes, envelopes, slides, vibrato, tremolo, glides, loops and priorities, routine for routine,
; with the same values. Where the original writes its sound chip, this driver writes the S-DSP, at the same
; point: a note's pitch from the S-DSP pitches its notes were converted to at build time (SPitch, SStep), the
; waveform as a BRR instrument in the form that pitch needs, the volume as GAIN, the balance by pan as each
; side's VOL (BALVOL), the noise as the recorded noise sample at its pitch (NOISEP). Nothing keeps the
; original chip's registers or values.
;
; The earlier attempt's driver (branch snes-port, docs/rondo/snes/SOUND.md) is the base. What differs here:
;   - the tick comes from SPC timer 2, at the PC Engine's frame rate, not from the S-CPU (see Tick);
;   - the in-game voice is streamed in: a clip is BRR in the MSU-1's data (spc_voices.py); the S-CPU fills one buffer
;     (SET_BASE up, the one sample VOICE_FIRST) a chunk at a time while the clip plays, ahead of the S-DSP, and a
;     voice is played by one item giving its pitch;
;   - the data is brought in by the S-CPU through the load mode (the IPL brings only this code).
; The data's addresses are spc_layout.asm's (written by spc_data.py).
;
; Assembled by asar (arch spc700; tools/snes/sound/spc_asar.sh pins it). The output is SPC RAM from $0600.
;
; Talking to the S-CPU (ports $F4-$F7 here, $2140-$2143 there). An item: the S-CPU writes ports 1-3, then
; port 0, a count it moves on for each item (never 0); the driver, seeing port 0 change, takes the item and echoes
; the count on port 0 when it is done. Port 2 says what the item is:
;   $00         a sound command (the original's SoundCommand), port 1 the command; answered in port 1: 0 taken or
;               dropped, 1 an in-game voice command ($62 up) for the S-CPU's voice side to play, 2 held by music $60
;   $04         the main volume: port 1 the S-DSP's MVOL
;   $08         start: the data is in, run SoundInit and the tick
;   $10         load mode: blocks of data follow, three bytes a handshake (LoadBlocks), until the end block
;   $20         stop the in-game voice
;   $30         a chunk of the in-game voice's clip: port 1 the handshakes (1-255); that many three-byte handshakes
;               follow, into the buffer where the last chunk ended (the load mode's handshake), then the main loop
;   $31         a new clip: the voice stopped, the buffer's write place back at its start
;   $40 + h     play the in-game voice: port 1 its sample number, port 3 the pitch's low byte, h its high 4 bits
;   $80 + p     the game's pause bit p (zPaused bit 0): the next tick follows it
; Port 3 out: $A0, plus 1 while the in-game voice plays. Port 1 out is a command's result.

arch spc700
norom
org 0
base $0600

incsrc "spc_layout.asm"

; ------------------------------------------------------------------------------- the S-DSP and the ports
DSPADDR = $F2
DSPDATA = $F3
CONTROL = $F1
TIMER2  = $FC                   ; timer 2's divisor
T2OUT   = $FF                   ; its output (4 bits, cleared by a read)
PORT0 = $F4
PORT1 = $F5
PORT2 = $F6
PORT3 = $F7

DIRPAGE   = $1D         ; the sample directory, $1D00
NOISESRC  = 0           ; the noise sample's number
SILENTSRC = 2           ; a silent sample: a voice with no instrument, or a pitch the S-DSP cannot carry
MVOL      = 127         ; the main volume (spc_data.py: LEVELS)
VOICE_VOL = 127         ; the in-game voice: S-DSP voice 6, VOL and GAIN
TICK_DIV  = 107         ; timer 2's divisor: 107 x 15.625 us = 1.671875 ms
TICK_EVERY = 10         ; timer counts a tick: 16.71875 ms, 59.813 Hz (the PC Engine's frame is 59.826 Hz, 1365 x 263 /
                        ; 21.477 MHz: the tick is 0.02% slow)

; ------------------------------------------------------------------------------- direct page
zWordLo      = $00      ; zSoundWordLo/Hi: a product, a pointer, the pitch offset
zWordHi      = $01
zScratch     = $02      ; zSoundScratch
zFine        = $03      ; zSoundFine (the low byte of the step word with zStepHi)
zStepHi      = $04      ; zSoundStepHi
zQuoLo       = $05      ; zSoundQuotientLo/Hi
zQuoHi       = $06
zSeqLo       = $07      ; zSoundSequenceLo/Hi: the place in the channel's sequence
zSeqHi       = $08
zTableLo     = $09      ; zSoundTableLo/Hi
zTableHi     = $0A
zChannel     = $0B      ; zSoundChannel
zChannelBit  = $0C      ; zSoundChannelBit
zChannelsOn  = $0D      ; zSoundChannelsOn
zAltBalance  = $0E      ; zSoundAltBalance
zVoice       = $0F      ; the voice (0-5) the driver is setting: the original's selected PSG channel
zArgs        = $10      ; SoundCommandArgs: 3 bytes
zCmdByte     = $13      ; SoundCommandByte
zT0          = $14      ; work
zT1          = $15
zT2          = $16
zT3          = $17
zPtrLo       = $18      ; work pointer
zPtrHi       = $19
zCount       = $1A      ; the S-CPU's last count
zEnded       = $1B      ; set when a sequence's end took the channel off
zLess        = $1C      ; SoundApplyVolume's amount to take off
zHeld        = $1D      ; set when channel 4 or 5 is left alone for an effect
zResult      = $1E      ; a command's result for the S-CPU
zItemType    = $1F      ; the item's port 2
zPausedIn    = $20      ; the game's pause bit (zPaused bit 0)
zKon         = $21      ; voices to key on in this output pass
zVox         = $22      ; the S-DSP routines' own work byte (zT2 is SoundVolumeTick's across them)
zTickAcc     = $23      ; timer 2's counts not yet made a tick
zVoiceOn     = $24      ; the in-game voice is playing
zRunning     = $25      ; the data is in and SoundInit has run
zH1          = $28      ; LoadBlocks: a handshake's ports 1-3
zH2          = $29
zH3          = $2A
zDestLo      = $2B      ; where the next byte goes
zDestHi      = $2C
zLeftLo      = $2D      ; triplets left
zLeftHi      = $2E
zRem         = $2F      ; bytes left over
zVPtrLo      = $30      ; the in-game voice's buffer: where the next chunk goes
zVPtrHi      = $31

; ------------------------------------------------------------------------------- globals
CommandIn    = $0580    ; SoundCommandIn
Fading       = $0581    ; SoundFading
FadeStep     = $0582    ; SoundFadeStep
InCommand    = $0583    ; SoundInCommand
Paused       = $0584    ; SoundPaused
FullTempo    = $0585    ; SoundFullTempo (nothing sets it; kept as the original reads it)
MainVol      = $0586    ; the main volume: $FF full, 0 off (voices 0-5's VOL 0)
; the S-DSP voices 0-5, as the driver last set them
VolL         = $0590    ; VOL left and right as SoundSetControl set them (written while MainVol is not 0)
VolR         = $0598
Inst         = $05A0    ; the BRR instrument loaded (WAVESRC's sample number), $FF none
Form         = $05A8    ; its form by the note (SFORM: 0-5), $FF silent
Mode         = $05B0    ; 0 the instrument, 1 the noise sample (voices 4 and 5)
Loads        = $05B8    ; waveform loads this tick

; ------------------------------------------------------------------------------- the channels: 8 bytes each
!f = $0200
macro field(name)
  <name> = !f
  !f #= !f+8
endmacro
%field(SequenceLo)
%field(SequenceHi)
%field(TempoSlideBy)
%field(TempoLo)
%field(TempoTarget)
%field(TempoPhase)
%field(Tempo)
%field(NoteLength)
%field(GateTimer)
%field(DefaultArg)
%field(Gate)
%field(LoopACount)
%field(LoopBCount)
%field(VolumeAddA)
%field(VolumeAddB)
%field(DetuneAFine)
%field(DetuneBFine)
%field(DetuneANote)
%field(DetuneBNote)
%field(LoopAStartLo)
%field(LoopBStartLo)
%field(LoopAStartHi)
%field(LoopBStartHi)
%field(RepeatState)
%field(RepeatMarkLo)
%field(RepeatMarkHi)
%field(RepeatReturnLo)
%field(RepeatReturnHi)
%field(SlideStepLo)
%field(SlideStepHi)
%field(SlideLo)
%field(SlideHi)
%field(SlideTarget)
%field(VolumeBase)
%field(PanStepLo)
%field(PanStepHi)
%field(PanLo)
%field(Pan)
%field(PanTarget)
%field(PanSet)
%field(GlideFrames)
%field(GlideDelay)
%field(PitchFine)
%field(PitchNote)
%field(GlideStepLo)
%field(GlideStepHi)
%field(GlideTargetFine)
%field(GlideTargetNote)
%field(GlideFramesSet)
%field(GlideDelaySet)
%field(GlideFromLast)
%field(GlideOffsetFine)
%field(GlideOffsetNote)
%field(VibratoWait)
%field(VibratoPhase)
%field(VibratoDepthLo)
%field(VibratoDepth)
%field(VibratoDepthMax)
%field(VibratoDelay)
%field(VibratoSpeed)
%field(VibratoGrowLo)
%field(VibratoGrowHi)
%field(ModulationPhaseLo)
%field(ModulationPhase)
%field(ModulationSpeed)
%field(ModulationMaskLo)
%field(ModulationMaskHi)
%field(TremoloPhase)
%field(TremoloWait)
%field(TremoloDepth)
%field(TremoloSpeed)
%field(TremoloDelay)
%field(ChannelWave)
%field(Transpose)
%field(FineTune)
%field(Resting)
%field(RampBy)
%field(RampLo)
%field(RampHi)
%field(AttackRate)
%field(AttackLevel)
%field(DecayRate)
%field(ReleaseRate)
%field(SustainLevel)
%field(EnvelopeTimer)
%field(EnvelopePhase)
%field(EnvelopeLevel)
%field(ChannelCommand)
%field(GateSet)
%field(VolumeDefault)
%field(ReturnLo)
%field(ReturnHi)
%field(ChannelPriority)
assert !f <= $0580, "channel fields overrun the globals"

; =============================================================================== start
; Start: the IPL's upload ends here. Nothing is run until the S-CPU's start item: the data it needs is not yet in.
Start:
    clrp
    mov x, #$EF
    mov sp, x
    mov a, #0
    mov x, #0
-   mov (x+), a                 ; direct page $00-$EF
    cmp x, #$F0
    bne -
    mov y, #0                   ; $0200-$05FF
-   mov $0200+y, a
    mov $0300+y, a
    mov $0400+y, a
    mov $0500+y, a
    dbnz y, -
    mov TIMER2, #TICK_DIV
    mov CONTROL, #$B4           ; IPL ROM kept, input ports cleared, timer 2 on
    ; the S-DSP: no reset, no mute, no echo writes; no echo, no noise, no pitch modulation
    mov DSPADDR, #$6C : mov DSPDATA, #$20
    mov DSPADDR, #$4C : mov DSPDATA, #$00          ; KON
    mov DSPADDR, #$5C : mov DSPDATA, #$00          ; KOF
    mov DSPADDR, #$5D : mov DSPDATA, #DIRPAGE      ; DIR
    mov DSPADDR, #$6D : mov DSPDATA, #$FF          ; ESA
    mov DSPADDR, #$7D : mov DSPDATA, #$00          ; EDL
    mov DSPADDR, #$0D : mov DSPDATA, #$00          ; EFB
    mov DSPADDR, #$2C : mov DSPDATA, #$00          ; EVOLL
    mov DSPADDR, #$3C : mov DSPDATA, #$00          ; EVOLR
    mov DSPADDR, #$2D : mov DSPDATA, #$00          ; PMON
    mov DSPADDR, #$3D : mov DSPDATA, #$00          ; NON
    mov DSPADDR, #$4D : mov DSPDATA, #$00          ; EON
    mov DSPADDR, #$0C : mov DSPDATA, #MVOL         ; MVOLL
    mov DSPADDR, #$1C : mov DSPDATA, #MVOL         ; MVOLR
    mov x, #0
-   mov a, x                    ; each voice: no ADSR (GAIN), gain 0, volume 0, the silent sample
    or a, #$05
    mov DSPADDR, a : mov DSPDATA, #$00             ; ADSR1: GAIN mode
    mov a, x
    or a, #$07
    mov DSPADDR, a : mov DSPDATA, #$00             ; GAIN
    mov a, x
    mov DSPADDR, a : mov DSPDATA, #$00             ; VOLL
    or a, #$01
    mov DSPADDR, a : mov DSPDATA, #$00             ; VOLR
    mov a, x
    or a, #$04
    mov DSPADDR, a : mov DSPDATA, #SILENTSRC       ; SRCN
    mov a, x
    clrc
    adc a, #$10
    mov x, a
    bpl -
    mov a, #$FF
    mov x, #5
-   mov Inst+x, a               ; no instrument loaded
    dec x
    bpl -
    mov PORT0, #0
    mov PORT1, #0
    mov PORT2, #0
    mov PORT3, #$A0
    mov.b zCount, #0

MainLoop:
    call Status
    mov a, T2OUT                ; timer 2's counts since the last read
    clrc
    adc.b a, zTickAcc
    cmp a, #40
    bcc +
    mov a, #20                  ; (a tick that ran long: catch up by two, not by ever more)
+   mov.b zTickAcc, a
    mov a, PORT0
    cmp a, PORT0
    bne MainLoop
    cmp.b a, zCount
    bne .item
    mov a, zRunning             ; no item: a tick if one is due
    beq MainLoop
    mov a, zTickAcc
    cmp a, #TICK_EVERY
    bcc MainLoop
    sbc a, #TICK_EVERY
    mov.b zTickAcc, a
    mov a, #0
    mov x, #5
-   mov Loads+x, a
    dec x
    bpl -
    call SoundDriverTick
    call KeyOn
    bra MainLoop
.item
    mov.b zCount, a             ; (a store sets no flags: the type is tested from port 2)
    mov a, PORT2
    mov.b zItemType, a
    bpl +
    and a, #$01                 ; $80 + p: the pause bit
    mov.b zPausedIn, a
    jmp .done
+   cmp a, #$40
    bcc +
    call VoicePlay              ; $40 + h
    bra .done
+   cmp a, #$20
    bne +
    call VoiceStop
    bra .done
+   cmp a, #$30
    bne +
    mov a, PORT1                ; a chunk: the handshakes' count, then the item taken and the data
    mov.b zLeftLo, a
    mov a, zCount
    mov PORT0, a
    call VoiceChunk
    jmp MainLoop
+   cmp a, #$31
    bne +
    call VoiceStop              ; a new clip: the buffer's start
    mov.b zVPtrLo, #SET_BASE&$FF
    mov.b zVPtrHi, #SET_BASE>>8
    bra .done
+   cmp a, #$10
    bne +
    call VoiceStop
    mov a, zCount               ; load mode: this item is taken, then the blocks
    mov PORT0, a
    call LoadBlocks
    jmp MainLoop
+   cmp a, #$08
    bne +
    call SoundInit              ; the data is in
    mov.b zRunning, #1
    bra .done
+   cmp a, #$04
    bne +
    mov DSPADDR, #$0C
    mov a, PORT1
    mov DSPDATA, a              ; MVOLL
    mov DSPADDR, #$1C
    mov DSPDATA, a              ; MVOLR
    bra .done
+   mov a, zRunning             ; $00: a sound command (nothing before the start item)
    beq .done
    mov.b zResult, #0
    mov a, PORT1
    call SoundDriverCommand
    call KeyOn
    mov a, zResult
    mov PORT1, a
.done
    call Status
    mov a, zCount
    mov PORT0, a
    jmp MainLoop

; Status: port 3 $A0, plus 1 while the in-game voice plays. The voice is over when the S-DSP says it has reached
; the end flag of its last block (ENDX bit 6).
Status:
    mov a, zVoiceOn
    beq +
    mov DSPADDR, #$7C
    mov a, DSPDATA
    and a, #$40
    beq +
    mov.b zVoiceOn, #0
+   mov a, zVoiceOn
    or a, #$A0
    mov PORT3, a
    ret

; VoicePlay: the item's port 1 the voice's sample number, port 3 its pitch's low byte, zItemType's low 4 bits the
; pitch's high bits. S-DSP voice 6: off first, set, then on from the sample's first block.
VoicePlay:
    mov DSPADDR, #$5C : mov DSPDATA, #$40          ; KOF
    mov DSPADDR, #$62
    mov a, PORT3
    mov DSPDATA, a              ; pitch low
    mov DSPADDR, #$63
    mov a, zItemType
    and a, #$0F
    mov DSPDATA, a              ; pitch high
    mov DSPADDR, #$64
    mov a, PORT1
    mov DSPDATA, a              ; SRCN
    mov DSPADDR, #$65 : mov DSPDATA, #$00          ; ADSR1: GAIN, not ADSR
    mov DSPADDR, #$67 : mov DSPDATA, #$7F          ; GAIN: full
    mov DSPADDR, #$60 : mov DSPDATA, #VOICE_VOL
    mov DSPADDR, #$61 : mov DSPDATA, #VOICE_VOL
    mov DSPADDR, #$7C : mov DSPDATA, #$00          ; ENDX cleared (the key-on clears it again)
    mov DSPADDR, #$5C : mov DSPDATA, #$00          ; KOF off
    mov DSPADDR, #$4C : mov DSPDATA, #$40          ; KON
    mov.b zVoiceOn, #1
    ret

; VoiceStop: the in-game voice off.
VoiceStop:
    mov DSPADDR, #$5C : mov DSPDATA, #$40
    mov.b zVoiceOn, #0
    ret

; VoiceChunk: zLeftLo handshakes (1-255) of three bytes each into the buffer at zVPtr, which moves on. The main
; loop (and with it the tick) runs again when the chunk is in: the S-CPU gives a chunk a frame, not the clip at once.
VoiceChunk:
.next
    call Get
    mov y, #0
    mov a, zH1
    mov (zVPtrLo)+y, a
    inc y
    mov a, zH2
    mov (zVPtrLo)+y, a
    inc y
    mov a, zH3
    mov (zVPtrLo)+y, a
    mov a, zVPtrLo
    clrc
    adc a, #3
    mov.b zVPtrLo, a
    mov a, zVPtrHi
    adc a, #0
    mov.b zVPtrHi, a
    dec.b zLeftLo
    bne .next
    ret

; LoadBlocks: the S-CPU's data, three bytes a handshake: it writes ports 1-3, then port 0 a count it moves on; this
; takes the three and echoes the count. A block: (1, address low, high); (triplets low, high, bytes left over 0-2);
; the triplets; then, if any are left over, one handshake with them in ports 1-2. The end: (0, 0, 0).
LoadBlocks:
.block
    call Get
    mov a, zH1
    bne +
    ret                         ; the end
+   mov a, zH2
    mov.b zDestLo, a
    mov a, zH3
    mov.b zDestHi, a
    call Get
    mov a, zH1
    mov.b zLeftLo, a
    mov a, zH2
    mov.b zLeftHi, a
    mov a, zH3
    mov.b zRem, a
    mov y, #0
    mov a, zLeftLo
    or.b a, zLeftHi
    beq .tail
.triplet
    call Get
    mov a, zH1
    mov (zDestLo)+y, a
    call .step
    mov a, zH2
    mov (zDestLo)+y, a
    call .step
    mov a, zH3
    mov (zDestLo)+y, a
    call .step
    decw.b zLeftLo
    bne .triplet
.tail
    mov a, zRem
    beq .block
    call Get
    mov a, zH1
    mov (zDestLo)+y, a
    call .step
    mov a, zRem
    cmp a, #2
    bne .block
    mov a, zH2
    mov (zDestLo)+y, a
    call .step
    bra .block
.step
    inc y
    bne +
    inc.b zDestHi
+   ret

; Get: the next handshake's ports 1-3 into zH1-zH3, the count echoed.
Get:
-   mov a, PORT0
    cmp.b a, zCount
    beq -
    mov.b zCount, a
    mov a, PORT1
    mov.b zH1, a
    mov a, PORT2
    mov.b zH2, a
    mov a, PORT3
    mov.b zH3, a
    mov a, zCount
    mov PORT0, a
    ret

; =============================================================================== the S-DSP voices
; Where the original writes its sound chip for the selected channel, these write S-DSP voice zVoice (0-5: the
; music's channels 0-5, the effects' channels 6 and 7 on voices 4 and 5, as the original puts them on its
; channels 4 and 5).

; SoundSilenceAll: every voice's GAIN 0, then the main volume off. zChannel and zVoice 0 at the end.
SoundSilenceAll:
    mov x, #5
-   mov.b zChannel, x
    mov.b zVoice, x
    mov a, x
    xcn a
    or a, #$07
    mov DSPADDR, a
    mov DSPDATA, #0             ; GAIN
    dec x
    bpl -
    mov a, #0
    jmp SetMain

; SoundVolumeFull: the main volume full.
SoundVolumeFull:
    mov a, #$FF
    ; (falls into SetMain)

; SetMain: A the main volume, $FF or 0. Voices 0-5's VOL: their own (VolL, VolR) when $FF, 0 when 0. Nothing
; changes when it is already that (the VOLs are already what it makes them). X and Y kept.
SetMain:
    cmp a, MainVol
    bne +
    ret
+   mov MainVol, a
    push x
    mov x, #5
-   mov a, x
    xcn a
    mov DSPADDR, a
    mov a, MainVol
    beq +
    mov a, VolL+x
+   mov DSPDATA, a              ; VOL left
    inc DSPADDR
    mov a, MainVol
    beq +
    mov a, VolR+x
+   mov DSPDATA, a              ; VOL right
    dec x
    bpl -
    pop x
    ret

; EffectHolds: X channel. zHeld set when X is 4 or 5 and an effect plays on its voice (6 or 7).
EffectHolds:
    mov.b zHeld, #0
    cmp x, #4
    bcc +
    cmp x, #6
    bcs +
    mov a, ChannelCommand+2+x
    beq +
    mov.b zHeld, #1
+   ret

; SoundSilenceChannel: X channel. Its envelope level $1F and phase off; unless held, the voice's GAIN and VOL 0.
SoundSilenceChannel:
    mov a, #$1F
    mov EnvelopeLevel+x, a
    mov a, #0
    mov EnvelopePhase+x, a
    call EffectHolds
    mov a, zHeld
    bne +
    push x
    mov x, zVoice
    call VoiceOff
    pop x
+   ret

; VoiceOff: X voice. Its VOL (and VolL, VolR) and GAIN 0. zT3 its registers' base.
VoiceOff:
    mov a, #0
    mov VolL+x, a
    mov VolR+x, a
    mov a, x
    xcn a
    mov.b zT3, a
    mov DSPADDR, a
    mov DSPDATA, #0             ; VOL left
    inc DSPADDR
    mov DSPDATA, #0             ; VOL right
    or a, #$07
    mov DSPADDR, a
    mov DSPDATA, #0             ; GAIN
    ret

; SoundSetControl: A volume (0-31), X channel. Unless held: GAIN by the volume (0 off); each side's VOL from
; BALVOL by the channel's pan (the second 16 with zAltBalance), 0 where the volume is at or below the side's
; limit; VOL written as set while the main volume is on.
SoundSetControl:
    mov.b zT0, a
    call EffectHolds
    mov a, zHeld
    bne .done
    mov a, Pan+x
    mov.b zT1, a
    mov a, zAltBalance
    beq +
    mov a, #16
+   clrc
    adc.b a, zT1
    asl a
    asl a
    mov.b zVox, a               ; the balance entry times 4
    push x
    mov x, zVoice
    mov a, x
    xcn a
    mov.b zT3, a
    or a, #$07
    mov DSPADDR, a
    mov y, zT0
    mov a, GAINTAB+y
    mov DSPDATA, a              ; GAIN
    mov y, zVox
    mov a, BALVOL+2+y           ; left: silent at or below this volume
    cmp.b a, zT0
    mov a, #0
    bcs +
    mov a, BALVOL+y
+   mov VolL+x, a
    mov a, BALVOL+3+y           ; right
    cmp.b a, zT0
    mov a, #0
    bcs +
    mov a, BALVOL+1+y
+   mov VolR+x, a
    mov a, MainVol
    beq +
    mov a, zT3
    mov DSPADDR, a
    mov a, VolL+x
    mov DSPDATA, a              ; VOL left
    inc DSPADDR
    mov a, VolR+x
    mov DSPDATA, a              ; VOL right
+   pop x
.done
    ret

; SoundSetFrequency: A the fine part, X channel, Y the note. Unless held: the voice's pitch, the note's
; (SPitch) plus the fine part's share of the step to the next (SStep), in the waveform's form the note plays
; in (SForm), silent at 16 kHz and up. On a channel whose
; waveform is noise ($FF), voices 4 and 5: the noise sample at the pitch of the note less one (NOISEP); the
; voice keyed on when it changes between the two.
SoundSetFrequency:
    mov.b zFine, a
    mov.b zT1, y
    call EffectHolds
    mov a, zHeld
    beq +
    ret
+   push x
    mov a, ChannelWave+x
    mov x, zVoice
    cmp a, #$FF
    bne .tone
    cmp x, #4
    bcc .done                   ; voices 0-3 play no noise: the original's noise there changes nothing
    mov a, x
    xcn a
    mov.b zT3, a
    mov a, zT1
    dec a
    and a, #$1F
    asl a
    mov y, a
    mov a, zT3
    or a, #$02
    mov DSPADDR, a
    mov a, NOISEP+y
    mov DSPDATA, a              ; pitch
    inc DSPADDR
    mov a, NOISEP+1+y
    mov DSPDATA, a
    mov a, Mode+x
    bne .done
    inc a
    mov Mode+x, a               ; to the noise sample
    mov a, zT3
    or a, #$04
    mov DSPADDR, a
    mov DSPDATA, #NOISESRC      ; SRCN
    call KeyLater
.done
    pop x
    ret
.tone
    mov a, x
    xcn a
    mov.b zT3, a
    mov a, Mode+x
    beq +
    mov a, #0
    mov Mode+x, a               ; from the noise sample back to the instrument
    call KeyLater
+   mov a, zT1
    asl a
    mov.b zVox, a               ; the note times two (8 bits, as the original's index)
    mov y, a
    mov a, SSTEP+y              ; the share: (fine x step) >> 8
    mov y, zFine
    mul ya
    mov.b zPtrLo, y
    mov y, zVox
    mov a, SSTEP+1+y
    mov y, zFine
    mul ya
    clrc
    adc.b a, zPtrLo
    mov.b zPtrLo, a
    mov a, y
    adc a, #0
    mov.b zPtrHi, a
    mov y, zVox
    mov a, SPITCH+y             ; plus the note's pitch
    clrc
    adc.b a, zPtrLo
    mov.b zPtrLo, a
    mov a, SPITCH+1+y
    adc.b a, zPtrHi
    mov.b zPtrHi, a
    mov a, zT1
    and a, #$7F
    mov y, a
    mov a, SFORM+y              ; the note's form
    mov Form+x, a
    bmi +                       ; silent: the pitch is left as it was
    mov a, zT3
    or a, #$02
    mov DSPADDR, a
    mov a, zPtrLo
    mov DSPDATA, a              ; pitch
    inc DSPADDR
    mov a, zPtrHi
    mov DSPDATA, a
+   call VoiceSrcn
    pop x
    ret

; VoiceSrcn: X voice, zT3 its registers' base. SRCN: the instrument in the voice's form; the silent sample
; when it has none or its pitch is silent. Not on a voice playing the noise sample.
VoiceSrcn:
    mov a, Mode+x
    bne .done
    mov a, Form+x
    bmi .silent
    mov a, Inst+x
    cmp a, #$FF
    beq .silent
    clrc
    adc a, Form+x
    bra .set
.silent
    mov a, #SILENTSRC
.set
    push a
    mov a, zT3
    or a, #$04
    mov DSPADDR, a
    pop a
    mov DSPDATA, a              ; SRCN
.done
    ret

; KeyLater: X voice. Keyed on when the command or the tick ends (KeyOn: one KON write for all).
KeyLater:
    mov a, ChannelBits+x
    or.b a, zKon
    mov.b zKon, a
    ret

; KeyOn: the voices keyed on in this command or tick.
KeyOn:
    mov a, zKon
    beq +
    mov DSPADDR, #$4C
    mov DSPDATA, a              ; KON
    mov.b zKon, #0
+   ret

; SoundLoadWave: A waveform, X channel. $FF loads none; unless held, the voice's GAIN and VOL 0, its
; instrument the waveform's BRR (WAVESRC), started from its first sample (keyed on). On a voice playing the
; noise sample the instrument waits for the noise to end, as the original's waveform does.
SoundLoadWave:
    cmp a, #$FF
    bne +
    ret
+   mov.b zT0, a
    call EffectHolds
    mov a, zHeld
    beq +
    ret
+   push x
    mov x, zVoice
    call VoiceOff
    mov y, zT0
    mov a, WAVESRC+y
    mov Inst+x, a
    mov a, Loads+x
    inc a
    mov Loads+x, a
    mov a, Mode+x
    bne +
    call VoiceSrcn
    call KeyLater
+   pop x
    ret

; =============================================================================== small routines
SoundInit:
    mov a, #0
    mov InCommand, a
    mov x, #7
-   mov ChannelCommand+x, a
    mov ChannelPriority+x, a
    dec x
    bpl -
    mov.b zAltBalance, #0
    call SoundSilenceAll
    mov a, #0
    mov Fading, a
    mov.b zChannelsOn, #0
    ret

SoundDriverStopAll:
    mov x, #7
    mov a, #0
-   mov ChannelCommand+x, a
    mov ChannelPriority+x, a
    dec x
    bpl -
    mov Fading, a
    mov.b zChannelsOn, a
    jmp SoundSilenceAll         ; (the original's noise and LFO writes that follow touch no voice of the
                                ; S-DSP: its channel 0 has no noise)

SoundStartFade:
    mov a, Fading
    bne +
    mov a, #1
    mov Fading, a
    mov a, #$10
    mov FadeStep, a
+   ret

; SoundSetPan: A pan, X channel.
SoundSetPan:
    mov PanSet+x, a
    mov Pan+x, a
    push a
    mov a, #0
    mov PanLo+x, a
    pop a
    ret

; SoundReadPair: X channel. The two bytes at zWord into the channel's place, zWord moved past them.
SoundReadPair:
    mov y, #0
    mov a, (zWordLo)+y
    mov SequenceLo+x, a
    incw.b zWordLo
    mov a, (zWordLo)+y
    mov SequenceHi+x, a
    incw.b zWordLo
    ret

SoundLoadSequence:
    mov a, SequenceLo+x
    mov.b zSeqLo, a
    mov a, SequenceHi+x
    mov.b zSeqHi, a
    ret

SoundSaveSequence:
    mov a, zSeqLo
    mov SequenceLo+x, a
    mov a, zSeqHi
    mov SequenceHi+x, a
    ret

; SoundSlideStep and SoundPanSlideStep: X channel.
SoundSlideStep:
    mov a, SlideStepLo+x
    or a, SlideStepHi+x
    beq .done
    mov a, SlideHi+x
    cmp a, SlideTarget+x
    bne +
    mov a, #0
    mov SlideStepLo+x, a
    mov SlideStepHi+x, a
    ret
+   mov a, SlideStepLo+x
    clrc
    adc a, SlideLo+x
    mov SlideLo+x, a
    mov a, SlideStepHi+x
    adc a, SlideHi+x
    mov SlideHi+x, a
.done
    ret

SoundPanSlideStep:
    mov a, PanStepLo+x
    or a, PanStepHi+x
    beq .done
    mov a, Pan+x
    cmp a, PanTarget+x
    bne +
    mov a, #0
    mov PanStepLo+x, a
    mov PanStepHi+x, a
    ret
+   mov a, PanStepLo+x
    clrc
    adc a, PanLo+x
    mov PanLo+x, a
    mov a, Pan+x
    adc a, PanStepHi+x
    mov Pan+x, a
.done
    ret

; =============================================================================== reading commands
; SoundReadCommand: X channel. The command at zSeq into zCmdByte and its arguments into zArgs, zSeq moved
; past them. SoundPeekCommand: the same through a copy of zSeq in zWord, zSeq left where it is.
SoundReadCommand:
    mov y, #0
    mov a, (zSeqLo)+y
    mov.b zCmdByte, a
    incw.b zSeqLo
    call CommandLength          ; A the count
    mov.b zT0, a
    mov.b zT1, #0
-   mov a, zT0
    beq +
    mov y, #0
    mov a, (zSeqLo)+y
    mov y, zT1
    mov zArgs+y, a
    inc.b zT1
    incw.b zSeqLo
    dec.b zT0
    bra -
+   ret

SoundPeekCommand:
    mov a, zSeqLo
    mov.b zWordLo, a
    mov a, zSeqHi
    mov.b zWordHi, a
    mov y, #0
    mov a, (zWordLo)+y
    mov.b zCmdByte, a
    incw.b zWordLo
    call CommandLength
    mov.b zT0, a
    mov.b zT1, #0
-   mov a, zT0
    beq +
    mov y, #0
    mov a, (zWordLo)+y
    mov y, zT1
    mov zArgs+y, a
    inc.b zT1
    incw.b zWordLo
    dec.b zT0
    bra -
+   ret

; CommandLength: zCmdByte the command, X channel. A the argument bytes that follow: below $60 (bit 7 off)
; one; with bit 7 none, the command made the note alone and the channel's default length its argument;
; $60-$DF none; $E0 up from SoundCommandLengths. (The table's counts are 0-3.)
CommandLength:
    mov a, zCmdByte
    and a, #$7F
    cmp a, #$60
    bcs .high
    mov a, zCmdByte
    bmi .default
    mov a, #1
    ret
.default
    and a, #$7F
    mov.b zCmdByte, a
    mov a, DefaultArg+x
    mov.b zArgs, a
    mov a, #0
    ret
.high
    mov a, zCmdByte
    cmp a, #$E0
    bcs +
    mov a, #0
    ret
+   setc
    sbc a, #$E0
    mov y, a
    mov a, SoundCommandLengths+y
    ret

; =============================================================================== arithmetic
; SoundDivide: A divisor. zWord / divisor into zQuoLo/Hi, with the original's steps exactly: where the
; remainder's low byte is under the divisor but its high byte is not 0, the high byte is taken down once
; before the subtract and again by its borrow.
SoundDivide:
    mov.b zStepHi, a
    mov.b zScratch, #0
    mov.b zFine, #0
    mov.b zQuoLo, #0
    mov.b zQuoHi, #0
    mov.b zT0, #16
.step
    asl.b zWordLo
    rol.b zWordHi
    rol.b zScratch
    rol.b zFine
    asl.b zQuoLo
    rol.b zQuoHi
    mov a, zScratch
    cmp.b a, zStepHi
    bcs .take
    mov a, zFine
    beq .next
    dec.b zFine
.take
    mov a, zScratch
    setc
    sbc.b a, zStepHi
    mov.b zScratch, a
    mov a, zFine
    sbc a, #0
    mov.b zFine, a
    inc.b zQuoLo                ; the quotient's low bit, which the shift left clear
.next
    dbnz.b zT0, .step
    ret

; GateFromProduct: YA the product (Y high). A the gate timer: the product shifted down four places, its
; low byte, never 0.
GateFromProduct:
    mov.b zWordLo, a
    mov.b zWordHi, y
    mov.b zT0, #4
-   lsr.b zWordHi
    ror.b zWordLo
    dbnz.b zT0, -
    mov a, zWordLo
    bne +
    mov a, #1
+   ret

; =============================================================================== the frame's parts
; SoundModulate: X channel. The modulation added to zWord: the table's word at the phase, masked; the
; phase moved on by the speed.
SoundModulate:
    mov a, ModulationSpeed+x
    beq .done
    mov a, ModulationPhase+x
    mov y, a                    ; the phase before
    mov a, ModulationSpeed+x
    clrc
    adc a, ModulationPhaseLo+x
    mov ModulationPhaseLo+x, a
    bcc +
    mov a, ModulationPhase+x
    inc a
    mov ModulationPhase+x, a
+   mov a, SoundModulationTable+y
    and a, ModulationMaskLo+x
    clrc
    adc.b a, zWordLo
    mov.b zWordLo, a
    mov a, SoundModulationTable+1+y
    and a, ModulationMaskHi+x
    adc.b a, zWordHi
    mov.b zWordHi, a
.done
    ret

; SoundRampStep: X channel.
SoundRampStep:
    mov a, GateTimer+x
    bne .done
    mov a, RampBy+x
    beq .done
    mov a, VolumeBase+x
    setc
    sbc a, SlideHi+x
    cmp a, RampHi+x
    bcc .done
    mov a, RampLo+x
    clrc
    adc a, RampBy+x
    mov RampLo+x, a
    mov a, RampHi+x
    adc a, #0
    mov RampHi+x, a
.done
    ret

; SoundTempoSlideStep: X channel.
SoundTempoSlideStep:
    mov a, TempoSlideBy+x
    beq .done
    mov a, TempoTarget+x
    cmp a, Tempo+x
    bne +
    mov a, #0
    mov TempoSlideBy+x, a
    ret
+   bcc .down                   ; the target below the tempo
    mov a, TempoLo+x
    clrc
    adc a, TempoSlideBy+x
    mov TempoLo+x, a
    bcc .done
    mov a, Tempo+x
    inc a
    mov Tempo+x, a
    ret
.down
    mov a, TempoLo+x
    setc
    sbc a, TempoSlideBy+x
    mov TempoLo+x, a
    bcs .done
    mov a, Tempo+x
    dec a
    mov Tempo+x, a
.done
    ret

; SoundEnvelopeStep: X channel. One frame of the envelope: 1 start, 2 attack, 3 decay, 4 release.
SoundEnvelopeStep:
    mov a, EnvelopePhase+x
    bne +
    ret                         ; off
+
    cmp a, #1
    bne .attack
    inc a                       ; start
    mov EnvelopePhase+x, a
    mov a, AttackLevel+x
    mov EnvelopeLevel+x, a
    mov a, AttackRate+x
    beq .decayphase
    mov EnvelopeTimer+x, a
    ret
.attack
    cmp a, #2
    bne .decay
    mov a, EnvelopeTimer+x
    dec a
    mov EnvelopeTimer+x, a
    bne .done
    mov a, EnvelopeLevel+x
    dec a
    mov EnvelopeLevel+x, a
    beq .decayphase
    mov a, AttackRate+x
    mov EnvelopeTimer+x, a
    ret
.decayphase
    mov a, EnvelopePhase+x
    inc a
    mov EnvelopePhase+x, a
    mov a, DecayRate+x
    mov EnvelopeTimer+x, a
    ret
.decay
    cmp a, #3
    bne .release
    mov a, EnvelopeTimer+x
    dec a
    mov EnvelopeTimer+x, a
    bne .done
    mov a, EnvelopeLevel+x
    inc a
    mov EnvelopeLevel+x, a
    cmp a, SustainLevel+x
    bne +
    mov a, EnvelopePhase+x
    inc a
    mov EnvelopePhase+x, a
    mov a, ReleaseRate+x
    mov EnvelopeTimer+x, a
    ret
+   mov a, DecayRate+x
    mov EnvelopeTimer+x, a
    ret
.release
    cmp a, #4
    bne .done                   ; past the release: nothing
    mov a, EnvelopeTimer+x
    dec a
    mov EnvelopeTimer+x, a
    bne .done
    mov a, EnvelopeLevel+x
    inc a                       ; on without end, as the original's never stops itself
    mov EnvelopeLevel+x, a
    mov a, ReleaseRate+x
    mov EnvelopeTimer+x, a
.done
    ret

; SoundScaledOffset: A the byte, X channel. zWord = SoundOffsetTable[byte & $3F] times the vibrato's
; depth, negated when bit 6 of the byte is set.
SoundScaledOffset:
    mov.b zT0, a
    and a, #$3F
    mov y, a
    mov a, SoundOffsetTable+y
    push a
    mov a, VibratoDepth+x
    mov y, a
    pop a
    mul ya
    movw.b zWordLo, ya
    mov a, zT0
    and a, #$40
    beq +
    mov a, #0
    setc
    sbc.b a, zWordLo
    mov.b zWordLo, a
    mov a, #0
    sbc.b a, zWordHi
    mov.b zWordHi, a
+   ret

; SoundApplyVolume: A the amount to take off, X channel. A frame of the envelope, then the voice's volume:
; the base less the envelope, the slide, the ramp and the amount, less the fade on channels 0-5, plus the
; two loops' additions; below 0 it is 0, above $1F it is $1F.
SoundApplyVolume:
    mov.b zLess, a
    call SoundEnvelopeStep
    mov a, VolumeBase+x
    setc
    sbc a, EnvelopeLevel+x
    setc
    sbc a, SlideHi+x
    setc
    sbc a, RampHi+x
    setc
    sbc.b a, zLess
    cmp x, #6
    bcs +
    setc
    sbc a, Fading
+   clrc
    adc a, VolumeAddA+x
    clrc
    adc a, VolumeAddB+x
    bpl +
    mov a, #0
    bra .set
+   cmp a, #$20
    bcc .set
    mov a, #$1F
.set
    jmp SoundSetControl

; SoundVolumeTick: X channel. The ramp; then with a volume, the voice's volume less the tremolo once its
; wait is over. zT2 1 while the tremolo waits.
SoundVolumeTick:
    mov.b zT2, #0
    call SoundRampStep
    mov a, VolumeBase+x
    bne +
    ret
+   mov a, TremoloDepth+x
    beq .plain
    mov a, TremoloWait+x
    cmp a, TremoloDelay+x
    beq .tremolo
    mov.b zT2, #1
.plain
    mov a, #0
    jmp SoundApplyVolume
.tremolo
    mov a, TremoloPhase+x
    clrc
    adc a, TremoloSpeed+x
    mov TremoloPhase+x, a
    bpl +
    eor a, #$FF
    inc a
+   mov.b zWordLo, a
    mov a, TremoloDepth+x
    mov y, a
    mov a, #0
-   asl.b zWordLo
    rol a
    dbnz y, -
    jmp SoundApplyVolume

; VibratoOffset: X channel. The vibrato's phase moved on and its offset into zWord.
VibratoOffset:
    mov a, VibratoPhase+x
    clrc
    adc a, VibratoSpeed+x
    mov VibratoPhase+x, a
    jmp SoundScaledOffset

; SoundPitchTick: X channel. The glide, the vibrato growing, the modulation, then the voice's period.
SoundPitchTick:
    mov.b zWordLo, #0
    mov.b zWordHi, #0
    mov a, GlideFrames+x
    beq .vibrato
    mov a, GlideDelay+x
    beq +
    dec a
    mov GlideDelay+x, a
    bra .vibrato
+   mov a, GlideFrames+x
    dec a
    mov GlideFrames+x, a
    bne +
    mov a, GlideTargetFine+x
    mov PitchFine+x, a
    mov a, GlideTargetNote+x
    mov PitchNote+x, a
    bra .vibrato
+   mov a, PitchFine+x
    clrc
    adc a, GlideStepLo+x
    mov PitchFine+x, a
    mov a, PitchNote+x
    adc a, GlideStepHi+x
    mov PitchNote+x, a
.vibrato
    mov a, VibratoDepthMax+x
    beq .modulation
    mov a, VibratoWait+x
    cmp a, VibratoDelay+x
    beq +
    inc a
    mov VibratoWait+x, a
    bra .modulation
+   mov a, VibratoDepth+x
    cmp a, VibratoDepthMax+x
    bcs +
    mov a, VibratoDepthLo+x
    clrc
    adc a, VibratoGrowLo+x
    mov VibratoDepthLo+x, a
    mov a, VibratoDepth+x
    adc a, VibratoGrowHi+x
    mov VibratoDepth+x, a
+   call VibratoOffset
.modulation
    call SoundModulate
    mov a, PitchFine+x
    clrc
    adc.b a, zWordLo
    push a
    mov a, PitchNote+x
    adc.b a, zWordHi
    mov y, a
    pop a
    jmp SoundSetFrequency

; SoundPitchTickPlain: X channel. Between ticks: the vibrato at its depth, the pitch, the glide's step
; scaled down by the tempo's phase, the modulation, then the voice's period.
SoundPitchTickPlain:
    mov.b zWordLo, #0
    mov.b zWordHi, #0
    mov a, VibratoDepthLo+x
    or a, VibratoDepth+x
    beq +
    mov a, VibratoWait+x
    cmp a, VibratoDelay+x
    bne +
    call VibratoOffset
+   mov a, zWordLo
    clrc
    adc a, PitchFine+x
    mov.b zWordLo, a
    mov a, zWordHi
    adc a, PitchNote+x
    mov.b zWordHi, a
    mov a, GlideFrames+x
    beq .modulation
    mov a, GlideDelay+x
    bne .modulation
    mov a, GlideStepLo+x
    mov.b zFine, a
    mov a, GlideStepHi+x
    mov.b zStepHi, a
    mov.b zT1, a                ; the step's sign
    bpl +
    mov a, #0
    setc
    sbc.b a, zFine
    mov.b zFine, a
    mov a, #0
    sbc.b a, zStepHi
    mov.b zStepHi, a
+   mov a, TempoPhase+x         ; one place down for each clear bit above the highest set bit, and one more
-   lsr.b zStepHi
    ror.b zFine
    asl a
    bcc -
    mov a, zT1
    bmi .minus
    mov a, zFine
    clrc
    adc.b a, zWordLo
    mov.b zWordLo, a
    mov a, zStepHi
    adc.b a, zWordHi
    mov.b zWordHi, a
    bra .modulation
.minus
    mov a, zWordLo
    setc
    sbc.b a, zFine
    mov.b zWordLo, a
    mov a, zWordHi
    sbc.b a, zStepHi
    mov.b zWordHi, a
.modulation
    call SoundModulate
    mov a, zWordLo
    mov y, zWordHi
    jmp SoundSetFrequency

; SoundGlideSetup: A the target's fine part, Y its note, X channel.
SoundGlideSetup:
    mov.b zT0, a
    mov a, GlideFrames+x
    bne +
    ret
+   mov a, zT0
    mov GlideTargetFine+x, a
    mov a, y
    mov GlideTargetNote+x, a
    mov a, zT0
    setc
    sbc a, PitchFine+x
    mov.b zWordLo, a
    mov a, y
    sbc a, PitchNote+x
    mov.b zWordHi, a
    bpl .up
    mov a, #0
    setc
    sbc.b a, zWordLo
    mov.b zWordLo, a
    mov a, #0
    sbc.b a, zWordHi
    mov.b zWordHi, a
    mov a, GlideFrames+x
    call SoundDivide
    mov a, #0
    setc
    sbc.b a, zQuoLo
    mov.b zQuoLo, a
    mov a, #0
    sbc.b a, zQuoHi
    mov.b zQuoHi, a
    bra .set
.up
    mov a, GlideFrames+x
    call SoundDivide
.set
    mov a, zQuoHi
    mov GlideStepHi+x, a
    mov a, zQuoLo
    mov GlideStepLo+x, a
    ret

; SoundNotePitch: X channel, zCmdByte the note.
SoundNotePitch:
    mov a, PitchFine+x          ; the last note's pitch
    mov.b zScratch, a
    mov a, PitchNote+x
    mov.b zFine, a
    mov a, zCmdByte
    clrc
    adc a, Transpose+x
    mov.b zWordLo, a
    mov a, FineTune+x
    bpl +
    dec.b zWordLo
+   clrc
    adc a, DetuneAFine+x
    push a
    mov a, zWordLo
    adc a, DetuneANote+x
    mov.b zWordLo, a
    pop a
    clrc
    adc a, DetuneBFine+x
    mov PitchFine+x, a
    mov a, zWordLo
    adc a, DetuneBNote+x
    mov PitchNote+x, a
    mov a, #0
    mov VibratoPhase+x, a
    mov VibratoWait+x, a
    mov VibratoDepthLo+x, a
    mov VibratoDepth+x, a
    mov a, GlideFramesSet+x
    mov GlideFrames+x, a
    beq .noglide
    mov a, GlideDelaySet+x
    mov GlideDelay+x, a
    mov a, GlideFromLast+x
    bne .fromlast
    mov a, PitchFine+x          ; from an offset below the note
    push a
    setc
    sbc a, GlideOffsetFine+x
    mov PitchFine+x, a
    mov a, PitchNote+x
    mov y, a
    sbc a, GlideOffsetNote+x
    mov PitchNote+x, a
    pop a
    call SoundGlideSetup
    bra .noglide
.fromlast
    mov a, PitchNote+x
    mov y, a
    mov a, PitchFine+x
    push a
    mov a, zScratch
    mov PitchFine+x, a
    mov a, zFine
    mov PitchNote+x, a
    pop a
    call SoundGlideSetup
.noglide
    mov a, PitchNote+x
    mov y, a
    mov a, PitchFine+x
    call SoundSetFrequency
    mov a, #1                   ; SoundStartEnvelope
    mov EnvelopePhase+x, a
    mov a, #0
    mov TremoloPhase+x, a
    mov TremoloWait+x, a
    mov RampLo+x, a
    mov RampHi+x, a
    jmp SoundPitchTick

; SoundStartNote: X channel; zArgs the length, the gate, the volume.
SoundStartNote:
    mov a, zArgs
    mov DefaultArg+x, a
    mov a, zArgs+1
    and a, #$0F
    mov Gate+x, a
    mov a, zArgs+2
    and a, #$0F
    clrc
    adc a, #$10
    mov VolumeBase+x, a
    call SoundNotePitch
    mov a, DefaultArg+x
    mov NoteLength+x, a
    mov a, Gate+x
    bne +
    mov a, DefaultArg+x
    mov GateTimer+x, a
    ret
+   mov a, DefaultArg+x
    mov y, a
    mov a, Gate+x
    mul ya
    call GateFromProduct
    mov GateTimer+x, a
    ret

; SoundRest: X channel.
SoundRest:
    mov a, #1
    mov Resting+x, a
    call SoundSilenceChannel
    mov a, zArgs
    mov DefaultArg+x, a
    mov NoteLength+x, a
    mov a, #0
    mov Gate+x, a
    mov GateTimer+x, a
    mov VolumeBase+x, a
    ret

; SoundSetLength: X channel.
SoundSetLength:
    mov a, zArgs
    mov DefaultArg+x, a
    mov NoteLength+x, a
    mov a, zArgs+1
    mov Gate+x, a
    mov GateSet+x, a
    bne +
    mov a, zArgs
    mov GateTimer+x, a
    ret
+   and a, #$0F
    mov y, zArgs
    mul ya
    call GateFromProduct
    mov GateTimer+x, a
    ret

; =============================================================================== the sequence commands
; Each: X channel, zArgs its arguments. CmdReturn sets zEnded when the sequence ends.
CmdWave:                        ; $E2
    mov a, zArgs
    mov ChannelWave+x, a
    jmp SoundLoadWave
CmdPan:                         ; $E3
    mov a, zArgs
    beq +
    call SoundSetPan
+   ret
CmdVibrato:                     ; $E4
    mov a, zArgs
    mov VibratoDelay+x, a
    mov a, zArgs+1
    mov VibratoSpeed+x, a
    mov a, zArgs+2
    mov VibratoDepthMax+x, a
    mov VibratoGrowHi+x, a
    mov a, #0
    mov VibratoDepthLo+x, a
    ret
CmdModulation:                  ; $E5
    mov a, zArgs
    mov ModulationSpeed+x, a
    mov a, zArgs+1
    mov ModulationMaskHi+x, a
    mov a, zArgs+2
    mov ModulationMaskLo+x, a
    mov a, #0
    mov ModulationPhaseLo+x, a
    mov ModulationPhase+x, a
    ret
CmdLoopA:                       ; $E6
    mov a, zSeqLo
    mov LoopAStartLo+x, a
    mov a, zSeqHi
    mov LoopAStartHi+x, a
    mov a, #0
    mov LoopACount+x, a
    mov VolumeAddA+x, a
    mov DetuneAFine+x, a
    mov DetuneANote+x, a
    ret
CmdLoopB:                       ; $E8
    mov a, zSeqLo
    mov LoopBStartLo+x, a
    mov a, zSeqHi
    mov LoopBStartHi+x, a
    mov a, #0
    mov LoopBCount+x, a
    mov VolumeAddB+x, a
    mov DetuneBFine+x, a
    mov DetuneBNote+x, a
    ret
; LoopDetune: zArgs+2 the detune in sixteenths, signed: A its low byte, zWordLo its high.
LoopDetune:
    mov.b zWordLo, #0
    mov a, zArgs+2
    bpl +
    dec.b zWordLo
+   mov y, #4
-   asl a
    rol.b zWordLo
    dbnz y, -
    ret
CmdLoopAEnd:                    ; $E7
    mov a, zArgs
    beq .again
    mov a, LoopACount+x
    inc a
    mov LoopACount+x, a
    cmp a, zArgs
    bne .again
    mov a, #0
    mov VolumeAddA+x, a
    mov DetuneAFine+x, a
    mov DetuneANote+x, a
    ret
.again
    mov a, zArgs+1
    clrc
    adc a, VolumeAddA+x
    mov VolumeAddA+x, a
    call LoopDetune
    clrc
    adc a, DetuneAFine+x
    mov DetuneAFine+x, a
    mov a, zWordLo
    adc a, DetuneANote+x
    mov DetuneANote+x, a
    mov a, LoopAStartLo+x
    mov.b zSeqLo, a
    mov a, LoopAStartHi+x
    mov.b zSeqHi, a
    ret
CmdLoopBEnd:                    ; $E9
    mov a, zArgs
    beq .again
    mov a, LoopBCount+x
    inc a
    mov LoopBCount+x, a
    cmp a, zArgs
    bne .again
    mov a, #0
    mov VolumeAddB+x, a
    mov DetuneBFine+x, a
    mov DetuneBNote+x, a
    ret
.again
    mov a, zArgs+1
    clrc
    adc a, VolumeAddB+x
    mov VolumeAddB+x, a
    call LoopDetune
    clrc
    adc a, DetuneBFine+x
    mov DetuneBFine+x, a
    mov a, zWordLo
    adc a, DetuneBNote+x
    mov DetuneBNote+x, a
    mov a, LoopBStartLo+x
    mov.b zSeqLo, a
    mov a, LoopBStartHi+x
    mov.b zSeqHi, a
    ret
CmdTempo:                       ; $EA
    mov a, zArgs
    mov Tempo+x, a
    ret
CmdTempoSlide:                  ; $EB
    mov a, zArgs
    mov TempoSlideBy+x, a
    mov a, #0
    mov TempoLo+x, a
    mov a, zArgs+1
    mov TempoTarget+x, a
    ret
CmdTranspose:                   ; $EC
    mov a, zArgs
    mov Transpose+x, a
    ret
CmdTremolo:                     ; $ED
    mov a, zArgs
    mov TremoloDelay+x, a
    mov a, zArgs+1
    mov TremoloSpeed+x, a
    mov a, zArgs+2
    mov TremoloDepth+x, a
    ret
CmdVolume:                      ; $EE: the slide's attenuation $0F less the volume
    mov a, #$0F
    setc
    sbc a, zArgs
    mov SlideHi+x, a
    mov a, #0
    mov SlideLo+x, a
    ret
CmdVolumeSlide:                 ; $EF
    mov a, zArgs
    mov SlideStepLo+x, a
    mov a, #0
    mov SlideStepHi+x, a
    mov a, #$0F
    setc
    sbc a, zArgs+1
    mov SlideTarget+x, a
    cmp a, SlideHi+x
    bcs +
    mov a, #0
    setc
    sbc a, zArgs
    mov SlideStepLo+x, a
    mov a, SlideStepHi+x
    dec a
    mov SlideStepHi+x, a
+   ret
CmdGlideFromLast:               ; $F0
    mov a, #1
    mov GlideFromLast+x, a
    mov a, #0
    mov GlideDelaySet+x, a
    mov a, zArgs
    mov GlideFramesSet+x, a
    ret
CmdGlideFromBelow:              ; $F1
    mov a, #0
    mov GlideFromLast+x, a
    mov a, zArgs
    mov GlideDelaySet+x, a
    mov a, zArgs+1
    mov GlideFramesSet+x, a
    mov a, zArgs+2
    mov GlideOffsetNote+x, a
    mov a, #0
    mov GlideOffsetFine+x, a
    ret
CmdFineTune:                    ; $F2
    mov a, zArgs
    mov FineTune+x, a
    ret
CmdNothing:                     ; $F3, $F4, $F5, $FC
    ret
CmdRepeatMark:                  ; $F6
    mov a, zSeqLo
    mov RepeatMarkLo+x, a
    mov a, zSeqHi
    mov RepeatMarkHi+x, a
    mov a, #0
    mov RepeatState+x, a
    ret
CmdRepeat:                      ; $F7
    mov a, RepeatState+x
    bne +
    mov a, #1                   ; the first time: on
    mov RepeatState+x, a
    ret
+   cmp a, #1
    bne +
    mov a, #2                   ; the second: back to the mark, this place kept
    mov RepeatState+x, a
    mov a, zSeqLo
    mov RepeatReturnLo+x, a
    mov a, zSeqHi
    mov RepeatReturnHi+x, a
    mov a, RepeatMarkLo+x
    mov.b zSeqLo, a
    mov a, RepeatMarkHi+x
    mov.b zSeqHi, a
    ret
+   cmp a, #2
    bne +
    mov a, #1                   ; the third: back to where the second was
    mov RepeatState+x, a
    mov a, RepeatReturnLo+x
    mov.b zSeqLo, a
    mov a, RepeatReturnHi+x
    mov.b zSeqHi, a
+   ret
CmdPanSlide:                    ; $F8
    mov a, zArgs
    mov PanStepLo+x, a
    mov a, #0
    mov PanStepHi+x, a
    mov a, zArgs+1
    mov PanTarget+x, a
    cmp a, PanSet+x
    bcs +
    mov a, #0
    setc
    sbc a, zArgs
    mov PanStepLo+x, a
    mov a, PanStepHi+x
    dec a
    mov PanStepHi+x, a
+   ret
CmdVibratoGrow:                 ; $F9: sixteenths a frame
    mov a, zArgs
    xcn a
    push a
    and a, #$0F
    mov VibratoGrowHi+x, a
    pop a
    and a, #$F0
    mov VibratoGrowLo+x, a
    ret
CmdEnvelope:                    ; $FA
    mov a, zArgs
    asl a
    mov y, a
    mov a, SoundAttackPresets+y
    mov AttackRate+x, a
    inc y
    mov a, SoundAttackPresets+y
    mov AttackLevel+x, a
    mov a, zArgs+1
    mov y, #0
-   cmp a, #10
    bcc +
    sbc a, #10                  ; C is set here
    inc y
    bra -
+   push a
    mov a, SoundRatePresets+y
    mov DecayRate+x, a
    pop a
    mov y, a
    mov a, SoundRatePresets+y
    mov ReleaseRate+x, a
    mov a, zArgs+2
    mov SustainLevel+x, a
    ret
CmdRamp:                        ; $FB
    mov a, zArgs
    mov RampBy+x, a
    ret
CmdJump:                        ; $FD
    mov a, zArgs
    mov.b zSeqLo, a
    mov a, zArgs+1
    mov.b zSeqHi, a
    ret
CmdCall:                        ; $FE: one level
    mov a, zSeqLo
    mov ReturnLo+x, a
    mov a, zSeqHi
    mov ReturnHi+x, a
    bra CmdJump
CmdReturn:                      ; $FF: back from a call, or the sequence's end
    mov a, ReturnLo+x
    or a, ReturnHi+x
    beq .end
    mov a, ReturnLo+x
    mov.b zSeqLo, a
    mov a, ReturnHi+x
    mov.b zSeqHi, a
    mov a, #0
    mov ReturnLo+x, a
    mov ReturnHi+x, a
    ret
.end
    mov.b zEnded, #1
    call SoundSilenceChannel
    mov a, Paused
    beq +
    mov a, #0
    call SetMain
+   cmp x, #4
    bcc +
    mov a, #0
    mov ChannelCommand+x, a
+   cmp x, #6
    bcc +
    mov a, #0
    mov ChannelPriority+x, a
    mov a, ChannelWave-2+x      ; the music's waveform back on the PSG channel the effect shared
    jmp SoundLoadWave
+   ret

CmdTable:
    dw CmdWave, CmdPan, CmdVibrato, CmdModulation, CmdLoopA, CmdLoopAEnd, CmdLoopB, CmdLoopBEnd
    dw CmdTempo, CmdTempoSlide, CmdTranspose, CmdTremolo, CmdVolume, CmdVolumeSlide, CmdGlideFromLast
    dw CmdGlideFromBelow, CmdFineTune, CmdNothing, CmdNothing, CmdNothing, CmdRepeatMark, CmdRepeat
    dw CmdPanSlide, CmdVibratoGrow, CmdEnvelope, CmdRamp, CmdNothing, CmdJump, CmdCall, CmdReturn

; SoundReadSequence: X channel. Reads on to the next note, rest or length; zEnded set if it ended.
SoundReadSequence:
    mov.b zEnded, #0
.read
    call SoundReadCommand
    mov a, zCmdByte
    cmp a, #$E2
    bcc .other
    sbc a, #$E2                 ; C set
    asl a
    call .dispatch
    mov a, zEnded
    beq .read
    ret
.dispatch                       ; A the handler's index times two: its address pushed and returned to,
    mov x, a                    ; with X the channel from zChannel; its RET comes back here
    mov a, CmdTable+1+x
    push a
    mov a, CmdTable+x
    push a
    mov x, zChannel
    ret
.other
    cmp a, #$E0
    bne +
    call SoundRest
    bra .save
+   cmp a, #$E1
    bne +
    call SoundSetLength
    bra .save
+   cmp a, #$70
    bcc +
    and a, #$0F
    mov VolumeDefault+x, a
    bra .read
+   cmp a, #$60
    bcc +
    and a, #$0F
    mov GateSet+x, a
    bra .read
+   mov a, #0
    mov Resting+x, a
    mov a, GateSet+x
    mov.b zArgs+1, a
    mov a, VolumeDefault+x
    mov.b zArgs+2, a
    call SoundStartNote
.save
    jmp SoundSaveSequence

; =============================================================================== a channel's frame
; SoundGateStep: X channel. The gate's frame, then the pitch's.
SoundGateStep:
    mov a, GateTimer+x
    beq .over
    dec a
    mov GateTimer+x, a
    beq +
    jmp SoundPitchTick
+   mov a, RampBy+x             ; just over: with no ramp, silenced
    beq .silence
.over
    mov a, VolumeBase+x
    setc
    sbc a, SlideHi+x
    cmp a, RampHi+x
    bcc .silence
    mov a, RampLo+x
    clrc
    adc a, RampBy+x
    mov RampLo+x, a
    mov a, RampHi+x
    adc a, #0
    mov RampHi+x, a
    jmp SoundPitchTick
.silence
    call SoundSilenceChannel
    jmp SoundPitchTick

; SoundGlideLookahead: X channel. With no glide going, a $F3 next is taken: a glide to its note.
SoundGlideLookahead:
    mov a, GlideFrames+x
    beq +
    ret
+   call SoundPeekCommand
    mov a, zCmdByte
    cmp a, #$F3
    beq +
    ret
+   mov a, zWordLo              ; SoundSequenceFromWord
    mov.b zSeqLo, a
    mov a, zWordHi
    mov.b zSeqHi, a
    mov a, zArgs
    mov GlideDelay+x, a
    mov a, zArgs+1
    mov GlideFrames+x, a
    mov a, zArgs+2
    clrc
    adc a, Transpose+x
    mov y, a
    mov a, FineTune+x
    bpl +
    dec y
+   jmp SoundGlideSetup

; SoundChannelTick: X channel, zChannelBit its bit.
SoundChannelTick:
    mov a, FullTempo
    and a, #1
    beq +
    mov a, #$FF
    bra ++
+   mov a, Tempo+x
++  clrc
    adc a, TempoPhase+x
    mov TempoPhase+x, a
    bcs .tick
    mov a, Resting+x            ; between ticks
    beq +
    ret
+   call SoundVolumeTick
    jmp SoundPitchTickPlain
.tick
    call SoundLoadSequence
    mov a, NoteLength+x
    dec a
    mov NoteLength+x, a
    bne .sounding
    call SoundReadSequence
    mov a, zEnded
    beq .common
    mov a, zChannelBit
    eor a, #$FF
    and.b a, zChannelsOn
    mov.b zChannelsOn, a
    ret
.sounding
    mov a, Resting+x
    beq +
    call SoundTempoSlideStep
    call SoundSlideStep
    jmp SoundPanSlideStep
+   call SoundGateStep
.common
    call SoundTempoSlideStep
    call SoundGlideLookahead
    call SoundSlideStep
    call SoundPanSlideStep
    call SoundVolumeTick
    mov a, zT2
    beq +
    mov a, TremoloWait+x
    inc a
    mov TremoloWait+x, a
+   ret

; SoundStartChannel: X channel. From nothing, as the original clears and sets it (and no more).
SoundStartChannel:
    mov a, #0
    mov ModulationMaskLo+x, a
    mov GateTimer+x, a
    mov DefaultArg+x, a
    mov Gate+x, a
    mov LoopACount+x, a
    mov LoopBCount+x, a
    mov VolumeAddA+x, a
    mov VolumeAddB+x, a
    mov DetuneAFine+x, a
    mov DetuneANote+x, a
    mov DetuneBFine+x, a
    mov DetuneBNote+x, a
    mov SlideStepLo+x, a
    mov PanLo+x, a
    mov PanStepLo+x, a
    mov GlideFramesSet+x, a
    mov VibratoDepthLo+x, a
    mov VibratoDepthMax+x, a
    mov VibratoGrowHi+x, a
    mov VibratoGrowLo+x, a
    mov TremoloDepth+x, a
    mov ChannelWave+x, a
    mov Transpose+x, a
    mov FineTune+x, a
    mov RampBy+x, a
    mov Resting+x, a
    mov ModulationSpeed+x, a
    mov SlideHi+x, a
    mov SlideLo+x, a
    mov SlideStepHi+x, a
    mov EnvelopeLevel+x, a
    mov AttackRate+x, a
    mov AttackLevel+x, a
    mov SustainLevel+x, a
    mov EnvelopePhase+x, a
    mov DecayRate+x, a
    mov ReleaseRate+x, a
    mov TempoSlideBy+x, a
    mov GateSet+x, a
    mov VolumeDefault+x, a
    mov ReturnLo+x, a
    mov ReturnHi+x, a
    mov a, #1
    mov NoteLength+x, a
    mov Tempo+x, a
    mov a, #$1F
    mov VolumeBase+x, a
    mov a, #8
    call SoundSetPan
    mov a, #$FF
    mov TempoPhase+x, a
    ret

; =============================================================================== commands
; SoundStartMusic: CommandIn the music ($55-$61), on channels 0-5.
SoundStartMusic:
    mov a, zChannelsOn
    or a, #$3F
    mov.b zChannelsOn, a
    mov a, CommandIn
    setc
    sbc a, #$55
    asl a
    mov y, a
    mov a, SoundMusicTable+y
    mov.b zWordLo, a
    mov a, SoundMusicTable+1+y
    mov.b zWordHi, a
    mov x, #0
-   mov a, CommandIn
    mov ChannelCommand+x, a
    call SoundReadPair
    call SoundStartChannel
    inc x
    cmp x, #6
    bne -
    mov a, #0
    mov Fading, a
    jmp SoundVolumeFull

; EffectEntry: CommandIn the effect. zTable at its entry (three bytes: priority, sequence); A the priority.
EffectEntry:
    mov a, CommandIn
    mov y, #3
    mul ya
    clrc
    adc a, #SoundEffectTable&$FF
    mov.b zTableLo, a
    mov a, y
    adc a, #SoundEffectTable>>8
    mov.b zTableHi, a
    mov y, #0
    mov a, (zTableLo)+y
    ret

SoundStartEffect:
    mov x, #7
    mov a, ChannelCommand+7
    beq .chosen
    mov a, CommandIn
    cmp a, ChannelCommand+7
    beq .chosen
    cmp a, ChannelCommand+6
    beq .six
    mov a, ChannelPriority+6
    cmp a, ChannelPriority+7
    bcs .chosen
.six
    mov x, #6
.chosen
    call EffectEntry
    cmp a, ChannelPriority+x
    bcs +
    ret                         ; lower than what plays there
+   mov ChannelPriority+x, a
    mov a, #$40
    cmp x, #7
    bne +
    mov a, #$80
+   or.b a, zChannelsOn
    mov.b zChannelsOn, a
    mov a, CommandIn
    mov ChannelCommand+x, a
    call EffectSequence
    call SoundReadPair
    call SoundStartChannel
    jmp SoundVolumeFull

; EffectSequence: zWord the effect's sequence address, from its entry at zTable.
EffectSequence:
    mov y, #1
    mov a, (zTableLo)+y
    mov.b zWordLo, a
    inc y
    mov a, (zTableLo)+y
    mov.b zWordHi, a
    ret

SoundStartEffectPair:
    mov x, #6
    mov a, ChannelPriority+6
    cmp a, ChannelPriority+7
    bcs +
    mov x, #7
+   call EffectEntry
    cmp a, ChannelPriority+x
    bcs +
    ret
+   mov ChannelPriority+6, a
    mov ChannelPriority+7, a
    mov a, zChannelsOn
    or a, #$C0
    mov.b zChannelsOn, a
    mov a, CommandIn
    mov ChannelCommand+6, a
    mov ChannelCommand+7, a
    call EffectSequence
    mov x, #6
    call SoundReadPair
    call SoundStartChannel
    mov x, #7
    call SoundReadPair
    call SoundStartChannel
    jmp SoundVolumeFull

; SoundDriverCommand: A command. zResult: 0, or 1 an ADPCM voice command for the S-CPU, 2 held by music $60.
SoundDriverCommand:
    mov.b zT0, a
    mov a, #1
    mov InCommand, a
    mov a, zT0
    cmp a, #$FF
    bne +
    call SoundDriverStopAll
    bra .done
+   cmp a, #$FE
    bne +
    call SoundStartFade
    bra .done
+   cmp a, #$FD
    bne +
    mov.b zAltBalance, #1
    bra .done
+   cmp a, #$FC
    bne +
    mov.b zAltBalance, #0
    bra .done
+   cmp a, #$61
    bne +
    mov CommandIn, a
    call SoundStartMusic
    bra .done
+   mov a, CommandIn            ; nothing starts while music $60 plays
    cmp a, #$60
    bne +
    mov a, zChannelsOn
    and a, #1
    beq +
    mov.b zResult, #2
    bra .done
+   mov a, zT0
    mov CommandIn, a
    cmp a, #$62
    bcc +
    mov.b zResult, #1           ; a voice: the S-CPU's voice side plays it
    bra .done
+   cmp a, #$55
    bcc +
    call SoundStartMusic
    bra .done
+   cmp a, #$3D
    bcc +
    call SoundStartEffectPair
    bra .done
+   call SoundStartEffect
.done
    mov a, #0
    mov InCommand, a
    ret

; GiveBack: A voice (4 or 5), Y its effect's channel bit. The effect channel let go, the music's waveform back.
GiveBack:
    mov.b zVoice, a
    mov.b zChannel, a
    mov x, a
    mov a, #0
    mov ChannelCommand+2+x, a
    mov ChannelPriority+2+x, a
    mov a, y
    eor a, #$FF
    and.b a, zChannelsOn
    mov.b zChannelsOn, a
    mov a, ChannelWave+x
    jmp SoundLoadWave

; SoundCheckPause: zPausedIn the game's pause bit.
SoundCheckPause:
    mov a, zPausedIn
    cmp a, Paused
    bne +
    ret
+   mov Paused, a
    cmp a, #0                   ; (a store sets no flags: the test is on the bit itself)
    beq .goon
    call SoundSilenceAll        ; (the S-CPU stops ADPCM on the same bit)
    mov a, #$53
    jmp SoundDriverCommand
.goon
    mov a, #4
    mov y, #$40
    call GiveBack
    mov a, #5
    mov y, #$80
    call GiveBack
    jmp SoundVolumeFull

; FadeStep: the music's fade a step on; at its end channels 0-5 silenced and let go.
FadeStepRun:
    mov a, Fading
    bne +
    ret
+   mov a, FadeStep
    dec a
    mov FadeStep, a
    beq +
    ret
+   mov a, #$10
    mov FadeStep, a
    mov a, Fading
    inc a
    mov Fading, a
    cmp a, #$14
    beq +
    ret
+   mov a, #0
    mov Fading, a
    mov x, #5
-   mov.b zChannel, x
    mov.b zVoice, x
    call SoundSilenceChannel
    dec x
    bpl -
    mov a, zChannelsOn
    and a, #$C0
    mov.b zChannelsOn, a
    ret

; RunChannels: X the first channel (0, or 6 while paused). Each playing channel's frame.
RunChannels:
-   mov.b zChannel, x
    mov a, ChannelBits+x
    mov.b zChannelBit, a
    and.b a, zChannelsOn
    beq +
    mov a, x
    cmp a, #6
    bcc ++
    sbc a, #2                   ; C set: channels 6 and 7 are voices 4 and 5
++  mov.b zVoice, a
    call SoundChannelTick
    mov x, zChannel
+   inc x
    cmp x, #8
    bne -
    mov a, zChannelsOn
    bne +
    call SetMain
+   mov a, #0
    mov InCommand, a
    ret

ChannelBits:
    db $01, $02, $04, $08, $10, $20, $40, $80

; SoundDriverTick: one frame.
SoundDriverTick:
    mov a, InCommand
    beq +
    ret
+   inc a
    mov InCommand, a
    call SoundCheckPause
    mov a, Paused
    beq +
    mov x, #6
    jmp RunChannels
+   call FadeStepRun
    mov x, #0
    jmp RunChannels

assert pc() <= SPITCH, "the driver's code overruns its tables"
