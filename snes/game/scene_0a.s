; The scene overlay of scenes $0A and $0B (disc scene 11, 6B:8000 at sector 23F6): asm/rondo/menu/scene_0a.s converted for the SA-1: the begin
; (the character's script), the two objects that swing and swoop on circles, the scroll steps, the slide and the frame lists.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The two scripts of the characters (Scene0AScripts, pointers into this file's bank) are this file's data from the disc (`@disc`
; lines at the end); the script step that reads them is ending.s's, so the begin stores the pointer's bank in zScriptPtrBank.
; An object's position and speed words are reached by the slot doubled in Y (SLOT2 and YKEEP of slot.inc, Y given back) or
; by constant offsets. The disc-independent hardware names this file CALLs are in hw/scene_0a.txt.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export Scene0ABegin, Scene0AOrbit, Scene0ASwoop, Scene0ASteps, Scene0AScrollStart, Scene0AScrollRight
.export Scene0APlayListOnce, Scene0ASlideForCount, Scene0AFrameList, Scene0AStep, Scene0AFrame

.segment "CODE"
.a8
.i8

; @original Scene0ABegin 6B:800B
; WHAT IT DOES: Starts the scene of $0A and $0B: bit 1 of ProgressCharacter, the script of the character from $802D.
; HOW: ResetGameState; an ORA into ProgressCharacter; the script pointer (the character's word of Scene0AScripts, copied as one word to zScriptPtr, a pointer into
; this file's bank) with its bank stored in zScriptPtrBank, since the script step is another file's (ending.s); the frame counter
; (the word zWaitTimer3/4) set to $FFFF in one store, the sub-mode up.
; WAITS: yes, through ResetGameState (the vertical blank).
; Entry: X the doubled sub-mode and Y kept. Exit: A $FF, X 0, N and Z from the new state; Y and C from the character
; where the script is picked by it, else Y $FF and C kept.
Scene0ABegin:
.a8
.i8
    CALL VecResetGameState
    lda ProgressCharacter
    ora #$02
    sta ProgressCharacter
    lda <zCharacter
    asl a
    tay
    rep #$20
.a16
    lda Scene0AScripts,y
    sta <zScriptPtr
    sep #$20
.a8
    phb
    pla
    sta zScriptPtrBank
    rep #$20
.a16
    lda #$FFFF
    sta <zWaitTimer3            ; the frame counter, one word
    sep #$20
.a8
    inc <zGameSubMode
    rts

; @original Scene0AOrbit 6B:8234
; WHAT IT DOES: Shows an object, swings it on a growing circle from ($CE, $B1), then after pauses flies it off.
; HOW: States 0 to 3 on SetVelocityFromAngle and ApplyVelocity.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0AOrbit:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$0D
    sta OBJ_FRAME,x
    lda #$60
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    rep #$20
.a16
    lda #$5F00
    sta <zTemp00
    sep #$20
.a8
    inc OBJ_FLASH_FRAMES,x
    lda OBJ_FLASH_FRAMES,x
    CALL VecSetVelocityFromAngle
    SLOT2
    lda #$CE
    clc
    adc OBJ_VX+1,y
    sta OBJ_X,y
    lda #$B1
    clc
    adc OBJ_VY+1,y
    sta OBJ_Y,y
    YKEEP
    lda OBJ_FLASH_FRAMES,x
    bpl @at2
    lda #$08
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
@at2:
    rts
@at1:
    dec a
    bne @t829F
    dec OBJ_FLASH_FRAMES,x
    bne @at2
    lda #$08
    sta OBJ_FLASH_FRAMES,x
    SLOT2
    rep #$20
.a16
    lda #$FC00
    sta OBJ_VX,y
    lda #$0200
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    inc OBJ_STATE,x
    rts
@t829F:
    dec a
    bne @at2
    CALL VecApplyVelocity
    dec OBJ_FLASH_FRAMES,x
    bne @at2
    inc OBJ_STATE,x
    rts

; @original Scene0ASwoop 6B:82AE
; WHAT IT DOES: Shows an object and swoops it on a circle from ($90, $FF) one way, then, after a pause, back the other, until its angle count is $98.
; HOW: States 0 to 3 on SetVelocityFromAngle (its radius word in zTemp00 stored as one word); the Y place is one 16-bit add
; of $00FF and the signed speed byte sign-extended (the X place is a byte add into OBJ_X's low byte alone, as the original).
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0ASwoop:
.a8
.i8
    lda OBJ_STATE,x
    bne @t82C6
    lda #$03
    sta OBJ_SPRITE_SET,x
    lda #$12
    sta OBJ_FRAME,x
    lda #$80
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@t82C6:
    dec a
    bne @t8309
    rep #$20
.a16
    lda #$4F00
    sta <zTemp00
    sep #$20
.a8
    inc OBJ_FLASH_FRAMES,x
    lda OBJ_FLASH_FRAMES,x
    CALL VecSetVelocityFromAngle
    SLOT2
    lda #$90
    clc
    adc OBJ_VX+1,y
    sta OBJ_X,y
    lda OBJ_VY+1,y
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @pos0
    ora #$FF00
@pos0:
.a16
    clc
    adc #$00FF
    sta OBJ_Y,y
    sep #$20
.a8
    YKEEP
    lda OBJ_FLASH_FRAMES,x
    cmp #$B0
    bne @at1
    lda #$01
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
@at1:
    rts
@t8309:
    dec a
    bne @at2
    dec OBJ_FLASH_FRAMES,x
    bne @at1
    lda #$B0
    sta OBJ_FLASH_FRAMES,x
    inc OBJ_STATE,x
    rts
@at2:
    dec a
    bne @at1
    rep #$20
.a16
    lda #$4F00
    sta <zTemp00
    sep #$20
.a8
    dec OBJ_FLASH_FRAMES,x
    dec OBJ_FLASH_FRAMES,x
    dec OBJ_FLASH_FRAMES,x
    lda OBJ_FLASH_FRAMES,x
    CALL VecSetVelocityFromAngle
    SLOT2
    lda #$90
    clc
    adc OBJ_VX+1,y
    sta OBJ_X,y
    lda OBJ_VY+1,y
    rep #$20
.a16
    and #$00FF
    cmp #$0080
    bcc @pos3
    ora #$FF00
@pos3:
.a16
    clc
    adc #$00FF
    sta OBJ_Y,y
    sep #$20
.a8
    YKEEP
    lda OBJ_FLASH_FRAMES,x
    cmp #$98
    bne @at1
    inc OBJ_STATE,x
    rts

; @original Scene0ASteps 6B:835E
; WHAT IT DOES: Goes to the step its state names.
; HOW: The state doubled indexes the table; the word through zTemp00 and zTemp01.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0ASteps:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    rep #$20
.a16
    lda Scene0AJumpTableA,y
    sta <zTemp00
    sep #$20
.a8
    jmp (zTemp00)

; @original Scene0AScrollStart 6B:8376
; WHAT IT DOES: Puts the scroll's X low at $80 and goes on.
; HOW: Two stores.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0AScrollStart:
.a8
.i8
    lda #$80
    sta ScrollX
    inc OBJ_STATE,x
    rts

; @original Scene0AScrollRight 6B:837F
; WHAT IT DOES: Scrolls X right by a dot and a half a frame; on the carry out of the low byte the low byte goes to zero, the high byte up, and the object goes on.
; HOW: ADC of $80 to the fraction and 1 to the low byte; left as bytes (see below): the carry out of the low byte alone gates
; the low byte's clearing and the high byte's increment, so it is no 16-bit carry chain (the original's inc of the high byte has no
; carry on beyond it).
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0AScrollRight:
.a8
.i8
    lda #$80
    clc
    adc ScrollXFrac
    sta ScrollXFrac
    lda #$01
    adc ScrollX
    sta ScrollX
    bcc Scene0AScrollRightEnd
    stz ScrollX
    inc ScrollX+1
    inc OBJ_STATE,x
; @entry Scene0AScrollRightEnd 6B:839B
Scene0AScrollRightEnd:
.a8
.i8
    rts

; @original Scene0APlayListOnce 6B:83A6
; WHAT IT DOES: Plays the start argument's frame list once.
; HOW: ScenePlayListOnce with this overlay's lists.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0APlayListOnce:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    lda OBJ_START_ARG,x
    jsr Scene0AFrameList
    bne @at0
    lda OBJ_START_ARG,x
    bmi @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original Scene0ASlideForCount 6B:83BC
; WHAT IT DOES: As the $5C overlay's slide, with this overlay's speed tables.
; HOW: SceneSlide.
; The velocity words are reached by the slot doubled in X (pushed first, pulled back); each is made of a low and a high byte from the
; disc's separate byte tables (XBA joins them) and stored as one word.
; WAITS: no.
; Entry: X the object. Exit: as the last test or store left them.
Scene0ASlideForCount:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    ldy OBJ_START_ARG,x
    phx
    txa
    asl a
    tax
    lda Scene0ASpeedsXHi,y
    xba
    lda Scene0ASpeedsXLo,y      ; A the low byte, B the high byte: the word
    rep #$20
.a16
    sta OBJ_VX,x
    sep #$20
.a8
    lda Scene0ASpeedsYHi,y
    xba
    lda Scene0ASpeedsYLo,y
    rep #$20
.a16
    sta OBJ_VY,x
    sep #$20
.a8
    plx
@at2:
    inc OBJ_STATE,x
    rts
@at0:
    dec a
    bne @at1
    CALL VecApplyVelocity
    dec OBJ_FLASH_FRAMES,x
    beq @at2
@at1:
    rts

; @original Scene0AFrameList 6B:8400
; WHAT IT DOES: Steps an object through the frame list this overlay's table names for A.
; HOW: ObjectFrameListAt.
; WAITS: no.
; Entry: A the list, X the object. Exit: as StepObjectFrames.
Scene0AFrameList:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda Scene0AFrameLists,y
    sta <zTemp10
    sep #$20
.a8
    JUMP VecStepObjectFrames

; @original Scene0AStep 6B:8000
; WHAT IT DOES: One call of the scene's mode: the handler of the sub-mode zGameSubMode names in the table at $8007 (0 begins the scene, 1 runs a
; frame of it).
; HOW: The sub-mode doubled indexes the table of native addresses (Scene0ASteps8007); the jump is through it with X the doubled mode, as the original.
; Entry: nothing. Exit: as the handler leaves them.
Scene0AStep:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (Scene0ASteps8007,x)

; @original Scene0AFrame 6B:8031
; WHAT IT DOES: One frame of the scene: the script's frame counter up, the script's command run when it is due, every object run by its kind.
; HOW: The program's bytes from $8031 to $8227 are those of 1E61's (Scene0EFrame and the script engine): the counter and the script step are
; scene_0e.s's (the script is reached through zScriptPtr and zScriptPtrBank, which Scene0ABegin set); the objects' step is this program's own,
; since its kind table at $8226 is its own.
; Entry: nothing. Exit: as Scene0AObjectsStep.
Scene0AFrame:
.a8
.i8
    inc <zWaitTimer3
    bne :+
    inc <zWaitTimer4
:   CALL Scene0EScriptStep
    jmp Scene0AObjectsStep

; @original Scene0AObjectsStep 6B:8207
; WHAT IT DOES: Runs every object slot from 0 to $57 that has a kind through this scene's kind table.
; HOW: A loop of X, the original's.
; Entry: nothing. Exit: X $58, N and Z from the compare, A and Y as the last handler left them.
Scene0AObjectsStep:
.a8
.i8
    ldx #$00
@slot:
    lda OBJ_KIND,x
    beq @next
    jsr Scene0ADispatchKind
@next:
    inx
    cpx #$58
    bne @slot
    rts

; @original Scene0ADispatchKind 6B:8216
; WHAT IT DOES: Sends the object to the code its kind names in the table at $8226 (kind 1 first).
; HOW: The table word (a native address) to zTemp00-01 by one 16-bit load and store, the jump through it. The table's kinds 1 and 4 are 0 on the
; disc (the original would jump to $0000): they go to DispatchKindWithoutHandler, which halts.
; Entry: A the kind, X the slot. Exit: as the handler.
Scene0ADispatchKind:
.a8
.i8
    dec a
    asl a
    tay
    rep #$20
.a16
    lda Scene0AKinds,y
    sta <zTemp00
    sep #$20                    ; (Z is still the 16-bit load's: the whole word 0)
.a8
    beq @none
    jmp (zTemp00)
@none:
    JUMP DispatchKindWithoutHandler

; @disc load scene 11
; @disc code Scene0ASteps8007 6B:8007 2 pick=800B:Scene0ABegin,8031:Scene0AFrame
; @disc code Scene0AKinds 6B:8226 7 pick=83A6:Scene0APlayListOnce,83BC:Scene0ASlideForCount,835E:Scene0ASteps,8234:Scene0AOrbit,82AE:Scene0ASwoop
; @disc ptrs Scene0AScripts 6B:802D 2
; @disc code Scene0AJumpTableA 6B:8370 3 pick=8376:Scene0AScrollStart,837F:Scene0AScrollRight,839B:Scene0AScrollRightEnd
; @disc bytes Scene0ASpeedsXLo 6B:83EC 5
; @disc bytes Scene0ASpeedsXHi 6B:83F1 5
; @disc bytes Scene0ASpeedsYLo 6B:83F6 5
; @disc bytes Scene0ASpeedsYHi 6B:83FB 5
; @disc ptrs Scene0AFrameLists 6B:840F 10
; @disc bytes Scene0AFrameListData 6B:8423 78
; @disc bytes Scene0AScript0 6B:8471 331
; @disc bytes Scene0AScript1 6B:85BE 311
