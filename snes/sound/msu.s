; The MSU-1 player: the game's CD music and streamed cutscene speech, as MSU-1 audio tracks. It runs on the
; S-CPU, in the frame's housekeeping (the NMI), and takes its orders from a queue the game side (the SA-1) writes.
;
; ENTRY POINTS (S-CPU, 65816; any register widths on entry, kept on exit; the data bank does not matter: every
; access is long)
;   MsuInit     once at the start, before the SA-1 posts anything: zeroes the shared block, looks for the MSU-1 (the
;               "S-MSU1" in $2002-$2007), stops it and sets the volume to MSU_FULL. Without an MSU-1 every command
;               is taken and ignored.
;   MsuService  once a frame (at the NMI): steps a fade, finishes a track select that was waiting on the MSU-1,
;               copies $2000 to MsuHwStatus, and takes up to MSU_PER_FRAME commands from the queue. Short: no
;               loops but the 16-step divide of a fade's start.
;
; THE QUEUE (msu.inc has every address and code)
;   A ring of 16 entries of 4 bytes in BW-RAM at MsuRing: command, a, b, 0. The SA-1 writes the entry and then
;   advances MsuHead by 4 (mod $40); the S-CPU takes the entry at MsuTail and advances it. Each side writes only
;   its own index. A full ring (head + 4 = tail) loses the new command and counts it in MsuDropped.
;   Commands (a, b are bytes; a track is a, b = low, high):
;     MC_PLAY_ONCE   t   select track t, play it once (the track ends and stays silent)
;     MC_PLAY_REPEAT t   select track t, play it repeating, from the track's loop point (rondo-N.pcm's header)
;     MC_OPEN        t   select track t, no sound; a MC_PLAY_* of the same track next needs no second select
;     MC_STOP            stop; the next play of any track starts at its beginning
;     MC_PAUSE           stop, keeping the place; MC_RESUME goes on from it
;     MC_FADE        n   from the volume as it is to 0, in n frames (60 Hz), then stay at 0 (the track still plays,
;                        silent, as the original's CD did); n = 0 is at once
;     MC_VOLUME      v   the volume register's value, at once; it ends a fade
;     MC_STOP_LINE       MC_STOP, only if the selected track is a speech track
;     MC_FADE_MUSIC  n   MC_FADE, only if the selected track is a game track
;     MC_FADE_LINE   n   MC_FADE, only if the selected track is a speech track
;   A play or open writes the track number and waits for the MSU-1's audio-busy flag to clear (and for its
;   track-missing flag to stay clear) before it writes the control byte: at once if the MSU-1 is quick, else frame
;   by frame, MSU_SELECT_TIMEOUT frames at most, after which MsuStatus bit 2 says the track is missing. While a
;   select waits, later commands wait behind it, in order. A play does not touch the volume.
;   Order of play: MsuStatus bit 5 is set from the select to its end.
;
; THE ONE UNCERTAIN PART: MC_PAUSE and MC_RESUME write the control byte's bit 2 ("remember the place"), as
; snes/include/hardware.inc names it; how a core or cartridge resumes from it is not checked here. The original
; never pauses CD music (cd_pause there is a stop), so nothing in the converted game uses them.

.p816
.include "hardware.inc"
.include "msu.inc"

.export MsuInit, MsuService

.segment "CODE"

MsuIdName:
    .byte "S-MSU1"

; WHAT IT DOES: Sets the player up (see the header).
; Entry: any widths; no SA-1 post in progress. Exit: widths kept, A X Y changed.
.a8
.i8
MsuInit:
.a8
.i8
    php
    sep #$30
    .a8
    .i8
    ldx #$7F
    lda #$00
@clear:
    sta f:MSU_BLOCK,x
    dex
    bpl @clear
    lda #$FF
    sta f:MsuLast
    ldx #$05
@id:
    lda f:MSU_ID,x
    cmp f:MsuIdName,x
    bne @none
    dex
    bpl @id
    lda #$01
    sta f:MsuPresent
    lda #MSU_FULL
    sta f:MsuVol16+1
    sta f:MsuVolume
    sta f:MSU_VOLUME
    lda #$00
    sta f:MSU_CONTROL
@none:
    plp
    rts

; WHAT IT DOES: One frame of the player (see the header).
; Entry: any widths. Exit: widths kept, A X Y changed.
MsuService:
.a8
.i8
    php
    sep #$30
    .a8
    .i8
    lda f:MsuPresent
    bne @present
    lda f:MsuHead               ; no MSU-1: every command is taken and nothing is done
    sta f:MsuTail
    plp
    rts
@present:
    jsr MsuFadeTick
    jsr MsuSelectTick
    lda f:MSU_STATUS
    sta f:MsuHwStatus
    lda #MSU_PER_FRAME
    sta f:MsuBudget
