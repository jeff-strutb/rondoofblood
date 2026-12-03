; The list channel runners of overlays no read of the game loads (the census of the sectors 0441, 0651, 1231, 1A31, 1B91, 1CF1, 25F7, 1531, 14E1,
; 1551): asm/rondo/menu/list_channels_census.s converted for the SA-1. Conventions: snes/game/CONVENTIONS.md and snes/game/player_input.s's head.
; The VRAM list loops and command streams (VramListRun*, VramCommands*) are the video chip's: hardware, not converted
; (snes/game/hw/list_channels_census.txt); so is the VRAM-to-VRAM copy of a channel entry (ListChannelVramCopy). The overlays' own tables
; (ListChannelCopySource*, ListChannelCopyLists*, ChannelCopyLists*, VramListsOwn*, OverlayListChannelSeqs) are in sectors no scene loads: the
; names are used as the original's and are not defined here (build/snes/game/unresolved.txt lists them).

.p816
.include "state.inc"

.export RunListChannel0441, RunListChannel0651, RunListChannel1231, RunListChannel1A31, RunListChannel1B91, RunListChannel1CF1, RunListChannel25F7, RunListChannel1531, AddToListWord1531, VramListFromTable1531, VramListFromIndex1531, RunListChannel14E1, AddToListWord14E1, VramListFromTable14E1, VramListFromIndex14E1, RunListChannel1551, VramListFromTable1551, VecVramListRun14E1, VecVramListRun1531

.segment "CODE"
.a8
.i8


; @original RunListChannel0441 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8E6A), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource0441, zTemp00, ListChannelCopyLists0441, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_0441.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
RunListChannel0441:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource0441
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
    JUMP VramListFromIndex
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
    bra RunListChannel0441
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
    lda ListChannelCopyLists0441,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel0651 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8DC1), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource0651, zTemp00, ListChannelCopyLists0651, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_0651.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
RunListChannel0651:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource0651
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
    JUMP VramListFromIndex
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
    bra RunListChannel0651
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
    lda ListChannelCopyLists0651,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel1231 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8EA0), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource1231, zTemp00, ListChannelCopyLists1231, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_1231.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
RunListChannel1231:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource1231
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
    JUMP VramListFromIndex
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
    bra RunListChannel1231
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
    lda ListChannelCopyLists1231,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel1A31 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8E9A), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource1A31, zTemp00, StageTileVramAddress, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_1A31.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
RunListChannel1A31:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource1A31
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
    JUMP VramListFromIndex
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
    bra RunListChannel1A31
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
    lda StageTileVramAddress+4,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel1B91 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $8CF2), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource1B91, zTemp00, ListChannelCopyLists1B91, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
; liftcmp: 414 of 414 cases match its census draft (census_draft.py; callees as filed wrappers; curated
; census_list_channels_1B91.txt, every path); every lifted line reached. The draft's line for $80FA is reported
; unreached but is in the one straight block from $80F9 to $8103 that curated case 4 runs.
RunListChannel1B91:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource1B91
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
    JUMP VramListFromIndex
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
    bra RunListChannel1B91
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
    lda ListChannelCopyLists1B91,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel1CF1 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $9049), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource1CF1, zTemp00, ListChannelCopyLists1CF1, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
RunListChannel1CF1:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource1CF1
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
    JUMP VramListFromIndex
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
    bra RunListChannel1CF1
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
    lda ListChannelCopyLists1CF1,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel25F7 6C:8018
; WHAT IT DOES: Runs one list channel by its kind: 1 plays a list of VRAM lists with a hold between them, 3 steps a
; list of VRAM copies (its lists from the table at $829F), any other runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original. The branch labels the listing takes from other overlays are this routine's own: TitleSteps ($802E) the hold test, EmitObjectSprites ($8066) the channel's freeing, TitleBlink ($809E) the entry at the list word, TitleCycle ($8111) the copy loop. The table pointer is read through the stack (zBiosAl/Ah are not state); the list word is a word (ListWord, the channel doubled); the VRAM copy of an entry is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: ListChannelCopySource25F7, zTemp00, ListChannelCopyLists25F7, ListWord, zTemp08, zTemp0A handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind (not zero), X the channel. Exit: as the path it took leaves them, X the channel.
RunListChannel25F7:
.a8
.i8
    dec a
    beq @hold
    dec a
    dec a
    beq @at0
    lda ListChannelList,x
    phx
    CALL VramListFromIndex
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
    lda ListChannelCopySource25F7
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
    JUMP VramListFromIndex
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
    bra RunListChannel25F7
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
    lda ListChannelCopyLists25F7,y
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
    CALL AddToListWord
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
    CALL AddToListWord
    bra @blink
