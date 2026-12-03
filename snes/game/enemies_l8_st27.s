; The first boss's frame routines, part four: asm/rondo/object/enemies_l8_st27.s converted for the SA-1 (the
; routines Stage 0 runs). Conventions: snes/game/player_input.s's head; snes/game/batch1.inc.

.p816
.include "state.inc"
.include "huc.inc"
.include "batch1.inc"

.export BossFrameRoutines, SpawnRowsWhenScrollAtZero

.import SetBossFixedFields, StepVerticalScrollTable, SetTimerThenNextState, SwingByCosineFromState0B
.import EnterState0BWhenFlagged, StartRandomScriptWhenFlagged, PushPlayerWhenFlagged, HitSoundThenSpawnPieces
.import JumpByStateTable025B545, SpawnStageObjectsRows34

.segment "CODE"
.a8
.i8

; @original BossFrameRoutines 70:B471
; WHAT IT DOES: The boss's frame: OBJ_WORK_F up, then the swing, the entry of state $0B, the random script, the
; push, the hit sound and pieces, and the state's own routine.
; HOW: A memory increment and seven calls.
; Entry: X object. Exit: as JumpByStateTable025B545 leaves them.
BossFrameRoutines:
    .a8
    .i8
    inc OBJ_WORK_F,x
    CALL SwingByCosineFromState0B
    CALL EnterState0BWhenFlagged
    CALL StartRandomScriptWhenFlagged
    CALL PushPlayerWhenFlagged
    CALL HitSoundThenSpawnPieces
    CALL JumpByStateTable025B545
    rts

