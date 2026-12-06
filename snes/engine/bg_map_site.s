; bg_map_site: the words the game's objects write into the background map themselves (snes/native_plan/format_lists.md section 6).
; The original's objects put words of the PC Engine's tile numbers into the table at run time (a block set's broken block, a column of the ripple floor, the hit
; countdown's cells, the swing's strips). Natively each of those words is made once, at build time, a SNES map word of the loaded room (tools/snes/native/lists.py
; site_image: the room's own tile slot), next to the game's collision word (the original's word, as terrain.s reads it); the room's list record names the image.
; The game's routines keep their names and their cells (the game's own 64 x 64 map cell numbers); what they write is looked up by a plain index in the room's image.
; SA-1 code, game conventions (snes/game/CONVENTIONS.md): `CALL Name`, D = $3000, M = X = 1 on entry and exit; every routine keeps the registers its original keeps.

.p816
.include "state.inc"
.include "engine.inc"
.include "bg_load.inc"
.include "bg_map.inc"

.export BlockDrawTiles0D53, DrawColumnCell0ECB, HitCountdownThenTileRowsDraw161E, SoundAndTileWriteAtFrame24Vdc, SwingSlotChain07DFWriteStrips
.export SiteWriteColTile161E

.import RoomRecPtr                       ; snes/native/rooms.s: the loaded room's record (ptr3, 0 none)

V = BGM_VARS

; The long forms of LDX/LDY/STX/STY do not exist: these keep A (M16, X16).
.macro LDXF addr
    pha
    lda f:addr
    tax
    pla
.endmacro
.macro LDYF addr
    pha
    lda f:addr
    tay
    pla
.endmacro
.macro STXF addr
    pha
    txa
    sta f:addr
    pla
.endmacro
.macro STYF addr
    pha
    tya
    sta f:addr
    pla
.endmacro

.segment "CODE"
.a8
.i8

; WHAT IT DOES: Makes SITE_IMG the loaded room's image (the room record's list record ends in a ptr3 to it: word length, the image), copied again only when another room
; record is loaded; no room, or none for the room: NT 0 (SiteTable finds no table).
; Entry: M16. Exit: M16; A, X, Y changed; zTemp0C-0F kept.
SiteEnsure:
.a16
.i16
    lda f:SITE_KEYV+4
    cmp #$5A5A
    bne @new                            ; the battery RAM comes up with whatever it held
    lda f:RoomRecPtr
    cmp f:SITE_KEYV
    bne @new
    lda f:RoomRecPtr+2
    and #$00FF
    cmp f:SITE_KEYV+2
    bne @new
    rts
@new:
    lda #$5A5A
    sta f:SITE_KEYV+4
    lda f:RoomRecPtr
    sta f:SITE_KEYV
    lda f:RoomRecPtr+2
    and #$00FF
    sta f:SITE_KEYV+2
    lda #$0000
    sta f:SITE_IMG                      ; NT 0 until the copy is done
    lda f:SITE_KEYV
    ora f:SITE_KEYV+2
    bne :+
    rts
:
    lda <zTemp0C
    pha
    lda <zTemp0E
    pha
    lda f:SITE_KEYV
    sta <zTemp0C
    lda f:SITE_KEYV+2
    sta <zTemp0E
    ldy #RN_LISTS                       ; the room's list record
    lda [<zTemp0C],y
    sta f:V+V_S6
    iny
    iny
    lda [<zTemp0C],y
    and #$00FF
    sta <zTemp0E
    lda f:V+V_S6
    sta <zTemp0C
    ora <zTemp0E
    beq @restore
    ldy #$0000
    lda [<zTemp0C],y                    ; ncopy | nvram << 8
    sta f:V+V_S6
    and #$00FF
    sta f:V+V_S7
    asl a
    clc
    adc f:V+V_S7                        ; 3 * ncopy
    sta f:V+V_S7
    lda f:V+V_S6
    xba
    and #$00FF
    asl a
    asl a                               ; 4 * nvram
    clc
    adc f:V+V_S7
    clc
    adc #$0002
    tay                                 ; the ptr3 to the site image follows the entries
    lda [<zTemp0C],y
    sta f:V+V_S6
    iny
    iny
    lda [<zTemp0C],y
    and #$00FF
    sta <zTemp0E
    lda f:V+V_S6
    sta <zTemp0C
    ora <zTemp0E
    beq @restore
    ldy #$0000
    lda [<zTemp0C],y                    ; the image's length in bytes
    sta f:V+V_S7
    ldy #$0002
    ldx #$0000
@copy:
    lda [<zTemp0C],y
    sta f:SITE_IMG,x
    iny
    iny
    inx
    inx
    txa
    cmp f:V+V_S7
    bcc @copy
