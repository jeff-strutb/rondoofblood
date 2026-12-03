; The stage's tile draws: asm/rondo/system/map_draw.s's SetStageTileVramAddress converted for the SA-1. What it
; jumps to (SetVramAddresses) sets the VDC's address registers: hardware, pending. Conventions:
; snes/game/player_input.s's head.

.p816
.include "state.inc"

.export SetStageTileVramAddress, SetStageTileVramAddressLong
.import SetVramAddresses, StageTileVramAddress

.segment "CODE"
.a8
.i8

; @original SetStageTileVramAddress 6B:8E87
; WHAT IT DOES: Points the VDC's VRAM addresses at the tile row the stage's tile step names: one of the eight
; words of StageTileVramAddress (the overlay's table at $8E96, from the disc by gamedata.py), picked by zTemp04
; rounded down to even.
; HOW: The word into SetVramAddresses, which this routine jumps to with no frame of its own.
; Entry: zTemp04 the step. Exit: as SetVramAddresses. X and Y the address bytes.
SetStageTileVramAddress:
.a8
.i8
    lda <zTemp04
    and #$FE
    tax
    lda StageTileVramAddress,x
    ldy StageTileVramAddress+1,x
    tax
    JUMP SetVramAddresses

; The rest of asm/rondo/system/map_draw.s: SetVramAddresses, AndVramData, OrVramData and their copies in the 05BF group of
; overlays (SetVramAddressesLong, AndVramDataLong, OrVramDataLong) read and write the video chip's memory: hardware, not
; converted (snes/game/hw/map_draw.txt).

; @disc load stage 12
; @disc bytes StageTileVramAddressLong 6B:8E96 16

; @original SetStageTileVramAddressLong 6B:8E87
; WHAT IT DOES: SetStageTileVramAddress for the stages whose overlay has its SetVramAddresses at $968F.
; HOW: The same code, jumping to SetVramAddressesLong; the table is the 05BE overlay's own, read from the disc here.
; Entry: zTemp04 the step. Exit: as SetVramAddressesLong. X and Y the address bytes.
SetStageTileVramAddressLong:
.a8
.i8
    lda <zTemp04
    and #$FE
    tax
    lda StageTileVramAddressLong,x
    ldy StageTileVramAddressLong+1,x
    tax
    JUMP SetVramAddressesLong
