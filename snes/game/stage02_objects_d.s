; Stage 2's (the overlay of sectors 051B-051F) object handlers: asm/rondo/object/stage02_objects_d.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md.
; The overlay's tables are read from the disc as `@disc` tables local to this file (the image after the stage's load);
; handler words of dispatch tables are the routines' names, the frame lists the routines hand to StepObjectFrames in
; zTemp10-11 are the lists' own labels (a native address in this bank; StepObjectFrames reads them through the caller's
; data bank). The words of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY) are reached through a doubled slot register put
; round the instructions that touch them (SLOT2*/YKEEP/XKEEP: A, X, Y and every flag come back as they were).

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export FallingRubble051B, RisingPuff051B, LoadPictureByStartArg051B
.export FadeOutWhenDoorHit051B, EndAfterScripts051B, StepListByStartArg051B
.export FlickerColoursThenDrawWater051B, DrawWaterTiles051B, LoadAndRecordFlipped051B
.export CloseScrollOnce051B, MarkOtherWhenFlag051B, StartScriptWhenOtherAdvances051B
.export RaftOnWater051B, SwingAndDrift051B, CarryTouchingPlayer051B
.export SinkAndThrowOnTouch051B, StartPiece4CBeside051B, SetKindAndPlaceOfY051B
.export BreakRaftIntoSix051B, DebrisFall051B, FallAndClearBelow051B

.segment "CODE"
.a8
.i8

; @disc load stage 2
; @disc ptrs FallingRubble051BLists 71:C38C 2
; @disc ptrs StepListByStartArg051BLists 71:C4A1 3
; @disc bytes FlickerColoursThenDrawWater051BScripts 71:C4B6 16
; @disc bytes StartScriptWhenOtherAdvances051BScripts 6B:9C1A 6
; @disc bytes SinkAndThrowOnTouch051BBob 71:C7E6 16
; @disc bytes List_C3F4 71:C3F4 25
; @disc bytes List_C64B 71:C64B 35
; @disc bytes List_C393 71:C393 47
; @disc bytes List_C390 71:C390 3
; @disc bytes List_C4A7 71:C4A7 5
; @disc bytes List_C4AC 71:C4AC 5
; @disc bytes List_C4B1 71:C4B1 5

; Mine: the slot's doubled register without losing A (SLOT2K, SLOT2XK, SLOT2YK) or with A lost (SLOT2XF, SLOT2YF); the
; flags are kept by all of them. SLOT2F and YKEEP (slot.inc) are the same for Y := 2 * X; XKEEP puts X back.
.macro SLOT2K
    phy
    php
    pha
    txa
    asl a
    tay
    pla
    plp
.endmacro
.macro SLOT2XK
    phx
    php
    pha
    txa
    asl a
    tax
    pla
    plp
.endmacro
.macro SLOT2YK
    phx
    php
    pha
    tya
    asl a
    tax
    pla
    plp
.endmacro

