; The SPC700's keeper: the S-CPU's side of the native sound. The S-CPU alone reaches the SPC700's ports
; ($2140-$2143); the game, on the SA-1, leaves its requests in a ring in BW-RAM (apu.inc; snes/sound/spc/sound_calls.s
; writes it) and this takes them to the driver (snes/sound/spc/driver.asm).
;
; ENTRY POINTS (S-CPU, 65816; any register widths on entry, kept on exit, with the direct page and data bank; every
; access to the cartridge is long, so neither matters)
;   SpcInit     once at the start, display off, before the SA-1 posts anything: empties the block, brings the
;               driver's code in through the SPC700's IPL, the driver's data in through its load mode, and starts it.
;               About 0.7 s: the IPL takes a byte a handshake (5 KB), the load mode three. Without an answer from the
;               SPC700 (SB_READY stays 0) every request is taken and dropped.
;   SpcService  once a frame: takes the ring's requests, gives the driver its items (a command, the pause bit, the
;               voices), answers its replies (a voice command it passes on is played here, SpcVoiceStart), and keeps
;               SB_BUSY and SB_DONE. Short unless a request is a sample set's load (SK_VOICE_SET, SK_LOAD_SET): then it
;               waits for the items before it and loads the set, three bytes a handshake, up to about 36 KB:
;               a second. Call it from the main loop, with the display off for such loads (a stage's load), not
;               from the NMI.
;
; WHAT IT KEEPS (the original's SoundStartVoice, 0053:3F0): the in-game voices are commands $62 up. The driver
; takes the music-$60 hold and returns every voice command here, where SpcVoiceStart does the original's: the
; voice's priority (SoundVoicePriority, SoundVoiceFlags), a lower priority dropped, the playing one replaced by the new.
; Which clips play comes from the context AdpcmLoad gave (SK_VOICE_SET): spc_voices.py's tables, SpcCtxCommands.
; "Playing" (ad_stat) is the driver's port 3 bit 0, or a play queued.
;
; The driver's tick is its own (SPC timer 2), so the S-CPU gives it no ticks; the pause bit (zPaused bit 0) is
; read here each frame and sent when it changes.

.p816
.include "state.inc"
.include "apu.inc"
.include "msu.inc"

.export SpcInit, SpcService

.import SpcDriverImage, SpcDriverCode, SpcCoreBlob, SpcSetTable, SpcCtxOf, SpcCtxSets, SpcCtxCommands
.import SpcMsuBase               ; 3 bytes in ROM (written by tools/snes/logic/gamebuild.py): where spc_msu.bin starts in rondo.msu
.import SpcContexts, SpcSetCount

; the MSU-1's data port (snes/include/hardware.inc has the same)
.ifndef MSU_READ
MSU_STATUS = $2000
MSU_READ   = $2001
MSU_SEEK   = $2000
.endif

APUIO0 = $2140
APUIO1 = $2141
APUIO2 = $2142
APUIO3 = $2143

SPC_TRIES_ITEM  = 100           ; polls for a reply to an item in the frame's service, each about 15 us
SPC_TRIES_LOAD  = $FFFF         ; and when a load waits (a driver that does not answer in that long is given up)
SPC_DEAD_FRAMES = 120           ; frames an item may stay unanswered before the driver is given up
SPC_COMMANDS    = 136           ; commands $62-$E9
SPC_CTX_BYTES   = 816           ; a context's command table: 136 x 6

.segment "CODE"

; ---- the entry's and exit's bookkeeping: P, D and DB kept; DB 0, D the block's window; A 8, X and Y 8 ----
.macro ENTER
    php
    phd
    phb
    sep #$30
    .a8
    .i8
    lda #$00
    pha
    plb
    rep #$20
    .a16
    lda #SND_DP
    tcd
    sep #$20
    .a8
.endmacro

.macro LEAVE
    plb
    pld
    plp
.endmacro

; A = [SB_PTR], the pointer on by one (24 bits)
.macro NEXTBYTE
    lda SB_SRC
    bne :+
    lda [SB_PTR]
    bra :++
:   lda MSU_READ                ; the voices' sample sets come from the MSU-1's data port, in order (SeekPtr put it at SB_PTR)
:   rep #$20
    .a16
    inc SB_PTR
    sep #$20
    .a8
    bne :+
    inc SB_PTR+2
:
.endmacro

; a branch on carry set that reaches any label in the routine
.macro BCSJ label
    bcc :+
    jmp label
:
.endmacro

.macro SET_TRIES n
    rep #$20
    .a16
    lda #n
    sta SB_TRIES
    sep #$20
    .a8
.endmacro

; ------------------------------------------------------------------------------------------ small things
; NextCount: the count of the next item, never 0. A the count, kept in SB_COUNT.
NextCount:
.a8
.i8
    lda SB_COUNT
    inc a
    bne :+
    inc a
:   sta SB_COUNT
    rts

; WaitEcho: A the value port 0 must show; SB_TRIES (16 bits) the polls. C clear when it did, set when the polls ran
; out (the driver is not answering).
WaitEcho:
.a8
.i8
:   cmp APUIO0
    beq @ok
    rep #$20
    .a16
    dec SB_TRIES
    sep #$20
    .a8
    bne :-
    sec
    rts
@ok:
.a8
.i8
    clc
    rts

; Hand: ports 1-3 are written: the next count on port 0, and the echo waited for. C set when it never came.
Hand:
.a8
.i8
    jsr NextCount
    sta APUIO0
    pha
    SET_TRIES SPC_TRIES_LOAD
    pla
    jmp WaitEcho

; SendNow: an item sent and its echo waited for. A port 2, SB_V+6 port 1, SB_V+7 port 3. C set: no answer.
SendNow:
.a8
.i8
    sta APUIO2
    lda SB_V+6
    sta APUIO1
    lda SB_V+7
    sta APUIO3
    jmp Hand

; ------------------------------------------------------------------------------------------ the load
; SendBody: a block of the loader's format sent, its header already in SB_V (+0 the address, +2 the triplets, +4 the bytes
; left over), its bytes next at SB_PTR. C set: the driver stopped answering.
SendBody:
.a8
.i8
    lda #$01                    ; (1, address)
    sta APUIO1
    lda SB_V+0
    sta APUIO2
    lda SB_V+1
    sta APUIO3
    jsr Hand
    BCSJ @dead
    lda SB_V+2                  ; (triplets, left over)
    sta APUIO1
    lda SB_V+3
    sta APUIO2
    lda SB_V+4
    sta APUIO3
    jsr Hand
    BCSJ @dead
    lda SB_V+2
    ora SB_V+3
    beq @tail
@triplet:
    NEXTBYTE
    sta APUIO1
    NEXTBYTE
    sta APUIO2
    NEXTBYTE
    sta APUIO3
    jsr Hand
    BCSJ @dead
    rep #$20
    .a16
    dec SB_V+2
    sep #$20
    .a8
    bne @triplet
@tail:
    lda SB_V+4
    beq @done
    NEXTBYTE
    sta APUIO1
    lda SB_V+4
    cmp #$02
    bne @one
    NEXTBYTE
    sta APUIO2
@one:
    jsr Hand
    BCSJ @dead
@done:
    clc
    rts
@dead:
    sec
    rts

; SendBlob: SB_PTR the blob's address (24 bits): blocks in the loader's format (tools/snes/sound/spc_data.py): address
; (2), triplets (2), left over (1), then the bytes; the end a block of three zeros, which is read and not sent (SendEnd
; sends it). C set: the driver stopped answering.
SendBlob:
.a8
.i8
    NEXTBYTE
    sta SB_V+0                  ; the address
    NEXTBYTE
    sta SB_V+1
    NEXTBYTE
    sta SB_V+2                  ; the triplets
    NEXTBYTE
    sta SB_V+3
    NEXTBYTE
    sta SB_V+4                  ; left over
    lda SB_V+0
    ora SB_V+1
    ora SB_V+2
    ora SB_V+3
    ora SB_V+4
    bne :+
    clc                         ; the end
    rts
:   jsr SendBody
    BCSJ @dead
    jmp SendBlob
@dead:
.a8
.i8
    sec
    rts

; SendClips: SB_PTR a set's clip list: the count, then for each the SPC RAM address and the clip's address in the ROM
; (SpcSet's, spc_voices.py). Each clip is sent as one block. C set: the driver stopped answering.
SendClips:
.a8
.i8
    NEXTBYTE
    sta SB_P2+3                 ; the count
@clip:
    lda SB_P2+3
    bne :+
    clc
    rts
:   NEXTBYTE
    sta SB_V+0                  ; where it goes
    NEXTBYTE
    sta SB_V+1
    NEXTBYTE
    sta SB_TMP+0                ; where it is
    NEXTBYTE
    sta SB_TMP+1
    NEXTBYTE
    sta SB_TMP+2
    lda SB_PTR                  ; the list's place kept; the clip's header, then its bytes
    sta SB_P2+0
    lda SB_PTR+1
    sta SB_P2+1
    lda SB_PTR+2
    sta SB_P2+2
    lda SB_TMP+0
    sta SB_PTR
    lda SB_TMP+1
    sta SB_PTR+1
    lda SB_TMP+2
    sta SB_PTR+2
    jsr SeekPtr                 ; the clip
    NEXTBYTE
    sta SB_V+2
    NEXTBYTE
    sta SB_V+3
    NEXTBYTE
    sta SB_V+4
    jsr SendBody
    BCSJ @dead
    lda SB_P2+0
    sta SB_PTR
    lda SB_P2+1
    sta SB_PTR+1
    lda SB_P2+2
    sta SB_PTR+2
    jsr SeekPtr                 ; back in the list
    dec SB_P2+3
    jmp @clip
@dead:
.a8
.i8
    sec
    rts

; SeekPtr: the MSU-1's data port to SpcMsuBase + SB_PTR, and waits until it is ready.
SeekPtr:
.a8
.i8
    clc
    lda f:SpcMsuBase
    adc SB_PTR
    sta MSU_SEEK
    lda f:SpcMsuBase+1
    adc SB_PTR+1
    sta MSU_SEEK+1
    lda f:SpcMsuBase+2
    adc SB_PTR+2
    sta MSU_SEEK+2
    lda #$00
    adc #$00
    sta MSU_SEEK+3
:   lda MSU_STATUS
    bmi :-
    rts

; SendEnd: the end of the load mode, (0, 0, 0). C set: no answer.
SendEnd:
.a8
.i8
    stz APUIO1
    stz APUIO2
    stz APUIO3
    jmp Hand

; ------------------------------------------------------------------------------------------ SpcInit
.a8
.i8
SpcInit:
.a8
.i8
    ENTER
    ldx #$00                    ; the block's two pages empty
:   lda #$00
    sta f:SND_BLOCK,x
    sta f:SND_RING,x
    inx
    bne :-
    lda #$FF
    sta SB_CTX
    sta SB_SET
    sta SB_SET+1
    ; the IPL's ready mark, $AA in port 0 and $BB in port 1
    SET_TRIES $FFFF
:   lda APUIO0
    cmp #$AA
    beq :+
    rep #$20
    .a16
    dec SB_TRIES
    sep #$20
    .a8
    bne :-
    jmp @fail
:   lda APUIO1
    cmp #$BB
    beq :+
    jmp @fail
:
    ; one block: the driver's code at $0600
    lda #<SPC_RAM_CODE
    sta APUIO2
    lda #>SPC_RAM_CODE
    sta APUIO3
    lda #$01
    sta APUIO1
    lda #$CC
    sta APUIO0
    SET_TRIES $FFFF
    lda #$CC
    jsr WaitEcho
    BCSJ @fail
    lda #<SpcDriverImage        ; the pointer on the length, then the code
    sta SB_PTR
    lda #>SpcDriverImage
    sta SB_PTR+1
    lda #^SpcDriverImage
    sta SB_PTR+2
    NEXTBYTE
    sta SB_V+0                  ; its length: bytes left
    NEXTBYTE
    sta SB_V+1
    stz SB_V+2                  ; the IPL's counter
@code:
    NEXTBYTE
    sta APUIO1
    lda SB_V+2
    sta APUIO0
    SET_TRIES $FFFF
    lda SB_V+2
    jsr WaitEcho
    BCSJ @fail
    inc SB_V+2
    rep #$20
    .a16
    dec SB_V+0
    sep #$20
    .a8
    bne @code
    ; start it: port 1 0, the address, the counter on by two (never 0)
    lda #<SPC_RAM_CODE
    sta APUIO2
    lda #>SPC_RAM_CODE
    sta APUIO3
    stz APUIO1
    lda SB_V+2                  ; (the counter is now the last byte's, on by one)
    inc a
    bne :+
    inc a
:   sta APUIO0
    SET_TRIES $FFFF             ; the driver's ready mark: port 3 $A0
:   lda APUIO3
    and #$F0
    cmp #$A0
    beq :+
    rep #$20
    .a16
    dec SB_TRIES
    sep #$20
    .a8
    bne :-
    jmp @fail
:   stz SB_COUNT                ; its ports cleared, its count 0
    ; the core: tables, waveforms, sequences, noise
    lda #$00
    sta SB_V+6
    sta SB_V+7
    lda #SI_LOAD
    jsr SendNow
    BCSJ @fail
    lda #<SpcCoreBlob
    sta SB_PTR
    lda #>SpcCoreBlob
    sta SB_PTR+1
    lda #^SpcCoreBlob
    sta SB_PTR+2
    jsr SendBlob
    BCSJ @fail
    jsr SendEnd
    BCSJ @fail
    lda #$00
    sta SB_V+6
    sta SB_V+7
    lda #SI_START
    jsr SendNow
    BCSJ @fail
    lda #$01
    sta SB_READY
    LEAVE
    rts
@fail:
    stz SB_READY
    LEAVE
    rts

; ------------------------------------------------------------------------------------------ the queue
; Enq: an item for the driver: A port 2, SB_TMP+0 port 1, SB_TMP+1 port 3, SB_TMP+2 its kind (0 a command, 1 an
; in-game voice's play, 2 another). Lost when the queue is full.
Enq:
.a8
.i8
    pha
    lda SB_QHEAD
    tax
    clc
    adc #$04
    and #SB_Q_MASK
    cmp SB_QTAIL
    beq @full
    pha
    lda SB_TMP+0
    sta SB_Q+0,x
    lda 2,s
    sta SB_Q+1,x
    lda SB_TMP+1
    sta SB_Q+2,x
    lda SB_TMP+2
    sta SB_Q+3,x
    pla
    sta SB_QHEAD
@full:
    pla
    rts

; Pump: the driver's replies taken and the queue's items given it, while it answers within the tries (SB_TRIES). C
; clear: nothing in flight and the queue empty; C set: the tries ran out first.
Pump:
@top:
    lda SB_INFL
    beq @idle
    lda APUIO0
    cmp SB_COUNT
    beq @answered
    rep #$20
    .a16
    dec SB_TRIES
    sep #$20
    .a8
    bne @top
    sec
    rts
@answered:
    stz SB_INFL
    stz SB_DEAD
    lda SB_INFL_TYPE
    beq @command
    cmp #$01
    bne @top
    lda SB_VOICEQ               ; a voice's play answered
    beq @top
    dec SB_VOICEQ
    bra @top
@command:
    lda APUIO1                  ; the command's result: 1, an in-game voice command to play here
    cmp #$01
    bne @top
    jsr SpcVoiceStart
    bra @top
@idle:
    lda SB_QTAIL
    cmp SB_QHEAD
    beq @empty
    tax
    lda SB_Q+0,x
    sta APUIO1
    lda SB_Q+1,x
    sta APUIO2
    lda SB_Q+2,x
    sta APUIO3
    lda SB_Q+3,x
    sta SB_INFL_TYPE
    bne :+
    lda SB_Q+0,x
    sta SB_INFL_CMD
:   txa
    clc
    adc #$04
    and #SB_Q_MASK
    sta SB_QTAIL
    jsr NextCount
    sta APUIO0
    lda #$01
    sta SB_INFL
    bra @top
@empty:
.a8
.i8
    clc
    rts

; Flush: everything queued sent and answered, waiting as long as SPC_TRIES_LOAD polls. C set: the driver is not
; answering.
Flush:
.a8
.i8
    SET_TRIES SPC_TRIES_LOAD
    jmp Pump

; ------------------------------------------------------------------------------------------ the voices
; SpcVoiceStart: SoundStartVoice (0053:3F0) for the command in SB_INFL_CMD ($62-$E9) the driver passed on: its
; priority against the playing voice's, then the clip in the set loaded, played by an item to the driver.
SpcVoiceStart:
.a8
.i8
    lda APUIO3                  ; ad_stat: nothing playing or waiting: no priority
    and #$01
    ora SB_VOICEQ
    bne :+
    stz SB_PRI
:   lda SB_CTX
    cmp #$FF
    bne :+
    rts                         ; no context: no clips
:   lda SB_INFL_CMD
    sec
    sbc #$62
    cmp #SPC_COMMANDS
    bcc :+
    rts
:   sta SB_V+0                  ; the command less $62
    ; the entry: SpcCtxCommands + context x 816 + (command less $62) x 6
    rep #$30
    .a16
    .i16
    lda SB_CTX
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    sta SB_V+2                  ; x 16
    asl a
    clc
    adc SB_V+2
    sta SB_V+4                  ; x 48
    lda SB_V+2
    asl a
    asl a
    asl a
    asl a
    sta SB_V+2                  ; x 256
    asl a
    clc
    adc SB_V+2                  ; x 768
    adc SB_V+4                  ; x 816
    sta SB_V+2
    lda SB_V+0
    and #$00FF
    sta SB_V+4
    asl a
    clc
    adc SB_V+4                  ; x 3
    asl a                       ; x 6
    clc
    adc SB_V+2
    tax
    lda f:SpcCtxCommands,x      ; the clip's set
    sta SB_V+2
    sep #$20
    .a8
    lda f:SpcCtxCommands+2,x    ; its sample number
    sta SB_V+4
    lda f:SpcCtxCommands+3,x    ; its pitch
    sta SB_V+5
    lda f:SpcCtxCommands+4,x
    sta SB_V+6
    lda f:SpcCtxCommands+5,x    ; its priority
    sta SB_V+7
    sep #$10
    .i8
    ; the second set: from $72 on, in a context that has one
    lda SB_FLAGS
    and #$7F
    sta SB_FLAGS
    lda SB_INFL_CMD
    cmp #$72
    bcc :+
    lda SB_S2
    beq :+
    lda SB_FLAGS
    ora #$80
    sta SB_FLAGS
:   rep #$20
    .a16
    lda SB_V+2                  ; no clip in this context
    cmp #$FFFF
    sep #$20
    .a8
    bne :+
    rts
:   lda SB_V+7                  ; a lower priority than the playing voice's is dropped unless a flag is set
    cmp SB_PRI
    bcs @store
    lda SB_FLAGS
    bne :+
    rts
:   lda SB_PRI
@store:
    sta SB_PRI
    rep #$20                    ; the clip must be in the driver
    .a16
    lda SB_V+2
    cmp SB_SET
    sep #$20
    .a8
    beq :+
    rts
:   lda SB_V+4                  ; the play: port 1 the sample, port 2 $40 + the pitch's high bits, port 3 its low
    sta SB_TMP+0
    lda SB_V+5
    sta SB_TMP+1
    lda #$01
    sta SB_TMP+2
    lda SB_V+6
    and #$0F
    ora #SI_VOICE_PLAY
    jsr Enq
    inc SB_VOICEQ
    stz SB_FLAGS
    rts

; SetContext: A the key AdpcmLoad gave (image | second set << 6 | character << 7). The context it names, or with
; the second-set bit the other way if none; the voices stopped; the context's first set loaded.
SetContext:
.a8
.i8
    tax
    lda f:SpcCtxOf,x
    cmp #$FF
    bne @got
    txa
    eor #$40
    tax
    lda f:SpcCtxOf,x
    cmp #$FF
    bne @got
    sta SB_CTX                  ; none: the voices play nothing
    rts
@got:
    sta SB_CTX
    txa
    and #$40
    sta SB_S2
    stz SB_TMP+0
    stz SB_TMP+1
    lda #$02
    sta SB_TMP+2
    lda #SI_VOICE_STOP
    jsr Enq                     ; (ad_stop: the voice that was playing is the old image's)
    lda #$00
    ; falls into LoadCtxSet

; LoadCtxSet: A the context's set number (0-7): the set into the driver unless it is there. Waits for the items
; before it. C set: the driver is not answering.
LoadCtxSet:
    and #$07
    pha
    jsr Flush                   ; (the items it sends may use SB_V)
    pla
    bcc :+
    rts
:   sta SB_V+0
    lda f:MsuPresent            ; the sample sets are in the MSU-1's data: without one no voice is loaded
    bne :+
    clc
    rts
:   lda SB_CTX
    cmp #$FF
    bne :+
    clc
    rts
:   rep #$30
    .a16
    .i16
    lda SB_CTX                  ; SpcCtxSets: 8 words for each context
    and #$00FF
    asl a
    asl a
    asl a
    asl a
    sta SB_V+2
    lda SB_V+0
    and #$0007
    asl a
    clc
    adc SB_V+2
    tax
    lda f:SpcCtxSets,x
    cmp #$FFFF
    beq @none
    cmp SB_SET
    beq @none                   ; already in
    sta SB_TMP+6                ; (SendBlob uses SB_V)
    sta SB_V+2
    asl a
    clc
    adc SB_V+2                  ; x 3: SpcSetTable's entries
    tax
    lda f:SpcSetTable,x
    sta SB_PTR
    sep #$20
    .a8
    lda f:SpcSetTable+2,x
    sta SB_PTR+2
    sep #$10
    .i8
    rep #$20
    .a16
    lda #$FFFF
    sta SB_SET                  ; none while it is half in
    sep #$20
    .a8
    lda #$00
    sta SB_V+6
    sta SB_V+7
    lda #SI_LOAD
    jsr SendNow
    BCSJ @dead
    lda #$01
    sta SB_SRC                  ; from here the set is read from the MSU-1's data port
    jsr SeekPtr
    jsr SendBlob                ; the directory entries
    BCSJ @dead
    jsr SendClips               ; the clips
    BCSJ @dead
    jsr SendEnd
    BCSJ @dead
    stz SB_SRC
    rep #$20
    .a16
    lda SB_TMP+6
    sta SB_SET
    sep #$20
    .a8
    clc
    rts
@none:
.a16
.i16
    sep #$30
    .a8
    .i8
    clc
    rts
@dead:
.a8
.i8
    stz SB_SRC
    stz SB_READY
    sec
    rts

; ------------------------------------------------------------------------------------------ SpcService
.a8
.i8
SpcService:
.a8
.i8
    ENTER
    lda SB_READY
    bne :+
    lda SB_HEAD                 ; no driver: every request is taken and dropped
    sta SB_TAIL
    jmp @out
:   lda SB_INFL                 ; an item unanswered for long: the driver is given up
    beq :+
    inc SB_DEAD
    lda SB_DEAD
    cmp #SPC_DEAD_FRAMES
    bcc :+
    stz SB_READY
    jmp @out
:   lda f:zPaused               ; the game's pause bit, to the driver when it changes
    and #$01
    cmp SB_PAUSE
    beq @paused
    sta SB_PAUSE
    sta SB_V+0
    stz SB_TMP+0
    stz SB_TMP+1
    lda #$02
    sta SB_TMP+2
    lda SB_V+0
    ora #SI_PAUSE
    jsr Enq
    lda SB_V+0
    beq @paused
    stz SB_TMP+0                ; pausing stops the ADPCM (SoundCheckPause: ad_stop)
    stz SB_TMP+1
    lda #$02
    sta SB_TMP+2
    lda #SI_VOICE_STOP
    jsr Enq
@paused:
    lda SB_POSTED               ; what is posted now, to be done when this call has taken it
    pha
    SET_TRIES SPC_TRIES_ITEM
    jsr Pump
@ring:
    lda SB_READY
    bne :+
    jmp @fin
:   lda SB_TAIL
    cmp SB_HEAD
    bne :+
    jmp @taken
:
    tax
    lda f:SND_RING,x
    sta SB_TMP+4                ; the kind
    lda f:SND_RING+1,x
    sta SB_TMP+5                ; the value
    txa
    inc a
    inc a
    and #SND_RING_MASK
    sta SB_TAIL
    lda SB_TMP+4
    cmp #SK_CMD
    bne @k1
    lda SB_TMP+5                ; a command
    sta SB_TMP+0
    stz SB_TMP+1
    stz SB_TMP+2
    lda #SI_COMMAND
    jsr Enq
    bra @ring
@k1:
    cmp #SK_VOICE_SET
    bne @k2
    jsr Flush
    BCSJ @dead
    lda SB_TMP+5
    jsr SetContext
    bra @ring
@k2:
    cmp #SK_LOAD_SET
    bne @k3
    jsr Flush
    BCSJ @dead
    lda SB_TMP+5
    jsr LoadCtxSet
    bra @ring
@k3:
    cmp #SK_VOICE_STOP
    bne @k4
    stz SB_TMP+0
    stz SB_TMP+1
    lda #$02
    sta SB_TMP+2
    lda #SI_VOICE_STOP
    jsr Enq
    bra @ring
@k4:
    cmp #SK_MVOL
    bne @ring
    lda SB_TMP+5
    sta SB_TMP+0
    stz SB_TMP+1
    lda #$02
    sta SB_TMP+2
    lda #SI_MVOL
    jsr Enq
    jmp @ring
@dead:
    stz SB_READY
@fin:
    pla
    bra @out
@taken:
    SET_TRIES SPC_TRIES_ITEM
    jsr Pump                    ; the items just queued
    pla                         ; all taken, and nothing waits: done up to what was posted
    ldx SB_INFL
    bne @busy
    ldx SB_QTAIL
    cpx SB_QHEAD
    bne @busy
    sta SB_DONE
@busy:
    lda APUIO3                  ; busy: a voice plays or is queued
    and #$01
    ora SB_VOICEQ
    sta SB_BUSY
@out:
    LEAVE
    rts
