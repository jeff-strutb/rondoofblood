; The title overlay's mode steps: asm/rondo/menu/title_steps.s converted for the SA-1 (6B:8000 of scene 4): the entry and the step
; dispatch, the set-up, the screen and sound begins, the stage select, and the attract scene's steps. Conventions:
; snes/game/CONVENTIONS.md, snes/game/player_input.s's head.
;
; The code of the original's ModeDoneAdd (`inc zModeDone`, an address of attract.s's) is reached by JUMP, and the tail of the
; original's StageSelectStep runs into it; the stage select's two bytes live in the glyph buffer's place (StageMaskBuffer+$40,
; +$41, the original's $3B80 and $3B81). The script the attract scene goes on to ($9192) is this file's data TitleAttractScript:
; the pointer is stored with its bank (zScriptPtrBank; the script step is attract.s's). The video chip, BIOS and the sound
; driver are hardware: the names this file CALLs and does not define are in hw/title_steps.txt.

.p816
.include "state.inc"
.include "huc.inc"

StageSelectEntry = StageMaskBuffer+$40
StageSelectCharacter = StageMaskBuffer+$41

.export TitleEntry, TitleStep, TitleSetUp, TitleScreenStep, TitleScreenBegin, TitleSoundBegin, StageSelectStep
.export StageSelectMove, StageSelectToggleCharacter, StageSelectStage, AttractStep, AttractWaitStart, AttractStartCheck, AttractBlink

.segment "CODE"
.a8
.i8

; @original TitleEntry 6B:8000
; WHAT IT DOES: The title overlay's entry for a frame: runs TitleStep.
; HOW: A jump to TitleStep.
; WAITS: no.
; Entry: Y kept. Exit: as TitleStep.
; not checked: as TitleStep.
TitleEntry:
.a8
.i8
    jmp TitleStep

; @original TitleStep 6B:800F
; WHAT IT DOES: One frame of the title: the sub-mode's handler, by zGameSubMode's word in the table at
; $802E (sub-mode 0 is TitleSetUp, then the scroll in, the blinks, the wipe, a wait, the logo, its
; fades, a wait, its cycles, a wait, the last script, a wait and the end).
; HOW: Past the first sub-mode, with the backup file read and the title seen before, START (the joypad
; byte's bit 3) skips the title: zModeDone is counted down and it returns (A 8, N and Z from zModeDone,
; X, Y and C kept). Otherwise it reads zGameSubMode again, doubles it and jumps through the table. A word
; this overlay does not hold runs as the original code.
; WAITS: no.
; Entry: Y kept. Exit: as the handler leaves them.
; not checked: the START skip arm (the 3 bytes at 8024) has no draft code.
TitleStep:
.a8
.i8
    lda <zGameSubMode
    beq @at0
    lda TitleSaveRead
    beq @at0
    lda TitleSeen
    beq @at0
    lda BiosJoyTrigger
    and #$08
    beq @at0
    dec <zModeDone
    rts
@at0:
    lda <zGameSubMode
    asl a
    tax
    jmp (TitleSteps,x)

; @original TitleSetUp 6B:8048
; WHAT IT DOES: The title's first sub-mode: the music stopped, the backup file read (TitleSaveRead
; is set when it read without trouble), the screen's size set, the title's first list and script
; started, the raster effect on at line $10, and on to the next sub-mode.
; HOW: SoundStopAll, BackupRead, ex_scrsiz with 3, StartListChannel0Kind2 and StartScriptSlot0Kind1
; with 0, six stores, zGameSubMode counted up. A and X read back from the backup call reach no
; branch that a result other than 0 makes differ.
; WAITS: no.
; Entry: X the doubled sub-mode, Y kept. Exit: A $10 (the last load), X and Y 0, N and Z from the new
; sub-mode, C and V as ex_scrsiz leaves them.
; not checked: the draft only ran a backup read that returns 0; the other results are untraced.
TitleSetUp:
.a8
.i8
    CALL VecSoundStopAll
    CALL VecBackupRead
    tax
    beq @at0
    dec a
    bne @at1
    inx
    beq @at0
    bra @at1
@at0:
    lda #$01
    sta TitleSaveRead
@at1:
    lda #$03
    CALL BiosExScrSiz
    lda #$00
    CALL VecStartListChannel0Kind2
    lda #$00
    CALL VecStartScriptSlot0Kind1
    lda #$01
    sta <zRasterEffect
    stz ScrollX+2
    lda #$03
    sta ScrollX+3
    lda #$10
    sta <zRasterArg
    stz ScrollY+2
    stz ScrollY+3
    inc <zGameSubMode
    rts

; @original TitleScreenStep 6B:81F8
; WHAT IT DOES: One frame of the screen's setup: the handler zGameSubMode's word names in the table
; at $81FF (sub-mode 0 is TitleScreenBegin, 1 is TitleSoundBegin).
; HOW: Reads zGameSubMode, doubles it and jumps through the table. A word this overlay does not
; hold runs as the original code.
; WAITS: no.
; Entry: Y kept. Exit: as the handler leaves them.
; not checked: one case reaches the skip arm of TitleStep.
TitleScreenStep:
.a8
.i8
    lda <zGameSubMode
    asl a
    tax
    jmp (SetupSteps,x)