; @original FallingRubble051B 71:C302
; WHAT IT DOES: State 0 loads the record and turns the speed by the player's side. State 1 waits out its count (then becomes kind
; $9B), steps its list on odd counts, falls and lands (state on, attribute $10, Y down by it) or rises away at frame
; $62 up. Later states count out, starting a kind $50 object every eighth count.
; HOW: Branches by state. 16-bit runs (rep #$20 / sep #$20): OBJ_VY, zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallingRubble051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne FallingRubble051B_at1
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    beq FallingRubble051B_at0
    CALL VecNegateVelocityX
FallingRubble051B_at0:
    rts
FallingRubble051B_at1:
    dec a
    beq @far3
    jmp FallingRubble051B_at6
@far3:
    dec OBJ_PIECE_NEXT,x
    bne FallingRubble051B_at4
    lda #$9B
    sta OBJ_KIND,x
    stz OBJ_STATE,x
FallingRubble051B_at2:
    rts
FallingRubble051B_at3:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FF00
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocityY
FallingRubble051B_at4:
    lda OBJ_PIECE_NEXT,x
    lsr a
    bcc FallingRubble051B_at2
    lda OBJ_START_ARG,x
    asl a
    tay
    rep #$20
    .a16
    lda FallingRubble051BLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq FallingRubble051B_at5
    lda OBJ_FRAME,x
    cmp #$62
    bcs FallingRubble051B_at3
    CALL VecApplyGravityUnlimited
    lda #$04
    CALL VecStopOnLanding
    bcc FallingRubble051B_at2
    inc OBJ_STATE,x
    lda #$10
    sta OBJ_SPRITE_ATTR,x
    clc
    SLOT2K
    adc OBJ_Y,y
    sta OBJ_Y,y
    YKEEP
    rts
FallingRubble051B_at5:
    JUMP VecClearObject
FallingRubble051B_at6:
    dec OBJ_PIECE_NEXT,x
    beq FallingRubble051B_at5
    lda OBJ_PIECE_NEXT,x
    and #$07
    beq @far2
    jmp FallingRubble051B_at2
@far2:
    CALL VecFindFreeSlotFrom30
    bcs @far1
    jmp FallingRubble051B_at2
@far1:
    lda #$50
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    rts

; @original RisingPuff051B 71:C3C2
; WHAT IT DOES: State 0 loads the record with sound $13 and a rise of -3; after that moves up and steps the list at $C3F4,
; clearing the object at its end.
; HOW: Branches by state. 16-bit runs (rep #$20 / sep #$20): OBJ_VY, zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RisingPuff051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne RisingPuff051B_at0
    CALL VecLoadObjectRecord
    lda #$13
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FD00
    sta OBJ_VY,y
    sep #$20
    .a8
    rts
RisingPuff051B_at0:
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(List_C3F4)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne RisingPuff051B_at1
    JUMP VecClearObject
RisingPuff051B_at1:
    rts

; @original LoadPictureByStartArg051B 71:C40D
; WHAT IT DOES: State 0 loads the record, takes the frame from OBJ_START_ARG and sprite set 6.
; HOW: Stores.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadPictureByStartArg051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne LoadPictureByStartArg051B_at0
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
LoadPictureByStartArg051B_at0:
    rts

; @original FadeOutWhenDoorHit051B 71:C421
; WHAT IT DOES: State 0 loads the record. With the door ready and not held, a hit count of 1 or 2 sets zField8C to $80 plus
; OBJ_START_ARG and sub-step 3, and fades the CD out.
; HOW: cd_fade $0C by a tail jump.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FadeOutWhenDoorHit051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne FadeOutWhenDoorHit051B_at0
    JUMP VecLoadObjectRecord
FadeOutWhenDoorHit051B_at0:
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq FadeOutWhenDoorHit051B_at1
    lda OBJ_HIT_TAKEN,x
    beq FadeOutWhenDoorHit051B_at1
    cmp #$03
    bcs FadeOutWhenDoorHit051B_at1
    lda #$80
    ora OBJ_START_ARG,x
    sta <zField8C
    lda #$03
    sta <zSubStep
    lda #$0C
    JUMP BiosCdFade
FadeOutWhenDoorHit051B_at1:
    rts

; @original EndAfterScripts051B 71:C44D
; WHAT IT DOES: State 0 loads the record. State 1 waits for script slot 5's script to be $80, then starts the fade. From then on
; keeps the wave counter at 0 and the player's piece count 4, pose 2 and swoop count 0, and once script slot 5 is
; empty sets zField8C $80 and sub-step 3.
; HOW: Branches by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
EndAfterScripts051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne EndAfterScripts051B_at1
    CALL VecLoadObjectRecord
EndAfterScripts051B_at0:
    rts
EndAfterScripts051B_at1:
    dec a
    bne EndAfterScripts051B_at2
    lda ScriptSlotScript+5
    cmp #$80
    bne EndAfterScripts051B_at0
    lda #$01
    sta <zFadeActive
    inc OBJ_STATE,x
EndAfterScripts051B_at2:
    stz <zWaveCounter
    lda #$04
    sta OBJ_PIECE_PLACE
    lda #$02
    sta PlayerStartPose
    stz OBJ_SWOOP_SPEED_LO
    lda ScriptSlotScript+5
    bne EndAfterScripts051B_at0
    lda #$80
    sta <zField8C
    lda #$03
    sta <zSubStep
    rts

; @original StepListByStartArg051B 71:C484
; WHAT IT DOES: State 0 loads the record with sprite set 6; then steps the list the table at $C4A1 names for OBJ_START_ARG.
; HOW: A tail jump to StepObjectFrames. 16-bit runs (rep #$20 / sep #$20): zTemp10.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StepListByStartArg051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StepListByStartArg051B_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
StepListByStartArg051B_at0:
    ldy OBJ_START_ARG,x
    rep #$20
    .a16
    lda StepListByStartArg051BLists,y
    sta <zTemp10
    sep #$20
    .a8
    JUMP VecStepObjectFrames

; @original FlickerColoursThenDrawWater051B 71:C4C6
; WHAT IT DOES: Starts two scripts in slots 8 and 9 by the wave counter, then in state 0 loads the record and keeps the camera's
; place ($C4E8), else draws the water ($C4F5).
; HOW: StartScriptSlotKind4 twice with a number from the table at $C4B6.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler). In state 0 it runs on into
; CopyScrollToTimer.
FlickerColoursThenDrawWater051B:
    .a8
    .i8
    phx
    lda <zWaveCounter
    lsr a
    and #$0F
    tax
    lda FlickerColoursThenDrawWater051BScripts,x
    ora #$80
    pha
    ldx #$08
    CALL VecStartScriptSlotKind4
    pla
    inc a
    ldx #$09
    CALL VecStartScriptSlotKind4
    plx
    lda OBJ_STATE,x
    bne DrawWaterTiles051B
    CALL VecLoadObjectRecord

; @original DrawWaterTiles051B 71:C4F5
; WHAT IT DOES: Picks a wave place from the camera's movement and draws the water's tiles into VRAM from the bank $14 above the
; RAM base: eight and two of the moving rows ($C56B), then five merged rows ($C58F).
; HOW: MPR4 changed around the three loops; zTemp08-09 the source.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DrawWaterTiles051B:
    .a8
    .i8
    lda ScrollStepX+12
    eor ScrollStepX+13
    beq DrawWaterTiles051B_at0
    CALL VecNextRandom
    and #$03
    clc
    adc OBJ_PIECE_NEXT,x
    bra DrawWaterTiles051B_at1
DrawWaterTiles051B_at0:
    lda OBJ_PIECE_NEXT,x
DrawWaterTiles051B_at1:
    lsr a
    and #$0F
    eor #$0F
    sta <zTemp00
    CALL CopyScrollToTimer
    ; The original maps the bank $14 above zRamBaseBank at MPR4 round the three loops (TMA, TAM, and back) so that
    ; zTemp08-09 reach the water's tiles: bank mapping, not converted (hw/stage02_objects_d.txt).
    ldy #$00
DrawWaterTiles051B_at2:
    tya
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    lda <zTemp00
    adc #$80
    sta <zTemp09
    CALL CopyEightWordsToVram051B
    iny
    cpy #$08
    bne DrawWaterTiles051B_at2
DrawWaterTiles051B_at3:
    tya
    and #$07
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    lda <zTemp00
    adc #$80
    sta <zTemp09
    CALL CopyEightWordsToVram051B
    iny
    cpy #$0A
    bne DrawWaterTiles051B_at3
    ldy #$00
DrawWaterTiles051B_at4:
    lda <zTemp00
    and #$03
    asl a
    asl a
    asl a
    asl a
    asl a
    sta <zTemp08
    lda #$00
    adc #$90
    sta <zTemp09
    CALL MergeEightWordsToVram051B
    iny
    cpy #$05
    bne DrawWaterTiles051B_at4
    rts

; (not converted) CopyEightWordsToVram051B 71:C56B: copies eight words of tiles to the water's rows in video memory; hardware only, listed in hw/stage02_objects_d.txt;
; its callers here leave CALL CopyEightWordsToVram051B.

; (not converted) MergeEightWordsToVram051B 71:C58F: merges eight words of tiles over the water's rows in video memory; hardware only, listed in hw/stage02_objects_d.txt;
; its callers here leave CALL MergeEightWordsToVram051B.

; @original LoadAndRecordFlipped051B 71:C5C8
; WHAT IT DOES: Loads the record, sets the player's sprite flip byte to $C0 and records the event.
; HOW: The calls in turn.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
LoadAndRecordFlipped051B:
    .a8
    .i8
    CALL VecLoadObjectRecord
    lda #$C0
    sta OBJ_SPRITE_FLIP
    JUMP VecRecordObjectEvent

; @original CloseScrollOnce051B 71:C5D3
; WHAT IT DOES: Once zField8F has a bit of OBJ_START_ARG: limits the camera (X minimum 1 for bit 3, else maximum 3), sets
; zField8E bit 7 and records the event.
; HOW: Done once, kept in OBJ_PIECE_NEXT.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
CloseScrollOnce051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne CloseScrollOnce051B_at0
    CALL VecLoadObjectRecord
CloseScrollOnce051B_at0:
    lda OBJ_PIECE_NEXT,x
    bne CloseScrollOnce051B_at3
    lda <zField8F
    and OBJ_START_ARG,x
    beq CloseScrollOnce051B_at3
    cmp #$08
    bne CloseScrollOnce051B_at1
    lda #$01
    sta ScrollXMinHi
    bra CloseScrollOnce051B_at2
CloseScrollOnce051B_at1:
    lda #$03
    sta ScrollXMaxHi
CloseScrollOnce051B_at2:
    inc OBJ_PIECE_NEXT,x
    SMB_KEEP 7, <zField8E
    CALL VecRecordObjectEvent
CloseScrollOnce051B_at3:
    rts

; @original MarkOtherWhenFlag051B 71:C600
; WHAT IT DOES: Once zField8F bit 3 is set, puts 8 into the low digit of the OBJ_START_ARG of the object OBJ_START_ARG names.
; HOW: Done once, kept in OBJ_PIECE_NEXT.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
MarkOtherWhenFlag051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne MarkOtherWhenFlag051B_at0
    CALL VecLoadObjectRecord
MarkOtherWhenFlag051B_at0:
    lda OBJ_PIECE_NEXT,x
    bne MarkOtherWhenFlag051B_at1
    lda <zField8F
    and #$08
    beq MarkOtherWhenFlag051B_at1
    ldy OBJ_START_ARG,x
    lda OBJ_START_ARG,y
    and #$F0
    ora #$08
    sta OBJ_START_ARG,y
    inc OBJ_PIECE_NEXT,x
MarkOtherWhenFlag051B_at1:
    rts

; @original StartScriptWhenOtherAdvances051B 71:C624
; WHAT IT DOES: Once the object OBJ_START_ARG names is past state 1: starts in slot 8 the script the table at $9C1A holds for
; twice zField82 + 1 plus the character, and records the event.
; HOW: StartScriptSlotKind1.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
StartScriptWhenOtherAdvances051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne StartScriptWhenOtherAdvances051B_at0
    JUMP VecLoadObjectRecord
StartScriptWhenOtherAdvances051B_at0:
    ldy OBJ_START_ARG,x
    lda OBJ_STATE,y
    cmp #$02
    bcc StartScriptWhenOtherAdvances051B_at1
    phx
    lda <zField82
    inc a
    asl a
    adc <zCharacter
    tax
    lda StartScriptWhenOtherAdvances051BScripts,x
    ldx #$08
    CALL VecStartScriptSlotKind1
    plx
    JUMP VecRecordObjectEvent
StartScriptWhenOtherAdvances051B_at1:
    rts

; @original RaftOnWater051B 71:C66E
; WHAT IT DOES: A floating platform. State 0 loads the record as sprite set 6 frame 1 and keeps its map X. After: steps the list
; once started; at four in OBJ_KNOCK_FORWARD breaks up ($C7CF); else swings ($C6DE), moves sideways unless holding
; the player while the screen scrolls, checks for the player ($C736) and sinks on a new touch ($C781).
; HOW: The calls in turn; OBJ_WORK_K marks a touch that began this frame. 16-bit runs (rep #$20 / sep #$20): OBJ_X, zTemp10, ScrollStepX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
RaftOnWater051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne RaftOnWater051B_at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$01
    sta OBJ_FRAME,x
    txa
    asl a
    tay
    lda ScrollXHiScreen
    xba
    lda ScrollX                 ; A the screen byte over the scroll's low byte
    rep #$20
    .a16
    clc
    adc OBJ_X,y
    sep #$20
    .a8
    sta OBJ_SWOOP_SPEED_HI,x    ; the sum's low byte
    xba
    sta OBJ_SWOOP_SPEED_LO,x    ; its high byte
    rts
RaftOnWater051B_at0:
    lda OBJ_ANIM_STEP,x
    beq RaftOnWater051B_at1
    rep #$20
    .a16
    lda #.loword(List_C64B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
RaftOnWater051B_at1:
    lda OBJ_KNOCK_FORWARD,x
    cmp #$04
    bcc RaftOnWater051B_at2
    jmp BreakRaftIntoSix051B
RaftOnWater051B_at2:
    jsr SwingAndDrift051B
    lda OBJ_LOOP_FLAGS,x
    and #$01
    beq RaftOnWater051B_at3
    rep #$20
    .a16
    lda ScrollStepX             ; the first scroll step word: zero test (Z)
    sep #$20
    .a8
    bne RaftOnWater051B_at4
RaftOnWater051B_at3:
    CALL VecApplyVelocityX
RaftOnWater051B_at4:
    stz OBJ_WORK_K,x
    lda OBJ_RAIN_COUNT,x
    sta OBJ_WORK_L,x
    jsr CarryTouchingPlayer051B
    lda OBJ_WORK_L,x
    eor OBJ_RAIN_COUNT,x
    and OBJ_RAIN_COUNT,x
    sta OBJ_WORK_K,x
    jsr SinkAndThrowOnTouch051B
    rts

; @original SwingAndDrift051B 71:C6DE
; WHAT IT DOES: X speed from the cosine of a 16-bit angle (OBJ_PIECE_PLACE:PIECE_NEXT) times $B0; every full turn corrects X by
; how far it has drifted from the kept map X.
; HOW: ScaleByCosine; the angle steps by $0180.
; Entry: X the object. Exit: X kept; RaftOnWater051B reads no register after it.
SwingAndDrift051B:
    .a8
    .i8
    rep #$20
    .a16
    lda #$00B0
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_PIECE_PLACE,x
    CALL VecScaleByCosine
    txa
    asl a
    tay
    rep #$20
    .a16
    lda <SpriteFlipMask         ; the product's middle and high bytes (adjacent): OBJ_VX in one load
    sta OBJ_VX,y
    sep #$20
    .a8
    lda OBJ_PIECE_NEXT,x
    clc
    adc #$80
    sta OBJ_PIECE_NEXT,x
    lda OBJ_PIECE_PLACE,x
    adc #$01
    sta OBJ_PIECE_PLACE,x
    bcc SwingAndDrift051B_at0
    stz OBJ_PIECE_NEXT,x
    stz OBJ_PIECE_PLACE,x
    stz OBJ_X_FRAC,x
    lda ScrollX
    clc
    SLOT2K
    adc OBJ_X,y
    sec
    sbc OBJ_SWOOP_SPEED_HI,x
    sta <zTemp00
    lda ScrollXHiScreen
    adc OBJ_X+1,y
    sbc OBJ_SWOOP_SPEED_LO,x
    sta <zTemp01
    lda <zTemp00
    eor #$FF
    inc a
    sta OBJ_VX+1,y
    YKEEP
    SLOT2XK
    stz OBJ_VX,x
    XKEEP
SwingAndDrift051B_at0:
    rts

; @original CarryTouchingPlayer051B 71:C736
; WHAT IT DOES: With the player touching (box $20 by $10): marks it in OBJ_RAIN_COUNT (and OBJ_WORK_L on a column hit) and, the
; player standing still, pushes them by the object's X speed (zPlayerPush bit 4) and sets loop flag bit 0; else
; clears that bit.
; HOW: ContactWithPlayer. 16-bit runs (rep #$20 / sep #$20): OBJ_VX.
; Entry: X the object. Exit: X kept; RaftOnWater051B reads no register after it.
CarryTouchingPlayer051B:
    .a8
    .i8
    stz OBJ_RAIN_COUNT,x
    lda #$20
    sta <zTemp08
    lda #$10
    sta <zTemp09
    CALL ContactWithPlayer
    bcc CarryTouchingPlayer051B_at1
    lda RichterColumnHit
    ora RichterColumnHit+1
    ora RichterColumnHit+2
    beq CarryTouchingPlayer051B_at0
    lda #$01
    sta OBJ_WORK_L,x
CarryTouchingPlayer051B_at0:
    lda #$01
    sta OBJ_RAIN_COUNT,x
    rep #$20
    .a16
    lda OBJ_VX                  ; the player's X speed: zero test (Z)
    sep #$20
    .a8
    bne CarryTouchingPlayer051B_at1
    SMB_KEEP 4, <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VX,y
    sta <zPushXLo               ; zPushXLo-zPushXHi, adjacent
    sep #$20
    .a8
    lda OBJ_LOOP_FLAGS,x
    ora #$01
    sta OBJ_LOOP_FLAGS,x
    rts
CarryTouchingPlayer051B_at1:
    lda OBJ_LOOP_FLAGS,x
    and #$FE
    sta OBJ_LOOP_FLAGS,x
    rts

; @original SinkAndThrowOnTouch051B 71:C781
; WHAT IT DOES: On a new touch, starts a bob (OBJ_WORK_J) and, a free slot found, starts a piece ($C7B7), counting up to four in
; OBJ_KNOCK_FORWARD; while bobbing, takes Y from the table at $C7E6.
; HOW: A 15-frame bob.
; Entry: X the object. Exit: X kept; RaftOnWater051B reads no register after it.
SinkAndThrowOnTouch051B:
    .a8
    .i8
    lda OBJ_WORK_J,x
    bne SinkAndThrowOnTouch051B_at2
    lda OBJ_WORK_K,x
    beq SinkAndThrowOnTouch051B_at1
    inc OBJ_WORK_J,x
    lda #$01
    sta OBJ_ANIM_STEP,x
    inc OBJ_KNOCK_FORWARD,x
    CALL VecFindFreeSlotFrom30
    bcc SinkAndThrowOnTouch051B_at0
    jmp StartPiece4CBeside051B
SinkAndThrowOnTouch051B_at0:
    dec OBJ_KNOCK_FORWARD,x
SinkAndThrowOnTouch051B_at1:
    rts
SinkAndThrowOnTouch051B_at2:
    ldy OBJ_WORK_J,x
    cpy #$10
    beq SinkAndThrowOnTouch051B_at3
    lda SinkAndThrowOnTouch051BBob,y
    SLOT2K
    sta OBJ_Y,y
    YKEEP
    inc OBJ_WORK_J,x
    rts
SinkAndThrowOnTouch051B_at3:
    stz OBJ_WORK_J,x
    rts

; @original StartPiece4CBeside051B 71:C7B7
; WHAT IT DOES: Kind $4C into $C7B9.
; HOW: One load, then on.
; Entry: X the object, Y the free slot. Exit: as SetKindAndPlaceOfY051B, which it runs on into with A $4C.
StartPiece4CBeside051B:
    .a8
    .i8
    lda #$4C

; @original SetKindAndPlaceOfY051B 71:C7B9
; WHAT IT DOES: Gives slot Y the kind in A and this object's Y low and X.
; HOW: Four stores. 16-bit runs (rep #$20 / sep #$20): OBJ_X.
; Entry: A the kind, X the object, Y the other slot. Exit: X and Y kept; its callers read no other register.
SetKindAndPlaceOfY051B:
    .a8
    .i8
    sta OBJ_KIND,y
    SLOT2F
    lda OBJ_Y,y
    YKEEP
    SLOT2YK
    sta OBJ_Y,x
    XKEEP
    phx
    phy
    txa
    asl a
    tax
    tya
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,x                 ; this object's X word to slot Y
    sta OBJ_X,y
    sep #$20
    .a8
    ply
    plx
    rts

; @original BreakRaftIntoSix051B 71:C7CF
; WHAT IT DOES: Clears slots $10-$15 and starts a kind $4D piece in each at this place, sound $19, and clears this object.
; HOW: ClearObjectInY and SetKindAndPlaceOfY051B per slot.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
BreakRaftIntoSix051B:
    .a8
    .i8
    ldy #$10
BreakRaftIntoSix051B_at0:
    CALL VecClearObjectInY
    lda #$4D
    jsr SetKindAndPlaceOfY051B
    iny
    cpy #$16
    bne BreakRaftIntoSix051B_at0
    lda #$19
    CALL VecSoundCommand
    CALL VecClearObject
    rts

; @original DebrisFall051B 71:C7F6
; WHAT IT DOES: State 0 loads the record as sprite set 6 frame $37; else falls ($C809).
; HOW: A branch by state.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
DebrisFall051B:
    .a8
    .i8
    lda OBJ_STATE,x
    bne FallAndClearBelow051B
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$37
    sta OBJ_FRAME,x
    rts

; @original FallAndClearBelow051B 71:C809
; WHAT IT DOES: Falls by $28 a frame and clears the object on Y screen 1.
; HOW: A 16-bit add to the Y speed, then ApplyVelocityY and ApplyVelocityX.
; Entry: X the object. Exit: X kept; no caller reads more (it ends an object's handler).
FallAndClearBelow051B:
    .a8
    .i8
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    clc
    adc #$0028
    sta OBJ_VY,y
    sep #$20
    .a8
    CALL VecApplyVelocityY
    CALL VecApplyVelocityX
    SLOT2F
    lda OBJ_Y+1,y
    YKEEP
    cmp #$01
    bne FallAndClearBelow051B_at0
    JUMP VecClearObject
FallAndClearBelow051B_at0:
    rts