@at5:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord

; @original RunListChannel1531 6C:8018
; WHAT IT DOES: Runs one list channel of the list program at sector 1531: kind 1 plays a list of VRAM lists with
; holds, kind 3 steps a list of shifted VRAM copies (kind 3's copy lists at $8E98; an op of $80 or more starts the
; list again), any other kind runs one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original (this overlay's variant: kind 3 knows the hold, the packed copy and the restart). The table pointer is read through the stack; the list word is a word (ListWord, the channel doubled); the VRAM copy is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: OverlayListChannelSeqs, zTemp00, ChannelCopyLists1531, ListWord handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind, X the channel. Exit: as RunListChannel0441.
; Nothing the game does loads this program, so nothing is known to reach it.
RunListChannel1531:
.a8
.i8
    dec a
    beq @at1
    dec a
    dec a
    beq @at5
    lda ListChannelList,x
    phx
    jsr VramListFromIndex1531
    plx
    jmp @at2
@at0:
    dec ListChannelHold,x
    rts
@at1:
    lda ListChannelHold,x
    bne @at0
    rep #$20
.a16
    lda OverlayListChannelSeqs
    pha
    sep #$20
.a8
    lda ListChannelList,x
    asl a
    tay
    sep #$20
.a8
    phb                         ; the table is read through the cell's bank (OverlayListChannelSeqsBank)
    lda a:OverlayListChannelSeqsBank
    pha
    plb
    rep #$20
.a16
    lda ($02,s),y               ; the pointer word is under the saved data bank
    sta <zTemp00
    sep #$20
.a8
    plb
    rep #$20
.a16
    pla
    sep #$20
.a8
    lda ListChannelPlace,x
    asl a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at2
    cmp #$FE
    beq @at4
    sta ListChannelHold,x
    inc ListChannelPlace,x
    iny
    lda (<zTemp00),y
    jmp VramListFromIndex1531
@at2:
    stz ListChannelKind,x
    stz ListChannelList,x
    stz ListChannelHold,x
    stz ListChannelPlace,x
@at3:
    rts
@at4:
    stz ListChannelHold,x
    stz ListChannelPlace,x
    bra RunListChannel1531
@at5:
    lda <zPaused
    bne @at3
    lda ListChannelPlace,x
    bne @at7
    inc ListChannelPlace,x
@at6:
    lda ListChannelList,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ChannelCopyLists1531,y
    sta ListWord,x
    sep #$20
.a8
    plx
    bra @at8
@at7:
    lda ListChannelHold,x
    beq @at8
    jmp @at0                    ; (the branch is out of range since the table read sets the data bank)
@at8:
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
    beq @at10
    dec a
    bne @at6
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
    jsr AddToListWord1531
    bra @at8
@at10:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02


; @original AddToListWord1531 6C:8100
; WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
; HOW: The amount is added to the channel's list word as a word (the channel doubled); N and Z are lost, C is the add's. 16-bit: ListWord handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry, exit: as AddToListWord.
AddToListWord1531:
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


; @original VramListFromTable1531 6C:810F
; WHAT IT DOES: Runs the VRAM list whose number is in A, for a number of $80 or more, in the list program at sector
; 1531: its own table gives the pointer.
; HOW: The pointer of the list number's entry (a word of this overlay's table) goes to zProduct1/2 and the list loop (hardware: VramListRun1531) is jumped to. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: A the list number. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromTable1531:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda VramListsOwn1531,y
    sta <zProduct1
    sep #$20
.a8
    xba
    ldy #$00
    JUMP VramListRun1531


; @original VramListFromIndex1531 6C:811E
; WHAT IT DOES: Runs the VRAM list whose number is in A, in the list program at sector 1531.
; HOW: The overlay's table of lists is read through the stack; the list loop (hardware: VramListRun1531) the original runs on into is jumped to. 16-bit: zProduct1 handled as words (rep/sep around the run). Flags: where A, N or Z are read after the run they are made the original's by xba.
; Entry: A the list number, N from the load of it. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromIndex1531:
.a8
.i8
    bmi VramListFromTable1531
    asl a
    tay
    lda OverlayListChannelSeqs+3
    pha
    lda OverlayListChannelSeqs+2
    pha
    phb                         ; the table is read through the cell's bank (OverlayListChannelSeqsBank)
    lda a:OverlayListChannelSeqsBank
    pha
    plb
    rep #$20