; @original SpawnRowsWhenScrollAtZero 70:B09F
; WHAT IT DOES: Sets the fixed fields, steps the scroll table and clears the scroll step ScrollStepXHi+1; when
; the scroll's X (high and low bytes of layer 1) is 0 sets the game's sub-mode 5, lowers slot 0's OBJ_WORK_E,
; sets PlayerStartPose 1, clears bit 0 of zField8E, spawns the stage's objects of rows 3 and 4
; (SpawnStageObjectsRows34) and goes to the next state; otherwise raises the step.
; HOW: SetBossFixedFields, StepVerticalScrollTable, loads, an ORA, RMB_KEEP (A and the flags kept, as the ScrollX's second word is zero-tested by one 16-bit load (Z, the only flag read); the lone high-byte store and INC of ScrollStepX stay bytes.
; original's RMB), SpawnStageObjectsRows34 between a PHX and a PLX, a tail jump into SetTimerThenNextState.
; Entry: X object. Exit: as SetTimerThenNextState, or the step's INC.
SpawnRowsWhenScrollAtZero:
    .a8
    .i8
    CALL SetBossFixedFields
    CALL StepVerticalScrollTable
    stz ScrollStepX+3
    rep #$20
    .a16
    lda ScrollX+2               ; ScrollX's second word: zero test (Z)
    sep #$20
    .a8
    bne @raise
    lda #$05
    sta zGameSubMode
    dec OBJ_WORK_E
    lda #$01
    sta PlayerStartPose
    RMB_KEEP 0, <zField8E
    phx
    CALL SpawnStageObjectsRows34
    plx
    JUMP SetTimerThenNextState
@raise:
    inc ScrollStepX+3
    rts


; ---- Routines added to complete the file: asm/rondo/object/enemies_l8_st27.s converted for the SA-1 ----

.include "slot.inc"
.export BossFrameRoutinesC, BossFrameRoutinesB, HurtSoundsThenRunTable, BossFrameRoutinesD, HitBoxRowByFrameKind

; @original BossFrameRoutinesC 70:B13F
; WHAT IT DOES: One frame of the boss of overlay 05CB: counts OBJ_WORK_D up, runs FlagThenHitsCompare,
; EnterState5WhenFlagged and the code the state table names (JumpByStateTable05CB1CF); then, when OBJ_WORK_G and the
; frame are not 0, starts the list that the table at $B169 names for the frame less 1 (plus $81) on channel 5.
; HOW: An INC, three calls, a table read, StartListChannelKind2 between a PHX and a PLX. The 65816 form: tables read
; from the disc (@disc).
; Entry: X object. Exit: as the last instruction that ran.
BossFrameRoutinesC:
    .a8
    .i8
    inc OBJ_WORK_D,x
    CALL FlagThenHitsCompare
    CALL EnterState5WhenFlagged
    CALL JumpByStateTable05CB1CF
    lda OBJ_WORK_G,x
    bne @at0
    lda OBJ_FRAME,x
    beq @at0
    sec
    sbc #$01
    tay
    lda BossFrameRoutinesCTerms,y
    beq @at0
    phx
    clc
    adc #$81
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@at0:
    rts

; @original BossFrameRoutinesB 70:B556
; WHAT IT DOES: One frame of the boss of overlay 0B4B: counts OBJ_WORK_H up, runs FaceThePlayerByStateTable,
; StateTableHurtFlag, EnterState0FWhenFlagged, HitBoxByFrameTable and the code the state table names
; (JumpByStateTable0B4B64C); then, when OBJ_WORK_I is set, starts the list $83 plus the frame less 1 on channel 5.
; HOW: An INC, five calls, StartListChannelKind2 between a PHX and a PLX.
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran.
BossFrameRoutinesB:
    .a8
    .i8
    inc OBJ_WORK_H,x
    CALL FaceThePlayerByStateTable
    CALL StateTableHurtFlag
    CALL EnterState0FWhenFlagged
    CALL HitBoxByFrameTable
    CALL JumpByStateTable0B4B64C
    lda OBJ_WORK_I,x
    beq @at0
    phx
    lda OBJ_FRAME,x
    sec
    sbc #$01
    clc
    adc #$83
    ldx #$05
    CALL VecStartListChannelKind2
    plx
@at0:
    rts

; @original HurtSoundsThenRunTable 70:B38E
; WHAT IT DOES: Runs SoundWhenHurtThenFlag and SoundAndState6WhenFlagged and then the code the state table names
; (JumpByStateTable0F6B3EC).
; HOW: Three calls.
; Entry: X object, Y kept for the sounds. Exit: as the code the table names.
HurtSoundsThenRunTable:
    .a8
    .i8
    CALL SoundWhenHurtThenFlag
    CALL SoundAndState6WhenFlagged
    CALL JumpByStateTable0F6B3EC
    rts

; @original BossFrameRoutinesD 70:BB9C
; WHAT IT DOES: One frame of the boss of overlay 0F6C: runs EnterState0EWhenFlagged and FlashWhenHurtThenSound, the
; code the state table names (JumpByStateTable0F6C3C0) and, in the states the table at $BBB0 marks,
; HitBoxRowByFrameKind.
; HOW: Three calls, a table read, a call into the original code. The 65816 form: tables read from the disc (@disc).
; Entry: X object, Y kept for the sound. Exit: as the last instruction that ran. The call into HitBoxRowByFrameKind
; (0F6D:523) ran in no script; the draft stops there.
BossFrameRoutinesD:
    .a8
    .i8
    CALL EnterState0EWhenFlagged
    CALL FlashWhenHurtThenSound
    CALL JumpByStateTable0F6C3C0
    ldy OBJ_STATE,x
    lda BossFrameRoutinesDTable,y
    beq @at0
    jsr HitBoxRowByFrameKind
@at0:
    rts
    ; (14 bytes of table data the listing shows as code are read from the disc instead)

; @original HitBoxRowByFrameKind 71:C523
; WHAT IT DOES: Takes the hit box (OBJ_HITBOX_HALF_W, OBJ_HITBOX_HALF_H, OBJ_HITBOX_DX, OBJ_HITBOX_DY) from a four
; byte row of the table at $C575, the row the table at $C545 names for the object's frame (OBJ_FRAME).
; HOW: A read of the frame as Y, a table read, two shifts, four table reads and stores. The 65816 form: tables read
; from the disc (@disc).
; Entry: X object. Exit: A the last byte read, Y the row, C bit 6 of the kind, N and Z from A. The tables at $C545 and
; $C575 keep their address form until they have a name.
HitBoxRowByFrameKind:
    .a8
    .i8
    ldy OBJ_FRAME,x
    lda HitBoxRowByFrameKindTable,y
    asl a
    asl a
    tay
    lda HitBoxRowByFrameKindHitboxHalfW,y
    sta OBJ_HITBOX_HALF_W,x
    lda HitBoxRowByFrameKindHitboxHalfW+1,y
    sta OBJ_HITBOX_HALF_H,x
    lda HitBoxRowByFrameKindHitboxHalfW+2,y
    sta OBJ_HITBOX_DX,x
    lda HitBoxRowByFrameKindHitboxHalfW+3,y
    sta OBJ_HITBOX_DY,x
    rts

; ---- The disc's tables the added routines read (made by tools/snes/logic/gamegen.py at build time from these lines) ----
; @disc load stage 19
; @disc bytes BossFrameRoutinesCTerms 70:B169 64
; @disc load stage 26
; @disc bytes BossFrameRoutinesDTable 70:BBB0 16
; @disc bytes HitBoxRowByFrameKindTable 71:C545 48
; @disc bytes HitBoxRowByFrameKindHitboxHalfW 71:C575 16
