; @routine 1E61:0CB Scene0ECommandStartList
; @run 6B:80CB
; WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
; HOW: SceneCommandStartList.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene0ECommandStartList:
    lda (zScriptPtr),y
    jsr VecStartListChannel0Kind2
    bra Scene0EScriptAdvance

; @routine 1E61:15E Scene0EClearObjects
; @run 6B:815E
; WHAT IT DOES: Empties every object slot.
; HOW: SceneClearObjects.
; WAITS: no.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene0EClearObjects:
    clx
Scene0EClearObjects_at0:
    jsr VecClearObject
    inx
    cpx #$58
    bne Scene0EClearObjects_at0
    rts

; @routine 1E61:168 Scene0EPlaceObject
; @run 6B:8168
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ScenePlaceObject.
; WAITS: no.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
Scene0EPlaceObject:
    jsr VecClearObject
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_HI,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_HI,x
    rts

; @routine 20BC:0CF Scene0CCommandStartList
; @run 6B:80CF
; WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
; HOW: SceneCommandStartList.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene0CCommandStartList:
    lda (zScriptPtr),y
    jsr VecStartListChannel0Kind2
    bra Scene0CScriptAdvance

; @routine 20BC:162 Scene0CClearObjects
; @run 6B:8162
; WHAT IT DOES: Empties every object slot.
; HOW: SceneClearObjects.
; WAITS: no.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene0CClearObjects:
    clx
Scene0CClearObjects_at0:
    jsr VecClearObject
    inx
    cpx #$58
    bne Scene0CClearObjects_at0
    rts

; @routine 20BC:16C Scene0CPlaceObject
; @run 6B:816C
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ScenePlaceObject.
; WAITS: no.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
Scene0CPlaceObject:
    jsr VecClearObject
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_HI,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_HI,x
    rts

; @routine 224B:0C1 Scene02CommandStartList
; @run 6B:80C1
; WHAT IT DOES: Starts on list channel 0 the list the script names and steps past the command.
; HOW: SceneCommandStartList.
; WAITS: no.
; Entry: from the script step, Y 3. Exit: as the advance.
Scene02CommandStartList:
    lda (zScriptPtr),y
    jsr VecStartListChannel0Kind2
    bra Scene02ScriptAdvance

; @routine 224B:154 Scene02ClearObjects
; @run 6B:8154
; WHAT IT DOES: Empties every object slot.
; HOW: SceneClearObjects.
; WAITS: no.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene02ClearObjects:
    clx
Scene02ClearObjects_at0:
    jsr VecClearObject
    inx
    cpx #$58
    bne Scene02ClearObjects_at0
    rts

; @routine 224B:15E Scene02PlaceObject
; @run 6B:815E
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: ScenePlaceObject.
; WAITS: no.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
Scene02PlaceObject:
    jsr VecClearObject
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_HI,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_HI,x
    rts

; @routine 267B:18E Scene58ClearObjects
; @run 6B:818E
; WHAT IT DOES: Empties every object slot.
; HOW: SceneBClearObjects.
; WAITS: no.
; Entry: nothing. Exit: X $58, Z and C set, N clear.
Scene58ClearObjects:
    clx
Scene58ClearObjects_at0:
    jsr VecClearObject
    inx
    cpx #$58
    bne Scene58ClearObjects_at0
    rts

; @routine 267B:198 Scene58PlaceObject
; @run 6B:8198
; WHAT IT DOES: Empties an object and gives it the place four script bytes name.
; HOW: SceneBPlaceObject.
; WAITS: no.
; Entry: X the object, Y the byte before the four. Exit: A the last byte, Y plus 4, N and Z from A; X and C kept.
Scene58PlaceObject:
    jsr VecClearObject
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_X_HI,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_LO,x
    iny
    lda (zScriptPtr),y
    sta a:OBJ_Y_HI,x
    rts

; @routine 2703:2A4 Scene5ALoadPatterns
; @run 6B:82A4
; WHAT IT DOES: Scene58LoadPatterns' code in this overlay: loads five sets of patterns into VRAM $7000 and empties
; the object.
; HOW: SceneBLoadPatterns.
; WAITS: no.
; Entry: X the object, Y as the caller set it. Exit: as ClearObject.
Scene5APatternRow0 = $B980 ; a pattern row in the bank mapped at $A000
Scene5APatternRow1 = $B380 ; a pattern row in the bank mapped at $A000
Scene5APatternRow2 = $B200 ; a pattern row in the bank mapped at $A000
Scene5APatternRow3 = $B680 ; a pattern row in the bank mapped at $A000
Scene5APatternRow4 = $B180 ; a pattern row in the bank mapped at $A000
Scene5ALoadPatterns:
    jsr VecSelectVramWriteAddress
    st1 #$00
    st2 #$70
    jsr VecSelectVramData
    tia Scene5APatternRow0,VDC_DATA_LO,$0080
    tia Scene5APatternRow1,VDC_DATA_LO,$0080
    tia Scene5APatternRow2,VDC_DATA_LO,$0080
    tia Scene5APatternRow3,VDC_DATA_LO,$0080
    tia Scene5APatternRow4,VDC_DATA_LO,$0080
    jmp VecClearObject

; @routine 2703:53A Scene5ASparkleFall
; @run 6B:853A
; WHAT IT DOES: Scene58SparkleFall's code in this overlay: the object falls faster by $40/256 and goes once below
; the screen.
; HOW: SceneBSparkleFall.
; WAITS: no.
; Entry: X the object. Exit: as SceneBSparkleFall.
Scene5ASparkleFall:
    lda #$40
    clc
    adc a:OBJ_VY_LO,x
    sta a:OBJ_VY_LO,x
    cla
    adc a:OBJ_VY_HI,x
    sta a:OBJ_VY_HI,x
    jsr VecApplyVelocityY
    lda a:OBJ_Y_HI,x
    bmi Scene5ASparkleFall_at0
    beq Scene5ASparkleFall_at0
    jmp VecClearObject
Scene5ASparkleFall_at0:
    rts
