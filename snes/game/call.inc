; Calls between files of the port (snes/game/CONVENTIONS.md, "Calls"). Put in front of every converted file by
; tools/snes/logic/gamegen.py; a converter never includes it.
;
;   CALL name     a call to a routine of another file: the long entry name__L the build makes for every exported routine
;                 (it sets the data bank to the callee's, jumps to it with JSR, and restores the caller's data bank,
;                 keeping A, X, Y, C, V, Z, N, D and I as the routine left them)
;   JUMP name     the original's JMP to a routine of another file: CALL, then return to the caller's caller
;   NEAR_name     in a table of routine addresses (jmp (table,x), the RTS dispatch with -1): a near stub the build makes
;                 in this file's bank that does CALL name and returns (never written by hand)
.macro CALL name
    jsl .ident(.concat(.string(name), "__L"))
.endmacro

.macro JUMP name
    jsl .ident(.concat(.string(name), "__L"))
    rts
.endmacro
