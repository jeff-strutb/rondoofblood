; header.s -- the cart's header: an SA-1 cart (map mode $23, type $35: SA-1, RAM and battery), 4 MB of ROM, 256 KB
; of BW-RAM. The checksum is filled in by ncart.py.
.segment "HEADER"
    .byte "ZZ", "RNDO"              ; $FFB0 maker, game code
    .byte 0, 0, 0, 0, 0, 0, 0       ; $FFB6
    .byte 0, 0, 0                   ; $FFBD expansion RAM, special version, chipset subtype
    .byte "RONDO SA1 NATIVE     "   ; $FFC0 title, 21 bytes
    .byte $23                       ; $FFD5 map mode: SA-1
    .byte $35                       ; $FFD6 SA-1, RAM, battery
    .byte $0C                       ; $FFD7 ROM 4 MB
    .byte $08                       ; $FFD8 RAM 256 KB
    .byte $00                       ; $FFD9 region
    .byte $33                       ; $FFDA the extended header is present
    .byte $00                       ; $FFDB version
    .word $FFFF, $0000              ; $FFDC checksum complement, checksum