@restore:
    pla
    sta <zTemp0E
    pla
    sta <zTemp0C
    rts

; WHAT IT DOES: The room's site table A.
; Entry: M16, A the table id (SITE_*). Exit: M16; C clear: X the table's offset in SITE_IMG (its word count is at SITE_IMG + X); C set: the room has none (X changed).
SiteTable:
.a16
.i16
    pha
    jsr SiteEnsure
    pla
    cmp f:SITE_IMG
    bcs @none
    asl a
    tax
    lda f:SITE_IMG+2,x
    beq @none
    tax
    clc
    rts
@none:
    sec
    rts

; WHAT IT DOES: One cell of the map from a "pairs" table: the SNES word and the collision word of pair Y into the shadow and TerrainMap (RoomMapPut).
; Entry: M16, A the cell, X the table's offset (SiteTable), Y the pair index. Exit: M16; A, X, Y changed.
SitePut:
.a16
.i16
    sta f:V+V_S6
    STXF V+V_S7
    tya
    asl a
    asl a
    clc
    adc f:V+V_S7
    tax
    lda f:SITE_IMG+4,x                  ; the collision word (the table's count word, then 4 bytes a pair)
    tay
    lda f:SITE_IMG+2,x                  ; the SNES word
    pha
    lda f:V+V_S6
    tax
    pla
    CALL RoomMapPut
    rts

; WHAT IT DOES: V_S2 pairs of a table from pair Y, into consecutive cells from A.
; Entry: M16, A the first cell, X the table's offset, Y the first pair, V_S2 the count. Exit: M16; A, X, Y changed.
SiteRun:
.a16
.i16
    sta f:V+V_S3
    STXF V+V_S4
    STYF V+V_S5
@n:
    lda f:V+V_S3
    LDXF V+V_S4
    LDYF V+V_S5
    jsr SitePut
    lda f:V+V_S3
    inc a
    sta f:V+V_S3
    lda f:V+V_S5
    inc a
    sta f:V+V_S5
    lda f:V+V_S2
    dec a
    sta f:V+V_S2
    bne @n
    rts

; @original BlockDrawTiles0D53 0D53:358
; WHAT IT DOES: The two words of a broken block (the original's $01CF and $017E) at the map cell the object's start argument names (a table of 11 cells), side by side.
; Entry: X the object. Exit: X kept; zTemp10-11 the cell.
; @disc load stage 8
; @disc words BlockTileAddresses0D53 6C:938F 11
BlockDrawTiles0D53:
.a8
.i8
    phx
    lda f:OBJ_START_ARG,x
    asl a
    tay
    lda BlockTileAddresses0D53,y
    sta <zTemp10
    lda BlockTileAddresses0D53+1,y
    sta <zTemp11
    rep #$30
.a16
.i16
    lda <zTemp10
    and #$0FFF
    sta f:V+V_S0
    lda #SITE_BLOCK
    jsr SiteTable
    bcs @out
    ldy #$0000
    lda #$0002
    sta f:V+V_S2
    lda f:V+V_S0
    jsr SiteRun
@out:
    sep #$30
.a8
.i8
    plx
    rts

; @original DrawColumnCell0ECB 0ECB:595
; WHAT IT DOES: The map words of one column's cell, down a column (a row of the table is $40 cells on), from the cell zTemp07:zTemp05: the sequence of the room's table
; SITE_COL*_D that table SITE_COL*_P (A) names for column X, until the sequence's end (a cell of $1000 or more is not written, as the original's).
; Entry: A the pointers table's id (SITE_COLDN_P, _UP_P, _DNB_P, _UPB_P), X the column, zTemp05, zTemp07 the cell's address. Exit: X kept; A 0, C set.
DrawColumnCell0ECB:
.a8
.i8
    phx
    rep #$30
.a16
.i16
    and #$00FF
    sta f:V+V_S2                        ; the pointers table
    sep #$20
.a8
    lda <zTemp05
    sta f:V+V_S3
    lda <zTemp07
    sta f:V+V_S3+1
    rep #$20
.a16
    lda f:V+V_S2
    jsr SiteTable
    bcc :+
    jmp @end
:
    STXF V+V_S4                        ; the pointers' offset
    lda f:V+V_S2
    inc a
    jsr SiteTable                       ; the sequences
    bcc :+
    jmp @end
:
    STXF V+V_S5
    lda 1,s
    and #$00FF                          ; the column
    asl a
    clc
    adc f:V+V_S4
    tax
    lda f:SITE_IMG+2,x                  ; its sequence's first pair
    asl a
    asl a
    clc
    adc f:V+V_S5
    clc
    adc #$0002
    sta f:V+V_S6                        ; the first pair's offset
@next:
    LDXF V+V_S6
    lda f:SITE_IMG+2,x
    cmp #$FFFF
    beq @end
    tay                                 ; the collision word
    lda f:SITE_IMG,x                    ; the SNES word
    pha
    lda f:V+V_S3
    cmp #$1000
    bcs @skip
    tax
    pla
    CALL RoomMapPut
    bra @adv
@skip:
    pla
@adv:
    lda f:V+V_S6
    clc
    adc #$0004
    sta f:V+V_S6
    lda f:V+V_S3
    clc
    adc #64
    sta f:V+V_S3
    bra @next
@end:
    sep #$30
.a8
.i8
    plx
    lda #$00
    sec
    rts

; WHAT IT DOES: The word of tile pair A of DrawColumnWhenReady161E's list at the write cursor (the map cell VramWriteByArg161E set), the cursor one on.
; Entry: A the pair (0 to 19). Exit: A, X, Y kept.
SiteWriteColTile161E:
.a8
.i8
    pha
    phx
    phy
    rep #$30
.a16
.i16
    and #$00FF
    sta f:V+V_S1
    lda #SITE_COLTILE
    jsr SiteTable
    bcs @out
    lda f:V+V_WR
    and #$0FFF
    LDYF V+V_S1
    jsr SitePut
@out:
    lda f:V+V_WR
    inc a
    sta f:V+V_WR
    sep #$30
.a8
.i8
    ply
    plx
    pla
    rts

; @original HitCountdownThenTileRowsDraw161E 161E:...
; WHAT IT DOES: Two words (the original's $0111) side by side at the map cell the table gives for the object's OBJ_WORK_D (0 to 6).
; Entry: X the object. Exit: X kept.
; @disc load stage 14
; @disc words HitCountdownTileAddresses 71:D02C 7
HitCountdownThenTileRowsDraw161E:
.a8
.i8
    phx
    lda f:OBJ_WORK_D,x
    asl a
    tay
    lda HitCountdownTileAddresses,y
    sta f:V+V_S0
    lda HitCountdownTileAddresses+1,y
    sta f:V+V_S0+1
    rep #$30
.a16
.i16
    lda #SITE_HIT
    jsr SiteTable
    bcs @out
    lda f:V+V_S0
    and #$0FFF
    ldy #$0000
    pha
    lda #$0002
    sta f:V+V_S2
    pla
    jsr SiteRunSame
@out:
    sep #$30
.a8
.i8
    plx
    rts

; WHAT IT DOES: As SiteRun with one pair written V_S2 times (consecutive cells): Y is the pair, kept for each cell.
; Entry: M16, A the first cell, X the table's offset, Y the pair, V_S2 the count. Exit: M16.
SiteRunSame:
.a16
.i16
    sta f:V+V_S3
    STXF V+V_S4
    STYF V+V_S5
@n:
    lda f:V+V_S3
    LDXF V+V_S4
    LDYF V+V_S5
    jsr SitePut
    lda f:V+V_S3
    inc a
    sta f:V+V_S3
    lda f:V+V_S2
    dec a
    sta f:V+V_S2
    bne @n
    rts

; @original SoundAndTileWriteAtFrame24Vdc (the video half of 70:SoundAndTileAtFrame24)
; WHAT IT DOES: The word (the original's $518F) twice at row 6, map column A (0 to 63).
; Entry: A the column. Exit: A, X, Y kept.
SoundAndTileWriteAtFrame24Vdc:
.a8
.i8
    pha
    phx
    phy
    rep #$30
.a16
.i16
    and #$00FF
    clc
    adc #$0180
    sta f:V+V_S0
    lda #SITE_SOUND
    jsr SiteTable
    bcs @out
    lda #$0002
    sta f:V+V_S2
    lda f:V+V_S0
    ldy #$0000
    jsr SiteRunSame
@out:
    sep #$30
.a8
.i8
    ply
    plx
    pla
    rts

; @original SwingSlotChain07DF 71:D711 (its two video loops)
; WHAT IT DOES: When the swing ends, two strips of 16 map words at cells $062C and $066C: pairs 0-15 and 16-31 of the room's table.
; Entry: none. Exit: X kept as the original's video half leaves it.
; @disc load stage 4
SwingSlotChain07DFWriteStrips:
.a8
.i8
    phx
    rep #$30
.a16
.i16
    lda #SITE_SWING
    jsr SiteTable
    bcs @out
    STXF V+V_S0
    lda #$0010
    sta f:V+V_S2
    LDXF V+V_S0
    ldy #$0000
    lda #$062C
    jsr SiteRun
    lda #$0010
    sta f:V+V_S2
    LDXF V+V_S0
    ldy #$0010
    lda #$066C
    jsr SiteRun
@out:
    sep #$30
.a8
.i8
    plx
    rts
