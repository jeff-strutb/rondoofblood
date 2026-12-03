; The scene overlays' shared helpers, as each overlay holds its own copy of them: asm/rondo/menu/scene_copies.s converted for
; the SA-1. Each routine is the original's, named as the overlay names it: the script-command "start a list", "empty every
; object slot", "place an object" of overlays $02, $0C, $0E and $58, and the two helpers of overlay $5A's object code.
; Conventions: snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The script pointer (zScriptPtr) is read by the routines that begin with a script byte (the commands and the placing
; of an object), which are called from the overlay's own script step: they are `@db caller`, so the data bank is the
; overlay's, where the script is. An object's position words (OBJ_X, OBJ_Y) are reached by the slot doubled.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export Scene0ECommandStartList, Scene0EClearObjects, Scene0EPlaceObject
.export Scene0CCommandStartList, Scene0CClearObjects, Scene0CPlaceObject
.export Scene02CommandStartList, Scene02ClearObjects, Scene02PlaceObject
.export Scene58ClearObjects, Scene58PlaceObject
.export Scene5ALoadPatterns, Scene5ASparkleFall
.export SceneClearScrollBlock

.segment "CODE"
.a8
.i8

; @original Scene0EClearObjects 6B:815E
; WHAT IT DOES: Empties every object slot.
; HOW: SceneClearObjects.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene0EClearObjects:
.a8
.i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts

; @original Scene0EPlaceObject 6B:8168
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ScenePlaceObject. The position words are reached by the slot doubled (pushed first, with the flags the clear left, which are
; given back) and each loaded through the script pointer as one 16-bit word; XBA gives A the last byte, then N and Z are set from it.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
; @db caller
Scene0EPlaceObject:
.a8
.i8
    CALL VecClearObject
    php
    phx
    txa
    asl a
    tax
    iny
    rep #$20
.a16
    lda (<zScriptPtr),y
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y
    sta OBJ_Y,x
    sep #$20
.a8
    iny
    xba                         ; A the last byte (Y's high byte), as the original
    plx
    plp
    ora #$00
    rts

; @original Scene0ECommandStartList 6B:80CB
; WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
; HOW: SceneCommandStartList; the original's branch to Scene0EScriptAdvance is a JUMP (the script step is the overlay's file).
; Entry: from the script step, Y 3. Exit: as the advance.
; @db caller
Scene0ECommandStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    JUMP Scene0EScriptAdvance

; @original Scene0CClearObjects 6B:8162
; WHAT IT DOES: Empties every object slot.
; HOW: SceneClearObjects.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene0CClearObjects:
.a8
.i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts

; @original Scene0CPlaceObject 6B:816C
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ScenePlaceObject. The position words are reached by the slot doubled (pushed first, with the flags the clear left, which are
; given back) and each loaded through the script pointer as one 16-bit word; XBA gives A the last byte, then N and Z are set from it.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
; @db caller
Scene0CPlaceObject:
.a8
.i8
    CALL VecClearObject
    php
    phx
    txa
    asl a
    tax
    iny
    rep #$20
.a16
    lda (<zScriptPtr),y
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y
    sta OBJ_Y,x
    sep #$20
.a8
    iny
    xba                         ; A the last byte (Y's high byte), as the original
    plx
    plp
    ora #$00
    rts

; @original Scene0CCommandStartList 6B:80CF
; WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
; HOW: SceneCommandStartList; the original's branch to Scene0CScriptAdvance is a JUMP (the script step is the overlay's file).
; Entry: from the script step, Y 3. Exit: as the advance.
; @db caller
Scene0CCommandStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    JUMP Scene0CScriptAdvance

; @original Scene02CommandStartList 6B:80C1
; WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
; HOW: SceneCommandStartList; the original's branch to Scene02ScriptAdvance is a JUMP (the script step is the overlay's file).
; Entry: from the script step, Y 3. Exit: as the advance.
; @db caller
Scene02CommandStartList:
.a8
.i8
    lda (<zScriptPtr),y
    CALL VecStartListChannel0Kind2
    JUMP Scene02ScriptAdvance

; @original Scene02ClearObjects 6B:8154
; WHAT IT DOES: Empties every object slot.
; HOW: SceneClearObjects.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene02ClearObjects:
.a8
.i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts

; @original Scene02PlaceObject 6B:815E
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ScenePlaceObject. The position words are reached by the slot doubled (pushed first, with the flags the clear left, which are
; given back) and each loaded through the script pointer as one 16-bit word; XBA gives A the last byte, then N and Z are set from it.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
; @db caller
Scene02PlaceObject:
.a8
.i8
    CALL VecClearObject
    php
    phx
    txa
    asl a
    tax
    iny
    rep #$20
