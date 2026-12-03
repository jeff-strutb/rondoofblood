; The title's tile rows and the small hardware halves of the front-end overlay that touch the picture map. SA-1 code, CONVENTIONS entry/exit.
; The title's picture is the scene map of menu_defs.inc (128 x 32 cells): the original's VRAM places $0060 and $00E0 are row 0 / row 1, column 96.

.p816
.include "state.inc"
.include "menu_defs.inc"
MV              = $400000 + MenuVars

.import ScTitleRecs
.export TitleTileRowsHw, MirrorVramBlock
.export Scene02LoadBanksHw, Scene0CLoadBanksHw, Scene0ELoadBanksHw, Scene58LoadBanksHw, Scene5ALoadBanksHw, Scene5CLoadBanksHw
.export Scene58StepMapHw, Scene5AStepMapHw, AttractStepMapHw
.export OldCardMain, OldCardSoftReset, SetBackgroundScroll, SelectVdcRegisterOldCard
.export EndingLoadAdpcmBank

.segment "CODE"
.a8
.i8

; WHAT IT DOES: The title's two rows of cycling tiles (TitleTileRowsNative's records); zTemp00 ends four on.
; Entry: zTemp00 the first tile. Exit: A, X, Y kept.
TitleTileRowsHw:
.a8
.i8
    pha
    phx
    phy
    jsr TitleTileRowsNative
    ply
    plx
    pla
    rts

; WHAT IT DOES: The native form of TitleTileRows' video writes (title.s:257): the four phases of the cycling tiles ($96 on, four a phase, zTemp00 the first) are two ready queue records each
; (scenes.py's ScTitleRecs, phase * 2 + row: the SNES map words of the tile slots, palette and the fold's column 32 / 33 already in them), sent through queue 0; zTemp00 ends four on.
; A record the queue refuses is dropped (the title writes again next frame). Entry: zTemp00 the first tile. Exit: A, X, Y changed.
TitleTileRowsNative:
.a8
.i8
    lda <zTemp00
    sec
    sbc #$96
    lsr a
    lsr a
    and #$03
    asl a
    sta f:MV + (mvT - MenuVars)         ; the phase's first record
    lda #$02
    sta f:MV + (mvT - MenuVars) + 1     ; rows left
@row:
    lda f:MV + (mvT - MenuVars)
    asl a
    asl a
    asl a
    sec
    sbc f:MV + (mvT - MenuVars)         ; * 7
    tax
    ldy #$00
@copy:
    lda f:ScTitleRecs,x
    phx
    tyx
    sta f:EngVqArg,x
    plx
    inx
    iny
    cpy #$07
    bne @copy
    ldx #VQ_BG
    jsl VqAdd__L
    lda f:MV + (mvT - MenuVars)
    inc a
    sta f:MV + (mvT - MenuVars)
    lda f:MV + (mvT - MenuVars) + 1
    dec a
    sta f:MV + (mvT - MenuVars) + 1
    beq :+
    jmp @row
:
    lda <zTemp00
    clc
    adc #$04
    sta <zTemp00
    rts

; WHAT IT DOES: The attract's object handler that mirrors the title picture's block left to right on its second frame. The mirrored block is
; part of the scene's picture package (tools/snes/engine/menu_scenes.py flips it at build time), so nothing is drawn here: the first frame is
; counted, the second clears the object.
; Entry: X the object. Exit: as VecClearObject on the second frame; X kept.
MirrorVramBlock:
.a8
.i8
    lda OBJ_STATE,x
    bne @clear
    inc OBJ_STATE,x
    rts
@clear:
    JUMP VecClearObject

; The disc reads of a story scene's art (LoadBanksHw) and the bank mappings of its steps (StepMapHw) are the SNES build's: the scenes' data is in
; ROM and loaded by the scene package (menu_scene.s). Nothing is left to do at run time.
Scene02LoadBanksHw:
Scene0CLoadBanksHw:
Scene0ELoadBanksHw:
Scene58LoadBanksHw:
Scene5ALoadBanksHw:
Scene5CLoadBanksHw:
Scene58StepMapHw:
Scene5AStepMapHw:
AttractStepMapHw:
EndingLoadAdpcmBank:            ; the ending's scenery is ROM data on the SNES; its voices are the sound agents' (snes/sound)
    rts

; The old System Card's screen (the program a PC Engine with an old card runs instead of the game) does not exist on the SNES: the boot never
; reaches it. Each name returns without effect so a stray call is harmless.
OldCardMain:
OldCardSoftReset:
SetBackgroundScroll:
SelectVdcRegisterOldCard:
    rts                         ; (DrawSprites and DrawObjectSprite are obj_sprites.s's, PlayCdTrack is snes/sound/cd_calls.s's)