; @original TitleScreenBegin 6B:8205
; WHAT IT DOES: The screen's first sub-mode: the screen state cleared, the objects' fields at
; $2A68, $2A8A, $2A8B, $2A70 and $2A71 cleared, list 1 started on channel 0 as kind 2 and script 3
; on slot 0 as kind 1, zTitleBeginCleared and the script's step cleared, and on to the next sub-mode.
; HOW: ClearScreenState, five stores, the two starts, two stores and zGameSubMode counted up.
; WAITS: no.
; Entry: X the doubled sub-mode and Y kept (ClearScreenState saves them). Exit: A and Y 3, X 0, N and Z from the new sub-mode; C and V kept.
TitleScreenBegin:
.a8
.i8
    CALL VecClearScreenState
    stz OBJ_FRAME
    stz OBJ_FRAME+34
    stz OBJ_FRAME+35
    stz OBJ_FRAME+8
    stz OBJ_FRAME+9
    lda #$01
    CALL VecStartListChannel0Kind2
    lda #$03
    CALL VecStartScriptSlot0Kind1
    stz <zTitleBeginCleared
    stz <zWaitTimer4
    inc <zGameSubMode
    rts

; @original TitleSoundBegin 6B:822F
; WHAT IT DOES: The screen's second sub-mode: the sound reset pair at $3B80 cleared, sound command
; $FD sent, zGameSubMode counted up, zStage cleared, and zModeDone counted up (ModeDoneAdd).
; HOW: Two stores, SoundCommand, two more, then it branches into ModeDoneAdd.
; WAITS: no.
; Entry: X and Y as the caller's (passed to the sound command). Exit: as SoundCommand left A, X and Y,
; N and Z from zModeDone's new value, C and V as the command left them.
TitleSoundBegin:
.a8
.i8
    stz StageSelectEntry
    stz StageSelectCharacter
    lda #$FD
    CALL VecSoundCommand
    inc <zGameSubMode
    stz <zStage
    JUMP ModeDoneAdd

; @original StageSelectStep 6B:8240
; WHAT IT DOES: A frame of the stage select (title_steps.c).
; WAITS: no.
StageSelectStep:
.a8
.i8
    lda BiosJoyTrigger
    and #$09
    beq StageSelectMove
    lda StageSelectCharacter
    eor #$01
    ora StageSelectEntry
    beq StageSelectMove
    ldx StageSelectEntry
    lda StageSelectStages,x
    sta <zStage
    lda StageSelectCharacter
    sta <zCharacter
    tax
    lda StageSelectVoices,x
    CALL VecSoundCommand
    JUMP ModeDoneAdd

; @original StageSelectMove 6B:826A
; WHAT IT DOES: The stage select's pad (title_steps.c).
; WAITS: no.
StageSelectMove:
.a8
.i8
    lda BiosJoyTrigger
    and #$50
    bne StageSelectStage
    lda BiosJoyTrigger
    and #$A0
    rts

; @original StageSelectToggleCharacter 6B:8278
; WHAT IT DOES: Changes the stage select's character (title_steps.c).
; WAITS: no.
StageSelectToggleCharacter:
.a8
.i8
    lda StageSelectCharacter
    eor #$01
    sta StageSelectCharacter
    lda #$01
    CALL VecSoundCommand
    bra StageSelectStageDraw

; @original StageSelectStage 6B:8287
; WHAT IT DOES: Moves the stage select's entry and draws it (title_steps.c).
; WAITS: no.
StageSelectStage:
.a8
.i8
    pha
    lda #$01
    CALL VecSoundCommand
    pla
    and #$40
    beq @down
    inc StageSelectEntry
    lda StageSelectEntry
    cmp #$17
    bne StageSelectStageDraw
    stz StageSelectEntry
    bra StageSelectStageDraw
@down:
    dec StageSelectEntry
    bpl StageSelectStageDraw
    lda #$16
    sta StageSelectEntry
StageSelectStageDraw:
    lda StageSelectEntry
    asl a
    tax
    rep #$20
.a16
    lda StageSelectTexts,x
    sta <zTemp00
    sep #$20
.a8
    xba
    CALL DrawGlyphText
    rts

