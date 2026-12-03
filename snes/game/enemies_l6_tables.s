; The object routines that go to a code address a table holds, by the object's state or OBJ_SUBSTATE:
; asm/rondo/object/enemies_l6_tables.s converted for the SA-1 (the four Stage 0 runs; the others of the file are
; other stages' overlays). Conventions: snes/game/player_input.s's head.
;
; The original copies the table's word for the index into zTemp00 and zTemp01 and jumps through them, so the
; handler is entered with A the word's high byte, Y the doubled index, the flags the last load's and C the
; doubling's, and the two bytes of zero page hold the handler's address on the PC Engine. The port keeps all
; of that as it is: the two bytes are loaded from the disc's table (<Name>Words, read when the program is built:
; tools/snes/logic/batch1data.py, which also holds each <Name>Targets, written here, to the words it is the
; table of) and the jump goes to the native handler by the same index: its address less one is pushed and the
; last instruction is an RTS. The handlers a table names that are not converted yet are pending
; (snes/game/pending.d/batch1.inc).
;
; The three tables whose handlers are other files' routines (enemies_l8_st13.s, stage_pickups.s) are reached by the
; original's indirect JMP, which the recorder takes as a call (measure.c: JMP (abs)); each handler's instructions are
; then the calls of the table routine's own recorded case.

.p816
.include "state.inc"
.include "huc.inc"
.include "batch1.inc"

.export JumpByStateTable025B545
.import StartPieceAtTopLeft, CountDownThenStartScripts, CountDownWithSound77, StepListMarksThenSound74AtC8
.import SpinOutThenLeave, SpinThenCountDownToState, SpinThenCountDownToPhase80, SpinThenCountPhaseDown
.import StepListThenBurstAtFrame18, SpinThenCountWordDown, HomeOnPointThenRingAndSound
.import JumpByStateTable025B545Words

.segment "CODE"
.a8
.i8

; @original JumpByStateTable025B545 70:B545
; WHAT IT DOES: Goes to the code a table at $B557 names for the object's state.
; HOW: The table's two bytes (the disc's words) go to zTemp00-01 and the code is entered through JumpByStateTable025B545Targets.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable025B545:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable025B545Targets+1,y
    pha
    lda JumpByStateTable025B545Targets,y
    pha
    lda JumpByStateTable025B545Words,y
    sta <zTemp00
    lda JumpByStateTable025B545Words+1,y
    sta <zTemp01
    rts