@next:
    lda f:MsuSelWait            ; a select waits: nothing behind it goes before it
    bne @done
    lda f:MsuBudget
    beq @done
    dec a
    sta f:MsuBudget
    lda f:MsuTail
    cmp f:MsuHead
    beq @done
    tax
    lda f:MsuRing+2,x
    tay                         ; Y b
    lda f:MsuRing,x
    pha                         ; the command
    lda f:MsuRing+1,x
    pha                         ; a
    txa
    clc
    adc #$04
    and #MSU_RING_MASK
    sta f:MsuTail
    pla                         ; A a
    plx                         ; X the command
    jsr MsuDispatch
    bra @next
@done:
    plp
    rts

; WHAT IT DOES: Runs one command.
; Entry: 8-bit; X the command, A its a, Y its b. Exit: A X Y changed.
MsuDispatch:
.a8
.i8
    cpx #MC_PLAY_ONCE
    bne @n1
    ldx #$01                    ; control: play
    jmp MsuBeginTrack
@n1:
    cpx #MC_PLAY_REPEAT
    bne @n2
    ldx #$03                    ; control: play, repeat
    jmp MsuBeginTrack
@n2:
    cpx #MC_OPEN
    bne @n3
    ldx #$FF
    jmp MsuBeginTrack
@n3:
    cpx #MC_STOP
    bne @n4
@stop:
    lda #$00
    sta f:MsuOpenFresh
    jmp MsuWriteCtl
@n4:
    cpx #MC_FADE
    bne @n5
    jmp MsuFadeStart
@n5:
    cpx #MC_VOLUME
    bne @n6
    jmp MsuSetVolume
@n6:
    cpx #MC_STOP_LINE
    bne @n7
    jsr MsuIsSpeech
    bcs @stop
    rts
@n7:
    cpx #MC_FADE_MUSIC
    bne @n8
    pha
    jsr MsuIsSpeech
    pla
    bcs @none
    jmp MsuFadeStart
@n8:
    cpx #MC_FADE_LINE
    bne @n9
    pha
    jsr MsuIsSpeech
    pla
    bcc @none
    jmp MsuFadeStart
@n9:
    cpx #MC_PAUSE
    bne @n10
    lda f:MsuStatus
    and #MSU_STATUS_PLAYING
    beq @none
    lda f:MsuCtl
    sta f:MsuPausedCtl
    lda #$04                    ; stopped, the place kept
    sta f:MSU_CONTROL
    sta f:MsuCtl
    lda f:MsuStatus
    and #<~MSU_STATUS_PLAYING
    ora #MSU_STATUS_PAUSED
    sta f:MsuStatus
    rts
@n10:
    cpx #MC_RESUME
    bne @none
    lda f:MsuStatus
    and #MSU_STATUS_PAUSED
    beq @none
    lda f:MsuPausedCtl
    ora #$04
    jmp MsuWriteCtl
@none:
    rts                         ; MC_NOP and codes the player does not know

; WHAT IT DOES: Carry set when the selected track is a speech track (MSU_SPEECH_BASE or more).
; Entry: 8-bit. Exit: C; A changed, X and Y kept.
MsuIsSpeech:
.a8
.i8
    lda f:MsuTrack+1
    bne @yes
    lda f:MsuTrack
    cmp #MSU_SPEECH_BASE
    rts
@yes:
    sec
    rts

; WHAT IT DOES: Writes the control byte and the status bits that follow from it.
; Entry: 8-bit; A the control byte. Exit: A changed, X and Y kept.
MsuWriteCtl:
.a8
.i8
    sta f:MSU_CONTROL
    sta f:MsuCtl
    and #$03                    ; play, repeat: the status's bits 0 and 1
    pha
    lda f:MsuStatus
    and #<~(MSU_STATUS_PLAYING | MSU_STATUS_REPEAT | MSU_STATUS_PAUSED)
    ora 1,s
    sta f:MsuStatus
    pla
    rts

; WHAT IT DOES: Selects a track and, when the MSU-1 is ready, writes the control byte for it.
; Entry: 8-bit; A track low, Y track high, X the control byte ($FF: open only). Exit: A X Y changed.
MsuBeginTrack:
.a8
.i8
    sta f:MsuSelTrack
    tya
    sta f:MsuSelTrack+1
    txa
    sta f:MsuSelCtl
    lda f:MsuStatus
    and #<~MSU_STATUS_ERROR
    sta f:MsuStatus
    lda f:MsuOpenFresh          ; the track is open and unplayed, and this is a play of it: no new select
    beq @select
    lda f:MsuSelCtl
    cmp #$FF
    beq @select
    lda f:MsuSelTrack
    cmp f:MsuTrack
    bne @select
    lda f:MsuSelTrack+1
    cmp f:MsuTrack+1
    bne @select
    lda #$00
    sta f:MsuOpenFresh
    lda f:MsuSelCtl
    jmp MsuWriteCtl
@select:
    lda #$00                    ; what plays stops first
    jsr MsuWriteCtl
    lda f:MsuSelTrack
    sta f:MSU_TRACK
    sta f:MsuTrack
    lda f:MsuSelTrack+1
    sta f:MSU_TRACK+1           ; the second byte opens the track
    sta f:MsuTrack+1
    lda #$00
    sta f:MsuOpenFresh
    lda #$01
    sta f:MsuSelWait
    lda f:MsuStatus
    ora #MSU_STATUS_OPENING
    sta f:MsuStatus
    ; fall through: the MSU-1 may be done already

