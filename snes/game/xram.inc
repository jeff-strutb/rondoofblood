; Access to the game's RAM outside the native window: BW-RAM banks $42-$43 (state.inc's xbyte names, 24-bit addresses), where a long
; address has no ,y form. Include after state.inc. Not for use between XB_ON and XB_OFF with any other absolute name: the data bank is
; $42 there. A, X, Y and C V are kept; N and Z are not (XB_OFF's PLB sets them from the old data bank; XLD_Y's ORA restores N Z of A).
.macro XB_ON
    phb
    pea $4242
    plb
    plb
.endmacro
.macro XB_OFF
    plb
.endmacro
; one access with the data bank switched: XLD_Y Name+k loads A, XST_Y stores A (Y indexed)
.macro XLD_Y addr
    XB_ON
    lda .loword(addr),y
    XB_OFF
    ora #$00
.endmacro
.macro XST_Y addr
    XB_ON
    sta .loword(addr),y
    XB_OFF
.endmacro
; a read through a zero-page pointer into the extended RAM (the pointers SelectBlockTables* make lead into StageBlockTiles, bank $42): XLD_IZY zTemp04
.macro XLD_IZY zp
    XB_ON
    lda (zp),y
    XB_OFF
    ora #$00
.endmacro
