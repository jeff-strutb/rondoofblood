; vlist: the video list channels (snes/engine/vlist_NOTES.txt). What the original's eight list channels do each frame -- play a sequence of VRAM lists with holds (kind 1),
; step a copy list that moves tiles inside the video memory (kind 3), run one VRAM list and free the channel (any other kind) -- done here on the SNES-native programs
; tools/snes/engine/vlist_build.py makes from the disc's lists, room by room: tile loads (one kind-0 queue record each, through VqAdd), background-table words (bg_map), and a
; hand-off of every VRAM list number to the sprite subsystem (ObjLoadList). No PC Engine video address is interpreted here: the programs hold SNES VRAM addresses.
; SA-1 code, game conventions (snes/game/CONVENTIONS.md section 3): `CALL Name`, D = $3000, M = X = 1 on entry and exit.
; Direct-page scratch: P0 = zTemp00-02 (the program running), P1 = zTemp06-08 (the directory being read); zTemp04 is WriteTile's argument.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_pal.inc"
.include "vlist.inc"
.include "gen.inc"

.export FrameRunListChannels
.export RunListChannel00C5, RunListChannel0251, RunListChannel0511, RunListChannel05C1, RunListChannel0721, RunListChannel07D1
.export RunListChannel0881, RunListChannel0931, RunListChannel09E1, RunListChannel0A91, RunListChannel0B41, RunListChannel0BF1
.export RunListChannel0D51, RunListChannel0E01, RunListChannel0EB1, RunListChannel0F61, RunListChannel1011, RunListChannel10C1
.export RunListChannel1171, RunListChannel12D1, RunListChannel1611, RunListChannel16C1, RunListChannel18D1
.export VramListRun, VramListRun0111, VramListRun14E1, VramListRun1531
.export VramCommandsNext, VramCommandsNext0111, VramCommandsNext14E1, VramCommandsNext1531
.export VramCommandsFetch, VramCommandsFetch0111, VramCommandsFetch14E1, VramCommandsFetch1531
.export VramCommandsRepeat, VramCommandsRepeat0111, VramCommandsRepeat14E1, VramCommandsRepeat1531
.export VramCommandsPairs, VramCommandsPairs0111, VramCommandsPairs14E1, VramCommandsPairs1531
.export VramCommandsAddress, VramCommandsAddress0111, VramCommandsAddress14E1, VramCommandsAddress1531
.export VramCommandsAddressAdd, VramCommandsAddressAdd0111, VramCommandsAddressAdd14E1, VramCommandsAddressAdd1531
.export SaveVramToRam, ListChannelVramCopy

.import StWorld                         ; snes/native/story.s: nonzero while a story world (1-9) is up
.if MODE3
.import RoomStageSlotOf, ListStageProf, LsTileTab, RoomRecPtr   ; snes/native/rooms.s and its build's top.inc (tools/snes/native/rooms.py)
.endif

.macro M16
    rep #$30
.a16
.i16
.endmacro
.macro M8
    sep #$30
.a8
.i8
.endmacro

; P1 (zTemp06-08) := the ptr3 at [<zTemp06],y; Y += 3 (M16). Z set on exit when the pointer is null. The target may be zTemp00 (P0) or zTemp06 (P1).
.macro DEREF dst
    lda [<zTemp06],y
    sta f:VL_V_T0
    iny
    iny
    sep #$20
.a8
    lda [<zTemp06],y
    rep #$20
.a16
    and #$00FF
    iny
    sta f:VL_V_T1
    lda f:VL_V_T0
    sta <dst
    lda f:VL_V_T1
    sta <dst+2
    ora f:VL_V_T0
.endmacro

.segment "CODE"
.a8
.i8

; ======================================================================================================================================
; the names of the original's overlay copies: one routine, every copy an entry (the copy's stage id; the 00C5 copy is the title scene's)
; ======================================================================================================================================
; @original RunListChannel<sector> <sector>:018 (23 copies of one routine, HWROUTINES.txt "== bg_load ==")
; WHAT IT DOES FOR THE GAME: runs one list channel by its kind: 1 plays a sequence of VRAM lists with a hold between them, 3 steps a copy list (tile animation), any other
; runs one VRAM list and frees the channel; the channel's state (ListChannelKind/List/Place/Hold, ListWord) changes as the original's does.
; HOW: the stage id of the copy's overlay picks the profile (VlStageProf); VlChannelRun is the one routine. ListWord holds the program's byte offset, not an address.
; Entry: A the kind (not zero), X the channel. Exit: A, X, Y changed.
RunListChannel0251:
.a8
.i8
    ldy #$00
    jmp VlEntryStage
RunListChannel0511:
.a8
.i8
    ldy #$02
    jmp VlEntryStage
RunListChannel05C1:
.a8
.i8
    ldy #$82
    jmp VlEntryStage
RunListChannel0721:
.a8
.i8
    ldy #$83
    jmp VlEntryStage
RunListChannel07D1:
.a8
.i8
    ldy #$04
    jmp VlEntryStage
RunListChannel0881:
.a8
.i8
    ldy #$84
    jmp VlEntryStage
