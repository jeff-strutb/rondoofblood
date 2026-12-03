; scenepic_core: the scene pictures' entry points (notes: snes/engine/scenepic_NOTES.txt). The game reaches a scene's picture through ScenePicLoadWorld (A = world), ScenePicList,
; ScenePicBand, ScenePicClear and ScenePicChannel; this file only chooses who draws it:
;   world 0 (scenes 4 and 6: Konami logo, title, file menu, name entry, stage select): snes/native/scenes.s (data: tools/snes/native/scenes.py), SNES data and routines;
;   worlds 1-9 (opening/ending, the story scenes, the continue screen): snes/native/story.s (StoryLoadWorld, StoryList, StoryBand, StoryClear, StoryLeave).
; The old scenepic code (the units and sets of tools/snes/engine/scenepic_build.py, the PC Engine form menu layer and its tile-number and palette tables) is gone; scenepic_build.py's
; scene to world table (ScenePicSceneWorld) and blank blob (ScenePicZero) are what is still read from its output.
; SA-1 code, CONVENTIONS entry/exit (D $3000, M = X = 1). Every access to BW-RAM is long (`f:`). Another file's routine is only ever CALLed or JUMPed (each native file is its own bank).

.p816
.include "state.inc"
.include "scenepic_defs.inc"

.import ScenePicSceneWorld, ScenePicZero
.import ScStartList, ScBandSwitch, ScClearMap, ScReset, ScChannelStep       ; snes/native/scenes.s: the front end world (world 0)
.import StoryLoadWorld, StoryList, StoryBand, StoryClear, StoryLeave        ; snes/native/story.s: worlds 1-9

.export ScenePicLoadWorld, ScenePicList, ScenePicBand, ScenePicClear, ScenePicChannel, MenuSceneInit, MenuSceneLoad

.segment "CODE"
.a8
.i8

; Z set: the native front end world (world 0) is the one on screen: the scene profile is in force, a world has been set up, and it is 0. A changed.
IsFront:
.a8
.i8
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    bne @no
    lda f:spMagic
    cmp #$5A
    bne @no
    lda f:spWorld
    rts
@no:
    lda #$01
    rts

; WHAT IT DOES: Sets a scene's picture world up: world 0 is the native front end world (LoadWorldBody), the others the story world's.
; Entry: A the world's number. Exit: A, X, Y changed; the screen stays off (bg_raster turns it on).
ScenePicLoadWorld:
.a8
.i8
    and #$7F
    sta f:spWorld
    bne @notfront
    jmp LoadWorldBody
@notfront:
    JUMP StoryLoadWorld          ; A = the world

; WHAT IT DOES: One frame of list channel X (kind A) for the front end world: its copy lists (kind 3: the file screen's waves on channels 7 and 6, the file slot highlight copies) are
; stepped by scenes.s' ScChannelStep, whose step streams are native data; the channel table stays the game's state. Not the front end world: C set, nothing done (the caller runs its
; own path). Kind 2 (one list, then the channel is free) is the caller's VlRunList (ScenePicList is called from it), not this.
; Entry: A the kind, X the channel. Exit: C clear handled; C set not mine (or kind 1). X kept.
ScenePicChannel:
.a8
.i8
    pha
    jsr IsFront
    bne @no
    pla
    JUMP ScChannelStep
@no:
    pla
    sec
    rts

; WHAT IT DOES: The picture of the original's list number A. The front end world: ScStartList (the list's set loaded if needed, its SNES map words queued); C clear drawn, A = 1 (the
; sprite subsystem is asked as well: ObjLoadList takes every list number), C set the list is not a front end list. Other worlds: StoryList; the continue screen's list ($6C) outside the
; scene profile first sets world 9 up.
; Entry: A the list number. Exit: C clear: drawn; C set: no picture for the list. X and Y kept.
ScenePicList:
.a8
.i8
    pha
    jsr IsFront
    bne @other
    pla
    CALL ScStartList
    bcs @ret
    lda #$01
    clc
@ret:
    rts
@other:
    pla
    sta f:spLst
    cmp #$6C                    ; the continue screen's list outside the scene profile: its world (9) is set up first
    bne @story
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    beq @story
    phx
    phy
    lda #$09
    sta f:spWorld
    CALL StoryLoadWorld
    ply
    plx
@story:
    lda f:spLst
    JUMP StoryList

