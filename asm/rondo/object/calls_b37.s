; @routine 0E0B:286 NearStateElseCount0E0B
; @run 70:B286
; @stop B29F
; WHAT IT DOES: Walks; within 88 dots along X state 5, else the count towards state 6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
NearStateElseCount0E0B:
    jsr WalkByStateTurning0E0B
    lda a:OBJ_FACING_LEFT,x
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$58
    bcc NearStateElseCount0E0B_at0
    jmp CountDownThenState6
NearStateElseCount0E0B_at0:
    lda #$05
    sta a:OBJ_STATE,x
    rts

; @routine 0E0B:36F FarStateElseCount0E0B
; @run 70:B36F
; @stop B389
; WHAT IT DOES: Walks; at 120 or more dots along X state 4, else the count towards state 6.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
FarStateElseCount0E0B:
    jsr WalkByStateTurning0E0B
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_E,x
    jsr VecDistanceXToPlayer
    cmp #$78
    bcs FarStateElseCount0E0B_at0
    bra CountDownThenState6
FarStateElseCount0E0B_at0:
    lda #$04
    sta a:OBJ_STATE,x
    rts

; @routine 0E0C:6D8 SpawnThenClearUnless23_0E0C
; @run 70:BED8
; @stop BEE6
; WHAT IT DOES: Spawns with its sound; cleared unless slot $10 is kind $23.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnThenClearUnless23_0E0C:
    jsr SpawnWithSoundAtRandom0E0C
    lda a:OBJ_KIND+16
    cmp #$23
    beq SpawnThenClearUnless23_0E0C_at0
    jmp VecClearObject
SpawnThenClearUnless23_0E0C_at0:
    rts

; @routine 0EBB:533 PushBySpeed0EBB
; @run 70:B533
; @stop B540
; WHAT IT DOES: The player's push from the object's X speed, then bit 0 of its loop flags.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
PushBySpeed0EBB:
    lda a:OBJ_VX_LO,x
    sta z:zPushXLo
    lda a:OBJ_VX_HI,x
    sta z:zPushXHi
    jmp LoopFlagBit00EBC_183

; @routine 0EBC:0DE PushOnWhenHit0EBC
; @run 70:B8DE
; @stop B8FE
; WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared and bit 4 set), else the push zeroed.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
PushOnWhenHit0EBC:
    tst #$01,z:zPlayerPush
    bne PushOnWhenHit0EBC_at0
    lda #$20
    sta z:zTemp08
    lda #$16
    sta z:zTemp09
    jsr ContactWithPlayer
    bcc PushOnWhenHit0EBC_at1
    lda z:zPlayerPush
    ora #$10
    and #$F9
    sta z:zPlayerPush
    sec
    rts
PushOnWhenHit0EBC_at1:
    stz z:zPlayerPush
PushOnWhenHit0EBC_at0:
    clc
    rts

; @routine 0EBC:58A PushOffWhenHit0EBC
; @run 70:BD8A
; @stop BDA8
; WHAT IT DOES: Unless bit 0 of zPlayerPush: the test at $AA35 with $20 by $16; carry set when it hits (bits 1 and 2 cleared), else the push zeroed.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
PushOffWhenHit0EBC:
    tst #$01,z:zPlayerPush
    bne PushOffWhenHit0EBC_at0
    lda #$20
    sta z:zTemp08
    lda #$16
    sta z:zTemp09
    jsr ContactWithPlayer
    bcc PushOffWhenHit0EBC_at1
    lda z:zPlayerPush
    and #$F9
    sta z:zPlayerPush
    sec
    rts
PushOffWhenHit0EBC_at1:
    stz z:zPlayerPush
PushOffWhenHit0EBC_at0:
    clc
    rts

; @routine 0EBF:462 AnimateThenBecome9C_0EBF
; @run 71:D462
; @stop D472
; WHAT IT DOES: Faces the player and animates; at the list's end becomes kind $9C.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
AnimateThenBecome9C_0EBF:
    ldy #$08
    jsr FaceAndAnimate0EBF
    bne AnimateThenBecome9C_0EBF_at0
    lda #$9C
    sta a:OBJ_KIND,x
    stz a:OBJ_STATE,x
AnimateThenBecome9C_0EBF_at0:
    rts