; The handlers by state, each less one for the RTS (batch1data.py checks them against the disc's table at $B557).
JumpByStateTable025B545Targets:
    .addr NEAR_StartPieceAtTopLeft-1, NEAR_CountDownThenStartScripts-1, NEAR_CountDownWithSound77-1
    .addr NEAR_StepListMarksThenSound74AtC8-1, NEAR_SpinOutThenLeave-1, NEAR_SpinThenCountDownToState-1
    .addr NEAR_SpinThenCountDownToPhase80-1, NEAR_SpinThenCountPhaseDown-1, NEAR_StepListThenBurstAtFrame18-1
    .addr NEAR_SpinThenCountWordDown-1, NEAR_HomeOnPointThenRingAndSound-1, JumpByPhaseTable025C068-1

.import StageDropStart, StageDropFly, StepListThenStartChannel85, StepListThenStopAnimation
.import StepListB995ThenWait, StepListThenStartType2D, StepListThenClearAnimation, StepListThenStartType2E
.import StepListThenSoundAndStartChannel86, SpiralOutWhileStepping, MoveXUntilPastLeftEdge
.import CountDownThenClearAndAdvanceSlot10, StartRiseAndSpawnRing, FallAlongListUntilGround
.import StepListCCThenMoveOrClear, LoadRecordThrowByNumber, FallThenTurnAtTimerEnd, StepListCBThenMoveOrClear
.import JumpByPhaseTable025C068Words, JumpByPhaseTable025C40DWords, JumpByStateTable025C51CWords
.export JumpByPhaseTable025C068, JumpByPhaseTable025C40D, JumpByStateTable025C51C

; @original JumpByPhaseTable025C068 70:B868
; WHAT IT DOES: Goes to the code a table at $B87A names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes (the disc's words) go to zTemp00-01 and the code is entered through JumpByPhaseTable025C068Targets.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable025C068:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable025C068Targets+1,y
    pha
    lda JumpByPhaseTable025C068Targets,y
    pha
    lda JumpByPhaseTable025C068Words,y
    sta <zTemp00
    lda JumpByPhaseTable025C068Words+1,y
    sta <zTemp01
    rts

; The handlers by OBJ_SUBSTATE, each less one for the RTS (batch1data.py checks them against the disc's table at $B87A).
JumpByPhaseTable025C068Targets:
    .addr NEAR_StageDropStart-1, NEAR_StageDropFly-1, NEAR_StepListThenStartChannel85-1
    .addr NEAR_StepListThenStopAnimation-1, NEAR_StepListB995ThenWait-1, NEAR_StepListThenStartType2D-1
    .addr NEAR_StepListThenClearAnimation-1, NEAR_StepListThenStartType2E-1, NEAR_StepListThenSoundAndStartChannel86-1
    .addr NEAR_SpiralOutWhileStepping-1, NEAR_MoveXUntilPastLeftEdge-1, NEAR_CountDownThenClearAndAdvanceSlot10-1

; @original JumpByPhaseTable025C40D 70:BC0D
; WHAT IT DOES: Goes to the code a table at $BC1F names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes (the disc's words) go to zTemp00-01 and the code is entered through JumpByPhaseTable025C40DTargets.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable025C40D:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable025C40DTargets+1,y
    pha
    lda JumpByPhaseTable025C40DTargets,y
    pha
    lda JumpByPhaseTable025C40DWords,y
    sta <zTemp00
    lda JumpByPhaseTable025C40DWords+1,y
    sta <zTemp01
    rts

; The handlers by OBJ_SUBSTATE, each less one for the RTS (batch1data.py checks them against the disc's table at $BC1F).
JumpByPhaseTable025C40DTargets:
    .addr NEAR_StartRiseAndSpawnRing-1, NEAR_FallAlongListUntilGround-1, NEAR_StepListCCThenMoveOrClear-1

; @original JumpByStateTable025C51C 70:BD1C
; WHAT IT DOES: Goes to the code a table at $BD2E names for the object's state.
; HOW: The table's two bytes (the disc's words) go to zTemp00-01 and the code is entered through JumpByStateTable025C51CTargets.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable025C51C:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable025C51CTargets+1,y
    pha
    lda JumpByStateTable025C51CTargets,y
    pha
    lda JumpByStateTable025C51CWords,y
    sta <zTemp00
    lda JumpByStateTable025C51CWords+1,y
    sta <zTemp01
    rts

; The handlers by state, each less one for the RTS (batch1data.py checks them against the disc's table at $BD2E).
JumpByStateTable025C51CTargets:
    .addr NEAR_LoadRecordThrowByNumber-1, NEAR_FallThenTurnAtTimerEnd-1, NEAR_StepListCBThenMoveOrClear-1

; ---- the routines of asm/rondo/object/enemies_l6_tables.s the first conversion did not reach ----
.export JumpByStateTable051A190, JumpByStateTable051B225, JumpByPhaseTable051B350, JumpByPhaseTable051B5B5
.export JumpByStateTable05CB1CF, JumpByPhaseTable05CB212, JumpByPhaseTable05CB4B8, JumpByStateTable05CC0E9
.export JumpByStateTable072B1B1, JumpByStateTable072B24C, JumpByPhaseTable072C004, JumpByStateTable072C763
.export JumpByStateTable088A304, JumpByStateTable088A4E4, JumpByPhaseTable088B06C, JumpByStateTable093C3FF
.export JumpByStateTable093C4E5, JumpByStateTable09EB7D3, JumpByStateTable09EC18D, JumpByStateTable0B4A4DC
.export JumpByStateTable0B4A573, JumpByStateTable0B4B64C, JumpByPhaseTable0B4C0D7, JumpByPhaseTable0B4C42F
.export JumpByStateTable0B4D08F, JumpByStateTable0BFC12B, JumpByStateTable0CAB12F, JumpByPhaseTable0CAB4D7
.export JumpByStateTable0CAC47A, JumpByStateTable0CAC59D, JumpByStateTable0CAC6C3, JumpByPhaseTable0E0B16C
.export JumpByStateTable0F6B3EC, JumpByStateTable0F6C3C0, NextSubstate0CAB755

.segment "CODE"
.a8
.i8

; @original JumpByStateTable051A190 70:A990
; WHAT IT DOES: Goes to the code a table at $A9A2 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable051A190:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable051A190Handlers,y
    sta <zTemp00
    lda JumpByStateTable051A190Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable051B225 70:B225
; WHAT IT DOES: Goes to the code a table at $B237 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable051B225:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable051B225Handlers,y
    sta <zTemp00
    lda JumpByStateTable051B225Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable051B350 70:B350
; WHAT IT DOES: Goes to the code a table at $B362 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable051B350:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable051B350Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable051B350Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable051B5B5 70:B5B5
; WHAT IT DOES: Goes to the code a table at $B5C7 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable051B5B5:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable051B5B5Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable051B5B5Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable05CB1CF 70:B1CF
; WHAT IT DOES: Goes to the code a table at $B1E1 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable05CB1CF:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable05CB1CFHandlers,y
    sta <zTemp00
    lda JumpByStateTable05CB1CFHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable05CB212 70:B212
; WHAT IT DOES: Goes to the code a table at $B224 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable05CB212:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable05CB212Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable05CB212Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable05CB4B8 70:B4B8
; WHAT IT DOES: Goes to the code a table at $B4CA names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable05CB4B8:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable05CB4B8Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable05CB4B8Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable05CC0E9 70:B8E9
; WHAT IT DOES: Goes to the code a table at $B8FB names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable05CC0E9:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable05CC0E9Handlers,y
    sta <zTemp00
    lda JumpByStateTable05CC0E9Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable072B1B1 70:B1B1
; WHAT IT DOES: Goes to the code a table at $B1C3 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable072B1B1:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable072B1B1Handlers,y
    sta <zTemp00
    lda JumpByStateTable072B1B1Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable072B24C 70:B24C
; WHAT IT DOES: Goes to the code a table at $B25E names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable072B24C:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable072B24CHandlers,y
    sta <zTemp00
    lda JumpByStateTable072B24CHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable072C004 70:B804
; WHAT IT DOES: Goes to the code a table at $B816 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable072C004:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable072C004Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable072C004Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable072C763 70:BF63
; WHAT IT DOES: Goes to the code a table at $BF75 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable072C763:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable072C763Handlers,y
    sta <zTemp00
    lda JumpByStateTable072C763Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable088A304 70:AB04
; WHAT IT DOES: Goes to the code a table at $AB16 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable088A304:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable088A304Handlers,y
    sta <zTemp00
    lda JumpByStateTable088A304Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable088A4E4 70:ACE4
; WHAT IT DOES: Goes to the code a table at $ACF6 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable088A4E4:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable088A4E4Handlers,y
    sta <zTemp00
    lda JumpByStateTable088A4E4Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable088B06C 70:B06C
; WHAT IT DOES: Goes to the code a table at $B07E names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable088B06C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable088B06CHandlers,y
    sta <zTemp00
    lda JumpByPhaseTable088B06CHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable093C3FF 70:BBFF
; WHAT IT DOES: Goes to the code a table at $BC11 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable093C3FF:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable093C3FFHandlers,y
    sta <zTemp00
    lda JumpByStateTable093C3FFHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable093C4E5 70:BCE5
; WHAT IT DOES: Goes to the code a table at $BCF7 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable093C4E5:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable093C4E5Handlers,y
    sta <zTemp00
    lda JumpByStateTable093C4E5Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable09EB7D3 70:B7D3
; WHAT IT DOES: Goes to the code a table at $B7E5 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable09EB7D3:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable09EB7D3Handlers,y
    sta <zTemp00
    lda JumpByStateTable09EB7D3Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable09EC18D 70:B98D
; WHAT IT DOES: Goes to the code a table at $B99F names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable09EC18D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable09EC18DHandlers,y
    sta <zTemp00
    lda JumpByStateTable09EC18DHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0B4A4DC 70:ACDC
; WHAT IT DOES: Goes to the code a table at $ACEE names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4A4DC:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0B4A4DCHandlers,y
    sta <zTemp00
    lda JumpByStateTable0B4A4DCHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0B4A573 70:AD73
; WHAT IT DOES: Goes to the code a table at $AD85 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4A573:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0B4A573Handlers,y
    sta <zTemp00
    lda JumpByStateTable0B4A573Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0B4B64C 70:B64C
; WHAT IT DOES: Goes to the code a table at $B65E names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4B64C:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0B4B64CHandlers,y
    sta <zTemp00
    lda JumpByStateTable0B4B64CHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable0B4C0D7 70:B8D7
; WHAT IT DOES: Goes to the code a table at $B8E9 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0B4C0D7:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable0B4C0D7Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable0B4C0D7Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable0B4C42F 70:BC2F
; WHAT IT DOES: Goes to the code a table at $BC41 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0B4C42F:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable0B4C42FHandlers,y
    sta <zTemp00
    lda JumpByPhaseTable0B4C42FHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0B4D08F 70:C08F
; WHAT IT DOES: Goes to the code a table at $C0A1 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0B4D08F:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0B4D08FHandlers,y
    sta <zTemp00
    lda JumpByStateTable0B4D08FHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0BFC12B 70:B92B
; WHAT IT DOES: Goes to the code a table at $B93D names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0BFC12B:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0BFC12BTable,y
    sta <zTemp00
    lda JumpByStateTable0BFC12BTable+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0CAB12F 70:B12F
; WHAT IT DOES: Goes to the code a table at $B141 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAB12F:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0CAB12FHandlers,y
    sta <zTemp00
    lda JumpByStateTable0CAB12FHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable0CAB4D7 70:B4D7
; WHAT IT DOES: Goes to the code a table at $B4E9 names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0CAB4D7:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable0CAB4D7Handlers,y
    sta <zTemp00
    lda JumpByPhaseTable0CAB4D7Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0CAC47A 70:BC7A
; WHAT IT DOES: Goes to the code a table at $BC8C names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAC47A:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0CAC47AHandlers,y
    sta <zTemp00
    lda JumpByStateTable0CAC47AHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0CAC59D 70:BD9D
; WHAT IT DOES: Goes to the code a table at $BDAF names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAC59D:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0CAC59DHandlers,y
    sta <zTemp00
    lda JumpByStateTable0CAC59DHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0CAC6C3 70:BEC3
; WHAT IT DOES: Goes to the code a table at $BED5 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0CAC6C3:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0CAC6C3Handlers,y
    sta <zTemp00
    lda JumpByStateTable0CAC6C3Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByPhaseTable0E0B16C 70:B16C
; WHAT IT DOES: Goes to the code a table at $B17E names for the object's OBJ_SUBSTATE.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled OBJ_SUBSTATE.
JumpByPhaseTable0E0B16C:
.a8
.i8
    lda OBJ_SUBSTATE,x
    asl a
    tay
    lda JumpByPhaseTable0E0B16CHandlers,y
    sta <zTemp00
    lda JumpByPhaseTable0E0B16CHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0F6B3EC 70:B3EC
; WHAT IT DOES: Goes to the code a table at $B3FE names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0F6B3EC:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0F6B3ECHandlers,y
    sta <zTemp00
    lda JumpByStateTable0F6B3ECHandlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original JumpByStateTable0F6C3C0 70:BBC0
; WHAT IT DOES: Goes to the code a table at $BBD2 names for the object's state.
; HOW: The table's two bytes go to zTemp00-01 and the code is jumped through them.
; Entry: X object. Exit: as the code jumped to; A the high byte, Y the doubled state.
JumpByStateTable0F6C3C0:
.a8
.i8
    lda OBJ_STATE,x
    asl a
    tay
    lda JumpByStateTable0F6C3C0Handlers,y
    sta <zTemp00
    lda JumpByStateTable0F6C3C0Handlers+1,y
    sta <zTemp01
    jmp (ZeroPage)

; @original NextSubstate0CAB755 70:B755
; WHAT IT DOES: A handler of secret stage 07's overlay that the disassembly has no routine for (the bytes at 70:B755:
; INC, RTS): goes to the next OBJ_SUBSTATE.
; HOW: Read from the disc image (the disassembly lists no routine here).
; Entry: X object. Exit: the new substate's N and Z.
NextSubstate0CAB755:
.a8
.i8
    inc OBJ_SUBSTATE,x
    rts

; @disc load scene 21
; @disc code JumpByStateTable051A190Handlers 70:A9A2 4 map=4000:69,6000:6A
; @disc code JumpByStateTable051B225Handlers 70:B237 4 map=4000:69,6000:6A pick=B264:SetFirstObjectTimersThenCount
; @disc code JumpByPhaseTable051B350Handlers 70:B362 3 map=4000:69,6000:6A
; @disc code JumpByPhaseTable051B5B5Handlers 70:B5C7 3 map=4000:69,6000:6A pick=B5CD:StartPieceAtNextSlot,B648:StepListB66BToState2
; @disc load scene 24
; @disc code JumpByStateTable05CB1CFHandlers 70:B1E1 7 map=4000:69,6000:6A pick=B212:JumpByPhaseTable05CB212,B680:JumpByPhaseTable05CB680
; @disc code JumpByPhaseTable05CB212Handlers 70:B224 7 map=4000:69,6000:6A pick=B296:WaitForScreenByte2,B2C6:StepListFallAndSwing
; @disc code JumpByPhaseTable05CB4B8Handlers 70:B4CA 6 map=4000:69,6000:6A pick=B59A:StepListSlowDownThenPickRandom,B648:StepListThenBurstAtFrame14
; @disc code JumpByStateTable05CC0E9Handlers 70:B8FB 6 map=4000:69,6000:6A pick=B934:StepListBounceOffFloorAtRandom,BA04:StepListThenClearWhenEnded
; @disc load scene 27
; @disc code JumpByStateTable072B1B1Handlers 70:B1C3 4 map=4000:69,6000:6A pick=B219:FallingPieceStep
; @disc code JumpByStateTable072B24CHandlers 70:B25E 4 map=4000:69,6000:6A pick=B264:StartLevelPiece
; @disc code JumpByPhaseTable072C004Handlers 70:B816 11 map=4000:69,6000:6A pick=B89C:OrbitingObject,B980:StepFallingPieceStream,BB29:StepThenStop
; @disc code JumpByStateTable072C763Handlers 70:BF75 4 map=4000:69,6000:6A pick=BFAA:DropAndBurst
; @disc load scene 33
; @disc code JumpByStateTable088A304Handlers 70:AB16 4 map=4000:69,6000:6A
; @disc code JumpByStateTable088A4E4Handlers 70:ACF6 4 map=4000:69,6000:6A
; @disc code JumpByPhaseTable088B06CHandlers 70:B07E 3 map=4000:69,6000:6A pick=B084:StartFallWithFrame21,B098:FallThenSoundAtPeak
; @disc load scene 36
; @disc code JumpByStateTable093C3FFHandlers 70:BC11 4 map=4000:69,6000:6A pick=BC74:CountdownSoundThenFollowParent
; @disc code JumpByStateTable093C4E5Handlers 70:BCF7 4 map=4000:69,6000:6A pick=BCFD:StartSidewaysAndSpawn29B,BD34:CountdownSoundThenNextState
; @disc load scene 39
; @disc code JumpByStateTable09EB7D3Handlers 70:B7E5 4 map=4000:69,6000:6A pick=B811:CountdownNextStateC
; @disc code JumpByStateTable09EC18DHandlers 70:B99F 5 map=4000:69,6000:6A pick=B9A5:StartKickedPiece,B9BF:FallStepAndLeave
; @disc load scene 45
; @disc code JumpByStateTable0B4A4DCHandlers 70:ACEE 4 map=4000:69,6000:6A
; @disc code JumpByStateTable0B4A573Handlers 70:AD85 3 map=4000:69,6000:6A pick=AE50:ClearWhenHurtThenWait
; @disc code JumpByStateTable0B4B64CHandlers 70:B65E 17 map=4000:69,6000:6A pick=B690:CountDownThenDrawAndSpawnRing,B76E:FallThenSoundAtGround,B79B:CountDownThenHopTowardPlayer,B851:StepListThenPickStateByLuck,BC09:StepListThenState5,B99B:ListSpit0B4C,BCDB:JumpByPhaseKeepingPoint0B4C4DB
; @disc code JumpByPhaseTable0B4C0D7Handlers 70:B8E9 3 map=4000:69,6000:6A pick=B95F:StepListFallThenSoundAtGround
; @disc code JumpByPhaseTable0B4C42FHandlers 70:BC41 3 map=4000:69,6000:6A pick=BC6F:StepListFallThenCountLandings
; @disc code JumpByStateTable0B4D08FHandlers 71:C0A1 4 map=4000:69,6000:6A pick=C0E5:ListFallMove0B4D
; @disc load scene 48
; @disc bytes JumpByStateTable0BFC12BTable 70:B93D 16
; @disc load scene 51
; @disc code JumpByStateTable0CAB12FHandlers 70:B141 5 map=4000:69,6000:6A pick=B175:FallingWithGravity
; @disc code JumpByPhaseTable0CAB4D7Handlers 70:B4E9 17 map=4000:69,6000:6A pick=B5CD:StepThenWaitLonger,B640:StepThenRest,B687:SinkWhenPartnerGone,B6AB:SinkAndShootThenRestart,B722:SinkThenRestart,B5A0:ResetToStateThree
; @disc code JumpByStateTable0CAC47AHandlers 70:BC8C 4 map=4000:69,6000:6A
; @disc code JumpByStateTable0CAC59DHandlers 70:BDAF 4 map=4000:69,6000:6A pick=BDB5:StartFallingSpark,BDE5:TrackThenAimAtPlayer
; @disc code JumpByStateTable0CAC6C3Handlers 70:BED5 5 map=4000:69,6000:6A pick=BEDD:StartFromTable,BEFA:CountdownNextStateD
; @disc load scene 57
; @disc code JumpByPhaseTable0E0B16CHandlers 70:B17E 3 map=4000:69,6000:6A pick=B184:FallThenStopForRaster,B19A:StepListB1BAThenSound
; @disc load scene 63
; @disc code JumpByStateTable0F6B3ECHandlers 70:B3FE 8 map=4000:69,6000:6A pick=B415:ClearFourAtScreen2,B633:JumpByPhaseTable0F6B633
; @disc code JumpByStateTable0F6C3C0Handlers 70:BBD2 15 map=4000:69,6000:6A pick=BC4D:LoadRecordFrame24,BCFA:ChaseOrLeap0F6C,BFCA:LandThenChooseHop0F6C,C164:LeapFromPlayer0F6D