; WHAT IT DOES: Band X of an oversize picture (list A, the front end's list $0A: rows 0-23 and 24-63): ScBandSwitch. Exit as ScenePicList (A 0).
ScenePicBand:
.a8
.i8
    pha
    jsr IsFront
    bne @other
    pla
    CALL ScBandSwitch
    lda #$00
    rts
@other:
    pla
    JUMP StoryBand

; WHAT IT DOES: The scene profile's ClearScreenState half (ClearScreenState calls it at its end, the screen already off). The front end world: the layer's shadow zeroed, then the map (and
; the shadow) blanked as the loaded set's blank cell (ScClearMap). Other worlds: StoryClear. Does nothing outside the scene profile.
ScenePicClear:
.a8
.i8
    lda f:EngSceneKind
    cmp #ENG_PROFILE_SCENE
    beq @sc
    rts
@sc:
    jsr IsFront
    bne @other
    lda f:EngBlankAck
    bne @off
    CALL WaitVblankDisplayOff
@off:
    CALL MenuClearMap
    JUMP ScClearMap
@other:
    JUMP StoryClear

; WHAT IT DOES: Sets the front end world up (world 0; the scene's load hook calls it through MenuSceneLoad): the screen is put off, the SNES's scene profile is set (mode 1, BG1 tiles
; $0000, BG1 map $4000 64 x 64), the menu layer is cleared and switched on, the BG1 map is cleared, no set is loaded yet, the story world is forgotten.
; Entry: spWorld 0. Exit: A, X, Y changed; the screen stays off (bg_raster turns it on).
LoadWorldBody:
.a8
.i8
    lda #$00
    sta f:BgRoomValid           ; the scene's pictures replace the room's tiles and map: the next stage entry loads its room again (bg_load_room.s BgEnsureRoom)
    CALL WaitVblankDisplayOff
    lda #ENG_PROFILE_SCENE
    sta f:EngSceneKind
    lda #$01
    sta f:EngPpu + PPU_BGMODE
    lda #SCENE_BG1SC
    sta f:EngPpu + PPU_BG1SC
    lda #SCENE_BG2SC
    sta f:EngPpu + PPU_BG2SC
    lda #$00
    sta f:EngPpu + PPU_BG12NBA
    lda #$01
    sta f:EngPpuDirty
    lda #$FF
    sta f:MV + (mvTile - MenuVars)
    sta f:MV + (mvTile - MenuVars) + 1
    lda #$00
    sta f:MV + (mvNRegions - MenuVars)
    sta f:MV + (mvScene - MenuVars)
    lda #$01
    sta f:MV + (mvOn - MenuVars)
    CALL MenuClearMap
    lda #ENG_PROFILE_SCENE
    sta f:MV + (mvSceneKind - MenuVars)
    lda #$00
    sta f:MV + (mvFlush - MenuVars)
    lda #$5A
    sta f:spMagic
    jsr ClearBg1Map
    CALL ScReset                ; no set loaded, no banded picture
    CALL StoryLeave             ; the story world forgotten: nothing of it draws until StoryLoadWorld
    rts

; The BG1 map blanked: four bulk records of $400 words from the zero blob (the screen is off). M = X = 8.
ClearBg1Map:
.a8
.i8
    ldx #$00
@clr:
    phx
    rep #$20
.a16
    txa
    xba
    asl a
    asl a
    clc
    adc #SCENE_MAP_WORD
    sta f:EngVqArg
    lda #.loword(ScenePicZero)
    sta f:EngVqArg+2
    lda #$0800
    sta f:EngVqArg+5
    sep #$20
.a8
    lda #^ScenePicZero
    sta f:EngVqArg+4
    CALL MenuBulkAdd
    plx
    inx
    cpx #$04
    bcc @clr
    jsl BulkSubmit__L
    rts

; WHAT IT DOES: The scene load's hook: sets the picture world of scene A up when A is the first scene of a group, does nothing for the group's others.
; Entry: A the scene number. Exit: A, X, Y changed.
MenuSceneInit:
MenuSceneLoad:
    tax
    lda f:ScenePicSceneWorld,x
    cmp #$FF
    beq @none
    and #$80
    beq @rest
    lda f:ScenePicSceneWorld,x
    jmp ScenePicLoadWorld
@rest:
    rts
@none:
    lda #$FF
    sta f:MV + (mvScene - MenuVars)
    lda #$00
    sta f:MV + (mvOn - MenuVars)
    rts