; WHAT IT DOES: Finishes a track select that was waiting, once the MSU-1's audio-busy flag is clear.
; Entry: 8-bit. Exit: A changed, X and Y kept.
MsuSelectTick:
    lda f:MsuSelWait
    beq @ret
    lda f:MSU_STATUS
    and #$40                    ; audio busy
    beq @ready
    lda f:MsuSelWait
    inc a
    sta f:MsuSelWait
    cmp #MSU_SELECT_TIMEOUT
    bcc @ret
    bra @fail
@ready:
    lda f:MSU_STATUS
    and #$08                    ; track missing
    bne @fail
    lda f:MsuStatus
    and #<~MSU_STATUS_OPENING
    sta f:MsuStatus
    lda #$00
    sta f:MsuSelWait
    lda f:MsuSelCtl
    cmp #$FF
    beq @opened
    jmp MsuWriteCtl
@opened:
    lda #$01
    sta f:MsuOpenFresh
@ret:
    rts
@fail:
    lda f:MsuStatus
    and #<~MSU_STATUS_OPENING
    ora #MSU_STATUS_ERROR
    sta f:MsuStatus
    lda #$00
    sta f:MsuSelWait
    rts

; WHAT IT DOES: MC_VOLUME: the register's value set at once and any fade ended.
; Entry: 8-bit; A the value. Exit: A changed.
MsuSetVolume:
.a8
.i8
    sta f:MsuVol16+1
    sta f:MsuVolume
    sta f:MSU_VOLUME
    lda #$00
    sta f:MsuVol16
    sta f:MsuFadeLeft
    sta f:MsuFadeLeft+1
    lda f:MsuStatus
    and #<~MSU_STATUS_FADING
    sta f:MsuStatus
    rts

; WHAT IT DOES: MC_FADE: from the volume now to 0 in a, b frames. The step is the volume (8.8) divided by the
; frames, by 16 rounds of shift and subtract; the last frame sets 0 whatever the division left.
; Entry: 8-bit; A frames low, Y frames high. Exit: 8-bit; A X Y changed.
MsuFadeStart:
.a8
.i8
    sta f:MsuFadeLeft
    tya
    sta f:MsuFadeLeft+1
    ora f:MsuFadeLeft
    beq @instant
    lda f:MsuVol16+1
    beq @nothing                ; already silent
    rep #$30
    .a16
    .i16
    lda f:MsuFadeLeft
    cmp #$7FFF
    bcc @ok
    lda #$7FFF
    sta f:MsuFadeLeft
@ok:
    pha                         ; the divisor, at 3,s inside the loop
    lda f:MsuVol16              ; the dividend, which the quotient replaces bit by bit
    ldx #$0000                  ; the remainder
    ldy #$0010
@loop:
    asl a
    pha                         ; the shifted dividend; its carry goes into the remainder
    txa
    rol a
    cmp 3,s
    bcc @less
    sbc 3,s
    tax
    pla
    ora #$0001
    bra @next
@less:
    tax
    pla
@next:
    dey
    bne @loop
    plx                         ; the divisor off the stack
    cmp #$0001
    bcs @step
    lda #$0001
@step:
    sta f:MsuFadeStep
    sep #$30
    .a8
    .i8
    lda f:MsuStatus
    ora #MSU_STATUS_FADING
    sta f:MsuStatus
    rts
@nothing:
    lda #$00
    sta f:MsuFadeLeft
    sta f:MsuFadeLeft+1
    rts
@instant:
    lda #$00
    sta f:MsuVol16
    sta f:MsuVol16+1
    sta f:MsuVolume
    sta f:MSU_VOLUME
    lda f:MsuStatus
    and #<~MSU_STATUS_FADING
    sta f:MsuStatus
    rts

; WHAT IT DOES: One frame of a fade: the volume down by the step, 0 on the last frame.
; Entry: 8-bit. Exit: 8-bit; A changed, X and Y kept.
MsuFadeTick:
.a8
.i8
    rep #$20
    .a16
    lda f:MsuFadeLeft
    beq @idle
    dec a
    sta f:MsuFadeLeft
    beq @end
    lda f:MsuVol16
    sec
    sbc f:MsuFadeStep
    bcs @store
    lda #$0000
@store:
    sta f:MsuVol16
    bra @write
@end:
    lda #$0000
    sta f:MsuVol16
@write:
    sep #$20
    .a8
    lda f:MsuVol16+1
    sta f:MSU_VOLUME
    sta f:MsuVolume
    lda f:MsuFadeLeft
    ora f:MsuFadeLeft+1
    bne @going
    lda f:MsuStatus
    and #<~MSU_STATUS_FADING
    sta f:MsuStatus
@going:
    rts
@idle:
.a16
.i8
    sep #$20
    .a8
    rts
