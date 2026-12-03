; calls_b2.s: asm/rondo/object/calls_b2.s converted for the SA-1 (snes/game/CONVENTIONS.md): 43 routines.
; Conventions: snes/game/player_input.s's head and snes/game/CONVENTIONS.md. Every routine's tables are read from the disc at build
; time by the @disc lines above it; calls to routines of other files are CALL / JUMP.

.p816
.include "state.inc"
.include "huc.inc"
.include "slot.inc"

.export EachOfPatterns05CC_01E, SpawnEveryFew072C_3C7, EachOfPatterns072C_4E6, SpawnEveryFew09EB_3C4
.export LoadFrame4DWait0B4D_115, EachOfPatterns0B4D_164, SoundRestartSubstate0CAB_759, ListThenStep0CAC_059
.export ListThenStep0CAC_178, SpawnWithSound0CAC, LoadFrameByStep0EBB, ListThenStep0EBD_536
.export LoadAttrByArg0EBE, StopOnLandingThen0EBE_312, ListThenStep0EBE_7C2, ListThenStep0EBE_7DC
.export HitBoxWhenNear101B, StateOnWhenClose101D, LoadAndStartC0_101D, ListThenSubstate3_10CC
.export SoundRestartSubstate10CC_455, FacePlayerInStates117D_496, ListThenMove117E_10F, FacePlayerInStates117E_1AF
.export StopOnLandingThen117E_24B, FacePlayerInStates117F_296, LoadFrameByArg12D0, SpawnOnOddFrames12DB
.export CountThenSound73_12DB, LoadThenWaits12DB, SoundRestartSubstate12DB_5B5, LoadFrameByWorkD12DD
.export ListThenMove12DD_1FB, StartKind3DAt17_13FB, SpawnEveryFew13FB_63F, ListThenStep161B_388
.export ListThenStep161C_400, MoveAndCount161D, StateOnWhenHitOrNear161D, SpawnAtRandom16CC
.export EachOfPatterns05CC_01EFirst, EachOfPatterns072C_4E6First, EachOfPatterns0B4D_164First

.segment "CODE"
.a8
.i8



; @original EachOfPatterns05CC_01E 70:B81E
; WHAT IT DOES: Runs the routine at $B82D, then the one at $B858 for X 0 to 26, X restored.
; HOW: The calls in turn.
; Entry: Exit: X restored, N and Z from it; C set; else as the last call.
EachOfPatterns05CC_01E:
.a8
.i8
    phx
    jsr EachOfPatterns05CC_01EFirst
    ldx #$00
@at0:
    CALL ErodePattern05CC058
    inx
    cpx #$1B
    bcc @at0
    plx
    rts

; @original EachOfPatterns05CC_01EFirst 70:B82D
; WHAT IT DOES: From the pattern number in A: zTemp00 the high nibble, zTemp01-02 the complement of 1 shifted left by the low nibble (the code at 70:B82D, which the disassembly has no routine for).
; HOW: Decoded from the disc image; zTemp01-02 is one 16-bit word (the 1 shifted by the count in X, then complemented, one store); the count is counted down in X (saved), zTemp03 left 0 as the original left it; A, N and Z reproduced from the high byte (lda zTemp02) as the original's last eor left them.
; Entry: X object. Exit: X kept; A the high byte; N, Z from it; C not reproduced (no caller reads it: only the EachOf routines jsr here and then load X).
EachOfPatterns05CC_01EFirst:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F
    phx
    tax
    rep #$20
    .a16
    lda #$0001
@at0:
    cpx #$00
    beq @at1
    asl a
    dex
    bra @at0
@at1:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    stz <zTemp03
    plx
    lda <zTemp02
    rts