.a16
    lda ($02,s),y               ; the pointer word is under the saved data bank
    sta <zProduct1
    sep #$20
.a8
    plb
    rep #$20
.a16
    pla
    sep #$20
.a8
    xba
    ldy #$00
    JUMP VramListRun1531


; @original RunListChannel14E1 6C:8018
; WHAT IT DOES: Runs one list channel of the list program at sector 14E1: kind 1 plays a list of VRAM lists with
; holds, kind 3 steps a list of shifted VRAM copies (kind 3's copy lists at $8F98), any other kind runs one VRAM
; list and frees the channel.
; HOW: The kind-counted dispatch of the original (this overlay's variant: kind 3 knows the hold, the packed copy and the restart). The table pointer is read through the stack; the list word is a word (ListWord, the channel doubled); the VRAM copy is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: OverlayListChannelSeqs, zTemp00, ChannelCopyLists14E1, ListWord handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind, X the channel. Exit: as RunListChannel0441.
; Nothing the game does loads this program, so nothing is known to reach it.
RunListChannel14E1:
.a8
.i8
    dec a
    beq @at1
    dec a
    dec a
    beq @at5
    lda ListChannelList,x
    phx
    jsr VramListFromIndex14E1
    plx
    jmp @at2
@at0:
    dec ListChannelHold,x
    rts
@at1:
    lda ListChannelHold,x
    bne @at0
    rep #$20
.a16
    lda OverlayListChannelSeqs
    pha
    sep #$20
.a8
    lda ListChannelList,x
    asl a
    tay
    sep #$20
.a8
    phb                         ; the table is read through the cell's bank (OverlayListChannelSeqsBank)
    lda a:OverlayListChannelSeqsBank
    pha
    plb
    rep #$20
.a16
    lda ($02,s),y               ; the pointer word is under the saved data bank
    sta <zTemp00
    sep #$20
.a8
    plb
    rep #$20
.a16
    pla
    sep #$20
.a8
    lda ListChannelPlace,x
    asl a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at2
    cmp #$FE
    beq @at4
    sta ListChannelHold,x
    inc ListChannelPlace,x
    iny
    lda (<zTemp00),y
    jmp VramListFromIndex14E1
@at2:
    stz ListChannelKind,x
    stz ListChannelList,x
    stz ListChannelHold,x
    stz ListChannelPlace,x
@at3:
    rts
@at4:
    stz ListChannelHold,x
    stz ListChannelPlace,x
    bra RunListChannel14E1
@at5:
    lda <zPaused
    bne @at3
    lda ListChannelPlace,x
    bne @at7
    inc ListChannelPlace,x
@at6:
    lda ListChannelList,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ChannelCopyLists14E1,y
    sta ListWord,x
    sep #$20
.a8
    plx
    bra @at8
@at7:
    lda ListChannelHold,x
    beq @at8
    jmp @at0                    ; (the branch is out of range since the table read sets the data bank)
@at8:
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
    bmi @at2
    beq @at10
    dec a
    bne @at6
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
    jsr AddToListWord14E1
    bra @at8
@at10:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02


; @original AddToListWord14E1 6C:8102
; WHAT IT DOES: As AddToListWord (00C5:133), whose bytes these are.
; HOW: The amount is added to the channel's list word as a word (the channel doubled); N and Z are lost, C is the add's. 16-bit: ListWord handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry, exit: as AddToListWord.
AddToListWord14E1:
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


; @original VramListFromTable14E1 6C:8111
; WHAT IT DOES: Runs the VRAM list whose number is in A, for a number of $80 or more, in the list program at sector
; 14E1: its own table gives the pointer.
; HOW: The pointer of the list number's entry (a word of this overlay's table) goes to zProduct1/2 and the list loop (hardware: VramListRun14E1) is jumped to. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: A the list number. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromTable14E1:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda ChannelCopyLists14E1,y
    sta <zProduct1
    sep #$20
.a8
    xba
    ldy #$00
    JUMP VramListRun14E1


; @original VramListFromIndex14E1 6C:8120
; WHAT IT DOES: Runs the VRAM list whose number is in A, in the list program at sector 14E1.
; HOW: The overlay's table of lists is read through the stack; the list loop (hardware: VramListRun14E1) the original runs on into is jumped to. 16-bit: zProduct1 handled as words (rep/sep around the run). Flags: where A, N or Z are read after the run they are made the original's by xba.
; Entry: A the list number, N from the load of it. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromIndex14E1:
.a8
.i8
    bmi VramListFromTable14E1
    asl a
    tay
    lda OverlayListChannelSeqs+3
    pha
    lda OverlayListChannelSeqs+2
    pha
    phb                         ; the table is read through the cell's bank (OverlayListChannelSeqsBank)
    lda a:OverlayListChannelSeqsBank
    pha
    plb
    rep #$20
.a16
    lda ($02,s),y               ; the pointer word is under the saved data bank
    sta <zProduct1
    sep #$20
.a8
    plb
    rep #$20
.a16
    pla
    sep #$20
.a8
    xba
    ldy #$00
    JUMP VramListRun14E1


; @original RunListChannel1551 6C:8018
; WHAT IT DOES: Runs one list channel of the list program at sector 1551: kind 1 plays a list of VRAM lists with
; holds, kind 3 steps a list of shifted VRAM copies (as 14E1's, with the copy lists at $9165), any other kind runs
; one VRAM list and frees the channel.
; HOW: The kind-counted dispatch of the original (this overlay's variant: kind 3 knows the hold, the packed copy and the restart). The table pointer is read through the stack; the list word is a word (ListWord, the channel doubled); the VRAM copy is the hardware half ListChannelVramCopy (zTemp08/09 the read address, zTemp0A/0B the write address, zTemp0C the word count), the entry's bytes read here. 16-bit: a pointer or table word copied by one 16-bit load and store. Also 16-bit: OverlayListChannelSeqs, zTemp00, ChannelCopyLists1551, ListWord handled as words (rep/sep around the run). Flags: none read after the run differ.
; Entry: A the kind, X the channel. Exit: as RunListChannel0441.
; Nothing the game does loads this program, so nothing is known to reach it.
RunListChannel1551:
.a8
.i8
    dec a
    beq @at1
    dec a
    dec a
    beq @at5
    lda ListChannelList,x
    phx
    jsr VramListFromIndex14E1
    plx
    jmp @at2
@at0:
    dec ListChannelHold,x
    rts
@at1:
    lda ListChannelHold,x
    bne @at0
    rep #$20
.a16
    lda OverlayListChannelSeqs
    pha
    sep #$20
.a8
    lda ListChannelList,x
    asl a
    tay
    sep #$20
.a8
    phb                         ; the table is read through the cell's bank (OverlayListChannelSeqsBank)
    lda a:OverlayListChannelSeqsBank
    pha
    plb
    rep #$20
.a16
    lda ($02,s),y               ; the pointer word is under the saved data bank
    sta <zTemp00
    sep #$20
.a8
    plb
    rep #$20
.a16
    pla
    sep #$20
.a8
    lda ListChannelPlace,x
    asl a
    tay
    lda (<zTemp00),y
    cmp #$FF
    beq @at2
    cmp #$FE
    beq @at4
    sta ListChannelHold,x
    inc ListChannelPlace,x
    iny
    lda (<zTemp00),y
    jmp VramListFromIndex14E1
@at2:
    stz ListChannelKind,x
    stz ListChannelList,x
    stz ListChannelHold,x
    stz ListChannelPlace,x
@at3:
    rts
@at4:
    stz ListChannelHold,x
    stz ListChannelPlace,x
    bra RunListChannel1551
@at5:
    lda <zPaused
    bne @at3
    lda ListChannelPlace,x
    bne @at7
    inc ListChannelPlace,x
@at6:
    lda ListChannelList,x
    asl a
    tay
    phx
    txa
    asl a
    tax
    rep #$20
.a16
    lda ChannelCopyLists1551,y
    sta ListWord,x
    sep #$20
.a8
    plx
    bra @at8
@at7:
    lda ListChannelHold,x
    beq @at8
    jmp @at0                    ; (the branch is out of range since the table read sets the data bank)
@at8:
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
    bmi @at2
    beq @at10
    dec a
    bne @at6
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
    jsr AddToListWord14E1
    bra @at8
@at10:
    ldy #$01
    lda (<zTemp00),y
    sta ListChannelHold,x
    lda #$02
    JUMP AddToListWord14E1

; @original VramListFromTable1551 6C:8111
; WHAT IT DOES: As VramListFromTable14E1 with the table at $91A9, in the list program at sector 1551.
; HOW: The pointer of the list number's entry (a word of this overlay's table) goes to zProduct1/2 and the list loop (hardware: VramListRun14E1) is jumped to. 16-bit: a pointer or table word copied by one 16-bit load and store. Flags: where A or N and Z are read after it, they are made the original's (the high byte last loaded) by xba (or ora #$00 when the low byte was loaded last).
; Entry: A the list number. Exit: as VramListRun.
; Nothing the game does loads this program, so nothing is known to reach it.
VramListFromTable1551:
.a8
.i8
    asl a
    tay
    rep #$20
.a16
    lda VramListsOwn1551,y
    sta <zProduct1
    sep #$20
.a8
    xba
    ldy #$00
    JUMP VramListRun14E1


; @original VecVramListRun14E1 6C:8006
; WHAT IT DOES: The program's entry at $8006: goes to VramListRun14E1. The programs at 1551 and 1781 hold the same table. Nothing found calls it.
; HOW: One jump.
; Entry, exit: as VramListRun14E1.
VecVramListRun14E1:
.a8
.i8
    JUMP VramListRun14E1


; @original VecVramListRun1531 6C:8006
; WHAT IT DOES: The program's entry at $8006: goes to VramListRun1531. Nothing found calls it.
; HOW: One jump.
; Entry, exit: as VramListRun1531.
VecVramListRun1531:
.a8
.i8
    JUMP VramListRun1531

; ---- overlay tables (item 1 of the integration follow-up): read from the disc by @disc, see INTEGRATION.txt
; list channel overlays: copy lists, VRAM lists
; @disc load raw 0441 6C 8
; @disc bytes ListChannelCopySource0441 6C:9800 2
; @disc ptrs ListChannelCopyLists0441 6C:8E6A 62
; @disc bytes ListChannelCopyLists0441Data 6C:8EE6 314
; @disc load raw 0651 6C 8
; @disc bytes ListChannelCopySource0651 6C:9800 2
; @disc ptrs ListChannelCopyLists0651 6C:8DC1 1
; @disc bytes ListChannelCopyLists0651Data 6C:8DC3 162
; @disc load raw 1231 6C 8
; @disc bytes ListChannelCopySource1231 6C:9800 2
; @disc ptrs ListChannelCopyLists1231 6C:8EA0 19
; @disc bytes ListChannelCopyLists1231Data 6C:8EC6 594
; @disc load raw 1A31 6C 8
; @disc bytes ListChannelCopySource1A31 6C:9800 2
; @disc load raw 1B91 6C 8
; @disc bytes ListChannelCopySource1B91 6C:9800 2
; @disc ptrs ListChannelCopyLists1B91 6C:8CF2 8
; @disc bytes ListChannelCopyLists1B91Data 6C:8D02 128
; @disc load raw 1CF1 6C 8
; @disc bytes ListChannelCopySource1CF1 6C:9800 2
; @disc ptrs ListChannelCopyLists1CF1 6C:9049 8
; @disc bytes ListChannelCopyLists1CF1Data 6C:9059 48
; @disc load raw 25F7 6C 8
; @disc bytes ListChannelCopySource25F7 6C:9800 2
; @disc bytes ListChannelCopyLists25F7 6C:829F 32
; @disc load raw 14E1 6C 8
; @disc ptrs ChannelCopyLists14E1 6C:8F98 63
; @disc bytes ChannelCopyLists14E1Data 6C:9016 415
; @disc load raw 1531 6C 8
; @disc ptrs ChannelCopyLists1531 6C:8E98 2
; @disc bytes ChannelCopyLists1531Data 6C:8E9C 64
; @disc ptrs VramListsOwn1531 6C:8EDC 5
; @disc bytes VramListsOwn1531Data 6C:8EE6 109
; @disc load raw 1551 6C 8
; @disc ptrs ChannelCopyLists1551 6C:9165 2
; @disc bytes ChannelCopyLists1551Data 6C:9169 64
; @disc ptrs VramListsOwn1551 6C:91A9 6
; @disc bytes VramListsOwn1551Data 6C:91B5 116