RunListChannel0931:
.a8
.i8
    ldy #$05
    jmp VlEntryStage
RunListChannel09E1:
.a8
.i8
    ldy #$85
    jmp VlEntryStage
RunListChannel0A91:
.a8
.i8
    ldy #$06
    jmp VlEntryStage
RunListChannel0B41:
.a8
.i8
    ldy #$86
    jmp VlEntryStage
RunListChannel0BF1:
.a8
.i8
    ldy #$07
    jmp VlEntryStage
RunListChannel0D51:
.a8
.i8
    ldy #$08
    jmp VlEntryStage
RunListChannel0E01:
.a8
.i8
    ldy #$88
    jmp VlEntryStage
RunListChannel0EB1:
.a8
.i8
    ldy #$09
    jmp VlEntryStage
RunListChannel0F61:
.a8
.i8
    ldy #$89
    jmp VlEntryStage
RunListChannel1011:
.a8
.i8
    ldy #$0A
    jmp VlEntryStage
RunListChannel10C1:
.a8
.i8
    ldy #$8A
    jmp VlEntryStage
RunListChannel1171:
.a8
.i8
    ldy #$0B
    jmp VlEntryStage
RunListChannel12D1:
.a8
.i8
    ldy #$0C
    jmp VlEntryStage
RunListChannel1611:
.a8
.i8
    ldy #$0E
    jmp VlEntryStage
RunListChannel16C1:
.a8
.i8
    ldy #$8E
    jmp VlEntryStage
RunListChannel18D1:
.a8
.i8
    ldy #$10
VlEntryStage:                           ; A kind, X channel, Y the stage id
    pha
    phx
    tyx
.if MODE3
    jsr VlSetStage                      ; the native stage path: VL_V_PROF, VL_V_SLOT by the stage id
.else
    lda f:VlStageProf,x
    dec a                               ; 0 (no profile) becomes $FF
    sta f:VL_V_PROF
.endif
    plx
    pla
    jmp VlChannelRun

RunListChannel00C5:
.a8
.i8
    pha
    lda #VL_PROF_00C5
    sta f:VL_V_PROF
    pla
    jmp VlChannelRun

.if MODE3
; WHAT IT DOES: The native stage profile for the stage id X: VL_V_PROF := VL_PROF_NAT and VL_V_SLOT := the stage's slot in the rooms' index (RoomStageSlotOf), or VL_V_PROF := $FF when the stage has no rooms.
; Entry/Exit: 8-bit; A changed.
VlSetStage:
.a8
.i8
    lda f:RoomStageSlotOf,x
    cmp #$FF
    beq @none
    sta f:VL_V_SLOT
    lda #VL_PROF_NAT
    sta f:VL_V_PROF
    rts
@none:
    sta f:VL_V_PROF                     ; $FF
    rts
.endif

; WHAT IT DOES: Makes the variables once (BW-RAM is not cleared at power on): VL_VARS $02-$7D zero and the magic word, the profile and channel bytes untouched.
; Entry/Exit: 8-bit; A, X changed.
VlEnsure:
.a8
.i8
    rep #$30
.a16
.i16
    lda f:VL_VARS + $7E
    cmp #$A55A
    beq @ok
    ldx #$0002
    lda #$0000
@z:
    sta f:VL_VARS,x
    inx
    inx
    cpx #$007E
    bcc @z
    lda #$A55A
    sta f:VL_VARS + $7E
@ok:
    sep #$30
.a8
.i8
    rts

; ======================================================================================================================================
; the frame
; ======================================================================================================================================
; @original RunListChannels (the video overlay's OverlayEntry0, FrameInterrupt's second call: interrupt.s)
; WHAT IT DOES FOR THE GAME: first any VRAM list whose records a blank refused, then each active channel's step, from channel 7 down to 0, for the overlay that is loaded: a stage
; overlay (by zStage), the title/boot scene's (bg_pal's context 2); the front-end and ending overlays' own (converted) runners by the same context (3, 4, 5).
; Entry: nothing. Exit: A, X, Y changed.
FrameRunListChannels:
.a8
.i8
    jsr VlEnsure
    jsr VlPending
    lda f:EngSceneKind                  ; a story world's picture up (snes/native/story.s): its channels run natively, RunListChannel0111's kinds 2/3
    cmp #ENG_PROFILE_SCENE
    bne @nostory
    lda f:StWorld
    beq @nostory
    ldx #$07
@story:
    lda ListChannelKind,x
    beq @storynext
    phx
    CALL StoryChannelStep
    plx
@storynext:
    dex
    bpl @story
    rts
@nostory:
    lda f:BgPalCtx
    cmp #3
    beq @front14E1
    cmp #4
    beq @front1531
    cmp #5
    beq @ending
    jsr VlCtxProf
    lda f:VL_V_PROF
    cmp #$FF
    bne :+
    jmp @none
:
    ldx #$07
@loop:
    lda ListChannelKind,x
    beq @next
    phx
    jsr VlChannelRun
    plx
@next:
    dex
    bpl @loop
