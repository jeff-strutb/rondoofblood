; scene_banks: where the bytes of the Super RAM banks come from on the disc (MODE3_NOTES.txt section 6.3). SA-1 code, game conventions (CALL, D = $3000).
; The original's scene loader (LoadSceneScript 0048:7D8, SceneReadSectors 0049:0B1, asm/rondo/system/disc_load.s) runs the scene's list of ops: map three banks
; at $8000/$A000/$C000, read sectors to $8000/$9000/$9400, jump, copy $1400 bytes into bank 4, call the scene's program. Here the same ops run on a table: for
; every kilobyte of the 32 banks above zRamBaseBank, the kilobyte of the disc's data track it holds. The VRAM streams (vlist) read their source bytes from
; there through the MSU-1. The program calls ($80, $82, $83) are LoadSceneScript's own (bg_load_room.s: OverlaySync and the loads).

.p816
.include "state.inc"
.include "engine.inc"

.export SceneBanksLoad, SceneBankSrc, SceneByte, SR_MPR
.import ScenePoolRuns, ScenePoolUnits, SCENE_POOL_RUNS

; BW-RAM $43:E2C0-$E4CF (ENGINE.md section 2; moved from $43:3080 with its layout kept, + $B240: $43:1000-$3FFF is obj2's OBJDYN)
SceneBankSrc    = $43E2C0       ; 256 words: bank n (0-31 above zRamBaseBank) * 8 + kilobyte k (0-7): the track's kilobyte (sector * 2 + half), $FFFF none
SB_MPR          = $43E4C0       ; 3 bytes: the banks (0-31) at $8000, $A000, $C000 (the original's MPR4-6)
SB_BASE         = $43E4C4       ; word  the scene's first sector in the data track (the record's disc address - $0F32, as SceneReadSectors)
SB_PTR          = $43E4C6       ; word  the op's offset in SceneScript
SB_T            = $43E4C8       ; word  scratch
SB_N            = $43E4CA       ; word  scratch: kilobytes left of a read
SB_MAGIC        = $43E4CC       ; word  SB_MAGIC_V once the table has been made empty
SB_MAGIC_V      = $5CB5
SB_T2           = $43E4CE       ; word  scratch: a bank's first entry (bank * 8)
SCRIPT_AT       = $74D1         ; the kernel's address of SceneScript's first byte

; the reader (MODE3_NOTES.txt 6.4): BW-RAM $43:E4D0-$E53F and the cache $43:C900-$D0FF (ENGINE.md section 2)
SR_MPR          = $43E4D0       ; 3 bytes: the relative banks (0-31) the reader sees at $8000, $A000, $C000 (the caller sets them)
SR_TAG          = $43E4D4       ; 2 words: the track kilobyte each cache slot holds, $FFFF none
SR_NEXT         = $43E4D8       ; word  the slot the next miss fills: $0000 or $0400 (its offset in SR_CACHE)
SR_A            = $43E4DA       ; word  the logical address asked for
SR_T            = $43E4DC       ; word  scratch
SR_K            = $43E4DE       ; word  the track kilobyte of a miss
SR_P            = $43E4E0       ; word  its pool kilobyte
SR_N            = $43E4E2       ; word  runs left to search
SR_CACHE        = $43C900       ; 2 x 1,024 bytes

.segment "CODE"
.a8
.i8

; The kernel's scene records (95 x 5 bytes: the disc address, the address of the op list) and every op list they name, $74D1-$784E.
; @disc bytes SceneScript 6A:74D1 894

; @original LoadSceneScript 0048:7D8 (the ops), SceneReadSectors 0049:0B1 (a read)
; WHAT IT DOES: The scene A's ops, as the original's loader runs them, on SceneBankSrc instead of the RAM: a read names the track's kilobytes, the copy
; (op $81) copies five kilobytes' names from the bank at $C000 to bank 4 and leaves bank 4 at $A000, as the original's TAM and TII do.
; Ops 1-3 read to $8000, $9000, $9400 (SceneReadDestinations at $70F8); the original's loader ends at an op it does not know, so does this.
; Entry: A the scene. Exit: A, X, Y changed; M = 1, X = 1.
SceneBanksLoad:
.a8
.i8
    php
    rep #$30
.a16
.i16
    and #$00FF
    sta f:SB_T
    lda #$FFFF                  ; the banks change: the reader's cache holds nothing now
    sta f:SR_TAG
    sta f:SR_TAG+2
    lda #$0000
    sta f:SR_NEXT
    lda f:SB_MAGIC
    cmp #SB_MAGIC_V
    beq @made
    lda #$FFFF
    ldx #$01FE
@clr:
    sta f:SceneBankSrc,x
    dex
    dex
    bpl @clr
    lda #SB_MAGIC_V
    sta f:SB_MAGIC
@made:
    lda f:SB_T
    asl a
    asl a
    clc
    adc f:SB_T
    tax                         ; the record: scene * 5
    lda SceneScript,x           ; the disc address's low word
    sec
    sbc #$0F32                  ; (its high byte is consumed by the borrow: the track's sectors are below $10000)
    sta f:SB_BASE
    lda SceneScript+3,x
    sec
    sbc #SCRIPT_AT
    sta f:SB_PTR
@op:
    lda f:SB_PTR
    tax
    lda SceneScript,x
    and #$00FF
    bne @nz
    ; ---- op 0: the three banks ----
    sep #$20
.a8
    lda SceneScript+1,x
    sta f:SB_MPR
    lda SceneScript+2,x
    sta f:SB_MPR+1
    lda SceneScript+3,x
    sta f:SB_MPR+2
    rep #$20
.a16
    lda #$0004
    brl @adv
@nz:
    cmp #$0080
    bcs @hi
    cmp #$0004
    bcc @read
    brl @end                    ; (no list holds a read op over 3)
@read:
    ; ---- ops 1-3: op[2] sectors from the scene's sector op[1] to $8000 / $9000 / $9400 ----
    dec a
    asl a
    tay
    lda ReadDest,y
    sta f:SB_T                  ; the logical address the next kilobyte goes to
    lda SceneScript+1,x
    and #$00FF
    clc
    adc f:SB_BASE
    asl a                       ; the first kilobyte of the track: sector * 2
    pha
    lda SceneScript+2,x
    and #$00FF
    asl a
    sta f:SB_N                  ; kilobytes
    pla
    jsr ReadKilobytes
    lda #$0003
    bra @adv
@hi:
    cmp #$00C0
    bne @n81
    ; ---- op $C0: the ops go on at the address in the next two bytes ----
    lda SceneScript+1,x
    sec
    sbc #SCRIPT_AT
    sta f:SB_PTR
    bra @op
@n81:
    cmp #$0081
    bne @ncopy
    ; ---- op $81: bank 4 at $A000; $1400 bytes ($C000 -> $A000) copied: five kilobytes ----
    sep #$20
.a8
    lda #$04
    sta f:SB_MPR+1
    rep #$20
.a16
    lda f:SB_MPR+2
    and #$00FF
    cmp #$0020
    bcs @c81
    asl a
    asl a
    asl a
    asl a                       ; the source bank's first word: bank * 16
    tax
    ldy #$0000
@cp:
    lda f:SceneBankSrc,x
    phx
    tyx
    sta f:SceneBankSrc + 4 * 16,x
    plx
    inx
    inx
    iny
    iny
    cpy #$000A
    bcc @cp
@c81:
    lda #$0001
    bra @adv
@ncopy:
    cmp #$0080
    beq @call
    cmp #$0082
    beq @call
    cmp #$0083
    bne @end
@call:
    lda #$0001                  ; the scene's program: run by LoadSceneScript itself (OverlaySync)
@adv:
    clc
    adc f:SB_PTR
    sta f:SB_PTR
    brl @op
@end:
    plp
    rts

; The kilobytes A (first track kilobyte), SB_N of them, to the logical address SB_T on: each into the bank SB_MPR maps there. M = 0, X = 0.
ReadKilobytes:
.a16
.i16
    pha                         ; the track kilobyte the next one is (1,s)
@k:
    lda f:SB_N
    beq @done
    lda f:SB_T
    cmp #$8000
    bcc @done
    cmp #$E000
    bcs @done                   ; past $C000-$DFFF: the original's read has no bank there
    xba
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    and #$0007
    sec
    sbc #$0004
    tax                         ; 0, 1, 2: the window
    lda f:SB_MPR,x
    and #$00FF
    cmp #$0020
    bcs @skip                   ; a bank past the 32
    asl a
    asl a
    asl a
    sta f:SB_T2                 ; bank * 8
    lda f:SB_T
    and #$1C00
    xba
    lsr a
    lsr a                       ; the kilobyte in the bank, 0-7
    clc
    adc f:SB_T2
    asl a
    tax
    lda 1,s
    sta f:SceneBankSrc,x
@skip:
    pla
    inc a
    pha
    lda f:SB_T
    clc
    adc #$0400
    sta f:SB_T
    lda f:SB_N
    dec a
    sta f:SB_N
    bra @k
@done:
    pla
    rts

ReadDest:
    .word $8000, $9000, $9400   ; SceneReadDestinations ($70F8) for ops 1, 2, 3

; WHAT IT DOES: The byte the Super RAM holds at logical address A ($8000-$DFFF) with the banks SR_MPR at $8000, $A000, $C000 (MODE3_NOTES.txt 6.4): the kilobyte's
; name in SceneBankSrc, its 1 KB in one of the two cache slots (a miss reads it from rondo.msu: SrFetch). A bank of 32 or more, a kilobyte no scene read, or one
; in no run of the pool reads 0. SA-1 code; it may wait for the S-CPU's main loop (MsuFetch) on a miss.
; Entry: M = 0, X = 0; A the logical address. Exit: M = 0, X = 0; A the byte (0-255); X, Y kept; flags changed.
SceneByte:
.a16
.i16
    phx
    phy
    sta f:SR_A
    xba
    and #$00FF
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; address >> 13: 4, 5, 6 for $8000-$DFFF
    sec
    sbc #$0004
    cmp #$0003
    bcs @zero                   ; below $8000 or from $E000: no window of the reader
    tax
    lda f:SR_MPR,x
    and #$00FF
    cmp #$0020
    bcs @zero
    asl a
    asl a
    asl a
    sta f:SR_T                  ; bank * 8
    lda f:SR_A
    xba
    lsr a
    lsr a
    and #$0007                  ; the kilobyte in the bank: address >> 10 & 7
    clc
    adc f:SR_T
    asl a
    tax
    lda f:SceneBankSrc,x        ; the track kilobyte
    cmp #$FFFF
    beq @zero
    cmp f:SR_TAG
    bne @not0
    ldx #$0000
    bra @hit
@not0:
    cmp f:SR_TAG+2
    bne @miss
    ldx #$0400
    bra @hit
@miss:
    jsr SrFetch                 ; X := the slot it filled; C set: in no run
    bcs @zero
@hit:
    txa
    sta f:SR_T
    lda f:SR_A
    and #$03FF
    clc
    adc f:SR_T
    tax
    lda f:SR_CACHE,x
    and #$00FF
    bra @out
@zero:
    lda #$0000
@out:
    ply
    plx
    rts

; WHAT IT DOES: Reads track kilobyte A from rondo.msu into the cache slot SR_NEXT and tags the slot; the other slot is the next one filled.
; The run search: ScenePoolRuns is by first sector, so the first run that starts past the kilobyte ends the search.
; Entry: M = 0, X = 0; A the track kilobyte. Exit: M = 0, X = 0; C clear, X the slot's offset in SR_CACHE ($0000 / $0400); or C set (in no run); A, Y changed.
SrFetch:
.a16
.i16
    sta f:SR_K
    lda #SCENE_POOL_RUNS
    sta f:SR_N
    ldx #$0000
@run:
    lda f:SR_N
    beq @none
    dec a
    sta f:SR_N
    lda f:ScenePoolRuns,x       ; the run's first sector
    asl a                       ; its first kilobyte
    sta f:SR_T
    lda f:SR_K
    cmp f:SR_T
    bcc @none                   ; before this run, and past the ones before it
    sec
    sbc f:SR_T
    sta f:SR_P                  ; the kilobyte's place in the run
    lda f:ScenePoolRuns+2,x
    asl a                       ; the run's kilobytes
    cmp f:SR_P
    beq @next
    bcs @found
@next:
    txa
    clc
    adc #$0006
    tax
    bra @run
@none:
    sec
    rts
@found:
    lda f:SR_P
    clc
    adc f:ScenePoolRuns+4,x
    sta f:SR_P                  ; the pool kilobyte
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a                       ; its unit (64 KB)
    sta f:SR_T
    asl a
    clc
    adc f:SR_T
    tax                         ; the unit's entry in ScenePoolUnits (3 bytes each)
    lda f:SR_P
    and #$003F
    xba
    asl a
    asl a                       ; (pool kilobyte & 63) << 10: the kilobyte in its unit
    clc
    adc f:ScenePoolUnits,x      ; + the unit's offset in its virtual bank (a unit lies inside one bank: no carry)
    sta f:EngMsuArg+1
    sep #$20
.a8
    lda f:ScenePoolUnits+2,x
    sta f:EngMsuArg             ; the virtual bank
    lda #.bankbyte(SR_CACHE)
    sta f:EngMsuArg+5
    rep #$20
.a16
    lda f:SR_NEXT
    pha                         ; the slot's offset (1,s)
    clc
    adc #.loword(SR_CACHE)
    sta f:EngMsuArg+3
    lda #$0400
    sta f:EngMsuArg+6           ; 1,024 bytes
    lda 1,s
    beq @tag0
    lda f:SR_K
    sta f:SR_TAG+2
    bra @tagged
@tag0:
    lda f:SR_K
    sta f:SR_TAG
@tagged:
    lda 1,s
    eor #$0400
    sta f:SR_NEXT
    php
    sep #$30
.a8
.i8
    CALL MsuFetch
    plp
.a16
.i16
    plx                         ; the slot's offset
    clc
    rts