; @routine 0ECB:403 OnToD6BA0ECB
; @run 74:D403
; @stop D406
; WHAT IT DOES: A jump on to the code at $D6BA.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
OnToD6BA0ECBTarget = $D6BA ; a routine of this overlay
OnToD6BA0ECB:
    jmp OnToD6BA0ECBTarget

; @routine 101C:07C ListByRowThenBox101C
; @run 70:B87C
; @stop B88F
; WHAT IT DOES: Plays the frame list at row Y of the table after it and sets the hit box by frame, keeping the list's flags.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListByRowThenBox101CLists = $B88F ; frame lists
ListByRowThenBox101C:
    lda a:ListByRowThenBox101CLists,y
    sta z:zTemp10
    lda a:ListByRowThenBox101CLists+1,y
    sta z:zTemp11
    jsr VecStepObjectFrames
    php
    jsr HitBoxByFrameRow101B
    plp
    rts

; @routine 101C:4C6 ListSpawnOrFrame101C
; @run 70:BCC6
; @stop BCE1
; WHAT IT DOES: Plays the list at $BCE1: at its end frame $74 and state 1; on a step with carry, SpawnAtStep101C with 3 and 1.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSpawnOrFrame101C:
    lda #$E1
    sta z:zTemp10
    lda #$BC
    sta z:zTemp11
    jsr VecStepObjectFrames
    beq ListSpawnOrEnd101C+$18
    bcc ListSpawnOrFrame101C_at0
    lda #$03
    sta z:zTemp00
    lda #$01
    sta z:zTemp01
    jsr SpawnAtStep101C
ListSpawnOrFrame101C_at0:
    rts

; @routine 101C:670 LoadThenTakeBit7_101C
; @run 70:BE70
; @stop BE86
; WHAT IT DOES: Loads; bit 7 of the start argument moves into OBJ_WORK_L; slot $1A faces left.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenTakeBit7_101C:
    jsr LoadThenSet101C_307
    asl a:OBJ_START_ARG,x
    rol a:OBJ_WORK_L,x
    lsr a:OBJ_START_ARG,x
    cpx #$1A
    bne LoadThenTakeBit7_101C_at0
    lda #$01
    sta a:OBJ_FACING_LEFT,x
LoadThenTakeBit7_101C_at0:
    rts

; @routine 101C:6A8 SubstateUnlessEvent101C
; @run 70:BEA8
; @stop BEC0
; WHAT IT DOES: Substate on; with start argument $18 only once event $2A is recorded.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
SubstateUnlessEvent101C:
    ldy a:OBJ_START_ARG,x
    cpy #$18
    bne SubstateUnlessEvent101C_at0
    lda a:OBJ_START_ARG,x
    lda #$2A
    jsr VecBitOfIndex
    and a:EventFlags,y
    beq SubstateUnlessEvent101C_at1
SubstateUnlessEvent101C_at0:
    inc a:OBJ_SUBSTATE,x
SubstateUnlessEvent101C_at1:
    rts

; @routine 117B:3AA ScriptByScroll117B
; @run 70:B3AA
; @stop B3C0
; WHAT IT DOES: Once loaded, starts list channel 4 with a list by the scroll's low bits, every frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ScriptByScroll117B:
    lda a:OBJ_STATE,x
    bne ScriptByScroll117B_at0
    jmp VecLoadObjectRecord
ScriptByScroll117B_at0:
    lda a:ScrollXLo
    lsr a
    and #$07
    phx
    ldx #$04
    jsr VecStartListChannelKind3
    plx
    rts

; @routine 117E:36D ListCheckThenRush117E
; @run 71:CB6D
; @stop CB8B
; WHAT IT DOES: State 4 from 120 dots; list 1 and the state choice, then goes on into the end of GuardThenRush117E.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListCheckThenRush117E:
    jsr VecDistanceXToPlayer
    cmp #$78
    bcc ListCheckThenRush117E_at0
    lda #$04
    sta a:OBJ_STATE,x
ListCheckThenRush117E_at0:
    lda #$01
    jsr ListByAThenCheck117E
    lda a:OBJ_FACING_LEFT,x
    eor #$01
    sta a:OBJ_WORK_H,x
    jsr ChooseState117E
    bra GuardThenRush117E+$1A

; @routine 12CF:597 StockUpWithSound12CF
; @run 6B:9597
; @stop 95AA
; WHAT IT DOES: One more of the stock (decimal, held at 99), and sound $52.
; HOW: The calls in turn.
; WAITS: no.
; Entry: Exit: as the last call, compare or load left them.
StockUpWithSound12CF:
    sed
    lda z:zStock
    clc
    adc #$01
    bcc StockUpWithSound12CF_at0
    lda #$99
