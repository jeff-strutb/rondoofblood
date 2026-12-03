; asm/rondo/system/stage_state_start.s converted for the SA-1: the state a stage starts in. Conventions: snes/game/player_input.s's head;
; snes/game/huc.inc.

.p816
.include "state.inc"
.include "huc.inc"

.export EnterStageState

.segment "CODE"
.a8
.i8

; @original EnterStageState 6B:882B
; WHAT IT DOES: The state a stage starts in: the section (zField86) becomes the one the stage loads
; (zField83), two stage bytes are cleared, bit 2 of zField8E is cleared and, when the stage number
; is negative, the System Card routine is called until it answers zero and bit 3 of zField8E is set.
; Then, with the game running, the mode is counted done; otherwise the raster effect is cleared, the
; display delay set to 2 and the game sub mode cleared.
; HOW: A loop of the card call (BiosCdPause, hardware, left as a CALL); the rest is stores. A and the flags are
; dead where the original's RMB and SMB are, so TRB and TSB.
; Entry: nothing. Exit: A the last value loaded, X the card's last answer when it was called.
EnterStageState:
.a8
.i8
    lda <zField86
    sta <zField83
    stz <zField8A
    stz <zField8F
    lda #$04
    trb <zField8E
    lda <zStage
    bpl EnterStageState_at0
EnterStageState_at1:
    CALL BiosCdPause
    tax
    bne EnterStageState_at1
    lda #$08
    tsb <zField8E
EnterStageState_at0:
    lda <zGameRunning
    beq EnterStageState_at2
    inc <zModeDone
    rts
EnterStageState_at2:
    stz <zRasterEffect
    lda #$02
    sta <zDisplayDelay
    stz <zGameSubMode
    rts
