; The ending scene's copies of the list channel routines and one frame counter: asm/rondo/menu/front_end_copies.s converted for the SA-1
; (the copy of the overlay at sector 0111, at 6C:8000). Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head.
; The VRAM list loop and its command streams (VramListRun0111, VramCommands*0111, CopyWordsToVdc0111) are the video chip's: hardware, not
; converted, named in snes/game/hw/front_end_copies.txt; so is the VRAM-to-VRAM copy of a channel entry (ListChannelVramCopy). The
; overlay's data (the table of channel lists, OverlayListChannelSeqs, and the copy lists, ChannelCopyLists00C5) are read by name.

.p816
.include "state.inc"

.export RunListChannel0111, AddToListWord0111, VramListFromIndex0111, Scene5CFrameTick, VecRunListChannels0111

.segment "CODE"
.a8
.i8


; @original RunListChannel0111 6C:8018
; WHAT IT DOES: As RunListChannel00C5 (00C5:018), whose bytes these are.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here.
; The channel's list-table pointer is pushed as one 16-bit word and the entry's list pointer read through it by one 16-bit load into zTemp00-01; ListWord's pointer is copied to zTemp00-01 as a word; a copy entry's source and destination words go to zTemp08-09 and zTemp0A-0B by 16-bit loads through the pointer (A, N, Z differ; the next load sets them). The @at6 entry repacks nibbles of single bytes and stays 8-bit.
; Entry, exit: as RunListChannel00C5.
RunListChannel0111:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    jsr VramListFromIndex0111
    plx
    jmp @free
@at1:
    dec ListChannelHold,x
    rts
@hold:
    lda ListChannelHold,x
    bne @at1
    rep #$20
.a16
    lda ChannelLists
    pha
    sep #$20
.a8
    lda ListChannelList,x
    asl a
    tay
    rep #$20
.a16
    lda ($01,s),y
    sta <zTemp00
    pla
    sep #$20
.a8
    lda ListChannelPlace,x
    asl a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @free
    cmp #$FE
    beq @at2
    sta ListChannelHold,x
    inc ListChannelPlace,x
    iny
    lda (<zTemp00),y
    jmp VramListFromIndex0111
@free:
    stz ListChannelKind,x
    stz ListChannelList,x
    stz ListChannelHold,x
    stz ListChannelPlace,x
@at3:
    rts
@at2:
    stz ListChannelHold,x
    stz ListChannelPlace,x
    bra RunListChannel0111
@at0:
    lda <zPaused
    lsr a
    bcs @at3
    lda ListChannelPlace,x
    bne @at4
    inc ListChannelPlace,x
@at7:
    lda ListChannelList,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ChannelCopyLists00C5,y
    sta ListWord,x
    sep #$20
.a8
    plx
    bra @blink
@at4:
    lda ListChannelHold,x
    bne @at1
@blink:
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ListWord,x
    sta <zTemp00
    sep #$20
.a8
    plx
    lda (<zTemp00)
    bmi @free
    beq @at5
    dec a
    beq @at6
    dec a
    beq @at7
    ldy #$01
    rep #$20
.a16
    lda (<zTemp00),y
    sta <zTemp08
    iny
    iny
    lda (<zTemp00),y
    sta <zTemp0A
    sep #$20
.a8
    iny
    iny
    lda (<zTemp00),y
    sta <zTemp0C
    CALL ListChannelVramCopy
    lda #$06
    jsr AddToListWord0111
    bra @blink
@at6:
    ldy #$03
    lda (<zTemp00),y
    pha
    and #$F0
    sta <zTemp08
    ldy #$01
    lda (<zTemp00),y
    sta <zTemp09
    pla
    and #$0F
    asl a
    asl a
    asl a
    asl a
    sta <zTemp0A
    iny
    lda (<zTemp00),y
    sta <zTemp0B
    ldy #$04
    lda (<zTemp00),y
    sta <zTemp0C
    CALL ListChannelVramCopy
    lda #$05
    jsr AddToListWord0111
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02


; @original AddToListWord0111 6C:8133
; WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
; HOW: The amount is added to the channel's list word as a word (the channel doubled); N and Z are lost, C is the add's.
; Entry, exit: as AddToListWord.
AddToListWord0111:
.a8
.i8
    phx
    pha
    txa
    asl a
    tax
    pla
    rep #$20
.a16
    and #$00FF
    clc
    adc ListWord,x
    sta ListWord,x
    sep #$20
.a8
    plx
    rts

; @original VramListFromIndex0111 6C:8151
; WHAT IT DOES: As VramListFromIndex (00C5:151), whose bytes these are.
; HOW: The overlay's table of lists is read through the stack; the list loop (hardware: VramListRun0111) the original runs on into is jumped to.
; The VRAM-list table pointer is pushed as one word and the entry's list pointer read through it by one 16-bit load into zProduct1-2.
; Entry, exit: as VramListFromIndex.
VramListFromIndex0111:
.a8
.i8
    bpl @go
    JUMP VramListFromTableB
@go:
    asl a
    tay
    rep #$20
.a16
    lda ChannelLists+2
    pha
    lda ($01,s),y               ; the entry: this file's copy of the list (ChannelListsVramLists + its offset)
    sec
    sbc #.loword(ChannelListsVramLists)
    clc
    adc #$9841                  ; zp $14 is the list's address in the overlay, as the original's: the copy keeps the lists' layout from $6C:9841, and
    sta <zProduct1              ; VramListRun0111 names a list by that address (vlist's handle table VlHnd_0111, the original's pointers)
    pla
    sep #$20
.a8
    ldy #$00
    JUMP VramListRun0111

; @original Scene5CFrameTick 6B:8029
; WHAT IT DOES: As EndingFrameTick (010D:029), whose bytes these are.
; HOW: The 16-bit frame counter, as the original.
; Entry, exit: as EndingFrameTick.
Scene5CFrameTick:
.a8
.i8
    inc <zWaitTimer3
    bne @at0
    inc <zWaitTimer4
@at0:
    rts


; @original VecRunListChannels0111 6C:8000
; WHAT IT DOES: Goes to RunListChannels0111.
; HOW: One jump.
; Entry, exit: as RunListChannels0111.
VecRunListChannels0111:
.a8
.i8
    JUMP RunListChannels0111

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; ending scene copy of the list channel overlay (sector 0111): channel lists, VRAM lists, copy lists
; @disc load raw 0111 6C 8
; @disc ptrs ChannelLists 6C:9800 2
; @disc ptrs ChannelListsSeqTable 6C:9804 1
; @disc bytes ChannelListsSeqs 6C:9806 3
; @disc ptrs ChannelListsVramTable 6C:9809 28
; @disc bytes ChannelListsVramLists 6C:9841 727
; @disc ptrs ChannelCopyLists00C5 6C:829F 1
; @disc bytes ChannelCopyListsData00C5 6C:82A1 13