@none:
    rts
@front14E1:
.a8
.i8
    ldx #$07
@l3:
    lda ListChannelKind,x
    beq @n3
    phx
    CALL RunListChannel14E1
    plx
@n3:
    dex
    bpl @l3
    rts
@front1531:
.a8
.i8
    ldx #$07
@l4:
    lda ListChannelKind,x
    beq @n4
    phx
    CALL RunListChannel1531
    plx
@n4:
    dex
    bpl @l4
    rts
@ending:
.a8
.i8
    JUMP RunListChannels0111

; WHAT IT DOES: VL_V_PROF := the profile of the overlay that is loaded ($FF none): a stage overlay by zStage (VlStageProf), context 2 the title scene's, 5 the ending's.
VlCtxProf:
.a8
.i8
    lda f:BgPalCtx
    beq @stage
    cmp #2
    beq @c00C5
    cmp #5
    beq @c0111
    lda #$FF
    sta f:VL_V_PROF
    rts
@stage:
    lda <zStage
    tax
.if MODE3
    jmp VlSetStage
.else
    lda f:VlStageProf,x
    dec a
    sta f:VL_V_PROF
    rts
.endif
@c00C5:
    lda #VL_PROF_00C5
    sta f:VL_V_PROF
    rts
@c0111:
    lda #VL_PROF_0111
    sta f:VL_V_PROF
    rts

