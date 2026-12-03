; Converted from asm/rondo/object/calls_b8.s for the SA-1 (every routine of the file). Conventions: snes/game/CONVENTIONS.md,
; snes/game/player_input.s's head. Word fields of an object (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, ScrollX...) are one word for the
; original's low and high byte arrays: reached 16-bit where the original uses both halves together (the slot doubled once in Y), as one byte where it uses a half alone.

.p816
.include "state.inc"
.include "slot.inc"

.export FallUntilScreen4_072C, MoveOrAimShot088B, RunListThenState13_09EB, ListShootAtFrame3B_0E0B
.export DripAtFrame26_0E0B, ListThenWhenNear0EBD, RideSourceOrState5_0EBE, SpawnEvery48_10CC
.export TurnAround117B, ThrowThenLandRow117C, ListLandThen117D, LoadFacingWithPrevious117D
.export LoadAndStart30_117E, ListKeepingPace117E, ListDashThenState117F, MoveBounceOffWall12DC
.export ScriptsAtCounts12DC, ListThenHop13FB, ProbeSpawnListWhenAlone13FC, ListByStateThenProbe161C
.export ListThenAim161D, LoadThenListClear161E, CountThenDrop26_18DB, ListWithChecksThenSpawn18DB
.export ListThenSpawn27_18DC, SpawnWhenSlot24Gone18DC, ListSoundThenSpawn30_18DC

.segment "CODE"
.a8
.i8

