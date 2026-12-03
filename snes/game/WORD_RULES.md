# The 16-bit pass: every 16-bit quantity handled as 16-bit (the owner's ruling)

The memory layout is already native (WORDS.txt: 32 split pairs are single words; zero-page pairs are adjacent bytes).
The code is not: it still does word arithmetic as two 8-bit operations on the halves, often through per-file macros
(WD_LDA, WD_OP, WD_STA, WORD_X, YADC, ...) that run one original 8-bit instruction on one byte. This pass rewrites that
into native 65816 16-bit code. Read snes/game/CONVENTIONS.md first; everything there still holds except where this
file says otherwise.

## What is a word
- Every name in WORDS.txt (OBJ_X, OBJ_Y, OBJ_VX, OBJ_VY, Scroll*, Sound*, ...): low byte at NAME+2k, high at NAME+2k+1.
- Every zero-page pair the ORIGINAL uses as one 16-bit quantity (a value whose low byte's carry/borrow goes into the
  high byte, a pointer used by (zp),y, a coordinate built from a word's halves): zTemp00/01, zTemp02/03, ... The
  original source (asm/rondo/) decides: carry chains (adc/sbc/asl-rol/lsr-ror/inc-bne-inc) across the two bytes, or
  the two halves loaded/stored together from/to a word.
- A byte the original uses on its own (OBJ_Y_LO compared with an 8-bit constant and never carried into the high
  byte; the high byte alone stored as a tile row) stays an 8-bit access to that byte: that is byte data.

## How each routine that touches a word is written
- Convert from the ORIGINAL routine in asm/rondo/ (find it by the `; @original Name` header), side by side with the
  current file. The current file is the routine's branch structure and labels, the original is the meaning.
- Entry and exit stay M=1, X=1 (CONVENTIONS section 3). Inside, widen A (`rep #$20` / `.a16`) for each word
  operation run, and narrow back (`sep #$20` / `.a8`) when the run ends. Group consecutive word operations into one
  16-bit run; do not toggle per instruction. `rep`/`sep` do not change N, Z, C or V (only the bits in the mask).
- The doubled slot index: compute it ONCE per routine (or per slot change) into Y (`txa / asl a / tay`, or
  `ldy SlotDoubled,x`), not per access. 16-bit index registers (`rep #$10`/`.i16`) are allowed where they simplify,
  restored to 8-bit before any exit, call or branch to 8-bit code.
- Delete the per-file byte-at-a-time word macros once unused in that file. Never edit shared files (huc.inc, slot.inc,
  batch1.inc, call.inc, xram.inc, state.map, WORDS.txt, tools/).
- The routine's header keeps WHAT IT DOES / Entry / Exit; its HOW line says which quantities are 16-bit and any flag
  the routine reproduces (below).

## The patterns, and the flags each one changes
Each original two-byte sequence becomes one 16-bit operation. Columns: what is identical / what differs.
1. Copy (lda lo/sta lo/lda hi/sta hi): `lda w / sta d`. Differs: A (whole word; original A = high byte), N and Z
   (from the word; original from the high byte).
2. Add (clc, lda lo, adc s_lo, sta, lda hi, adc s_hi, sta): `clc / lda w / adc s / sta w`. Identical: C, V, N.
   Differs: Z (whole word; original high byte only), A.
   Adding an 8-bit signed value whose high byte the original makes with `adc #$00`/`adc #$FF` or a sign test:
   sign-extend to 16 bits first (`and #$00FF`, and `ora #$FF00` when negative), then one 16-bit adc.
   Adding an 8-bit unsigned value (`adc #$00` into the high byte): `and #$00FF` then adc.
3. Subtract (sec, sbc chain): as 2 with sec/sbc. Identical: C, V, N. Differs: Z, A.
4. Compare of two words (lda lo/cmp lo2/lda hi/sbc hi2, then bcc/bcs/bmi/bvs): `lda w / sec / sbc w2` (keeps N V C
   identical; do not use `cmp` if N or V is read, cmp does not set V). If only C is read, `cmp` is fine. A is
   different afterwards (original A = high byte of the difference). Z differs.
   Compare for equality (lda lo/cmp lo2/bne/lda hi/cmp hi2/bne): `lda w / cmp w2 / bne`: same branch.
5. Zero test (lda lo/ora hi/beq): `lda w / beq` (in 16-bit). Identical: Z. Differs: N, A.
6. Sign test (lda hi/bmi): `lda w / bmi` in 16-bit. Identical: N. Differs: Z, A.
7. Increment/decrement (inc lo/bne +/inc hi; or lda/clc/adc #1 chain): `inc w` (16-bit; `inc abs,x` exists, `inc
   abs,y` does not: use X for the doubled index or lda/inc a/sta). Differs: N, Z (from the word).
   Decrement (lda lo/bne +/dec hi/+ dec lo): `dec w`.
8. Shift left (asl lo/rol hi): `asl w`. Identical: C, N. Differs: Z. Shift right (lsr hi/ror lo): `lsr w`.
   Identical: C. Differs: N (always 0), Z. Arithmetic right (cmp #$80/ror hi/ror lo): `cmp #$8000 / ror w`.
9. Negate (sec/lda #0/sbc lo/sta/lda #0/sbc hi/sta): `sec / lda #0 / sbc w / sta w`. Identical: C, V, N. Differs: Z.
10. Pointer in zero page used by (zp),y: store it with one 16-bit store; the (zp),y read itself stays as it is.

THE FLAG RULE (every rewrite): for each flag or register the pattern marks "differs", trace forward in the ORIGINAL
from the end of the sequence to the next instruction that sets it, following branches, and through `rts` to the
routine's Exit line and the callers that read it. If nothing reads it: nothing to do. If something reads it,
reproduce the original value right after the 16-bit run, e.g. Z/N from the high byte: `sep #$20 / .a8 / lda w+1`
(A = high byte, N Z from it) or `xba` (A low <- high byte, N Z from it, 8-bit). Write which flag was reproduced in the
HOW line. Never leave a live flag different.

## Width state must match the CPU at every instruction (a fault of this kind halted the cartridge)
- Every routine label (each label with a `; @original` or `; @entry` header line above it) is followed by `.a8` and
  `.i8` on the next lines: the CPU enters with M=1, X=1.
- Every `rep #$20` is followed by `.a16`, every `sep #$20` by `.a8`; `rep #$10`/`.i16`, `sep #$10`/`.i8`;
  `rep #$30`/`sep #$30` by both. Never use a computed or variable `rep`/`sep` operand.
- No branch, jmp or fall-through from code in 16-bit width to a label that other paths reach in 8-bit width, or the
  reverse: narrow before the branch. A label reached only in 16-bit width gets `.a16` (and `.i16` if so) after it.
- Check this in EVERY routine of each file you edit, word routines or not.

## Per file
1. Read the file and, for each routine that touches a word, its original.
2. Rewrite by the patterns and the flag rule; fix width directives in every routine of the file.
3. Assemble: `python3 tools/snes/build.py --game-one snes/game/NAME.s` (from the repository root). Fix any error from
   the error text. Never run `--game`.
4. Write nothing else: no tests, proofs, checks, traces, emulator runs. No AI authorship or credit lines.
