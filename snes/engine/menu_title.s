; The title's tile rows and the small hardware halves of the front-end overlay that touch the picture map. SA-1 code, CONVENTIONS entry/exit.
; The title's picture is the scene map of menu_defs.inc (128 x 32 cells): the original's VRAM places $0060 and $00E0 are row 0 / row 1, column 96.

.p816
.include "state.inc"
.include "menu_defs.inc"

.export TitleTileRowsHw, TitleTileWrite, MirrorVramBlock
.export Scene02LoadBanksHw, Scene0CLoadBanksHw, Scene0ELoadBanksHw, Scene58LoadBanksHw, Scene5ALoadBanksHw, Scene5CLoadBanksHw
.export Scene58StepMapHw, Scene5AStepMapHw, AttractStepMapHw
.export OldCardMain, OldCardSoftReset, SetBackgroundScroll, SelectVdcRegisterOldCard
.export EndingLoadAdpcmBank

.segment "CODE"
.a8
.i8

; WHAT IT DOES: The title's two rows of cycling tiles: tiles zTemp00 and +1 at row 0 / column 96 and 97, +2 and +3 at row 1 / column 96 and 97
; (palette 3, tile high byte 1: the entry's high byte $31); zTemp00 ends four on.
; Entry: zTemp00 the first tile. Exit: A, X, Y kept.
TitleTileRowsHw:
.a8
.i8
    pha
    phx
    phy
    lda #$00
    ldx #96
    CALL MenuCursor
    jsr TitleTileWrite
    jsr TitleTileWrite
    lda #$01
    ldx #96
    CALL MenuCursor
    jsr TitleTileWrite
    jsr TitleTileWrite
    ply
    plx
    pla
    rts

; WHAT IT DOES: Writes the next tile of the title's cycling pattern ((zTemp00, $31)) at the map cursor and counts zTemp00 on.
; Entry: the map cursor set. Exit: A the tile written, X, Y kept.
TitleTileWrite:
.a8
.i8
    phx
    phy
    lda <zTemp00
    ldx #$31
    CALL MenuPutCell
    inc <zTemp00
    ply
    plx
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
