; asm/rondo/system/stage_start.s: the start of each stage overlay's lists converted for the SA-1
; Conventions: snes/game/player_input.s head; snes/game/huc.inc. Each overlay's tables are read from its disc image
; (the @disc lines: scene 5, character 0, then the stage's two scenes).

.p816
.include "state.inc"
.include "huc.inc"

.export StartStageLists024D, StartStageListsB, StartStageListsC, StartStageListsD, StartStageListsE, StartStageListsF
.export StartStageListsG, StartStageListsH, StartStageListsI, StartStageListsJ, StartStageListsK, StartStageListsL
.export StartStageListsM, StartStageListsN, StartStageListsO, StartStageListsP, StartStageListsQ, StartStageListsR
.export StartStageListsS, StartStageListsT, StartStageListsU, StartStageListsV, StartStageListsW

.segment "CODE"
.a8
.i8

; @disc load scene 5 0 16 18
; @disc bytes StageListByStep 6B:9B86 8
; @disc bytes StageScriptByStep 6B:9B8E 16

; @original StartStageLists 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageLists024D:                ; Stage 0's program (024D); StartStageLists chooses the loaded program's copy (stage_program_dispatch.s)
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStep,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageLists
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStep,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 19 21
; @disc bytes StageListByStepB 6B:9C12 8
; @disc bytes StageScriptByStepB 6B:9C1A 6

; @original StartStageListsB 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9C12 and $9C1A.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsB:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepB,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsB
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepB,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 22 24
; @disc bytes StageListByStepC 6B:9E6D 8
; @disc bytes StageScriptByStepC 6B:9E75 2

; @original StartStageListsC 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9E6D and $9E75.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsC:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepC,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsC
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepC,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 25 27
; @disc bytes StageListByStepD 6B:9F31 8
; @disc bytes StageScriptByStepD 6B:9F39 2

; @original StartStageListsD 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9F31 and $9F39.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsD:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepD,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsD
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepD,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 28 30
; @disc bytes StageListByStepE 6B:9CC6 4
; @disc bytes StageScriptByStepE 6B:9CCA 8

; @original StartStageListsE 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9CC6 and $9CCA.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsE:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepE,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsE
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepE,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 31 33
; @disc bytes StageListByStepF 6B:9E61 1
; @disc bytes StageScriptByStepF 6B:9E62 2

; @original StartStageListsF 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9E61 and $9E62.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsF:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepF,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsF
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepF,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 34 36
; @disc bytes StageListByStepG 6B:9CC3 8
; @disc bytes StageScriptByStepG 6B:9CCB 6

; @original StartStageListsG 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9CC3 and $9CCB.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsG:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepG,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsG
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepG,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 37 39
; @disc bytes StageListByStepH 6B:9EA8 1
; @disc bytes StageScriptByStepH 6B:9EA9 2

; @original StartStageListsH 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9EA8 and $9EA9.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsH:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepH,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsH
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepH,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 40 42
; @disc bytes StageListByStepI 6B:9C9C 8
; @disc bytes StageScriptByStepI 6B:9CA4 8

; @original StartStageListsI 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9C9C and $9CA4.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsI:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepI,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsI
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepI,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 43 45
; @disc bytes StageListByStepJ 6B:9E73 1
; @disc bytes StageScriptByStepJ 6B:9E74 2

; @original StartStageListsJ 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9E73 and $9E74.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsJ:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepJ,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsJ
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepJ,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 46 48
; @disc bytes StageListByStepK 6B:9CBB 3
; @disc bytes StageScriptByStepK 6B:9CBE 6

; @original StartStageListsK 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9CBB and $9CBE.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsK:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepK,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsK
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepK,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 49 51
; @disc bytes StageListByStepL 6B:9E76 1
; @disc bytes StageScriptByStepL 6B:9E77 2

; @original StartStageListsL 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9E76 and $9E77.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsL:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepL,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsL
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepL,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 52 54
; @disc bytes StageListByStepM 6B:9CDB 4
; @disc bytes StageScriptByStepM 6B:9CDF 8

; @original StartStageListsM 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9CDB and $9CDF.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsM:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepM,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsM
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepM,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 55 57
; @disc bytes StageListByStepN 6B:9EA4 1
; @disc bytes StageScriptByStepN 6B:9EA5 2

; @original StartStageListsN 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9EA4 and $9EA5.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsN:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepN,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsN
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepN,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 58 60
; @disc bytes StageListByStepO 6B:9DEA 4
; @disc bytes StageScriptByStepO 6B:9DEE 8

; @original StartStageListsO 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9DEA and $9DEE.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsO:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepO,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsO
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepO,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 61 63
; @disc bytes StageListByStepP 6B:9F19 1
; @disc bytes StageScriptByStepP 6B:9F1A 2

; @original StartStageListsP 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9F19 and $9F1A.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsP:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepP,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsP
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepP,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 64 66
; @disc bytes StageListByStepQ 6B:9C6C 3
; @disc bytes StageScriptByStepQ 6B:9C6F 6

; @original StartStageListsQ 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9C6C and $9C6F.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsQ:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepQ,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsQ
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepQ,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 67 69
; @disc bytes StageListByStepR 6B:9F03 1
; @disc bytes StageScriptByStepR 6B:9F04 2

; @original StartStageListsR 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9F03 and $9F04.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsR:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepR,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsR
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepR,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 70 72
; @disc bytes StageListByStepS 6B:9C65 6
; @disc bytes StageScriptByStepS 6B:9C6B 12

; @original StartStageListsS 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9C65 and $9C6B.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsS:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepS,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsS
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepS,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 73 75
; @disc bytes StageListByStepT 6B:9F27 8
; @disc bytes StageScriptByStepT 6B:9F2F 6

; @original StartStageListsT 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9F27 and $9F2F.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsT:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepT,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsT
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepT,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 79 81
; @disc bytes StageListByStepU 6B:9C9C 3
; @disc bytes StageScriptByStepU 6B:9C9F 6

; @original StartStageListsU 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9C9C and $9C9F.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsU:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepU,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsU
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepU,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 82 84
; @disc bytes StageListByStepV 6B:9F3F 1
; @disc bytes StageScriptByStepV 6B:9F40 2

; @original StartStageListsV 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9F3F and $9F40.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsV:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepV,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageLists16BD       ; 16BD's own copy at $9277 (its table $9F43); the decompilation's label ExpandStageListsU is 160D's
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepV,x
    ldx #$06
    JUMP VecStartScriptSlotKind1

; @disc load scene 5 0 85 87
; @disc bytes StageListByStepW 6B:9EA0 1
; @disc bytes StageScriptByStepW 6B:9EA1 2

; @original StartStageListsW 6B:88B1
; WHAT IT DOES: Starts the stage's lists: the list channel for the section, the section's stage
; lists built into the list buffer, and the section's script in script slot 6.
; HOW: Clears the list channels, starts channel 0 as kind 2 with the list the overlay's table
; names for zField82, builds the section's lists, then starts slot 6 with the script from the
; overlay's second table at twice zField82 plus the character.
; The same code as StartStageLists; this overlay's tables are at $9EA0 and $9EA1.
; Entry: nothing. Exit: A and Y the script, X 6, N and Z from it, C and V from the table
; index add.
StartStageListsW:
.a8
.i8
    CALL VecClearListChannels
    ldx <zField82
    lda StageListByStepW,x
    CALL VecStartListChannel0Kind2
    CALL ExpandStageListsV
    lda <zField82
    asl a
    clc
    adc <zCharacter
    tax
    lda StageScriptByStepW,x
    ldx #$06
    JUMP VecStartScriptSlotKind1