; @original AttractStep 6B:8700
; WHAT IT DOES: One frame of the attract scene: bank $07 plus zRamBaseBank mapped at MPR5, then the
; handler zGameSubMode's word names in the table at $870E: begin, wait for start, check start, (a sub-mode
; no script reached), the end count and the blink.
; HOW: reads zGameSubMode, doubles it and jumps through the table (the original's bank mapping first has no SNES counterpart).
; WAITS: yes, through AttractBegin and AttractEndCountdown, which reach ResetGameState.
; Entry: Y kept. Exit: as the handler leaves them.
AttractStep:
.a8
.i8
    ; (the original mapped its RAM bank zRamBaseBank + 7 at $A000 here, TAM #$20: the scene's data is in the cartridge's own memory on the SNES, nothing to map)
    lda <zGameSubMode
    asl a
    tax
    jmp (AttractSteps,x)

; @original AttractWaitStart 6B:8742
; WHAT IT DOES: An attract frame that waits for the file to have been read and START (the joypad byte's
; bit 3) pressed: the frame counted and the scene's script stepped; then, once the backup file is read
; and the button is down, the scene's script goes back to $9192, its counter to $FFFF, the sub-mode on,
; and the CD fades with type $0C. (The arm after the button is untraced.)
; HOW: AttractFrameTick, ScriptStep, TitleSaveRead and the joypad byte tested, the arm's stores, then a jump. Flags: none reproduced (A is loaded again by the next instructions).
; to cd_fade. 16-bit: a pointer or table word copied by one 16-bit load and store.
; WAITS: no.
; Entry: nothing. Exit, no start: A 0, N and Z set, the rest as ScriptStep left them.
; With start: as cd_fade leaves them.
AttractWaitStart:
.a8
.i8
    CALL AttractFrameTick
    CALL ScriptStep
    lda TitleSaveRead
    beq AttractStartCheckEnd
    lda BiosJoyTrigger
    and #$08
    beq AttractStartCheckEnd
    rep #$20
.a16
    lda #.loword(TitleAttractScript)
    sta <zScriptPtr
    sep #$20
.a8
    lda #^TitleAttractScript        ; the script's own bank (the data bank at this point need not be it)
    sta zScriptPtrBank
    lda #$FF
    sta <zWaitTimer3
    sta <zWaitTimer4
    inc <zGameSubMode
    lda #$0C
    JUMP BiosCdFade

; @original AttractStartCheck 6B:8769
; WHAT IT DOES: An attract frame in its second sub-mode: the frame counted and the script stepped; on the
; start button the scene's music is cut (sound command $7A), the counter set to $0080 with the blink's
; fields at $2758 to $2A71 cleared, and the sub-mode set to 5.
; HOW: AttractFrameTick, ScriptStep, the joypad byte's bit 3, SoundCommand, seven stores.
; WAITS: no.
; Entry: X the doubled sub-mode, Y kept. Exit, no start: A 0, N and Z set, the rest as ScriptStep left them.
; With start: A 5, N and Z clear, as SoundCommand leaves the rest.
; not checked: one case differs inside SoundDriverCommand (the sound driver's own frames).
AttractStartCheck:
.a8
.i8
    CALL AttractFrameTick
    CALL ScriptStep
    lda BiosJoyTrigger
    and #$08
    beq AttractStartCheckEnd
    lda #$7A
    CALL VecSoundCommand
    lda #$80
    sta <zWaitTimer3
    stz <zWaitTimer4
    stz OBJ_KIND+8
    stz OBJ_FRAME+8
    stz OBJ_KIND+9
    stz OBJ_FRAME+9
    lda #$05
    sta <zGameSubMode
AttractStartCheckEnd:
    rts

; @original AttractBlink 6B:8792
; WHAT IT DOES: The attract scene's last state before the end: every 16th frame, while its step is 0,
; flips the six low bits of the blink colour at $2A68; counts the frame counter down, and on 0 goes through
; three steps: the first clears the colour and starts script 8, the second starts script 9 (each with $40
; frames), the third counts zModeDone.
; HOW: zFrameTick's low nibble, the counter's low and high bytes (zWaitTimer3 and 4), StartScriptSlot0Kind2.
; WAITS: no.
; Entry: nothing. Exit: while counting, A the last byte loaded (or the colour), N and Z from the counter's
; new value, C kept. At a step, A and Y the script, X 0, C set. Third, A the step, N and Z from zModeDone's
; new value, C set when the step is 2 or more.
AttractBlink:
.a8
.i8
    lda <zFrameTick
    and #$0F
    bne @at0
    lda <zWaitTimer4
    bne @at0
    lda OBJ_FRAME
    eor #$3F
    sta OBJ_FRAME
@at0:
    dec <zWaitTimer3
    bne AttractStartCheckEnd
    inc <zWaitTimer4
    lda <zWaitTimer4
    cmp #$01
    beq @at1
    cmp #$02
    beq @at2
    inc <zModeDone
    rts
@at1:
    lda #$40
    sta <zWaitTimer3
    stz OBJ_FRAME
    lda #$08
    JUMP VecStartScriptSlot0Kind2
@at2:
    lda #$40
    sta <zWaitTimer3
    lda #$09
    JUMP VecStartScriptSlot0Kind2

; @disc load scene 4
; @disc code TitleSteps 6B:802E 13
; @disc code SetupSteps 6B:81FF 2
; @disc code AttractSteps 6B:870E 6
; @disc bytes StageSelectVoices 6B:8268 2
; @disc bytes StageSelectStages 6B:82BE 23
; @disc bytes TitleAttractScript 6B:9192 80

; the glyph strings and their pointer tables, headers in SNES form (tools/snes/native/scenes.py; were the @disc tables StageSelectTextData, StageSelectTexts)
.include "build/snes/native/scenes/scenes_glyph_ts.inc"
