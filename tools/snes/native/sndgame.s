; sndgame.s -- the game's routines that depend on what the PC Engine's sound, CD and ADPCM calls returned,
; hand-ported to 65816 from the decompilation (asm/rondo, src/rondo), so the calls can be the SNES's own
; requests (docs/rondo/snes/SOUND.md, section 10; tools/snes/sound/callreaders.py found them). Each is the
; original's logic, step for step, with the same game RAM written and the same registers left where its
; callers read them; the translated routines it calls are entered by native.py's exported names
; (R_<routine>__<MPR3-6>, the copy the original called), and the tables the original read in its overlay come
; from the build (tools/snes/sound/sndgame.py, sndgame.bin in the sound bank).
;
; Where a PC Engine call returned something the original read:
;   RichterInvincibleTick  after sound $31 compared the A SoundCommand left (the MPR4 bank its wrapper put
;                          back, never $10) with $10: the second sound never follows the first.
;   EnterStageState,       called the card's cd_pause until it answered 0 (in A, then X): the MSU-1's stop is
;   StagePauseCdThenStock  done at once, so the card's loop ran once and X was 0.
;   FadeAndStopSound,      gave the card's cd_fade $0C (the CD, 2.5 s; StageFadeTimer also 0, the fade off):
;   FlyInAndAnnounce025B,  the music's fade asked in frames, and its full volume.
;   ModeAttractPlay, StageFadeTimer, StageDoorTouched, StepScrollThenMoveOrFadeOut

.p816
.smart -

.include "native.inc"
.include "ram.inc"

.export Native_RichterInvincibleTick, Native_EnterStageState, Native_StagePauseCdThenStock
.export Native_FadeAndStopSound, Native_StopSound, Native_FlyInAndAnnounce025B, Native_ModeAttractPlay
.export Native_StageFadeTimer, Native_StageDoorTouched, Native_StepScrollThenMoveOrFadeOut
.import Native_SoundCommand, Native_ResetGameState, NativeMusicFade, NativeMusicFull, NativeMusicStop, SndGame

FADE_CD_25 = 150 / 2            ; cd_fade $0C: the CD's fade, 2.5 s, as frames / 2 (MB_MSU_FADE)
G_FLYIN    = 28                 ; sndgame.bin: FlyInAndAnnounce025B's tables, five bytes each
G_SCRIPTS  = 63                 ; RichterInvincibleScripts
G_MARKS    = 69                 ; RichterInvincibleMarks

.segment "GAME"
.a8
.i8

; RichterInvincibleTick (01BB:73D, richter_state.s): the potion's invincibility, every fourth frame.
; Exit: off, A 0, Z set; not this frame, A the frame's bits, N and Z from them; ended, A 1, N and Z clear; a mark,
; as RichterStartHitScript with its script, C set; no mark, A the timer, Y 6, Z and C set, N clear. X kept.
Native_RichterInvincibleTick:
    lda a:PlayerInvincibleTimer
    bne @on
    rts
@on:
    stz a:PlayerSlowTimerLo
    stz a:PlayerSlowTimerHi
    lda #$02
    sta a:OBJ_WORK_N
    lda z:zWaveCounter
    and #$03
    beq @frame
    rts