; @original SpawnEveryFew072C_3C7 70:BBC7
; WHAT IT DOES: On some counts of OBJ_WORK_D, starts a kind $2E object at this place (secret stage 03's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnEveryFew072C_3C7:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$07
    bne @at0
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$2E
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original EachOfPatterns072C_4E6 70:BCE6
; WHAT IT DOES: Runs the routine at $BCF5, then the one at $BD20 for X 0 to 7, X restored.
; HOW: The calls in turn.
; Entry: Exit: X restored, N and Z from it; C set; else as the last call.
EachOfPatterns072C_4E6:
.a8
.i8
    phx
    jsr EachOfPatterns072C_4E6First
    ldx #$00
@at0:
    CALL ErodePattern072C520
    inx
    cpx #$08
    bcc @at0
    plx
    rts

; @original EachOfPatterns072C_4E6First 70:BCF5
; WHAT IT DOES: As EachOfPatterns05CC_01EFirst, at 70:BCF5.
; HOW: Decoded from the disc image; zTemp01-02 is one 16-bit word (the 1 shifted by the count in X, then complemented, one store); the count is counted down in X (saved), zTemp03 left 0 as the original left it; A, N and Z reproduced from the high byte (lda zTemp02) as the original's last eor left them.
; Entry: X object. Exit: X kept; A the high byte; N, Z from it; C not reproduced (no caller reads it: only the EachOf routines jsr here and then load X).
EachOfPatterns072C_4E6First:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F
    phx
    tax
    rep #$20
    .a16
    lda #$0001
@at0:
    cpx #$00
    beq @at1
    asl a
    dex
    bra @at0
@at1:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    stz <zTemp03
    plx
    lda <zTemp02
    rts

; @original SpawnEveryFew09EB_3C4 70:B3C4
; WHAT IT DOES: On some counts of OBJ_WORK_G, starts a kind $30 object at this place (secret stage 05's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnEveryFew09EB_3C4:
.a8
.i8
    lda OBJ_WORK_G,x
    and #$3F
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$30
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original LoadFrame4DWait0B4D_115 71:C115
; WHAT IT DOES: Loads the record, frame $4D, OBJ_WORK_D 192 (secret stage 06's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrame4DWait0B4D_115:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$4D
    sta OBJ_FRAME,x
    lda #$C0
    sta OBJ_WORK_D,x
    rts

; @original EachOfPatterns0B4D_164 71:C164
; WHAT IT DOES: Runs the routine at $C173, then the one at $C19E for X 0 to 6, X restored.
; HOW: The calls in turn.
; Entry: Exit: X restored, N and Z from it; C set; else as the last call.
EachOfPatterns0B4D_164:
.a8
.i8
    phx
    jsr EachOfPatterns0B4D_164First
    ldx #$00
@at0:
    CALL ErodePattern0B4D19E
    inx
    cpx #$07
    bcc @at0
    plx
    rts

; @original EachOfPatterns0B4D_164First 71:C173
; WHAT IT DOES: As EachOfPatterns05CC_01EFirst, at 71:C173.
; HOW: Decoded from the disc image; zTemp01-02 is one 16-bit word (the 1 shifted by the count in X, then complemented, one store); the count is counted down in X (saved), zTemp03 left 0 as the original left it; A, N and Z reproduced from the high byte (lda zTemp02) as the original's last eor left them.
; Entry: X object. Exit: X kept; A the high byte; N, Z from it; C not reproduced (no caller reads it: only the EachOf routines jsr here and then load X).
EachOfPatterns0B4D_164First:
.a8
.i8
    pha
    lsr a
    lsr a
    lsr a
    lsr a
    sta <zTemp00
    pla
    and #$0F
    phx
    tax
    rep #$20
    .a16
    lda #$0001
@at0:
    cpx #$00
    beq @at1
    asl a
    dex
    bra @at0
@at1:
    eor #$FFFF
    sta <zTemp01
    sep #$20
    .a8
    stz <zTemp03
    plx
    lda <zTemp02
    rts

; @original SoundRestartSubstate0CAB_759 70:B759
; WHAT IT DOES: Sound $11, the animation restarted, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundRestartSubstate0CAB_759:
.a8
.i8
    lda #$11
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @disc load scene 5 0 49 51
; @disc bytes List0CAC_B86A 70:B86A 11
; @original ListThenStep0CAC_059 70:B859
; WHAT IT DOES: Plays the frame list at $B86A; when it ends, the substate stepped.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep0CAC_059:
.a8
.i8
    lda #<List0CAC_B86A
    sta <zTemp10
    lda #>List0CAC_B86A
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes List0CAC_B989 70:B989 19
; @original ListThenStep0CAC_178 70:B978
; WHAT IT DOES: Plays the frame list at $B989; when it ends, the substate stepped.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep0CAC_178:
.a8
.i8
    lda #<List0CAC_B989
    sta <zTemp10
    lda #>List0CAC_B989
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original SpawnWithSound0CAC 70:BA1E
; WHAT IT DOES: Sound $18 and a kind $2D object at this place, when a slot is free (secret stage 07's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnWithSound0CAC:
.a8
.i8
    CALL VecFindFreeSlotFrom20
    bcc @at0
    lda #$18
    CALL VecSoundCommand
    lda #$2D
    CALL VecStartObjectAtPlace
@at0:
    rts

; @disc load stage 9
; @disc bytes LoadFrameByStep0EBBFrames 70:B094 4
; @original LoadFrameByStep0EBB 70:B083
; WHAT IT DOES: Loads the record; the frame by the step through the stage, sprite set 6 (Stage 09's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrameByStep0EBB:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy <zField82
    lda LoadFrameByStep0EBBFrames,y
    sta OBJ_FRAME,x
    lda #$06
    sta OBJ_SPRITE_SET,x
    rts

; @disc bytes List0EBD_C56E 71:C56E 9
; @original ListThenStep0EBD_536 71:C536
; WHAT IT DOES: Plays the frame list at $C56E; when it ends, the state stepped.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep0EBD_536:
.a8
.i8
    lda #<List0EBD_C56E
    sta <zTemp10
    lda #>List0EBD_C56E
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    dec OBJ_STATE,x
@at0:
    rts

; @original LoadAttrByArg0EBE 71:C815
; WHAT IT DOES: Loads the record, attribute $8C; a start argument counts the state on (Stage 09's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAttrByArg0EBE:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$8C
    sta OBJ_SPRITE_ATTR,x
    lda OBJ_START_ARG,x
    beq @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original StopOnLandingThen0EBE_312 71:CB12
; WHAT IT DOES: Falls with height 4; on landing the state on with substate 0.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StopOnLandingThen0EBE_312:
.a8
.i8
    lda #$04
    CALL VecStopOnLanding
    bcc @at0
    inc OBJ_STATE,x
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes List0EBE_CFD3 71:CFD3 9
; @original ListThenStep0EBE_7C2 71:CFC2
; WHAT IT DOES: Plays the frame list at $CFD3; when it ends, the substate cleared.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep0EBE_7C2:
.a8
.i8
    lda #<List0EBE_CFD3
    sta <zTemp10
    lda #>List0EBE_CFD3
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @disc bytes List0EBE_CFED 71:CFED 25
; @original ListThenStep0EBE_7DC 71:CFDC
; WHAT IT DOES: Plays the frame list at $CFED; when it ends, the substate cleared.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep0EBE_7DC:
.a8
.i8
    lda #<List0EBE_CFED
    sta <zTemp10
    lda #>List0EBE_CFED
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    stz OBJ_SUBSTATE,x
@at0:
    rts

; @original HitBoxWhenNear101B 70:B0BC
; WHAT IT DOES: Within $60 dots of the player along X: hit-tested, state on (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
HitBoxWhenNear101B:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$60
    bcs @at0
    lda #$02
    sta OBJ_HITBOX_ON,x
    inc OBJ_STATE,x
@at0:
    rts

; @original StateOnWhenClose101D 71:C2CD
; WHAT IT DOES: Counts the state on once the player is within $70 along X and $30 along Y (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StateOnWhenClose101D:
.a8
.i8
    CALL VecDistanceXToPlayer
    cmp #$70
    bcs @at0
    CALL VecDistanceYToPlayer
    cmp #$30
    bcs @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original LoadAndStartC0_101D 71:C45C
; WHAT IT DOES: Loads the record and starts a kind $C0 object at its place in slot $1F (Stage 0A's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadAndStartC0_101D:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy #$1F
    CALL VecClearObjectInY
    lda #$C0
    CALL VecStartObjectAtPlace
    rts

; @disc load scene 5 0 67 69
; @disc bytes List10CC_B814 70:B814 25
; @original ListThenSubstate3_10CC 70:B801
; WHAT IT DOES: Plays the frame list at $B814; when it ends, substate 3 (secret stage 0A's overlay).
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenSubstate3_10CC:
.a8
.i8
    lda #<List10CC_B814
    sta <zTemp10
    lda #>List10CC_B814
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    lda #$03
    sta OBJ_SUBSTATE,x
@at0:
    rts

; @original SoundRestartSubstate10CC_455 70:BC55
; WHAT IT DOES: Sound $44, the animation restarted, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundRestartSubstate10CC_455:
.a8
.i8
    lda #$44
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @disc load stage 11
; @disc bytes FacePlayerInStates117D_496Turns 71:C4A7 6
; @original FacePlayerInStates117D_496 71:C496
; WHAT IT DOES: In the states the table at $C4A7 marks, turns the object by the player's side (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FacePlayerInStates117D_496:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerInStates117D_496Turns,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @disc bytes List117E_C8BE 71:C8BE 17
; @original ListThenMove117E_10F 71:C90F
; WHAT IT DOES: Plays the frame list at $C8BE, then moves the object.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenMove117E_10F:
.a8
.i8
    lda #>List117E_C8BE
    sta <zTemp11
    lda #<List117E_C8BE
    sta <zTemp10
    CALL VecStepObjectFrames
    JUMP VecApplyVelocity

; @disc bytes FacePlayerInStates117E_1AFTurns 71:C9C0 16
; @original FacePlayerInStates117E_1AF 71:C9AF
; WHAT IT DOES: In the states the table at $C9C0 marks, turns the object by the player's side (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FacePlayerInStates117E_1AF:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerInStates117E_1AFTurns,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @original StopOnLandingThen117E_24B 71:CA4B
; WHAT IT DOES: Falls with height 16; on landing the animation restarted and the state on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StopOnLandingThen117E_24B:
.a8
.i8
    lda #$10
    CALL VecStopOnLanding
    bcc @at0
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes FacePlayerInStates117F_296Turns 71:D2A7 16
; @original FacePlayerInStates117F_296 71:D296
; WHAT IT DOES: In the states the table at $D2A7 marks, turns the object by the player's side (Stage 0B's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
FacePlayerInStates117F_296:
.a8
.i8
    ldy OBJ_STATE,x
    lda FacePlayerInStates117F_296Turns,y
    beq @at0
    CALL VecSideOfPlayer
    and #$01
    sta OBJ_FACING_LEFT,x
@at0:
    rts

; @disc load stage 12
; @disc bytes LoadFrameByArg12D0Frames 6B:9CFD 4
; @original LoadFrameByArg12D0 6B:9CED
; WHAT IT DOES: Loads the record; the frame by the start argument's bit 0 (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrameByArg12D0:
.a8
.i8
    CALL VecLoadObjectRecord
    lda OBJ_START_ARG,x
    and #$01
    tay
    lda LoadFrameByArg12D0Frames,y
    sta OBJ_FRAME,x
    rts

; @original SpawnOnOddFrames12DB 70:B297
; WHAT IT DOES: Every other frame starts a kind $26 object at this place (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnOnOddFrames12DB:
.a8
.i8
    lda <zWaveCounter
    and #$01
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$26
    CALL VecStartObjectAtPlace
@at0:
    rts

; @original CountThenSound73_12DB 70:B2E6
; WHAT IT DOES: Counts OBJ_WORK_E; at zero sound $73 and the state on (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
CountThenSound73_12DB:
.a8
.i8
    dec OBJ_WORK_E,x
    bne @at0
    lda #$73
    CALL VecSoundCommand
    inc OBJ_STATE,x
@at0:
    rts

; @original LoadThenWaits12DB 70:B451
; WHAT IT DOES: Loads the record, OBJ_WORK_E $70 and OBJ_WORK_H $80 (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadThenWaits12DB:
.a8
.i8
    CALL VecLoadObjectRecord
    lda #$70
    sta OBJ_WORK_E,x
    lda #$80
    sta OBJ_WORK_H,x
    rts

; @original SoundRestartSubstate12DB_5B5 70:B5B5
; WHAT IT DOES: Sound $75, the animation restarted, substate on.
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SoundRestartSubstate12DB_5B5:
.a8
.i8
    lda #$75
    CALL VecSoundCommand
    stz OBJ_ANIM_STEP,x
    stz OBJ_ANIM_TIMER,x
    inc OBJ_SUBSTATE,x
    rts

; @disc bytes LoadFrameByWorkD12DDFrames 71:C06B 8
; @original LoadFrameByWorkD12DD 71:C059
; WHAT IT DOES: Loads the record; the frame by OBJ_WORK_D, OBJ_WORK_I 8 (Stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
LoadFrameByWorkD12DD:
.a8
.i8
    CALL VecLoadObjectRecord
    ldy OBJ_WORK_D,x
    lda LoadFrameByWorkD12DDFrames,y
    sta OBJ_FRAME,x
    lda #$08
    sta OBJ_WORK_I,x
    rts

; @disc bytes List12DD_C20A 71:C20A 5
; @original ListThenMove12DD_1FB 71:C1FB
; WHAT IT DOES: Plays the frame list at $C20A, then moves the object.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as the last call, compare or load left them.
ListThenMove12DD_1FB:
.a8
.i8
    lda #<List12DD_C20A
    sta <zTemp10
    lda #>List12DD_C20A
    sta <zTemp11
    CALL VecStepObjectFrames
    JUMP VecApplyVelocityX

; @original StartKind3DAt17_13FB 70:B3BC
; WHAT IT DOES: Starts a kind $3D object at this place in slot $11, substate on (secret stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StartKind3DAt17_13FB:
.a8
.i8
    ldy #$11
    CALL VecClearObjectInY
    lda #$3D
    CALL VecStartObjectAtPlace
    inc OBJ_SUBSTATE,x
    rts

; @original SpawnEveryFew13FB_63F 70:B63F
; WHAT IT DOES: On some counts of OBJ_WORK_D, starts a kind $41 object at this place (secret stage 0C's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnEveryFew13FB_63F:
.a8
.i8
    lda OBJ_WORK_D,x
    and #$01
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$41
    CALL VecStartObjectAtPlace
@at0:
    rts

; @disc load stage 14
; @disc bytes List161B_B399 70:B399 21
; @original ListThenStep161B_388 70:B388
; WHAT IT DOES: Plays the frame list at $B399; when it ends, the state stepped.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep161B_388:
.a8
.i8
    lda #<List161B_B399
    sta <zTemp10
    lda #>List161B_B399
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @disc bytes List161C_BC11 70:BC11 9
; @original ListThenStep161C_400 70:BC00
; WHAT IT DOES: Plays the frame list at $BC11; when it ends, the state stepped.
; HOW: The calls in turn.
; The frame lists are @disc tables of this file, and the list pointer is their native address.
; Entry: X object. Exit: as StepObjectFrames, or N and Z from the step.
ListThenStep161C_400:
.a8
.i8
    lda #<List161C_BC11
    sta <zTemp10
    lda #>List161C_BC11
    sta <zTemp11
    CALL VecStepObjectFrames
    bne @at0
    inc OBJ_STATE,x
@at0:
    rts

; @original MoveAndCount161D 71:C3D2
; WHAT IT DOES: Moves; every fourth count of OBJ_WORK_D the substate on (Stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
MoveAndCount161D:
.a8
.i8
    CALL VecApplyVelocity
    dec OBJ_WORK_D,x
    bne @at0
    lda #$04
    sta OBJ_WORK_D,x
    inc OBJ_SUBSTATE,x
@at0:
    rts

; @original StateOnWhenHitOrNear161D 71:C644
; WHAT IT DOES: Counts the state on once hit, or once the player is within $68 dots (Stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
StateOnWhenHitOrNear161D:
.a8
.i8
    lda OBJ_HIT_TAKEN,x
    bne @at0
    CALL VecDistanceXToPlayer
    cmp #$68
    bcs @at1
@at0:
    inc OBJ_STATE,x
@at1:
    rts

; @original SpawnAtRandom16CC 70:BD83
; WHAT IT DOES: One frame in 16 starts a kind $9B object at this place (secret stage 0E's overlay).
; HOW: The calls in turn.
; Entry: X object. Exit: as the last call, compare or load left them.
SpawnAtRandom16CC:
.a8
.i8
    CALL VecNextRandom
    and #$0F
    bne @at0
    CALL VecFindFreeSlotFrom30
    bcc @at0
    lda #$9B
    CALL VecStartObjectAtPlace
@at0:
    rts

