; The cartridge header and the vectors of the --game build (replaces snes/boot/header.s there): the same header, but COP, BRK and ABORT go to the
; halt screen (kernel_halt.s HaltVector) instead of a hang. The SA-1 reads the same COP/BRK/ABORT vectors; its reset, NMI and IRQ come from SA1_CRV/CNV/CIV.
; tools/snes/logic/gamebuild.py sets the ROM size byte and the checksum.

.p816

.import Reset, Nmi, Unused, HaltVector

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
    .byte $0D                   ; ROM size: 8 MB (the build sets the real one)
    .byte $08                   ; RAM size: 256 KB
    .byte $00                   ; Japan
    .byte $33                   ; the extended header is used
    .byte $00                   ; version
    .word $FFFF                 ; checksum complement (gamebuild.py)
    .word $0000                 ; checksum (gamebuild.py)

.segment "VECTORS"              ; $00:FFE0
    .word Unused, Unused        ; native mode
    .word HaltVector            ; COP
    .word HaltVector            ; BRK
    .word HaltVector            ; ABORT
    .word Nmi                   ; NMI
    .word Unused
    .word Unused                ; IRQ
    .word Unused, Unused        ; emulation mode
    .word HaltVector            ; COP
    .word Unused
    .word HaltVector            ; ABORT
    .word Unused                ; NMI
    .word Reset                 ; RESET
    .word Unused                ; IRQ and BRK