; ======================================================================================================================================
; one channel (the original's RunListChannel body)
; ======================================================================================================================================
; WHAT IT DOES: One step of channel X by its kind A, for the profile in VL_V_PROF.
; Entry: A kind, X channel (8-bit). Exit: A, X, Y changed; 8-bit.
VlChannelRun:
.a8
.i8
    pha
    phx
    jsr VlEnsure
    plx
    pla
    pha
    txa
    sta f:VL_V_CH
    pla
    cmp #1
    beq @kind1
    cmp #3
    bne @other
    jmp @kind3
@other:                                 ; any other kind: one VRAM list, then the channel is free
    lda ListChannelList,x
    jsr VlRunList
    jmp VlFreeCh

@kind1:                                 ; a sequence of lists with holds
    lda ListChannelHold,x
    beq @k1
    dec ListChannelHold,x
    rts
@k1:
    M16
    lda #PF_SEQ
    jsr VlP1Prof                        ; P1 := the profile's sequence table: byte count, count x ptr3
    bne :+
    jmp @free1
:
    ldy #$0000
    lda [<zTemp06],y
    and #$00FF
    sta f:VL_V_T0                       ; the number of sequences
    lda f:VL_V_CH
    and #$00FF
    tax
    lda ListChannelList,x
    and #$00FF
    cmp f:VL_V_T0
    bcc :+
    jmp @free1
:
    sta f:VL_V_T1
    asl a
    clc
    adc f:VL_V_T1
    inc a
    tay                                 ; 1 + 3 * the list
    DEREF zTemp06                       ; P1 := the sequence's pairs
    bne :+
    jmp @free1
:
    lda ListChannelPlace,x
    and #$00FF
    asl a
    tay
    lda [<zTemp06],y                     ; hold | list << 8
    sta f:VL_V_T0
    and #$00FF
    cmp #$00FF
    bne :+
    jmp @free1
:
    cmp #$00FE
    beq @fe
    sep #$20
.a8
    sta ListChannelHold,x
    inc ListChannelPlace,x
    lda f:VL_V_T0+1
    sep #$10
.i8
    jmp VlRunList                       ; the hold's list; the channel goes on
.a16
.i16
@fe:                                    ; the sequence's end: the channel's own list runs and the channel is freed (the original's path after $FE)
    sep #$30
.a8
.i8
    stz ListChannelHold,x
    stz ListChannelPlace,x
    lda ListChannelList,x
    jsr VlRunList
    rep #$30                            ; (the jumps into @free1 arrive 16-bit)
.a16
.i16
@free1:
    sep #$30
.a8
.i8
    jmp VlFreeCh

@kind3:                                 ; a copy list
.a8
.i8
    lda f:VL_V_PROF                     ; the front end world's copy lists (the file screen's waves, the highlight copies) are native step streams (scenes.s ScChannelStep, by
    cmp #VL_PROF_00C5                   ; scenepic_core.s ScenePicChannel): the original's RunListChannel00C5 kind 3 (hold n / copy / restart / end, zPaused bit 0 stops it)
    bne @oldk3
    lda #$03
    CALL ScenePicChannel                ; X the channel kept; C set: the front end world is not on screen
    bcs @oldk3
    rts
@oldk3:
    lda <zPaused
    lsr a
    bcs @out3
    lda ListChannelPlace,x
    bne @started
    inc ListChannelPlace,x
    txa
    asl a
    tax
    M16
    lda #$0000
    sta ListWord,x                      ; the program starts at offset 0
    M8
    bra @blink
@started:
    lda ListChannelHold,x
    beq @blink
    dec ListChannelHold,x
@out3:
    rts
@blink:
    jmp VlKind3

; WHAT IT DOES: Frees channel VL_V_CH: kind, list, hold and place zero (ListWord stays, as in the original).
VlFreeCh:
.a8
.i8
    lda f:VL_V_CH
    tax
    stz ListChannelKind,x
    stz ListChannelList,x
    stz ListChannelHold,x
    stz ListChannelPlace,x
    rts

; WHAT IT DOES: Runs the copy list's program from ListWord until a hold (a hold: the channel waits), the end (the channel is freed) or a refused record (tried again next frame).
; Entry: 8-bit; VL_V_CH, VL_V_PROF set. Exit: 8-bit.
VlKind3:
.a8
.i8
    M16
    jsr VlRoomRec                       ; P1 := the room's record
    bcc :+
    jmp @free
:
    ldy #$0000
    lda [<zTemp06],y
    and #$00FF                          ; ncopy
    sta f:VL_V_T0
    lda f:VL_V_CH
    and #$00FF
    tax
    lda ListChannelList,x
    and #$00FF
    cmp f:VL_V_T0
    bcc :+
    jmp @free
:
    sta f:VL_V_T1
    asl a
    clc
    adc f:VL_V_T1
    clc
    adc #$0002
    tay
    DEREF zTemp00                       ; P0 := the program
    bne :+
    jmp @free
:
    lda f:VL_V_CH
    and #$00FF
.if MODE3
    tax
    sep #$20
.a8
    lda f:RoomRecPtr+2                  ; the room record's bank
    cmp f:VL_V_KEYB,x
    beq @bankok
    sta f:VL_V_KEYB,x
    rep #$20
.a16
    txa
    asl a
    tax
    lda f:RoomRecPtr
    sta f:VL_V_KEY,x                    ; another room: the offset belongs to the other room's program, the list starts over
    bra @reset
@bankok:
.a8
    rep #$20
.a16
    txa
    asl a
    tax
    lda f:RoomRecPtr
    cmp f:VL_V_KEY,x
    beq @same
    sta f:VL_V_KEY,x
@reset:
    lda #$0000
    sta ListWord,x
.else
    asl a
    tax
    lda f:BgRoom + BgrRoomRec
    cmp f:VL_V_KEY,x
    beq @same
    sta f:VL_V_KEY,x                    ; another room: the offset belongs to the other room's program, the list starts over
    lda #$0000
    sta ListWord,x
.endif
@same:
    lda ListWord,x
    tay                                 ; the offset the last frame left
    lda #$0000
    sta f:VL_V_MODE
    jsr VlExec                          ; A: 0 hold, 1 end, 2 refused; Y the offset
    pha
    lda f:VL_V_CH
    and #$00FF
    asl a
    tax
    tya
    sta ListWord,x
    pla
    cmp #$0001
    bne :+
    jmp @free
:
    cmp #$0002
    bne :+
    jmp @done
:
    lda f:VL_V_CH                       ; a hold: the channel waits that many frames
    and #$00FF
    tax
    sep #$20
.a8
    lda f:VL_V_HOLD
    sta ListChannelHold,x
    rep #$20                            ; (the jump into @done arrives 16-bit)
.a16
@done:
    M8
    rts
@free:
.a16
.i16
    M8
    jmp VlFreeCh

; ======================================================================================================================================
; a VRAM list (the original's VramListFromIndex: the list's data went to the video memory)
; ======================================================================================================================================
; WHAT IT DOES FOR THE GAME: a scene's picture list is drawn by scenepic (ScenePicList); the sprite part of the list is the sprite subsystem's (ObjLoadList takes every list number); the background part is the room's program for this list
; number: tile loads and background-table words, run now; what a refused record leaves is kept for the next blank (VlPending).
; Entry: A the list number (8-bit). Exit: 8-bit; A, X, Y changed.
VlRunList:
.a8
.i8
    sta f:VL_V_N
    lda #$00
    sta f:VL_V_N+1
    lda f:VL_V_N
    CALL ScenePicList                   ; scenepic_NOTES NEEDS 5: C clear = a scene picture's list, drawn (A nonzero: it names sprite patterns too)
    bcs @obj
    cmp #$00
    beq @drawn                          ; drawn, and no sprite patterns in it
@obj:
    lda f:VL_V_N
    CALL ObjLoadList
@drawn:
    M16
    jsr VlRoomRec
    bcc :+
    jmp @done
:
    ldy #$0000
    lda [<zTemp06],y                     ; ncopy | nvram << 8
    sta f:VL_V_T0
    and #$00FF
    sta f:VL_V_T1
    asl a
    clc
    adc f:VL_V_T1
    clc
    adc #$0002
    tay                                 ; the VRAM entries follow the copy programs
    lda f:VL_V_T0
    xba
    and #$00FF
    sta f:VL_V_CNT
@search:
    lda f:VL_V_CNT
    bne :+
    jmp @done
:
    dec a
    sta f:VL_V_CNT
    lda [<zTemp06],y
    and #$00FF
    cmp f:VL_V_N
    beq @found
    iny
    iny
    iny
    iny
    bra @search
@found:
    iny
    DEREF zTemp00                       ; P0 := the program
    bne :+
    jmp @done
:
    ldy #$0000
    lda #$0001
    sta f:VL_V_MODE
    jsr VlExec
    cmp #$0002
    beq :+
    jmp @done
:
    jsr VlPendAdd                       ; refused: finish it in a later blank
@done:
    M8
    rts

; WHAT IT DOES: Keeps the program at P0 from offset Y in the pending list (4 places; a fifth is dropped).
; Entry: M16, P0 the program, Y the offset. Exit: M16.
VlPendAdd:
.a16
.i16
    lda f:VL_V_NPEND
    cmp #VL_PEND_MAX
    bcs @full
    asl a
    asl a
    asl a
    tax
    lda <zTemp00
    sta f:VL_V_PEND,x
    lda <zTemp02
    and #$00FF
.if MODE3
    sta f:VL_V_T0
    lda f:RoomRecPtr+2
    and #$00FF
    xba
    ora f:VL_V_T0                       ; program bank | room record bank << 8
.endif
    sta f:VL_V_PEND+2,x
    tya
    sta f:VL_V_PEND+4,x
.if MODE3
    lda f:RoomRecPtr
.else
    lda f:BgRoom + BgrRoomRec
.endif
    sta f:VL_V_PEND+6,x                 ; the room it belongs to (its record's low word)
    lda f:VL_V_NPEND
    inc a
    sta f:VL_V_NPEND
@full:
    rts

; WHAT IT DOES: Runs the first pending program on (the first blank that has room), then the next, until one is refused again.
; Entry/Exit: 8-bit.
VlPending:
.a8
.i8
.if MODE3
    jsr VlCtxProf                       ; the pending programs are a stage's (native data): another overlay's frame leaves them
    lda f:VL_V_PROF
    cmp #VL_PROF_NAT
    beq :+
    rts
:
.endif
    M16
@again:
    lda f:VL_V_NPEND
    beq @out
    lda f:VL_V_PEND+6
.if MODE3
    cmp f:RoomRecPtr
    bne @gone
    lda f:VL_V_PEND+2
    xba
    and #$00FF
    sta f:VL_V_T0
    lda f:RoomRecPtr+2
    and #$00FF
    cmp f:VL_V_T0
.else
    cmp f:BgRoom + BgrRoomRec
.endif
    bne @gone                           ; another room is loaded now: its programs are not these
    lda f:VL_V_PEND
    sta <zTemp00
    lda f:VL_V_PEND+2
.if MODE3
    and #$00FF
.endif
    sta <zTemp02
    lda f:VL_V_PEND+4
    tay
    lda #$0001
    sta f:VL_V_MODE
    jsr VlExec
    cmp #$0002
    bne @gone
    tya
    sta f:VL_V_PEND+4                   ; refused again: the same place next blank
    bra @out
@gone:
    ldx #$0000                          ; the others move up
@shift:
    lda f:VL_V_PEND+8,x
    sta f:VL_V_PEND,x
    inx
    inx
    cpx #(VL_PEND_MAX - 1) * 8
    bcc @shift
    lda f:VL_V_NPEND
    dec a
    sta f:VL_V_NPEND
    bra @again
@out:
    M8
    rts

; ======================================================================================================================================
; the program interpreter
; ======================================================================================================================================
; WHAT IT DOES: Runs the program at P0 (ptr3 in zTemp00-02) from offset Y. Ops: see vlist.inc. A load is one kind-0 queue record (VqAdd); a refused one stops the run and leaves
; its own offset in Y. In a channel's mode (VL_V_MODE 0) a hold stops the run, a restart goes back to offset 0 (at most four times in a call); in a list's mode (1) holds and restarts
; are skipped/ended.
; Entry: M16, Y the offset, VL_V_MODE. Exit: M16; A 0 hold (VL_V_HOLD, Y after the hold), 1 end, 2 refused (Y the refused op's offset).
VlExec:
.a16
.i16
    lda #$0000
    sta f:VL_V_GUARD
@op:
    tya
    sta f:VL_V_OP
    lda [<zTemp00],y
    and #$00FF
    beq @hold
    cmp #OP_LOAD
    beq @load
    cmp #OP_RESTART
    beq @rst
.if MODE3
    cmp #OP_MAPN
    bne :+
    jmp @mapn
:
.endif
    cmp #OP_MAP
    bne @end
    jmp @map
@end:
    lda #$0001
    rts
@hold:
    iny
    lda [<zTemp00],y
    and #$00FF
    sta f:VL_V_HOLD
    iny
    lda f:VL_V_MODE
    bne @op                             ; a list's program does not wait
    lda #$0000
    rts
@rst:
    lda f:VL_V_MODE
    bne @end
    lda f:VL_V_GUARD
    inc a
    sta f:VL_V_GUARD
    ldy #$0000
    cmp #$0004
    bcc @op
    lda #$0000
    sta f:VL_V_HOLD                     ; a program of restarts and no hold: end the frame as a hold of nothing
    lda #$0000
    rts
@load:
    iny
    lda [<zTemp00],y                     ; the SNES VRAM word address
    sta f:EngVqArg
    iny
    iny
    lda [<zTemp00],y                     ; the offset of the 32 bytes in their tile unit
    sta f:VL_V_T0
    iny
    iny
    lda [<zTemp00],y                     ; the length in bytes
    sta f:EngVqArg+5
    iny
    iny
    lda [<zTemp00],y                     ; the tile unit's number (the byte after it is the next op: masked off)
    and #$00FF
    sta f:VL_V_T1
    asl a
    clc
    adc f:VL_V_T1                        ; x 3: VlTileTab's entry
    tax
    iny
    tya
    sta f:VL_V_Y                        ; the next op
.if MODE3
    lda f:VL_V_PROF
    and #$00FF
    cmp #VL_PROF_NAT
    bne @oldtab
    lda f:LsTileTab,x                   ; a native program's tile unit (PAGED): only the address is read here, never a byte of the tiles
    clc
    adc f:VL_V_T0                       ; the unit is at most $8000 bytes and starts on a $8000 boundary: no carry into the bank
    sta f:EngVqArg+2
    sep #$20
.a8
    lda f:LsTileTab+2,x                 ; the paged bank byte ($C0 or more: the NMI pages the window for the DMA)
    bra @gotbank
.a16
@oldtab:
.endif
    lda f:VlTileTab,x                    ; the unit's far address (a PAGED unit: only the address is read here, never a byte of the tiles)
    clc
    adc f:VL_V_T0                        ; the unit is at most $8000 bytes and starts on a $8000 boundary: no carry into the bank
    sta f:EngVqArg+2
    sep #$20
.a8
    lda f:VlTileTab+2,x                  ; the paged bank byte ($C0 or more: the NMI pages the window for the DMA)
@gotbank:
    sta f:EngVqArg+4
    sep #$10
.i8
    ldx #VQ_BG
    CALL VqAdd
    rep #$30
.a16
.i16
    bcs @refused
    lda f:VL_V_Y
    tay
    jmp @op
@refused:
    lda f:VL_V_OP
    tay
    lda #$0002
    rts
@map:                                   ; background-table words, by bg_map
    iny
    lda [<zTemp00],y                     ; the table's cell number
    sta f:VL_V_T0
    iny
    iny
    lda [<zTemp00],y
    and #$00FF                          ; the count
    sta f:VL_V_CNT
    iny
    tya
    sta f:VL_V_Y                        ; the first word
    sep #$30
.a8
.i8
    lda f:VL_V_T0
    tax
    lda f:VL_V_T0+1
    tay
    CALL SetVramAddresses
    rep #$30
.a16
.i16
@mw:
    lda f:VL_V_CNT
    beq @mdone
    dec a
    sta f:VL_V_CNT
    lda f:VL_V_Y
    tay
    lda [<zTemp00],y
    iny
    iny
    sta f:VL_V_T1
    tya
    sta f:VL_V_Y
    sep #$30
.a8
.i8
    lda f:VL_V_T1+1
    sta <zTemp04
    lda f:VL_V_T1
    CALL WriteTile
    rep #$30
.a16
.i16
    bra @mw
@mdone:
    lda f:VL_V_Y
    tay
    jmp @op
.if MODE3
@mapn:                                  ; a native program's background-table words: SNES word and original word, RoomMapPut for cell, cell + 1, ...
    iny
    lda [<zTemp00],y                    ; the first cell
    sta f:VL_V_T0
    iny
    iny
    lda [<zTemp00],y
    and #$00FF                          ; the count
    sta f:VL_V_CNT
    iny
    tya
    sta f:VL_V_Y                        ; the first pair
@np:
    lda f:VL_V_CNT
    beq @ndone
    dec a
    sta f:VL_V_CNT
    lda f:VL_V_Y
    tay
    lda [<zTemp00],y                    ; the SNES map word
    sta f:VL_V_T1
    iny
    iny
    lda [<zTemp00],y                    ; the original word
    iny
    iny
    pha
    tya
    sta f:VL_V_Y                        ; the next pair
    ply                                 ; Y the original word
    lda f:VL_V_T0
    tax                                 ; X the cell
    lda f:VL_V_T1                       ; A the SNES word
    CALL RoomMapPut                     ; A the SNES word, X the cell, Y the original word (rooms.s: the long entry must keep M16: `; @db caller`)
    lda f:VL_V_T0
    inc a
    sta f:VL_V_T0
    bra @np
@ndone:
    lda f:VL_V_Y
    tay
    jmp @op
.endif

; ======================================================================================================================================
; directories
; ======================================================================================================================================
; WHAT IT DOES: P1 (zTemp06-08) := the ptr3 at the field of the profile's record: A the field's offset in the record (PF_*), the profile in VL_V_PROF.
; Entry: M16. Exit: M16; Z set when the pointer is null; A, X changed.
VlP1Prof:
.a16
.i16
    sta f:VL_V_T1
    lda f:VL_V_PROF
    and #$00FF
.if MODE3
    cmp #VL_PROF_NAT
    beq @native
    cmp #$00FF
    bne @scene
    lda #$0000                          ; no profile: a null pointer
    sta <zTemp06
    sta <zTemp08
    rts
@native:                                ; ListStageProf: 9 bytes by (slot * 2 + character): ptr3 sequences, ptr3 handles, ptr3 sprite mask
    lda f:VL_V_SLOT
    and #$00FF
    asl a
    sta f:VL_V_T0
    lda <zCharacter
    and #$0001
    clc
    adc f:VL_V_T0
    sta f:VL_V_T0                       ; slot * 2 + character
    asl a
    asl a
    asl a
    clc
    adc f:VL_V_T0                       ; * 9
    sta f:VL_V_T0
    lda f:VL_V_T1
    cmp #PF_HND
    bne :+
    lda #$0003                          ; the handles follow the sequences
    bra :++
:
    lda #$0000
:
    clc
    adc f:VL_V_T0
    tax
    lda f:ListStageProf,x
    sta <zTemp06
    sta f:VL_V_T0
    sep #$20
.a8
    lda f:ListStageProf+2,x
    rep #$20
.a16
    and #$00FF
    sta <zTemp08
    ora f:VL_V_T0
    rts
@scene:
.endif
    asl a
    asl a
    asl a                               ; * 8
    sta f:VL_V_T0
    asl a                               ; * 16
    clc
    adc f:VL_V_T0                       ; * 24
    clc
    adc f:VL_V_T1
    tax
    lda f:VlProf,x
    sta <zTemp06
    sta f:VL_V_T0
    sep #$20
.a8
    lda f:VlProf+2,x
    rep #$20
.a16
    and #$00FF
    sta <zTemp08
    ora f:VL_V_T0
    rts

; WHAT IT DOES: P1 := the record of the room that is loaded (BgRoom: step, entry, character) in the profile's room table.
; Entry: M16. Exit: M16; C set when there is none (no room loaded, a scene's profile, no program data for the room); A, X, Y changed.
VlRoomRec:
.a16
.i16
.if MODE3
    lda f:VL_V_PROF
    and #$00FF
    cmp #VL_PROF_NAT
    bne @scene
    lda f:RoomRecPtr                    ; the loaded native room's record (rooms.s RoomFind)
    sta <zTemp06
    sta f:VL_V_T0
    lda f:RoomRecPtr+2
    and #$00FF
    sta <zTemp08
    ora f:VL_V_T0
    bne :+
    jmp @none
:
    ldy #RN_LISTS
    DEREF zTemp06                       ; P1 := the room's list record
    bne :+
    jmp @none
:
    clc
    rts
@scene:
.endif
    sep #$30
.a8
.i8
    lda f:VL_V_PROF
    cmp #VL_NPROF_STAGE
    bcc :+
    jmp @none8
:
    lda f:BgRoom + BgrValid
    bne :+
    jmp @none8
:
    rep #$30
.a16
.i16
    lda f:BgRoom + BgrCharacter
    and #$0001
    sta f:VL_V_T0
    asl a
    clc
    adc f:VL_V_T0
    clc
    adc #PF_ROOMS0                      ; PF_ROOMS0 + 3 * character
    jsr VlP1Prof
    bne :+
    jmp @none
:
    ldy #$0000
    lda [<zTemp06],y
    sta f:VL_V_T0                       ; steps | entries << 8
    lda f:BgRoom + BgrStep
    and #$00FF
    sta f:VL_V_T1
    lda f:VL_V_T0
    and #$00FF
    cmp f:VL_V_T1
    bne :+
    jmp @none
:
    bcs :+
    jmp @none
:
    lda f:BgRoom + BgrEntry
    and #$00FF
    sta f:VL_V_CNT
    lda f:VL_V_T0
    xba
    and #$00FF
    sta f:VL_V_T0                       ; entries
    cmp f:VL_V_CNT
    bne :+
    jmp @none
:
    bcs :+
    jmp @none
:
    lda f:VL_V_T1
    tax                                 ; step times
    lda f:VL_V_CNT                      ; + entry
@mul:
    cpx #$0000
    beq @idx
    clc
    adc f:VL_V_T0
    dex
    bra @mul
@idx:
    sta f:VL_V_T1
    asl a
    clc
    adc f:VL_V_T1
    clc
    adc #$0002
    tay                                 ; 2 + 3 * index
    DEREF zTemp06
    bne :+
    jmp @none
:
    clc
    rts
@none8:
.a8
.i8
    rep #$30
.a16
.i16
@none:
    sec
    rts

.a8
.i8
; ======================================================================================================================================
; the hardware halves the original's list runners call: the lists are converted data, so the streams have nothing left to run
; ======================================================================================================================================
; @original VramListRun 00C5:169 (and VramListRun0111 0111:169, VramListRun14E1 14E1:138, VramListRun1531 1531:136)
; WHAT IT DOES FOR THE GAME: runs the VRAM list at zp $14 (zProduct1/2, the list's address in the overlay's own table): its words went to the video memory. Here the address is only
; a handle: the profile's handle table (build time, the overlay's list table in order) names the list number, and VlRunList does what the list's native data says.
; Entry: zProduct1/2 the list's address in the overlay, Y the place. Exit: A $FF, C and Z set, N clear (the original's last test); X, Y changed.
VramListRun:
.a8
.i8
    jsr VlCtxProf
    bra VlHandleRun
VramListRun0111:
.a8
.i8
    lda #VL_PROF_0111
    sta f:VL_V_PROF
    bra VlHandleRun
VramListRun14E1:
VramListRun1531:                        ; no handle table is built for these two overlays (OPEN 7): nothing to run
    lda #$FF
    sta f:VL_V_PROF
VlHandleRun:
    jsr VlEnsure
    lda f:VL_V_PROF
    cmp #$FF
    beq @out
    M16
    lda #PF_HND
    jsr VlP1Prof
    beq @nohnd
    ldy #$0000
    lda [<zTemp06],y
    sta f:VL_V_CNT                      ; the handles
    iny
    iny
    lda <zProduct1
    sta f:VL_V_T1
@s:
    lda f:VL_V_CNT
    beq @nohnd
    dec a
    sta f:VL_V_CNT
    lda [<zTemp06],y
    cmp f:VL_V_T1
    beq @found
    iny
    iny
    iny
    bra @s
@found:
    iny
    iny
    sep #$20
.a8
    lda [<zTemp06],y
    sep #$10
.i8
    jsr VlRunList
    bra @out
.a16
.i16
@nohnd:                                 ; no handle names this pointer
@out16:
    M8
@out:
    lda #$FF
    cmp #$FF
    rts

; @original VramCommandsFetch 00C5:1CD, Next 00C5:201, Repeat 00C5:20E, Pairs 00C5:22B, Address 00C5:266, AddressAdd 00C5:247 and their copies in 0111, 14E1 and 1531
; WHAT IT DOES FOR THE GAME: the video chip's command stream of a VRAM list (counted words, a repeated word, pairs, a new write address, an address added); its commands are run at build time
; (tools/snes/engine/vlist_build.py runs the list as video.py does and keeps what it wrote), so there is no stream here: every name returns as the original does at the stream's $FF.
; Entry: any. Exit: A $FF, C and Z set, N clear.
VramCommandsNext:
VramCommandsNext0111:
VramCommandsNext14E1:
VramCommandsNext1531:
VramCommandsFetch:
VramCommandsFetch0111:
VramCommandsFetch14E1:
VramCommandsFetch1531:
VramCommandsRepeat:
VramCommandsRepeat0111:
VramCommandsRepeat14E1:
VramCommandsRepeat1531:
VramCommandsPairs:
VramCommandsPairs0111:
VramCommandsPairs14E1:
VramCommandsPairs1531:
VramCommandsAddress:
VramCommandsAddress0111:
VramCommandsAddress14E1:
VramCommandsAddress1531:
VramCommandsAddressAdd:
VramCommandsAddressAdd0111:
VramCommandsAddressAdd14E1:
VramCommandsAddressAdd1531:
    lda #$FF
    cmp #$FF
    rts

; @original SaveVramToRam 0048:60A
; WHAT IT DOES FOR THE GAME: copied $400 bytes of video memory ($7E00, the stage's last pattern cells) to StageVramCopy so a secret stage, stage $0C or stage $10 could put the picture back.
; HOW: nothing: no routine of the game reads StageVramCopy (grep of snes/game and asm/rondo), and the video memory's cells are the sprite subsystem's; the buffer is left as it is.
; Entry: nothing. Exit: A, X, Y kept.
SaveVramToRam:
.a8
.i8
    rts

; @original ListChannelVramCopy (the hardware half of the front-end runners' kind-3 copy)
; WHAT IT DOES FOR THE GAME: copied zTemp0C words inside the video memory from zTemp08/09 to zTemp0A/0B (tile animation of a scene picture). The scene overlays that call it (0111, 14E1, 1531,
; 1551) show pictures that are the scene subsystem's (menu_), whose tiles are not in a room's table: no native data exists for the copy (OPEN 6).
; Entry: zTemp08-0C. Exit: A, X, Y and the flags kept; zTemp00/01 kept.
ListChannelVramCopy:
.a8
.i8
    php
    pha
    phx
    phy
    lda <zTemp00                ; the sprite engine's copy (obj2 NEEDS 6): zTemp00-01 the source, 02-03 the destination, 04 the words, from zTemp08-0C
    pha
    lda <zTemp01
    pha
    lda <zTemp02
    pha
    lda <zTemp03
    pha
    lda <zTemp04
    pha
    lda <zTemp08
    sta <zTemp00
    lda <zTemp09
    sta <zTemp01
    lda <zTemp0A
    sta <zTemp02
    lda <zTemp0B
    sta <zTemp03
    lda <zTemp0C
    sta <zTemp04
    CALL ObjCopyVram
    pla
    sta <zTemp04
    pla
    sta <zTemp03
    pla
    sta <zTemp02
    pla
    sta <zTemp01
    pla
    sta <zTemp00
    ply
    plx
    pla
    plp
    rts