@frame:
    lda #$80
    sta a:OBJ_ANIM_TIMER
    lda a:PlayerInvincibleTimer
    cmp #$80
    bne @wearing
    lda #$31                    ; as it starts
    jsr Native_SoundCommand
    bra @count                  ; (the original compared SoundCommand's A, a bank, with $10: never equal)
@wearing:
    cmp #$10
    bne @count
    lda #$32                    ; as it wears off
    jsr Native_SoundCommand
@count:
    dec a:PlayerInvincibleTimer
    beq @ended
    ldy #$00
@mark:
    phx
    tyx
    lda a:PlayerInvincibleTimer
    cmp f:SndGame+G_MARKS,x
    beq @script
    plx
    iny
    cpy #$06
    bne @mark
    rts
@script:
    lda f:SndGame+G_SCRIPTS,x
    plx
    ora #$00                    ; N and Z from the script, as its load left them (C 1 from the compare)
    jmp R_RichterStartHitScript__6A6B6D6E
@ended:
    lda #$01
    sta a:OBJ_ANIM_TIMER
    sta a:OBJ_WORK_N
    rts

; EnterStageState (024D's copy in stage 0, stage_state_start.s): the state a stage starts in. When the stage number
; is negative, the music stopped (the card's cd_pause, asked until it answered 0: X 0) and bit 3 of zField8E set.
; Exit: A the last value loaded; X 0 when the music was stopped.
Native_EnterStageState:
    lda z:zField86
    sta z:zField83
    stz z:zField8A
    stz z:zField8F
    lda #$04
    trb z:zField8E              ; rmb2
    lda z:zStage
    bpl @running
    jsr NativeMusicStop
    ldx #$00
    lda #$08
    tsb z:zField8E              ; smb3
@running:
    lda z:zGameRunning
    beq @start
    inc z:zModeDone
    rts
@start:
    stz z:zRasterEffect
    lda #$02
    sta z:zDisplayDelay
    stz z:zGameSubMode
    rts

; StagePauseCdThenStock (024D:7F3, stage_steps.s): the music stopped (X the card's answer, 0), then a life taken
; (StageStockTake), or with none left zModeDone $80.
Native_StagePauseCdThenStock:
    jsr NativeMusicStop
    ldx #$00
    lda z:zStock
    beq :+
    jmp R_StageStockTake__6A6B6D6E
:   lda #$80
    sta z:zModeDone
    rts

; FadeAndStopSound (0045:587, game_mode.s): unless bits 3 and 4 of zField8E keep a stage's track on, the music
; faded (2.5 s); then StopSound. StopSound (0045:592): the driver's stop, $FF. Exit: as SoundCommand.
Native_FadeAndStopSound:
    lda z:zField8E
    and #$18
    bne Native_StopSound
    lda #FADE_CD_25
    jsr NativeMusicFade
Native_StopSound:
    lda #$FF
    jmp Native_SoundCommand

; ModeAttractPlay (0045:1B6, game_mode.s): a demo's title frames; Run or the overlay's end stops the demo, fades the
; music (2.5 s) and goes to mode 8. Exit: as what ran last.
Native_ModeAttractPlay:
    lda a:BiosJoyTrigger
    and #$08
    bne @stop
    jsr E_126800_8000__6A6Bxxxx ; OverlayEntry0
    lda z:zModeDone
    bne @stop
    rts
@stop:
    stz z:zGameRunning
    lda #$FE
    jsr Native_SoundCommand
    lda #FADE_CD_25
    jsr NativeMusicFade
    lda #$40
    sta z:zWaitTimer
    jsr Native_ResetGameState
    lda #$08
    jmp R_SetGameMode__6A6Bxxxx

; FlyInAndAnnounce025B (025B:36F, stage00_objects_a.s): stage 0's boss intro, pieces flying in with the fade held.
; HoldByWorkD025B and HoldByWorkE025B drop their caller's return while their counts run: here, a return from this
; routine. X the object, kept. Exit: no caller reads a register (it ends an object's handler).
Native_FlyInAndAnnounce025B:
    jsr R_SetBossFixedFields__6A6B7071
    lda #$01
    sta z:zFadeActive
    lda a:OBJ_STATE,x
    bne @flying
    jsr R_LoadObjectRecord__6A6B7071
    ldy a:OBJ_START_ARG,x
    tya
    clc
    adc #$1E
    sta a:OBJ_FRAME,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+0,x   ; FlyInX
    plx
    sta a:OBJ_X_LO,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+10,x  ; FlyInXHi
    plx
    sta a:OBJ_X_HI,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+5,x   ; FlyInY
    plx
    sta a:OBJ_Y_LO,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+15,x  ; FlyInYHi
    plx
    sta a:OBJ_Y_HI,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+20,x  ; FlyInVx
    plx
    sta a:OBJ_VX_HI,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+25,x  ; FlyInVy
    plx
    sta a:OBJ_VY_HI,x
    phx
    tyx
    lda f:SndGame+G_FLYIN+30,x  ; FlyInFrames
    plx
    sta a:OBJ_PIECE_NEXT,x
    rts
@flying:
    dec a
    bne @announce
    jsr R_ApplyVelocity__6A6B7071
    dec a:OBJ_PIECE_NEXT,x
    bne @out
    lda a:OBJ_START_ARG,x
    cmp #$04
    bne @placed
    phx
    ldx #$05
    lda #$82
    jsr R_StartScriptSlotKind1__6A6B7071
    plx
@placed:
    inc a:OBJ_STATE,x
    lda #$05
    sta a:OBJ_PIECE_PLACE,x
@out:
    rts
@announce:
    dec a
    bne @second
    lda a:OBJ_START_ARG,x
    cmp #$04
    bne @out
    lda a:BiosJoyTrigger
    and #$08
    bne @fade
    dec a:OBJ_PIECE_NEXT,x      ; HoldByWorkD025B
    bne @out
    dec a:OBJ_PIECE_PLACE,x     ; HoldByWorkE025B
    bne @out
@fade:
    lda #FADE_CD_25             ; the music's fade (the card's cd_fade $0C)
    jsr NativeMusicFade
    phx
    lda #$81
    ldx #$05
    jsr R_StartScriptSlotKind2__6A6B7071
    plx
    lda #$50
    sta a:OBJ_PIECE_NEXT,x
    inc a:OBJ_STATE,x
    rts
@second:
    dec a
    bne @third
    dec a:OBJ_PIECE_NEXT,x      ; HoldByWorkD025B
    bne @out
    phx
    lda #$82
    ldx #$05
    jsr R_StartScriptSlotKind2__6A6B7071
    plx
    inc a:OBJ_STATE,x
    lda #$80
    sta a:OBJ_PIECE_NEXT,x
    rts
@third:
    dec a
    bne @last
    dec a:OBJ_PIECE_NEXT,x      ; HoldByWorkD025B
    bne @out
    phx
    lda #$83
    ldx #$05
    jsr R_StartScriptSlotKind2__6A6B7071
    plx
    inc a:OBJ_STATE,x
    lda #$80
    sta a:OBJ_PIECE_NEXT,x
    rts
@last:
    dec a:OBJ_PIECE_NEXT,x      ; HoldByWorkD025B
    bne @out
    lda #$03
    sta z:zSubStep
    lda #$83
    sta z:zField8C
    rts

; StageFadeTimer (024D:178, stage_flow.s): the fade's countdown, two a frame. Reaching zero on the first step: the
; fade running (zFadeActive 1) and, unless zField8E's bits 3 or 4 keep the track, the music's fade (the card's
; cd_fade $0C, 2.5 s). Otherwise the second step: zFadeActive 0 and, unless bit 4, zFadeSound (bit 3) or the fade
; off, the music back at full volume (the card's cd_fade 0). X and Y kept (its callers read nothing else).
Native_StageFadeTimer:
    lda z:zFadeCount
    beq @out
    dec z:zFadeCount
    beq @first
    dec z:zFadeCount
    stz z:zFadeActive
    lda z:zField8E
    bit #$10
    bne @out
    bit #$08
    bne @sound
    jmp NativeMusicFull
@sound:
    lda z:zFadeSound
    jmp Native_SoundCommand
@first:
    lda #$01
    sta z:zFadeActive
    lda z:zField8E
    and #$18
    bne @out
    lda #FADE_CD_25
    jmp NativeMusicFade
@out:
    rts

; StageDoorTouched (stage_attack.s, run 6B:99EF): a door the player can go through. A hit of 1 or 2 while he is ready
; and the door not held takes him: zField8C from the door's argument, camera modes 1 and $18 reset, sub-step 3, the
; door's opening started; an argument with a high nibble stops the raster effect and, but for $F0, starts a list on
; channel 6; one with a zero high nibble and 2 to 5 fades the music (the card's cd_fade $0C). X the object, kept;
; Y as the path leaves it (its callers read X and Y).
Native_StageDoorTouched:
    lda a:StageDoorHeld
    eor #$01
    and a:PlayerDoorReady
    beq @out
    lda a:OBJ_HIT_TAKEN,x
    beq @out
    cmp #$03
    bcs @out
    lda a:OBJ_START_ARG,x
    and #$0F
    inc a
    sta z:zField8C
    lda a:CameraMode
    cmp #$01
    beq @reset
    cmp #$18
    bne @open
@reset:
    stz a:CameraMode
@open:
    lda #$03
    sta z:zSubStep
    inc a:OBJ_STATE,x
    stz a:OBJ_GATE_STEP,x
    lda #$04
    sta a:OBJ_GATE_WAIT,x
    lda a:OBJ_START_ARG,x
    and #$F0
    beq @fade
    stz z:zRasterEffect
    stz a:CameraMode
    cmp #$F0
    beq @out
    lsr a
    lsr a
    lsr a
    lsr a
    ora #$80
    phx
    ldx #$06
    jsr R_StartListChannelKind2__6A6B7071
    plx
@out:
    rts
@fade:
    lda a:OBJ_START_ARG,x
    cmp #$02
    bcc @out
    cmp #$06
    bcs @out
    lda #FADE_CD_25
    jmp NativeMusicFade

; StepScrollThenMoveOrFadeOut (025A:7DE, enemies_l8_st11.s): StepVerticalScrollTable; then, with slot 0 still and the
; byte at $3BC3 set, by OBJ_WORK_I: 0, the object OBJ_START_ARG names sped up and given slot 0's sprite (on to the
; next state when the scroll reaches $FE); 1, that object cleared and made kind $31, and the music faded (the
; card's cd_fade $0C). X the object, kept; Y as the path leaves it.
Native_StepScrollThenMoveOrFadeOut:
    jsr R_StepVerticalScrollTable__6A6B7071
    lda a:OBJ_STATE
    ora a:OBJ_SUBSTATE
    bne @out
    lda a:OBJ_VY_HI
    bne @out
    lda a:RichterColumnHit
    beq @out
    lda a:OBJ_WORK_I,x
    bne @fade
    phx
    lda a:OBJ_START_ARG,x
    tax
    lda #$10
    clc
    adc a:OBJ_VX_LO,x
    sta a:OBJ_VX_LO,x
    lda #$00
    adc a:OBJ_VX_HI,x
    sta a:OBJ_VX_HI,x
    lda #$00
    sec
    sbc a:OBJ_VX_HI,x
    sta a:ScrollStepXHi+1
    plx
    lda #$10
    sta a:OBJ_WORK_E
    lda #$02
    sta a:PlayerStartPose
    stz a:OBJ_WORK_F
    ldy a:OBJ_START_ARG,x
    lda a:OBJ_SPRITE_SET
    sta a:OBJ_SPRITE_SET,y
    lda a:OBJ_FRAME
    sta a:OBJ_FRAME,y
    lda a:OBJ_FACING_LEFT
    sta a:OBJ_FACING_LEFT,y
    stz a:OBJ_FRAME
    ldy a:ScrollXHi+1
    lda #$40
    iny
    iny
    bne @out
    jmp R_SetTimerThenNextState__6A6B7071
@out:
    rts
@fade:
    stz a:OBJ_WORK_I,x
    ldy a:OBJ_START_ARG,x
    jsr R_ClearObjectInY__6A6B7071
    lda #$31
    sta a:OBJ_KIND,y
    lda #$10
    sta a:OBJ_WORK_E
    lda #$02
    sta a:PlayerStartPose
    stz a:OBJ_WORK_F
    lda #FADE_CD_25
    jmp NativeMusicFade