.a16
    lda (<zScriptPtr),y
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y
    sta OBJ_Y,x
    sep #$20
.a8
    iny
    xba                         ; A the last byte (Y's high byte), as the original
    plx
    plp
    ora #$00
    rts

; @original Scene58ClearObjects 6B:818E
; WHAT IT DOES: Empties every object slot.
; HOW: SceneBClearObjects.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene58ClearObjects:
.a8
.i8
    ldx #$00
@at0:
    CALL VecClearObject
    inx
    cpx #$58
    bne @at0
    rts

; @original Scene58PlaceObject 6B:8198
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: SceneBPlaceObject. The position words are reached by the slot doubled (pushed first, with the flags the clear left, which are
; given back) and each loaded through the script pointer as one 16-bit word; XBA gives A the last byte, then N and Z are set from it.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
; @db caller
Scene58PlaceObject:
.a8
.i8
    CALL VecClearObject
    php
    phx
    txa
    asl a
    tax
    iny
    rep #$20
.a16
    lda (<zScriptPtr),y
    sta OBJ_X,x
    iny
    iny
    lda (<zScriptPtr),y
    sta OBJ_Y,x
    sep #$20
.a8
    iny
    xba                         ; A the last byte (Y's high byte), as the original
    plx
    plp
    ora #$00
    rts

; @original Scene5ALoadPatterns 6B:82A4
; WHAT IT DOES: Scene58LoadPatterns' code in this overlay: loads five sets of patterns into VRAM $7000 and empties
; the object.
; HOW: SceneBLoadPatterns. The five copies of 128 bytes to the video chip are hardware (Scene5ALoadPatternsHw, listed in
; hw/scene_copies.txt: the original's VecSelectVramWriteAddress, the address $7000, VecSelectVramData and the five block
; moves of the rows at $B980, $B380, $B200, $B680 and $B180); the object's clearing is the jump.
; Entry: X the object, Y as the caller set it. Exit: as ClearObject.
Scene5ALoadPatterns:
.a8
.i8
    lda #$01                    ; native: the five pattern rows as SNES cells, slots 0-4 of the scene's profile (snes/native/sprites.s SprTextRows)
    CALL SprTextRows
    JUMP VecClearObject

; @original Scene5ASparkleFall 6B:853A
; WHAT IT DOES: Scene58SparkleFall's code in this overlay: the object falls faster by $40/256 and goes once below
; the screen.
; HOW: SceneBSparkleFall. The Y velocity word is reached by the slot doubled in Y (SLOT2, the old Y kept on the stack and
; given back); the gravity add is one 16-bit add; the original's high-byte test of the Y position stays a byte test of the word's high
; byte (zero or negative keeps the object; it is no word test).
; Entry: X the object. Exit: as SceneBSparkleFall.
Scene5ASparkleFall:
.a8
.i8
    SLOT2
    rep #$20
.a16
    lda OBJ_VY,y
    clc
    adc #$0040
    sta OBJ_VY,y
    sep #$20
.a8
    YKEEP
    CALL VecApplyVelocityY
    SLOT2
    lda OBJ_Y+1,y
    YKEEP
    bmi @at0
    beq @at0
    JUMP VecClearObject
@at0:
    rts

; SceneClearScrollBlock: the original's `tai KernelZeros,ScrollXFrac,$00EE` of the scene overlays' "start a list and clear" command
; (CommandStartListAndClear of overlays $02, $0C, $0E, $58, $5A and $5C): the $EE bytes from $3E00 are zeroed. In the original they
; are the camera's scroll block (ScrollXFrac to ScrollXMaxLo, the band and the raster scroll bytes, the camera mode and the speeds);
; the port places those names in several runs (snes/game/state.map), so the same bytes are cleared run by run.
; HOW: Eight runs of STZ by X: CameraMode and the two speeds (17), the scroll words ScrollXFrac to ScrollXMaxLo (100), the raster band
; scrolls ScrollBgx and ScrollBgy and the water and offset bytes (40), ScrollBandFirst and ScrollBandFourth (18), Scroll3E66,
; CameraScreenByte, ScrollYMinHi and ScrollBandYFracStep (32), ScrollYMax (2) and CameraWavePhase.
; Entry: nothing. Exit: X $FF, A and Y kept.
SceneClearScrollBlock:
    CLEAR_ORIG_3E00_238
    rts
