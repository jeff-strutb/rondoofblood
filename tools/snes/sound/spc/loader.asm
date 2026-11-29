; loader.asm -- the SPC700's loader for the driver's image (sound.s SpcUpload): the IPL ROM brings this to $1C00 and
; starts it, and it takes the image three bytes a handshake (the IPL takes one).
;
; The handshake: the S-CPU writes ports 1-3, then port 0 a count it moves on each time; the loader, seeing port 0
; change, takes ports 1-3 and echoes the count on port 0. Port 3 $5A once the loader runs.
;   a block: (1, address low, high), then (triplets low, high, the bytes left over 0-2), then the triplets, then,
;            if any are left over, one handshake with them in ports 1-2
;   the end: (0, address low, high): the loader jumps there (the driver's Start)
; Its direct page $E0-$EA; the driver clears $00-$EF when it starts. It lies in RAM the image leaves free
; ($1798-$1DFF).

arch spc700
norom
org 0
base $1C00

PORT0 = $F4
PORT1 = $F5
PORT2 = $F6
PORT3 = $F7
LAST = $E0                      ; the count last taken
H1 = $E1                        ; a handshake's ports 1-3
H2 = $E2
H3 = $E3
DEST = $E4                      ; 2: where the bytes go
LEFT = $E6                      ; 2: triplets left
REM = $E8                       ; bytes left over

Loader:
    mov.b a, PORT0
    mov.b LAST, a
    mov.b PORT3, #$5A
Block:
    call Get
    mov.b a, H1
    bne +
    jmp Run
+   mov.b a, H2
    mov.b DEST, a
    mov.b a, H3
    mov.b DEST+1, a
    call Get
    mov.b a, H1
    mov.b LEFT, a
    mov.b a, H2
    mov.b LEFT+1, a
    mov.b a, H3
    mov.b REM, a
    mov y, #0
    mov.b a, LEFT
    or.b a, LEFT+1
    beq Tail
Triplet:
-   mov.b a, PORT0                ; the next three
    cmp.b a, LAST
    beq -
    mov.b LAST, a
    mov.b H1, PORT1
    mov.b H2, PORT2
    mov.b H3, PORT3
    mov.b PORT0, a                ; taken: the S-CPU readies the next while these are stored
    mov.b a, H1
    mov (DEST)+y, a
    inc y
    bne +
    inc.b DEST+1
+   mov.b a, H2
    mov (DEST)+y, a
    inc y
    bne +
    inc.b DEST+1
+   mov.b a, H3
    mov (DEST)+y, a
    inc y
    bne +
    inc.b DEST+1
+   decw LEFT
    bne Triplet
Tail:
    mov.b a, REM
    bne +
    jmp Block
+
    call Get
    mov.b a, H1
    mov (DEST)+y, a
    inc y
    bne +
    inc.b DEST+1
+   mov.b a, REM
    cmp.b a, #2
    beq +
    jmp Block
+   mov.b a, H2
    mov (DEST)+y, a
    jmp Block
Run:
    mov x, #0
    jmp (H2+x)

; Get: the next handshake's ports 1-3 into H1-H3, the count echoed.
Get:
-   mov.b a, PORT0
    cmp.b a, LAST
    beq -
    mov.b LAST, a
    mov.b H1, PORT1
    mov.b H2, PORT2
    mov.b H3, PORT3
    mov.b PORT0, a
    ret