StockUpWithSound12CF_at0:
    sta z:zStock
    cld
    lda #$52
    jsr VecSoundCommand
    rts

; @routine 12DC:5C8 BobSpawnWhileList12DC
; @run 70:BDC8
; @stop BDE4
; WHAT IT DOES: Steers and spawns while the list at $BDE4 plays; at its end state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BobSpawnWhileList12DC:
    jsr SteerAndBob12DC
    jsr SpawnThreeAtStep12DC
    lda #$E4
    sta z:zTemp10
    lda #$BD
    sta z:zTemp11
    jsr VecStepObjectFrames
    bne SpitWhileList12DC+$3A
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
    rts

; @routine 12DC:6E5 BobFallThenState2_12DC
; @run 70:BEE5
; @stop BEF6
; WHAT IT DOES: Steers and falls; on the floor state 2.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
BobFallThenState2_12DC:
    jsr SteerAndBob12DC
    jsr FallToFloorA4_12DC
    bcc BobFallThenState2_12DC_at0
    lda #$02
    sta a:OBJ_STATE,x
    stz a:OBJ_SUBSTATE,x
BobFallThenState2_12DC_at0:
    rts

; @routine 12DC:7E3 DissolveThenClear12DC
; @run 70:BFE3
; @stop BFEF
; WHAT IT DOES: A dissolve step; after OBJ_WORK_L of them the object is cleared.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
DissolveThenClear12DC:
    jsr DissolveStepWorkO12DC
    dec a:OBJ_WORK_L,x
    bne DissolveThenClear12DC_at0
    jsr VecClearObject
DissolveThenClear12DC_at0:
    rts

; @routine 161E:5A9 VramWriteByArg161E
; @run 71:CDA9
; @stop CDAE
; WHAT IT DOES: The VRAM write address, then the end of VramReadByArg161E.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
VramWriteByArg161E:
    jsr VecSelectVramWriteAddress
    bra VramReadByArg161E+3

; @routine 161E:5AE VramReadByArg161E
; @run 71:CDAE
; @stop CDC5
; WHAT IT DOES: Sets the VDC read address (low byte by the start argument and zTemp08, high byte 4) and selects the data port.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
VramReadByArg161E:
    jsr VecSelectVramReadAddress
    lda #$05
    sec
    sbc a:OBJ_START_ARG,x
    and #$0F
    asl a
    asl a
    ora z:zTemp08
    sta a:VDC_DATA_LO
    st2 #$04
    jmp VecSelectVramData

; @routine 161F:203 ScriptByScroll161F
; @run 71:D203
; @stop D21E
; WHAT IT DOES: Once loaded, starts list channel 4 with a list by the scroll's low bits, every frame.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ScriptByScroll161F:
    lda a:OBJ_STATE,x
    bne ScriptByScroll161F_at0
    jmp VecLoadObjectRecord
ScriptByScroll161F_at0:
    lda a:ScrollXLo
    lsr a
    lsr a
    lsr a
    and #$0F
    clc
    adc #$03
    phx
    ldx #$04
    jsr VecStartListChannelKind3
    plx
    rts

; @routine 16CC:22F ListThenRiseFaster16CC
; @run 70:BA2F
; @stop BA3C
; WHAT IT DOES: Plays the list at $B901, then goes on into the end of ListRiseFasterThenClear16CC.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenRiseFaster16CC:
    lda #$01
    sta z:zTemp10
    lda #$B9
    sta z:zTemp11
    jsr VecStepObjectFrames
    bra ListRiseFasterThenClear16CC+$0B

; @routine 18DD:158 LoadThenClearBuffer18DD
; @run 71:C158
; @stop C165
; WHAT IT DOES: Loads the record and zeroes the 112 bytes at $3F90.
; HOW: The calls in turn.
; WAITS: no.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenClearBuffer18DDBuffer = $3F90 ; 112 bytes zeroed
LoadThenClearBuffer18DD:
    jsr VecLoadObjectRecord
    ldy #$6F
    cla
LoadThenClearBuffer18DD_at0:
    sta a:LoadThenClearBuffer18DDBuffer,y
    dey
    bpl LoadThenClearBuffer18DD_at0
    rts
