; @routine 07D8:58B StreamSetField92
; @run 6F:BD8B
; WHAT IT DOES: Stage 4's stream call: sets zField92 to 1 (the flag the shards and the boss test).
; HOW: One store.
; WAITS: no.
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
StreamSetField92:
    lda #$01
    sta z:zField92
    rts

; @routine 0AAC:7F8 StreamSelectRasterStage1
; @run 74:DFF8
; WHAT IT DOES: Stage 6's stream call: sets the stage value the raster effect tests (zRasterStage) to 1, as stage 5's
; SelectRasterStage1 does.
; HOW: One store.
; WAITS: no.
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
StreamSelectRasterStage1:
    lda #$01
    sta z:zRasterStage
    rts

; @routine 0BF8:29F StreamPlayerHitTestOn
; @run 6F:BA9F
; WHAT IT DOES: Stage 7's stream call: turns the player's hit test on (OBJ_HITBOX_ON of slot 0 to 1).
; HOW: One store.
; WAITS: no.
; Entry: nothing. Exit: A 1, N and Z clear; X, Y, C and V kept.
StreamPlayerHitTestOn:
    lda #$01
    sta a:OBJ_HITBOX_ON
    rts

; @routine 1018:4DC StreamFadeMusic
; @run 6F:BCDC
; WHAT IT DOES: Stage 10's stream call: fades the music (sound command $FE).
; HOW: A load and a tail jump into SoundCommand.
; WAITS: no.
; Entry: X and Y kept for the sound. Exit: as SoundCommand, after A $FE.
StreamFadeMusic:
    lda #$FE
    jmp VecSoundCommand

; @routine 1618:438 StreamNudgeSlot41
; @run 6F:BC38
; WHAT IT DOES: Stage $0E's stream call: when Maria plays (zCharacter not 0), moves slot $41 eight pixels right
; (its X low byte only).
; HOW: A test of zCharacter, an add of 8 to OBJ_X_LO of slot $41.
; WAITS: no.
; Entry: nothing. Exit: Richter, A 0, Z set, N clear; Maria, A the new byte, N, Z, C and V from the add. X, Y kept.
StreamNudgeSlot41:
    lda z:zCharacter
    beq StreamNudgeSlot41_at0
    lda a:OBJ_X_LO+$41
    clc
    adc #$08
    sta a:OBJ_X_LO+$41
StreamNudgeSlot41_at0:
    rts
