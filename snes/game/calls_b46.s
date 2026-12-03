; asm/rondo/object/calls_b46.s converted for the SA-1: object routines of the stage overlays (see each routine's header).
; Conventions: snes/game/CONVENTIONS.md; macros: huc.inc, slot.inc, batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"
.include "batch1.inc"

.export StruckDoor0EBB, RouteAfterDoor0EBB, LoadWithStage4Setup0EBB, RunBell0EBB, RideBell0EBB, CarryPlayerY0EBB
.export BounceUp0EBB, UnpushThenMoveX0EBB, StopPush0EBB, RollTowardEnd0EBB, PushBackAtEnd0EBB, BellEndBelow0EBB
.export BellEndAfter0EBB, SlopeStep0EBB, FollowSlope0EBB, NextPlankOnScreen0EBB, NextPlankByScroll0EBB, PathSetUp0EBB
.export AboveAll0EBB, PlankHeight0EBB, HalveAbove0EBB, RideRaft0EBC, NudgeByWave0EBC, SwingRaft0EBC
.export StartBellAbove0EBC, HangByRope0EBC, BellRiseTo0EBC, SwingingBell0EBC, DropOrNudge0EBC, BellDownTo0EBC
.export StartChainAfter0EBC, PlaceByOffsets0EBC, ChainWait0EBC, ChainFall0EBC, ChainSwing0EBC, ChainEnd0EBC

.segment "CODE"
.a8
.i8

; @original StruckDoor0EBB 70:B172
; WHAT IT DOES: A struck door, when not held and the player is ready: the route in zField8C, sub-step 3.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
StruckDoor0EBB:
.a8
.i8
    lda StageDoorHeld
    eor #$01
    and PlayerDoorReady
    beq @at0
    lda OBJ_HIT_TAKEN,x
    beq @at0
    cmp #$03
    bcs @at0
    lda OBJ_START_ARG,x
    and #$0F
    inc a
    sta <zField8C
    lda #$03
    sta <zSubStep
    inc OBJ_STATE,x
    stz OBJ_WORK_E,x
    lda #$04
    sta OBJ_WORK_D,x
@at0:
    rts

; @original RouteAfterDoor0EBB 70:B1C6
; WHAT IT DOES: Once the route is not set: counts, and for a character with bit 2 of ProgressCharacter takes the other route.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
RouteAfterDoor0EBB:
.a8
.i8
    lda <zField8C
    bmi @at0
    inc OBJ_STATE,x
    lda #$04
    sta OBJ_WORK_D,x
    lda ProgressCharacter
    and #$04
    beq @at1
    lda OBJ_START_ARG,x
    and #$0F
    ora #$A0
    sta OBJ_START_ARG,x
@at1:
    lda OBJ_START_ARG,x
    inc a
    sta <zField8C
@at0:
    rts

; @original LoadWithStage4Setup0EBB 70:B3A2
; WHAT IT DOES: Runs $9277 as in stage 4's number, loads; without bit 1 of $D5 cleared, else drops with the player facing by bit 0.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
LoadWithStage4Setup0EBB:
.a8
.i8
    phx
    lda <zField82
    pha
    lda #$04
    sta <zField82
    CALL ExpandStageListsO
    pla
    sta <zField82
    plx
    CALL VecLoadObjectRecord
    lda <zRaftRider
    and #$02
    bne @at0
    JUMP VecClearObject
@at0:
    lda <zRaftRider
    and #$01
    sta OBJ_FACING_LEFT
    txa
    asl a
    tay
    lda #$03
    sta OBJ_VY+1,y
    sta OBJ_VY+1
    rts

; @original RunBell0EBB 70:B3FC
; WHAT IT DOES: While on screen: barrels, the rope list, the push, the ride, the roll, the planks and the slope.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object, Y (it reaches the debris sound). Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EBB_B42C 70:B42C 7
RunBell0EBB:
.a8
.i8
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    beq @at0
    lda OBJ_Y,y
    cmp #$40
    bcs @at1
@at0:
    CALL ThrowBarrels0EBC
    rep #$20
    .a16
    lda #.loword(List_0EBB_B42C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL PushOnWhenHit0EBC
    rol OBJ_WORK_D,x
    jsr RideBell0EBB
    CALL LoopFlagBit00EBC_18C
    jsr RollTowardEnd0EBB
    jsr NextPlankByScroll0EBB
    jsr FollowSlope0EBB
@at1:
    rts

; @original RideBell0EBB 70:B433
; WHAT IT DOES: On the planks: nudges or bounces; falling, lands with debris on the rope's height.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP.
; Entry: X object, Y (it reaches the debris sound). Exit: no caller reads a register after it.
RideBell0EBB:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda ScrollYHiScreen
    cmp ScrollYMax+1
    beq @at1
    lda OBJ_WORK_I,x
    cmp #$13
    beq @at1
    lda OBJ_WORK_K,x
    beq @at2
    jmp BounceUp0EBB
@at2:
    jsr NudgeByWave0EBC
@at1:
    rts
@at0:
    lda #$04
    sta OBJ_FRAME,x
    CALL VecApplyVelocityY
    CALL VecApplyGravity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at3
    lda #$9A
    sta <zTemp00
    lda OBJ_X,y
    sec
    sbc #$70
    sta <zTemp01
    lda OBJ_X+1,y
    sec
    sbc #$00
    sta <zTemp02
    rep #$20
    .a16
    lsr <zTemp01
    sep #$20
    .a8
    clc
    adc <zTemp00
    sta <zTemp01
    lda #$00
    adc <zTemp02
    beq :+
    JUMP DebrisBelow0EBB
:
    lda OBJ_Y,y
    cmp <zTemp01
    bcc :+
    JUMP DebrisBelow0EBB
:
@at3:
    jsr CarryPlayerY0EBB
    rts

; @original CarryPlayerY0EBB 70:B4B9
; WHAT IT DOES: While bit 0 of OBJ_WORK_D, moves the player down with the object.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
CarryPlayerY0EBB:
.a8
.i8
    TST_KEEP $01, {OBJ_WORK_D,x}
    beq @at0
    txa
    asl a
    tay
    lda OBJ_VY,y
    clc
    adc OBJ_Y_FRAC
    sta OBJ_Y_FRAC
    lda OBJ_VY+1,y
    adc OBJ_Y+0
    sta OBJ_Y+0
@at0:
    rts

; @original BounceUp0EBB 70:B4D3
; WHAT IT DOES: Substate 1 with Y speed -3.
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; Entry: X object. Exit: no caller reads a register after it.
BounceUp0EBB:
.a8
.i8
    lda #$01
    sta OBJ_SUBSTATE,x
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda #$FD00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    rts

; @original UnpushThenMoveX0EBB 70:B4E3
; WHAT IT DOES: Clears the player's pushes and moves along X.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
UnpushThenMoveX0EBB:
.a8
.i8
    rep #$20
    .a16
    stz <zPushXLo
    stz <zPushYLo
    sep #$20
    .a8
    JUMP VecApplyVelocityX

; @original StopPush0EBB 70:B4EE
; WHAT IT DOES: Stops the object and the push; bit 4 of zPlayerPush off.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
StopPush0EBB:
.a8
.i8
    RMB_KEEP 4, <zPlayerPush
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    stz <zPushXLo
    sep #$20
    .a8
    rts

; @original RollTowardEnd0EBB 70:B4FB
; WHAT IT DOES: Rolls on with the player's push; stops at the end.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
RollTowardEnd0EBB:
.a8
.i8
    lda ScrollXHiScreen
    cmp ScrollXMaxHi
    beq StopPush0EBB
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0400
    sta OBJ_VX,y
    sep #$20
    .a8
    jsr BellEndAfter0EBB
    bcc :+
    jmp UnpushThenMoveX0EBB
:
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$70
    bcs PushBackAtEnd0EBB
    rep #$20
    .a16
    lda #$00E0
    sta OBJ_VX,y
    lda OBJ_VX
    sep #$20
    .a8
    beq @at0
    JUMP RollOnBeyond0EBB
@at0:
    SMB_KEEP 4, <zPlayerPush
    CALL VecApplyVelocityX
    JUMP PushBySpeed0EBB            ; falls on into the next routine of the overlay

; @original PushBackAtEnd0EBB 70:B540
; WHAT IT DOES: Pushes with the object's speed but never past the level's end.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
PushBackAtEnd0EBB:
.a8
.i8
    RMB_KEEP 4, <zPlayerPush
    CALL PushBySpeed0EBB
    lda <zPushXLo
    clc
    adc ScrollXFrac
    xba
    lda <zPushXHi
    adc ScrollX
    xba
    rep #$20
    .a16
    sta <zTemp00
    sep #$20
    .a8
    lda #$00
    adc ScrollXHiScreen
    cmp ScrollXMaxHi
    bne @at0
    CLA_KEEP
    sec
    sbc ScrollXFrac
    xba
    lda #$00
    sbc ScrollX
    xba
    rep #$20
    .a16
    sta <zPushXLo
    sep #$20
    .a8
@at0:
    rts

; @original BellEndBelow0EBB 70:B56A
; WHAT IT DOES: Carry set where the bell may end, unless it or the object two slots before is busy.
; HOW: The calls in turn.
; Entry: X object. Exit: C at the end.
BellEndBelow0EBB:
.a8
.i8
    lda OBJ_SUBSTATE,x
    ora OBJ_SUBSTATE-2,x
    bne BellEndAfter0EBB_at0
    bra BellEndAfter0EBB_at8

; @original BellEndAfter0EBB 70:B574
; WHAT IT DOES: Carry set when the screen is at the bell's end (scroll under $10, in sub-mode 4 or the player at Y 1), unless it or the object two after is busy.
; HOW: The calls in turn.
; Entry: X object. Exit: C at the end.
BellEndAfter0EBB:
.a8
.i8
    lda OBJ_SUBSTATE,x
    ora OBJ_SUBSTATE+2,x
    bne BellEndAfter0EBB_at0
BellEndAfter0EBB_at8:
    lda ScrollX
    cmp #$10
    bcs BellEndAfter0EBB_at0
    lda <zGameSubMode
    cmp #$04
    beq BellEndAfter0EBB_at1
    lda OBJ_Y+0
    dec a
    beq BellEndAfter0EBB_at1
    lda OBJ_Y+1
    bne BellEndAfter0EBB_at1
BellEndAfter0EBB_at0:
    clc
    rts
BellEndAfter0EBB_at1:
    sec
    rts

; @original SlopeStep0EBB 70:B598
; WHAT IT DOES: Moves the object down the plank's slope with no push.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes SlopeStep0EBBSlopes 70:B61B 40 at=PlankHeight0EBBSlopes:1
SlopeStep0EBB:
.a8
.i8
    lda OBJ_WORK_I,x
    asl a
    tay
    lda SlopeStep0EBBSlopes,y
    clc
    adc OBJ_Y_FRAC,x
    sta OBJ_Y_FRAC,x
    lda SlopeStep0EBBSlopes+1,y
    xba
    phx
    php
    txa
    asl a
    tax
    plp
    xba
    rep #$20
    .a16
    and #$00FF
    adc OBJ_Y,x
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    rep #$20
    .a16
    stz <zPushXLo
    stz <zPushYLo
    sep #$20
    .a8
    rts

; @original FollowSlope0EBB 70:B5C0
; WHAT IT DOES: Pushes the screen down the plank's slope, never past its end; at the last plank the object falls.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
FollowSlope0EBB:
.a8
.i8
    TST_KEEP $04, <zPlayerPush
    bne @at0
    lda ScrollYHiScreen
    cmp ScrollYMax+1
    beq @at1
    lda OBJ_WORK_I,x
    cmp #$13
    beq @at1
    jsr BellEndAfter0EBB
    bcc :+
    jmp SlopeStep0EBB
:
    lda OBJ_WORK_I,x
    asl a
    tay
    rep #$20
    .a16
    lda SlopeStep0EBBSlopes,y
    sta <zPushYLo
    sep #$20
    .a8
    lda <zPushYLo
    clc
    adc ScrollYFrac
    xba
    lda <zPushYHi
    adc ScrollY
    xba
    rep #$20
    .a16
    sta <zTemp00
    sep #$20
    .a8
    lda #$00
    adc ScrollYHiScreen
    cmp ScrollYMax+1
    bne @at0
    CLA_KEEP
    sec
    sbc ScrollYFrac
    xba
    lda #$00
    sbc ScrollY
    xba
    rep #$20
    .a16
    sta <zPushYLo
    sep #$20
    .a8
@at0:
    rts
@at1:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0380
    sta OBJ_VY,y
    sep #$20
    .a8
    JUMP VecApplyVelocityY

; @original NextPlankOnScreen0EBB 70:B643
; WHAT IT DOES: Steps to the next plank by the object's level place.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
NextPlankOnScreen0EBB:
.a8
.i8
    lda OBJ_WORK_I,x
    bne @at0
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$70
    bcc @at1
    inc OBJ_WORK_I,x
@at1:
    rts
@at0:
    lda OBJ_WORK_I,x
    cmp #$13
    beq @at1
    lda OBJ_SUBSTATE,x
    bne @at2
    CALL SpawnScattered0EBB
@at2:
    jsr PathSetUp0EBB
    txa
    asl a
    tay
    lda OBJ_X,y
    sec
    sbc #$70
    clc
    adc ScrollX
    sta <zTemp00
    lda ScrollXHiScreen
    adc #$00
    sta <zTemp01
    lda OBJ_WORK_I,x
    asl a
    tay
    lda PlankHeight0EBBPath+1,y
    cmp <zTemp01
    bne NextPlankByScroll0EBB_at1
    lda <zTemp00
    cmp PlankHeight0EBBPath,y
    bcc @at1
    inc OBJ_WORK_I,x
    rts

; @original NextPlankByScroll0EBB 70:B68F
; WHAT IT DOES: Steps to the next plank as the scroll passes the path's places.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes NextPlankByScroll0EBBPath 70:B6CF 40 at=PlankHeight0EBBPath:0
NextPlankByScroll0EBB:
.a8
.i8
    jsr BellEndAfter0EBB
    bcs NextPlankOnScreen0EBB
    lda OBJ_WORK_I,x
    bne NextPlankByScroll0EBB_at0
    txa
    asl a
    tay
    lda OBJ_X,y
    cmp #$70
    bcc NextPlankByScroll0EBB_at1
    inc OBJ_WORK_I,x
NextPlankByScroll0EBB_at1:
    rts
NextPlankByScroll0EBB_at0:
    lda OBJ_WORK_I,x
    cmp #$13
    beq NextPlankByScroll0EBB_at1
    lda OBJ_SUBSTATE,x
    bne NextPlankByScroll0EBB_at2
    CALL SpawnScattered0EBB
NextPlankByScroll0EBB_at2:
    jsr PathSetUp0EBB
    lda OBJ_WORK_I,x
    asl a
    tay
    lda NextPlankByScroll0EBBPath+1,y
    cmp ScrollXHiScreen
    bne NextPlankByScroll0EBB_at1
    lda ScrollX
    cmp NextPlankByScroll0EBBPath,y
    bcc NextPlankByScroll0EBB_at1
    inc OBJ_WORK_I,x
    rts

; @original PathSetUp0EBB 70:B6F7
; WHAT IT DOES: At screen 13 loops the path back to screen 3, twice; after that sets $3DBD-$3DBE.
; HOW: The calls in turn.
; Entry: X object. Exit: no caller reads a register after it.
PathSetUp0EBB:
.a8
.i8
    lda OBJ_WORK_J,x
    cmp #$02
    bcs @at0
    lda ScrollXHiScreen
    cmp #$0D
    bne @at1
    lda #$03
    sta ScrollXHiScreen
    lda #$03
    sta ScrollYHiScreen
    rep #$20
    .a16
    lda #$BB9E
    sta LevelStreamLo
    sep #$20
    .a8
    inc OBJ_WORK_J,x
@at1:
    rts
@at0:
    rep #$20
    .a16
    lda #$2423
    sta PathLoopWordA0EBB
    sep #$20
    .a8
    rts

; @original AboveAll0EBB 70:B783
; WHAT IT DOES: zTemp11 $FF.
; HOW: The calls in turn.
; Entry: nothing. Exit: no caller reads a register after it.
AboveAll0EBB:
.a8
.i8
    lda #$FF
    sta <zTemp11
    rts

; @original PlankHeight0EBB 70:B788
; WHAT IT DOES: The height in zTemp10-zTemp11 of the bell rope under A's place, by slot $11's plank and the level's path.
; HOW: The calls in turn.
; PORT: the words of the slot in Y through the Y* macros (X borrowed).
; Entry: A the offset. Exit: no caller reads a register after it.
PlankHeight0EBB:
.a8
.i8
    sta <zTemp10
    ldy #$11
    clc
    adc ScrollX
    sta <zTemp00
    lda #$FF
    adc ScrollXHiScreen
    sta <zTemp01
    rep #$20
    .a16
    lda OBJ_X+$22               ; slot $11's X (Y is $11)
    sec
    sbc #$0070
    sta <zTemp08
    clc
    adc <zTemp00
    sta <zTemp00
    sep #$20
    .a8
    lda ScrollXHiScreen
    cmp #$03
    bne @at0
    lda ScrollX
    cmp #$80
    bcc AboveAll0EBB
@at0:
    lda OBJ_WORK_I,y
    dec a
    asl a
    tay
    rep #$20
    .a16
    lda <zTemp00
    cmp PlankHeight0EBBPath,y
    sep #$20
    .a8
    bcs HalveAbove0EBB
@at1:
    rep #$20
    .a16
    lda PlankHeight0EBBPath,y
    sec
    sbc <zTemp00
    lsr a
    sta <zTemp02
    sep #$20
    .a8
    jsr HalveAbove0EBB
    lda PlankHeight0EBBSlopes,y
    cmp #$04
    beq @at2
    rep #$20
    .a16
    lda <zTemp10
    sec
    sbc <zTemp02
    sta <zTemp10
    sep #$20
    .a8
    rts
@at2:
    rep #$20
    .a16
    lda <zTemp10
    clc
    adc <zTemp02
    sta <zTemp10
    sep #$20
    .a8
    rts

; @original HalveAbove0EBB 70:B811
; WHAT IT DOES: zTemp11 $FF; unless the step after entry Y is 4, halves the word with a 1 above.
; HOW: The calls in turn.
; Entry: Y the path index. Exit: Y 2 on.
HalveAbove0EBB:
.a8
.i8
    lda #$FF
    sta <zTemp11
    iny
    iny
    lda PlankHeight0EBBSlopes,y
    cmp #$04
    beq @at0
    sec
    rep #$20
    .a16
    ror <zTemp10
    sep #$20
    .a8
@at0:
    rts

; @original RideRaft0EBC 70:B86D
; WHAT IT DOES: A platform drifting right that carries the player; notes in $D5 whether he rides.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object, Y (it reaches the resident fall). Exit: no caller reads a register after it.
RideRaft0EBC:
.a8
.i8
    CALL CountWord_FG_0EBC
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0100
    sta OBJ_VX,y
    sep #$20
    .a8
    rts
@at0:
    CALL PushOnWhenHit0EBC
    rol OBJ_WORK_D,x
    lda <zSubStep
    cmp #$02
    bne @at1
    lda OBJ_FACING_LEFT
    and #$01
    ora <zRaftRider
    sta <zRaftRider
    TST_KEEP $01, {OBJ_WORK_D,x}
    beq @at1
    lda #$02
    ora <zRaftRider
    sta <zRaftRider
@at1:
    jsr NudgeByWave0EBC
    CALL LoopFlagBit00EBC_18C
    CALL CallWhenLowAndDue0EBC
    CALL VecApplyVelocityY
    jsr CarryPlayerY0EBB
    TST_KEEP $01, {OBJ_WORK_D,x}
    bne @at2
    JUMP VecApplyVelocityX
@at2:
    JUMP RaftFollow0EBC

; @original NudgeByWave0EBC 70:B92C
; WHAT IT DOES: Every eighth frame bobs by the next of sixteen steps.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses; HuC6280-only instructions from huc.inc.
; Entry: X object, Y. Exit: Y the step index when it moved, else kept.
; @disc load stage 9
; @disc bytes NudgeByWave0EBCBobs 70:B94F 32
NudgeByWave0EBC:
.a8
.i8
    TST_KEEP $07, <zWaveCounter
    bne @at0
    lda OBJ_WORK_H,x
    and #$0F
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    clc
    lda OBJ_Y,x
    adc NudgeByWave0EBCBobs,y
    sta OBJ_Y,x
    sep #$20
    .a8
    plx
    inc OBJ_WORK_H,x
@at0:
    rts

; @original SwingRaft0EBC 70:B99A
; WHAT IT DOES: A swinging platform that bobs and dips when first stepped on.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object, Y (it reaches the contact test). Exit: no caller reads a register after it.
SwingRaft0EBC:
.a8
.i8
    CALL CountWord_FG_0EBC
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$18
    sta OBJ_FRAME,x
    lda #$02
    ora OBJ_LOOP_FLAGS,x
    sta OBJ_LOOP_FLAGS,x
    txa
    asl a
    tay
    lda ScrollX
    clc
    adc OBJ_X,y
    sta OBJ_WORK_N,x
    lda ScrollXHiScreen
    adc OBJ_X+1,y
    sta OBJ_WORK_M,x
    lda OBJ_START_ARG,x
    beq @at1
    lda #$80
    sta OBJ_WORK_K,x
    stz OBJ_WORK_L,x
@at1:
    rts
@at0:
    CALL PushOnWhenHit0EBC
    rol OBJ_WORK_D,x
    CALL SwingingPlatform0EBC
    lda OBJ_WORK_D,x
    and #$03
    cmp #$01
    bne @at2
    lda OBJ_WORK_E,x
    bmi @at2
    lda #$80
    sta OBJ_WORK_E,x
@at2:
    CALL BobByTable0EBC
    CALL LoopFlagBit00EBC_18C
    TST_KEEP $01, {OBJ_WORK_D,x}
    bne @at3
    JUMP VecApplyVelocityX
@at3:
    JUMP RaftFollow0EBC

; @original StartBellAbove0EBC 70:BBBB
; WHAT IT DOES: Starts left of the screen with a kind $35 in slot $14, then HangByRope0EBC.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: Y $11.
; @disc load stage 9
; @disc bytes List_0EBC_B42C 70:B42C 7
StartBellAbove0EBC:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    rep #$20
    .a16
    lda #.loword(List_0EBC_B42C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FFF0
    sta OBJ_X,y
    sep #$20
    .a8
    ldy #$14
    CALL VecClearObjectInY
    lda #$35
    CALL VecStartObjectAtPlace

; @original HangByRope0EBC 70:BBE2
; WHAT IT DOES: Placed OBJ_WORK_D from slot $11 at the rope's height; short of the end it drops.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; the words of the slot in Y through the Y* macros (X borrowed); routines of other files by CALL and JUMP.
; Entry: X object. Exit: Y $11.
HangByRope0EBC:
.a8
.i8
    lda OBJ_WORK_D,x
    jsr PlankHeight0EBB
    ldy #$11
    jsr BellEndBelow0EBB
    bcs @at0
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne @at1
    lda OBJ_X,y
    cmp #$68
    bcc :+
    jmp @at2
:
@at1:
    bra @at3
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    clc
    lda <zTemp10
    adc OBJ_Y+$22               ; slot $11's Y
    sta OBJ_Y,y
    sep #$20
    .a8
    bra @at4
@at3:
    rep #$20
    .a16
    lda OBJ_Y+$22               ; slot $11's Y, its high byte only
    and #$FF00
    clc
    adc <zTemp10
    clc
    adc #$009A
    sta OBJ_Y,y
    sep #$20
    .a8
@at4:
    txa
    asl a
    tay
    stz <zTemp00
    lda OBJ_WORK_D,x
    bpl @at5
    dec <zTemp00
@at5:
    xba
    lda <zTemp00
    xba
    rep #$20
    .a16
    clc
    adc OBJ_X+$22               ; slot $11's X
    sta OBJ_X,y
    sep #$20
    .a8
    ldy #$11
    rts
@at2:
    txa
    asl a
    tay
    lda #$04
    sta OBJ_VY+1,y
    ldy #$11
    JUMP VecApplyVelocityY

; @original BellRiseTo0EBC 70:BC41
; WHAT IT DOES: Moves OBJ_WORK_D to $C0 a dot every other frame, then the state on.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
BellRiseTo0EBC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0EBC_B42C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr HangByRope0EBC
    jsr DropOrNudge0EBC
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL SpawnScattered0EBB
@at0:
    lda OBJ_WORK_D,x
    cmp #$C0
    beq @at1
    TST_KEEP $01, <zWaveCounter
    bne @at2
    inc OBJ_WORK_D,x
@at2:
    rts
@at1:
    inc OBJ_STATE,x
    rts

; @original SwingingBell0EBC 70:BC6D
; WHAT IT DOES: Swings as a platform, carrying the player, until slot $11 reaches the last plank.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
SwingingBell0EBC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0EBC_B42C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr HangByRope0EBC
    jsr DropOrNudge0EBC
    lda OBJ_SUBSTATE,x
    bne @at0
    CALL SpawnScattered0EBB
@at0:
    CALL PushOffWhenHit0EBC
    rol OBJ_WORK_O,x
    ldy #$11
    lda OBJ_WORK_I,y
    cmp #$13
    beq @at1
    rep #$20
    .a16
    lda #$0C00
    sta <zTemp00
    sep #$20
    .a8
    lda OBJ_WORK_E,x
    CALL VecScaleBySine
    lda OBJ_WORK_D,x
    sta <zTemp00
    lda <zProduct2
    clc
    adc #$C0
    sta OBJ_WORK_D,x
    TST_KEEP $01, {OBJ_WORK_O,x}
    beq @at2
    lda OBJ_WORK_D,x
    sec
    sbc <zTemp00
    clc
    adc OBJ_X+0
    sta OBJ_X+0
@at2:
    lda OBJ_WORK_E,x
    clc
    adc #$02
    sta OBJ_WORK_E,x
    rts
@at1:
    inc OBJ_STATE,x
    rts

; @original DropOrNudge0EBC 70:BCD1
; WHAT IT DOES: Nudged, or on the planks bounced up and falling back onto its place (on to $B495).
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP.
; Entry: X object, Y (it reaches the debris sound). Exit: Y the step index when it nudged, else kept.
DropOrNudge0EBC:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    lda OBJ_WORK_K,x
    beq :+
    jmp @at1
:
    jmp NudgeByWave0EBC
@at0:
    lda #$04
    sta OBJ_FRAME,x
    stz <zTemp00
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bpl @at2
    dec <zTemp00
@at2:
    lda OBJ_WORK_L,x
    clc
    adc OBJ_VY,y
    sta OBJ_WORK_L,x
    lda OBJ_WORK_M,x
    adc OBJ_VY+1,y
    sta OBJ_WORK_M,x
    lda OBJ_WORK_N,x
    adc <zTemp00
    sta OBJ_WORK_N,x
    lda OBJ_WORK_L,x
    clc
    adc OBJ_Y_FRAC,x
    clc
    adc OBJ_Y_FRAC,x
    lda OBJ_WORK_N,x
    xba
    lda OBJ_WORK_M,x
    rep #$20
    .a16
    adc OBJ_Y,y
    sta OBJ_Y,y
    sep #$20
    .a8
    ply
    CALL VecApplyGravity
    phy
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at3b
    ply
    lda OBJ_WORK_M,x
    bpl @at4
@at3:
    rts
@at3b:
    ply
    rts
@at4:
    ; the original's jump to DebrisBelow0EBB+5 (calls_b9.s): that routine's tail from its second read of the Y position, written out here
    phy
    txa
    asl a
    tay
    lda OBJ_Y,y
    pha
    clc
    adc #$08
    sta OBJ_Y,y
    lda 2,s
    tay
    lda #$23
    CALL VecSoundCommand
    lda #$00                    ; the original's CLA
    CALL StartDebrisBurst
    pla
    xba
    txa
    asl a
    tay
    xba
    sta OBJ_Y,y
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VY,y
    sep #$20
    .a8
    ply
    stz OBJ_SUBSTATE,x
    stz OBJ_WORK_K,x
    rts
@at1:
    stz OBJ_WORK_L,x
    stz OBJ_WORK_M,x
    stz OBJ_WORK_N,x
    jmp BounceUp0EBB

; @original BellDownTo0EBC 70:BD41
; WHAT IT DOES: Moves OBJ_WORK_D up to $FC by 4, carrying the player along.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; HuC6280-only instructions from huc.inc.
; Entry: X object. Exit: no caller reads a register after it.
BellDownTo0EBC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0EBC_B42C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    jsr HangByRope0EBC
    jsr NudgeByWave0EBC
    CALL SpawnScattered0EBB
    CALL PushOffWhenHit0EBC
    rol OBJ_WORK_O,x
    lda OBJ_WORK_D,x
    cmp #$FC
    bcs @at0
    inc OBJ_WORK_D,x
    inc OBJ_WORK_D,x
    inc OBJ_WORK_D,x
    inc OBJ_WORK_D,x
    lda OBJ_WORK_D,x
    TST_KEEP $01, {OBJ_WORK_O,x}
    beq @at0
    inc OBJ_X+0
    inc OBJ_X+0
    inc OBJ_X+0
    inc OBJ_X+0
    inc OBJ_Y+0
    inc OBJ_Y+0
@at0:
    rts

; @original StartChainAfter0EBC 70:BE4F
; WHAT IT DOES: Loads, makes the next slot a kind $36, takes its anchor and starts.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EBC_C14B 71:C14B 5
StartChainAfter0EBC:
.a8
.i8
    CALL VecLoadObjectRecord
    inx
    CALL VecClearObject
    lda #$36
    sta OBJ_KIND,x
    dex
    CALL NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
; @entry StartChainAfter0EBC_at13 70:BE62
StartChainAfter0EBC_at13:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(List_0EBC_C14B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda #$10
    sta OBJ_WORK_N,x
    rts

; @original PlaceByOffsets0EBC 70:BE91
; WHAT IT DOES: The place from its anchor (OBJ_WORK_D-G) and offsets (OBJ_WORK_I-J, L-M).
; HOW: The calls in turn.
; PORT: the words of a slot through the W* macros (the slot doubled in Y).
; Entry: X object, C (added into the first byte). Exit: no caller reads a register after it.
PlaceByOffsets0EBC:
.a8
.i8
    php
    txa
    asl a
    tay
    plp
    lda OBJ_WORK_D,x
    adc OBJ_WORK_I,x
    xba
    lda OBJ_WORK_E,x
    adc OBJ_WORK_J,x
    xba
    rep #$20
    .a16
    sta OBJ_Y,y
    sep #$20
    .a8
    lda OBJ_WORK_F,x
    clc
    adc OBJ_WORK_L,x
    xba
    lda OBJ_WORK_G,x
    adc OBJ_WORK_M,x
    xba
    rep #$20
    .a16
    sta OBJ_X,y
    sep #$20
    .a8
    rts

; @original ChainWait0EBC 70:BEF6
; WHAT IT DOES: Once on screen counts OBJ_WORK_N down, then sets off in state 3.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ChainWait0EBC:
.a8
.i8
    CALL NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    rep #$20
    .a16
    lda #.loword(List_0EBC_C14B)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    txa
    asl a
    tay
    lda OBJ_X+1,y
    bne ChainWait0EBC_at0
    lda OBJ_X,y
    cmp #$20
    bcc ChainWait0EBC_at0
    dec OBJ_WORK_N,x
    bne ChainWait0EBC_at0
; @entry ChainWait0EBC_at22 70:BF18
ChainWait0EBC_at22:
.a8
.i8
    lda #$03
    sta OBJ_STATE,x
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0080
    sta OBJ_VX,y
    sep #$20
    .a8
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
ChainWait0EBC_at0:
    rts

; @original ChainFall0EBC 70:BF2E
; WHAT IT DOES: Falls on its offsets; back at its anchor goes to state 1.
; HOW: The calls in turn.
; PORT: a slot's word fields as 16-bit accesses with the slot doubled once (Y, or X saved where Y is live), a lone half as a byte access; zero-page pairs (zPushX/Y, zTemp00-01, zTemp10-11, ...) as one 16-bit access; where a word's two halves come from separate byte arrays (OBJ_WORK_*, ScrollXFrac, ...) the result is built with xba and stored in one 16-bit store (carry kept across); A, N and Z not reproduced where nothing reads them; routines of other files by CALL and JUMP.
; Entry: X object. Exit: no caller reads a register after it.
ChainFall0EBC:
.a8
.i8
    CALL NotePlaceAbovePrevious0EBC
    lda #$0F
    sta OBJ_FRAME,x
    stz <zTemp00
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bpl @at0
    dec <zTemp00
@at0:
    lda OBJ_VY,y
    clc
    adc OBJ_WORK_H,x
    sta OBJ_WORK_H,x
    lda OBJ_VY+1,y
    adc OBJ_WORK_I,x
    sta OBJ_WORK_I,x
    lda <zTemp00
    adc OBJ_WORK_J,x
    sta OBJ_WORK_J,x
    CALL VecApplyGravity
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_VY,y
    sep #$20
    .a8
    bmi @at1
    lda OBJ_WORK_I,x
    bpl @at2
@at1:
    CALL SumXVelocity0EBC
    jmp PlaceByOffsets0EBC
@at2:
    stz OBJ_WORK_H,x
    stz OBJ_WORK_I,x
    stz OBJ_WORK_J,x
    jsr PlaceByOffsets0EBC
    lda #$01
    sta OBJ_STATE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    jmp StartChainAfter0EBC_at13

; @original ChainSwing0EBC 70:BF87
; WHAT IT DOES: Swings along its X speed until an end (or hops when button 2 is pressed); then state 4.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EBC_C16A 71:C16A 9
ChainSwing0EBC:
.a8
.i8
    lda <zPadPressed
    and #$02
    beq @at0
    JUMP ChainHop0EBC               ; the original's ChainEnd0EBC+$1F ($BFE5)
@at0:
    lda OBJ_WORK_L,x
    cmp #$18
    beq @at1
    CALL VecNextRandom
    and #$01
    bne @at2
    lda OBJ_WORK_L,x
    cmp #$FE
    beq @at1
@at2:
    CALL SumXVelocity0EBC
    CALL NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    rep #$20
    .a16
    lda #.loword(List_0EBC_C16A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    rts
@at1:
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$04
    sta OBJ_STATE,x
    rts

; @original ChainEnd0EBC 70:BFC6
; WHAT IT DOES: At the list's end sets off again or hops by the offset's side.
; HOW: The calls in turn.
; PORT: routines of other files by CALL and JUMP; the tables it reads are read from the disc at build time (@disc), its lists by their native addresses.
; Entry: X object. Exit: no caller reads a register after it.
; @disc load stage 9
; @disc bytes List_0EBC_C150 71:C150 19
ChainEnd0EBC:
.a8
.i8
    CALL NotePlaceAbovePrevious0EBC
    jsr PlaceByOffsets0EBC
    rep #$20
    .a16
    lda #.loword(List_0EBC_C150)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda OBJ_WORK_L,x
    bpl @at1
    jmp ChainWait0EBC_at22
@at1:
    JUMP ChainHop0EBC               ; the original's ChainEnd0EBC+$1F ($BFE5)
@at0:
    rts

