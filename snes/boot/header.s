; The cartridge header and the S-CPU's vectors, at the end of the first 32 KB of ROM.
; HOW: map mode $23 and cartridge type $35 are the SA-1 with battery RAM; RAM size 8 is
; BW-RAM's 256 KB. The checksum and its complement are filled in by tools/snes/build.py.

.p816

.import Reset, Nmi, Unused

.segment "HEADER"               ; $00:FFB0
    .byte "  "                  ; maker code
    .byte "    "                ; game code
    .res 7, $00                 ; reserved
    .byte $00                   ; expansion RAM: none
    .byte $00                   ; special version
    .byte $00                   ; cartridge sub-type
    .byte "CHI NO RONDO         "   ; title, 21 bytes
    .byte $23                   ; map mode: SA-1
    .byte $35                   ; ROM, SA-1, RAM, battery
    .byte $0A                   ; ROM size: 1 MB
    .byte $08                   ; RAM size: 256 KB
    .byte $00                   ; Japan
    .byte $33                   ; the extended header is used
    .byte $00                   ; version
    .word $FFFF                 ; checksum complement (build.py)
    .word $0000                 ; checksum (build.py)

.segment "VECTORS"              ; $00:FFE0
    .word Unused, Unused        ; native mode
    .word Unused                ; COP
    .word Unused                ; BRK
    .word Unused                ; ABORT
    .word Nmi                   ; NMI
    .word Unused
    .word Unused                ; IRQ
    .word Unused, Unused        ; emulation mode
    .word Unused                ; COP
    .word Unused
    .word Unused                ; ABORT
    .word Unused                ; NMI
    .word Reset                 ; RESET
    .word Unused                ; IRQ and BRK