; @original FallUntilScreen4_072C 70:BB9F
; WHAT IT DOES: Falls four screens, running $BBC7; then new counts and the substate on (secret stage 03's overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
FallUntilScreen4_072C:
.a8
.i8
    lda #$05
    sta OBJ_WORK_I,x
    CALL VecApplyGravity
    CALL VecApplyVelocityY
    CALL SpawnEveryFew072C_3C7
    txa
    asl a
    tay
    lda OBJ_Y+1,y
    cmp #$04
    bne @at0
    lda #$00
    sta OBJ_WORK_N,x
    lda #$06
    sta OBJ_WORK_I,x
    lda #$30
    sta OBJ_WORK_J,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original MoveOrAimShot088B 70:B665
; WHAT IT DOES: Moving: moves; else loads, aims at the player at speed 6 with the frame of that angle, sound $2E
; (secret stage 04's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveOrAimShot088B:
.a8
.i8
    lda OBJ_STATE,x
    beq @at0
    JUMP VecApplyVelocity
@at0:
    CALL VecLoadObjectRecord
    CALL VecAngleToPlayer
    pha
    lsr a
    lsr a
    lsr a
    clc
    adc #$01
    sta OBJ_FRAME,x
    rep #$20
    .a16
    lda #$0600
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$2E
    CALL VecSoundCommand
    rts

; @original RunListThenState13_09EB 70:B3F2
; WHAT IT DOES: The routine at $AA35 and the list at $B41C; when it ends state $D, at least 3 frames not hit-tested
; (secret stage 05's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
RunListThenState13_09EB:
.a8
.i8
    lda #$20
    sta <zTemp08
    lda #$2C
    sta <zTemp09
    CALL ContactWithPlayer
    rep #$20
    .a16
    lda #.loword(RunListThenState13_09EBListB41C)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda #$0D
    sta OBJ_STATE,x
    lda OBJ_INVULN_TIMER,x
    cmp #$03
    bcs @at0
    lda #$03
    sta OBJ_INVULN_TIMER,x
@at0:
    rts

; @original ListShootAtFrame3B_0E0B 70:B5A8
; WHAT IT DOES: Plays the list at $B5D2; at frame $3B sound $CF and a kind $25 object; when it ends, substate on
; (secret stage 08's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListShootAtFrame3B_0E0B:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListShootAtFrame3B_0E0BListB5D2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_FRAME,x
    cmp #$3B
    bne @at1
    lda #$CF
    CALL VecSoundCommand
    ldy #$50
    CALL VecClearObjectInY
    lda #$25
    CALL VecStartObjectAtPlace
    rts
@at0:
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original DripAtFrame26_0E0B 70:B661
; WHAT IT DOES: At frame $26, every fourth count, a kind $28 object at the next of 16 X places (secret stage 08's
; overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
DripAtFrame26_0E0B:
.a8
.i8
    lda OBJ_FRAME,x
    cmp #$26
    bne @at0
    lda OBJ_WORK_F,x
    and #$03
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$28
    CALL VecStartObjectAtPlace
    phx
    lda OBJ_WORK_J,x
    and #$0F
    tax
    lda DripAtFrame26_0E0BPlaces,x
    pha
    tya
    asl a
    tax
    pla
    sta OBJ_X,x
    plx
    inc OBJ_WORK_J,x
@at0:
    rts

; @original ListThenWhenNear0EBD 71:C1AE
; WHAT IT DOES: Outside sub-mode 3: hit-tested, playing the list at $C223; within $70 dots the state on (Stage 09's
; overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenWhenNear0EBD:
.a8
.i8
    lda <zGameSubMode
    cmp #$03
    bne @at0
    rts
@at0:
    lda #$02
    sta OBJ_HITBOX_ON,x
    stz OBJ_LOOP_FLAGS,x
    rep #$20
    .a16
    lda #.loword(ListThenWhenNear0EBDListC223)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs @at1
    inc OBJ_STATE,x
    stz OBJ_HITBOX_ON,x
@at1:
    rts

; @original RideSourceOrState5_0EBE 71:C84B
; WHAT IT DOES: Rides 20 dots below the slot the start argument names while it is kind $2C; else stops, state 5 (Stage
; 09's overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
RideSourceOrState5_0EBE:
.a8
.i8
    ldy OBJ_START_ARG,x
    beq @at0
    lda OBJ_KIND,y
    cmp #$2C
    bne @at0
    CALL VecCopyObjectPlaceBack
    txa
    asl a
    tay
    lda #$14
    sta OBJ_VY+1,y
    CALL VecApplyVelocityY
    rts
@at0:
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$0000
    sta OBJ_VX,y
    sta OBJ_VY,y
    sep #$20
    .a8
    lda #$05
    sta OBJ_STATE,x
    rts

; @original SpawnEvery48_10CC 70:BA73
; WHAT IT DOES: Every 49th call, a kind $26 object in the first empty of slots $18 to $1A (secret stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnEvery48_10CC:
.a8
.i8
    lda OBJ_WORK_M,x
    beq @at0
    dec OBJ_WORK_M,x
    rts
@at0:
    lda #$30
    sta OBJ_WORK_M,x
    ldy #$18
@at2:
    lda OBJ_KIND,y
    beq @at1
    iny
    cpy #$1B
    bcc @at2
    rts
@at1:
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    rts

; @original TurnAround117B 70:B68D
; WHAT IT DOES: Turns the object around with a delay by the player's distance, substate on (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
TurnAround117B:
.a8
.i8
    lda OBJ_FACING_LEFT,x
    sta OBJ_WORK_K,x
    CALL VecPlayerDistanceSum
    and #$0F
    sta OBJ_WORK_I,x
    CALL PickSpeedAndTurnFromTable
    CALL VecNegateVelocityX
    CALL VecNegateVelocityY
    CALL HalveSpeeds117B
    lda #$0C
    sta OBJ_WORK_D,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @original ThrowThenLandRow117C 70:BDE1
; WHAT IT DOES: Throws the object up; then it falls, running $BBD8 on the $Dx row and $BBB1 after (Stage 0B's
; overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
ThrowThenLandRow117C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    bne @at0
    txa
    asl a
    tay
    rep #$20
    .a16
    lda #$FC00
    sta OBJ_VY,y
    sep #$20
    .a8
    inc OBJ_SUBSTATE,x
    rts
@at0:
    txa
    asl a
    tay
    lda OBJ_Y,y
    and #$F0
    cmp #$D0
    bne @at1
    CALL LandOnRowThenDebris117C
@at1:
    CALL VecApplyGravityUnlimited
    CALL VecApplyVelocity
    JUMP FrameOneBWhenFallingElseAnimate

; @original ListLandThen117D 71:C15A
; WHAT IT DOES: Plays the list at $C182 falling; on landing sound 2, OBJ_WORK_G 24, frame $3B, substate on (Stage 0B's
; overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListLandThen117D:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListLandThen117DListC182)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    CALL LandOnRowThenDebris117C
    lda #$0C
    CALL VecStopOnLandingFrontColumn
    bcc @at0
    lda #$02
    CALL VecSoundCommand
    lda #$18
    sta OBJ_WORK_G,x
    lda #$3B
    sta OBJ_FRAME,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadFacingWithPrevious117D 71:C515
; WHAT IT DOES: Loads facing the player with a kind $33 object in the slot before; start argument 2 sets attribute $87
; (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFacingWithPrevious117D:
.a8
.i8
    CALL VecLoadObjectRecord
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
    lda #$40
    sta OBJ_WORK_D,x
    txa
    tay
    dey
    CALL VecClearObjectInY
    lda #$33
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    cmp #$02
    bne @at0
    lda #$87
    sta OBJ_SPRITE_ATTR,x
@at0:
    rts

; @original LoadAndStart30_117E 71:CA21
; WHAT IT DOES: Loads with a kind $30 object in the next slot; a start argument takes the player's side and state 8
; (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndStart30_117E:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$B0
    sta OBJ_WORK_E,x
    lda #$40
    sta OBJ_WORK_F,x
    txa
    tay
    iny
    CALL VecClearObjectInY
    lda #$30
    CALL VecStartObjectAtPlace
    lda OBJ_START_ARG,x
    beq @at0
    CALL VecSideOfPlayer
    lsr a
    sta OBJ_WORK_I,x
    lda #$08
    sta OBJ_STATE,x
@at0:
    rts

; @original ListKeepingPace117E 71:CCD9
; WHAT IT DOES: Plays the list at $CD02 with OBJ_PACE bits 0-1 set; then clears them, state 5 (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListKeepingPace117E:
.a8
.i8
    lda OBJ_PACE,x
    ora #$03
    sta OBJ_PACE,x
    rep #$20
    .a16
    lda #.loword(ListKeepingPace117EListCD02)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda OBJ_PACE,x
    and #$FC
    sta OBJ_PACE,x
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    lda #$05
    sta OBJ_STATE,x
@at0:
    rts

; @original ListDashThenState117F 71:D416
; WHAT IT DOES: Dashes left on the list's new frames until X under $C0 on the first screen; then the state on (Stage
; 0B's overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
ListDashThenState117F:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListDashThenState117FListD479)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    txa
    asl a
    tay
    lda #$FB
    sta OBJ_VX+1,y
    CALL VecApplyVelocityX
    txa
    asl a
    tay
    rep #$20
    .a16
    lda OBJ_X,y
    cmp #$00C0
    sep #$20
    .a8
    bcs @at0
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original MoveBounceOffWall12DC 70:BC5C
; WHAT IT DOES: Moves along X; a wall met on the way it goes turns it back (Stage 0C's overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
MoveBounceOffWall12DC:
.a8
.i8
    CALL VecApplyVelocityX
    lda #$04
    sta <zProduct1
    lda #$02
    CALL VecProbeTerrain
    txa
    asl a
    tay
    lda OBJ_VX+1,y
    rol a
    rol a
    and #$01
    eor #$01
    asl a
    tay
    lda TileHit,y
    ora TileHit+1,y
    and #$02
    bne @at0
    rts
@at0:
    CALL VecNegateVelocityX
    JUMP VecApplyVelocityX

; @original ScriptsAtCounts12DC 70:BFB6
; WHAT IT DOES: While OBJ_WORK_L counts, scripts $8B-$8E at the table's counts; at zero 128 and substate on (Stage
; 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ScriptsAtCounts12DC:
.a8
.i8
    dec OBJ_WORK_L,x
    beq @at0
    ldy #$00
@at2:
    lda OBJ_WORK_L,x
    cmp ScriptsAtCounts12DCCounts,y
    beq @at1
    iny
    cpy #$04
    bcc @at2
    rts
@at1:
    tya
    clc
    adc #$8B
    phx
    ldx #$05
    CALL VecStartScriptSlotKind1
    plx
    rts
@at0:
    lda #$80
    sta OBJ_WORK_L,x
    inc OBJ_SUBSTATE,x
    rts

; @original ListThenHop13FB 70:B678
; WHAT IT DOES: Plays the list at $B6A2; then hops by facing, substate on (secret stage 0C's overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenHop13FB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListThenHop13FBListB6A2)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    lda OBJ_FACING_LEFT,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
    .a16
    lda ListThenHop13FBSpeeds,y
    sta OBJ_VX,x
    lda #$FC00
    sta OBJ_VY,x
    sep #$20
    .a8
    plx
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ProbeSpawnListWhenAlone13FC 70:B870
; WHAT IT DOES: Falls ($B6CC), spawns ($B493), plays the list at $B89A until slots $11 and $12 are empty (secret stage
; 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ProbeSpawnListWhenAlone13FC:
.a8
.i8
    CALL FallProbeToA8_13FB
    CALL SpawnOddFramesAnswer13FB
    bcc @at0
    lda #$01
    sta OBJ_START_ARG,y
@at0:
    rep #$20
    .a16
    lda #.loword(ProbeSpawnListWhenAlone13FCListB89A)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    lda OBJ_KIND+17
    ora OBJ_KIND+18
    bne @at1
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @original ListByStateThenProbe161C 70:BC37
; WHAT IT DOES: The list for the state from 4; on new frames the X speed by OBJ_WORK_E and a probe (Stage 0E's
; overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
ListByStateThenProbe161C:
.a8
.i8
    lda OBJ_STATE,x
    sec
    sbc #$04
    asl a
    tay
    rep #$20
    .a16
    lda ListByStateThenProbe161CLists,y
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bcc @at0
    ldy OBJ_WORK_E,x
    lda ListByStateThenProbe161CSpeeds,y
    phx
    pha
    txa
    asl a
    tax
    pla
    sta OBJ_VX+1,x
    plx
    lda #$0A
    sta <zProduct1
    CALL BounceAtWalls
@at0:
    rts

; @original ListThenAim161D 71:C211
; WHAT IT DOES: Moves while the list at $C238 plays; then aims at the player at speed 4, OBJ_WORK_D 48, substate on
; (Stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenAim161D:
.a8
.i8
    CALL VecApplyVelocityY
    rep #$20
    .a16
    lda #.loword(ListThenAim161DListC238)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    CALL VecAngleToPlayer
    pha
    rep #$20
    .a16
    lda #$0400
    sta <zTemp00
    sep #$20
    .a8
    pla
    CALL VecSetVelocityFromAngle
    lda #$30
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original LoadThenListClear161E 71:CDE5
; WHAT IT DOES: In state 0 loads rising; later moves playing the list at $CE0E and is cleared when it ends (Stage 0E's
; overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenListClear161E:
.a8
.i8
    lda OBJ_STATE,x
    bne @at0
    CALL VecLoadObjectRecord
    lda #$06
    sta OBJ_SPRITE_SET,x
    lda #$0D
    sta OBJ_FRAME,x
    txa
    asl a
    tay
    lda OBJ_VY+1,y
    dec a
    sta OBJ_VY+1,y
@at1:
    rts
@at0:
    CALL VecApplyVelocity
    rep #$20
    .a16
    lda #.loword(LoadThenListClear161EListCE0E)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at1
    JUMP VecClearObject

; @original CountThenDrop26_18DB 70:B2DE
; WHAT IT DOES: Counts OBJ_WORK_E; then moves to a random X, starts a kind $26 object in slot $18, substate on (Stage
; 10's overlay).
; HOW: The calls in turn. Word fields: the slot doubled once into Y (X kept); a pair used together is one 16-bit access, a lone half a byte access to that byte; the list/speed words zTemp10-11 / zTemp00-01 one 16-bit store (A, N, Z not reproduced: the next call sets its own / pla follows).
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenDrop26_18DB:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    CALL VecNextRandom
    and #$07
    tay
    lda CountThenDrop26_18DBPlaces,y
    pha
    txa
    asl a
    tay
    pla
    sta OBJ_X,y
    lda #$76
    sta OBJ_Y,y
    ldy #$18
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    inc OBJ_WORK_F,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListWithChecksThenSpawn18DB 70:B3F9
; WHAT IT DOES: Plays the list at $B422, on new frames setting the hit box and starting; when it ends a kind $26
; object, substate back (Stage 10's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListWithChecksThenSpawn18DB:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListWithChecksThenSpawn18DBListB422)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    CALL HitBoxByAnimationStep18DB
    CALL StartByAnimationStep18DB
@at1:
    rts
@at0:
    ldy #$18
    CALL VecClearObjectInY
    lda #$26
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    dec OBJ_SUBSTATE,x
    rts

; @original ListThenSpawn27_18DC 70:B882
; WHAT IT DOES: Plays the list at $B8AB; then a kind $27 object in slot $18 with the facing, substate on (Stage 10's
; overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenSpawn27_18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListThenSpawn27_18DCListB8AB)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    bne @at0
    ldy #$18
    CALL VecClearObjectInY
    lda #$27
    CALL VecStartObjectAtPlace
    lda #$01
    sta OBJ_START_ARG,y
    sta OBJ_WORK_J,x
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnWhenSlot24Gone18DC 70:B8B6
; WHAT IT DOES: Once slot $18 is empty: sound $26, a kind $2C object in slot $20, substate on (Stage 10's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnWhenSlot24Gone18DC:
.a8
.i8
    lda OBJ_KIND+24
    bne @at0
    lda #$26
    CALL VecSoundCommand
    ldy #$20
    CALL VecClearObjectInY
    lda #$2C
    CALL VecStartObjectAtPlace
    lda OBJ_FACING_LEFT,x
    sta OBJ_FACING_LEFT,y
    lda OBJ_WORK_I,x
    sta OBJ_START_ARG,y
    lda #$38
    sta OBJ_WORK_E,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original ListSoundThenSpawn30_18DC 70:BA49
; WHAT IT DOES: Plays the list at $BA73, sound $90 at step 2; when it ends a kind $30 object in slot $30, substate on
; (Stage 10's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
ListSoundThenSpawn30_18DC:
.a8
.i8
    rep #$20
    .a16
    lda #.loword(ListSoundThenSpawn30_18DCListBA73)
    sta <zTemp10
    sep #$20
    .a8
    CALL VecStepObjectFrames
    beq @at0
    bcc @at1
    lda OBJ_ANIM_STEP,x
    cmp #$02
    bne @at1
    lda #$90
    CALL VecSoundCommand
    rts
@at0:
    ldy #$30
    CALL VecClearObjectInY
    lda #$30
    CALL VecStartObjectAtPlace
    inc OBJ_SUBSTATE,x
@at1:
    rts

; @disc load scene 39
; @disc bytes RunListThenState13_09EBListB41C 70:B41C 22
; @disc load scene 57
; @disc bytes ListShootAtFrame3B_0E0BListB5D2 70:B5D2 12
; @disc bytes DripAtFrame26_0E0BPlaces 70:B68B 16
; @disc load scene 60
; @disc bytes ListThenWhenNear0EBDListC223 71:C223 38
; @disc load scene 72
; @disc bytes ListLandThen117DListC182 71:C182 10
; @disc bytes ListKeepingPace117EListCD02 71:CD02 32
; @disc bytes ListDashThenState117FListD479 71:D479 14
; @disc load scene 75
; @disc bytes ScriptsAtCounts12DCCounts 70:BFDF 8
; @disc load scene 78
; @disc bytes ListThenHop13FBListB6A2 70:B6A2 6
; @disc bytes ListThenHop13FBSpeeds 70:B6A7 16
; @disc bytes ProbeSpawnListWhenAlone13FCListB89A 70:B89A 6
; @disc load scene 81
; @disc ptrs ListByStateThenProbe161CLists 70:BC61 2
; @disc bytes ListByStateThenProbe161CListsListBC65 70:BC65 14
; @disc bytes ListByStateThenProbe161CListsListBC72 70:BC72 14
; @disc bytes ListByStateThenProbe161CSpeeds 70:BC5F 32
; @disc bytes ListThenAim161DListC238 71:C238 12
; @disc bytes LoadThenListClear161EListCE0E 71:CE0E 10
; @disc load scene 87
; @disc bytes CountThenDrop26_18DBPlaces 70:B305 8
; @disc bytes ListWithChecksThenSpawn18DBListB422 70:B422 28
; @disc bytes ListThenSpawn27_18DCListB8AB 70:B8AB 12
; @disc bytes ListSoundThenSpawn30_18DCListBA73 70:BA73 10
