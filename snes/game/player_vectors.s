; The player program's vectors at $A000-$A027 (6D:A000): the original loads Richter's or Maria's player overlay into bank $6D at load time,
; so the same addresses reach the routines of whichever character plays. The port has both sets in the ROM and these dispatch routines
; choose by the game's own state, zCharacter (0 Richter, else Maria), the key the loader uses to pick the overlay. A, X, Y and the flags are
; passed on as the vectors take them (A is saved across the test).

.p816
.include "state.inc"
.include "huc.inc"

.export PlayerProgramFrame, PlayerProgramStart, PlayerOvlMoved, PlayerProgramObjects, PlayerProgramDeathLeap, PlayerProgramDeathObjects, PlayerProgramAnimationSound, PlayerProgramClearObjects, PlayerProgramSetAnimation, PlayerProgramAnimationTick, PlayerProgramApplyVelocity, PlayerOvlWall, PlayerOvlFloor, PlayerProgramMoveAndPush

.segment "CODE"
.a8
.i8

; @original PlayerProgramFrame 6D:A000
; WHAT IT DOES: The player program's vector at $A000: Richter's RichterVecFrame when zCharacter is 0, else Maria's MariaVecFrame.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramFrame:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecFrame
@maria:
    pla
    JUMP MariaVecFrame

; @original PlayerProgramStart 6D:A003
; WHAT IT DOES: The player program's vector at $A003: Richter's RichterVecStart when zCharacter is 0, else Maria's MariaVecStart.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramStart:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecStart
@maria:
    pla
    JUMP MariaVecStart

; @original PlayerOvlMoved 6D:A006
; WHAT IT DOES: The player program's vector at $A006: Richter's RichterVecApplyMove when zCharacter is 0, else Maria's MariaVecApplyMove.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerOvlMoved:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecApplyMove
@maria:
    pla
    JUMP MariaVecApplyMove

; @original PlayerProgramObjects 6D:A009
; WHAT IT DOES: The player program's vector at $A009: Richter's RichterVecC3A7 when zCharacter is 0, else Maria's MariaVecRunObjects.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramObjects:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecC3A7
@maria:
    pla
    JUMP MariaVecRunObjects

; @original PlayerProgramDeathLeap 6D:A00C
; WHAT IT DOES: The player program's vector at $A00C: Richter's RichterVecC023 when zCharacter is 0, else Maria's MariaVecDeathLeap.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramDeathLeap:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecC023
@maria:
    pla
    JUMP MariaVecDeathLeap

; @original PlayerProgramDeathObjects 6D:A00F
; WHAT IT DOES: The player program's vector at $A00F: Richter's RichterVecC076 when zCharacter is 0, else Maria's MariaVecDeathObjects.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramDeathObjects:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecC076
@maria:
    pla
    JUMP MariaVecDeathObjects

; @original PlayerProgramAnimationSound 6D:A012
; WHAT IT DOES: The player program's vector at $A012: Richter's RichterVecAnimationSound when zCharacter is 0, else Maria's MariaVecAnimationSound.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramAnimationSound:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecAnimationSound
@maria:
    pla
    JUMP MariaVecAnimationSound

; @original PlayerProgramClearObjects 6D:A015
; WHAT IT DOES: The player program's vector at $A015: Richter's RichterVecCE1D when zCharacter is 0, else Maria's MariaVecClearObjectsBut.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramClearObjects:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecCE1D
@maria:
    pla
    JUMP MariaVecClearObjectsBut

; @original PlayerProgramSetAnimation 6D:A018
; WHAT IT DOES: The player program's vector at $A018: Richter's RichterVecSetAnimation when zCharacter is 0, else Maria's MariaVecSetAnimation.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramSetAnimation:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecSetAnimation
@maria:
    pla
    JUMP MariaVecSetAnimation

; @original PlayerProgramAnimationTick 6D:A01B
; WHAT IT DOES: The player program's vector at $A01B: Richter's RichterVecAnimationTick when zCharacter is 0, else Maria's MariaVecAnimationTick.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramAnimationTick:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecAnimationTick
@maria:
    pla
    JUMP MariaVecAnimationTick

; @original PlayerProgramApplyVelocity 6D:A01E
; WHAT IT DOES: The player program's vector at $A01E: Richter's RichterVecApplyVelocity when zCharacter is 0, else Maria's MariaVecObjectApplyVelocity.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramApplyVelocity:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecApplyVelocity
@maria:
    pla
    JUMP MariaVecObjectApplyVelocity

; @original PlayerOvlWall 6D:A021
; WHAT IT DOES: The player program's vector at $A021: Richter's RichterVecWall when zCharacter is 0, else Maria's MariaVecWall.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerOvlWall:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecWall
@maria:
    pla
    JUMP MariaVecWall

; @original PlayerOvlFloor 6D:A024
; WHAT IT DOES: The player program's vector at $A024: Richter's RichterVecFloor when zCharacter is 0, else Maria's MariaVecFloor.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerOvlFloor:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterVecFloor
@maria:
    pla
    JUMP MariaVecFloor

; @original PlayerProgramMoveAndPush 6D:A027
; WHAT IT DOES: The player program's vector at $A027: Richter's RichterApplyMoveAndPushGoTo when zCharacter is 0, else Maria's MariaVecApplyMoveAndPush.
; HOW: A saved across the test, then a jump to the character's routine (CALL and return: the routines are other files').
; Entry, exit: as the character's routine.
PlayerProgramMoveAndPush:
.a8
.i8
    pha
    lda <zCharacter
    bne @maria
    pla
    JUMP RichterApplyMoveAndPushGoTo
@maria:
    pla
    JUMP MariaVecApplyMoveAndPush
