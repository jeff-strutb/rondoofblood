; The profile marks (kernel_sa1_frame.s, PROFILE): `PROFX8 id` / `PROFX16 id` add a mark to this frame's ring record from any width of A and X, in any engine file; nothing is assembled
; without `-D PROFILE=1`. The ring: 8 frames of 256 bytes at $43:F000 (frame number +0, mark count +2, then marks of 6 bytes from +4: id, HCR word, VCR word, spare; at most 40).
; PROFX8 is for code assembled .a8/.i8, PROFX16 for .a16/.i16.
.ifdef PROFILE
.macro PROFX8 id
    php
    phy
    ldy #id
    jsl ProfMarkLong
    ply
    plp
.endmacro
.macro PROFX16 id
    php
    sep #$30
.a8
.i8
    phy
    ldy #id
    jsl ProfMarkLong
    ply
    plp
.a16
.i16
.endmacro
.else
.macro PROFX8 id
.endmacro
.macro PROFX16 id
.endmacro
.endif
