# SNES facts (the one fact sheet every design cites)

Every design for the port cites its numbers from here. Each fact carries its source:
- **bsnes**: the emulator the port is measured on (`stuntracefx/tools/toolchains/src/bsnes`, commit 78474e5 with the
  local `sfxbox` tracing patches; the accuracy PPU, `bsnes_ppu_fast` OFF, as `snesbox-trace.c` sets it). Paths are under
  `bsnes/sfc/`. bsnes is an accurate model, not the hardware: where its own comment says "unverified" or "needs
  hardware verification", the fact is marked so.
- **measured**: on a test cart or the port's cart under bsnes, with the method and the number.
- **inferred**: worked out from the above, not seen directly. Never to be used as a fact without measuring it.

Not yet cross-checked against fullsnes or the SNESdev wiki: none of this half has been. A design that depends on a
fact where bsnes and the hardware might differ should check it there first.

This half covers video and timing (the sprite session). The game-side half (SA-1, memory map, game RAM) is its own
section, written by its owner.

Units: **master clocks** (21.477 MHz NTSC). A scanline is 1,364 master clocks; an S-CPU cycle is 6, 8 or 12.

---

## 1. Frame and vertical blank

| fact | value | source |
|---|---|---|
| lines a frame (NTSC) | 262 (0-261); 263 on interlace's even field | bsnes `ppu/counter/counter-inline.hpp:23,29` |
| clocks a line | 1,364; line 240 is 1,360 on non-interlaced odd fields | bsnes `ppu/counter/counter-inline.hpp:34,37` |
| active lines | 1-224 with overscan off (vdisp 225); 1-239 with overscan on (vdisp 240) | bsnes `ppu/io.cpp:654` |
| vertical blank | lines 225-261 with overscan off: **37 lines, 50,468 clocks** | bsnes (as above) |
| NMI | raised as V reaches vdisp (225) | bsnes `cpu/irq.cpp:14-15` |
| usable vertical blank from the NMI handler's first instruction (line 225 dot ~52-54) to line 0 | **50,404 clocks (37.0 lines)** | measured, `costs.py` / `costtest.s` (ANALYSIS-STAGE0.md 3) |
| DRAM refresh | 40 clocks a line at H ≈ 530, every line, during DMA too (the CPU and DMA stall) | bsnes `cpu/timing.cpp:52-60,151` |
| auto-joypad read | starts on line vdisp (225), H 130-384; runs ~33 steps of 128 clocks (~4,224 clocks, ~3.1 lines) | bsnes `cpu/timing.cpp:243-250`; the length is **inferred** from the 33-step counter |

**The end of the vertical blank is line 0, not line 262's end.** At line 0 the PPU starts the frame: VRAM writes stop
being accepted (section 4) and HDMA's setup runs (section 6). Anything that must land in the vertical blank must end
before V wraps to 0.

## 2. VRAM

| fact | value | source |
|---|---|---|
| size | 64 KB: 32,768 16-bit words, addressed by word; addresses masked to 15 bits | bsnes `ppu/ppu.hpp:52-56` |
| tables used in these docs | T0-T7: eight 8 KB (4 K-word) tables | (naming) |
| access | $2116/$2117 the word address; $2118/$2119 the low/high byte; $2115 (VMAIN) increments by 1, 32 or 128 words after the low or high byte (bit 7), with the address remaps of bits 2-3 | bsnes `ppu/io.cpp:21-31,387-393` |
| writes outside the vertical blank with the display on | **dropped** (no error): `writeVRAM` returns when the display is on and V < vdisp | bsnes `ppu/io.cpp:39-40` |
| reads outside the vertical blank with the display on | return 0 | bsnes `ppu/io.cpp:33-34` |
| forced blank (INIDISP bit 7) | VRAM, OAM and CGRAM writable on any line | bsnes `ppu/io.cpp:40,52,65` |

## 3. Objects: OBSEL, OAM, the line limits

### 3.1 OBSEL ($2101)

| fact | value | source |
|---|---|---|
| base | bits 0-2 × $2000 words (8 K words = 16 KB); with VRAM's 15-bit mask, bases 4-7 alias 0-3: **four usable bases, T0, T2, T4, T6** | bsnes `ppu/io.cpp:215`, `ppu/ppu.hpp:55` |
| second table (name select) | an object with its name bit set reads base + (N + 1) × $1000 words, N = bits 3-4 (0-3): **base + 1 to base + 4 tables**, 16-bit add then the 15-bit mask (so base T6 + 2 is T0) | bsnes `ppu/io.cpp:216`, `ppu/object.cpp:131-132` |
| size pairs (bits 5-7) small / large | 0: 8/16, 1: 8/32, 2: 8/64, 3: 16/32, 4: 16/64, 5: 32/64, 6: 16x32/32x64, 7: 16x32/32x32 | bsnes `ppu/oam.cpp:55-74` |
| a table's cells | 256 8 x 8 tiles (16 x 16 tile grid); a 16 x 16 object uses tiles c, c+1, c+16, c+17 (the column wraps within 16) | bsnes `ppu/object.cpp:133-134,149` |

### 3.2 When the PPU reads OBSEL (mid-frame switching)

| fact | value | source |
|---|---|---|
| the next line's object tiles are fetched on the current line, from **H 1080 to at most 1352**, 8 clocks an object (4 a tile half) | | bsnes `ppu/main.cpp:66-69`, `ppu/object.cpp:98-159` |
| OBSEL's base and name select are read **for each object as it is fetched** | | bsnes `ppu/object.cpp:131-132` |
| HDMA's per-line transfers start at H 1104 | | bsnes `cpu/timing.cpp:156` |
| so an OBSEL written by HDMA on line L can apply to some of line L + 1's objects and not others (those fetched before the write keep the old base) | | **inferred** from the three rows above; the order of the fetch is by OAM index in reverse (`object.cpp:98`). Not measured on hardware. A piece within a line of the switch must read the same cells from either value (the port's band design does this). |

### 3.3 OAM

| fact | value | source |
|---|---|---|
| entries | 128 objects; 544 bytes: 512 (4 bytes each: X low, Y, tile, attributes) + 32 (2 bits each: X bit 8, size) | bsnes `ppu/oam.cpp` (the layout **not read line by line here**) |
| writes with the display on, lines 0-224 | go to the PPU's internal address (`latch.oamAddress`), not the requested one: OAM is written in the vertical blank or forced blank | bsnes `ppu/io.cpp:51-53` |
| OAMADD reload | the address resets to OAMADD at the start of the vertical blank when the display is on | bsnes `ppu/io.cpp:207`, `ppu/object.cpp:32` |
| priority rotation | $2103 bit 7 set: the first object evaluated is OAMADD >> 2 | bsnes `ppu/object.cpp:9`, `ppu/io.cpp:229-231` |
| **objects a line** | **32**; the 33rd sets the range-over flag and is not drawn | bsnes `ppu/object.cpp:38,47,163` |
| **tile slivers a line** | **34** (8-pixel wide pieces of the line's objects); the 35th sets time-over, the rest of the line's objects are not drawn | bsnes `ppu/object.cpp:139,162` |
| which are dropped | the line's 32 are taken in OAM order from the first object; slivers are fetched from the last of the 32 back to the first (`reverse(range(32))`), so **the earliest OAM entries lose slivers first** when over 34 | bsnes `ppu/object.cpp:98,139`; the consequence is **inferred** from the order |
| X off screen | an object wholly at X 256-511 is not counted against the slivers | bsnes `ppu/object.cpp:53,138` |
| object colours | CGRAM 128-255: eight palettes of 16 (colour 0 transparent) | bsnes `ppu/object.cpp:145` |

## 4. CGRAM

| fact | value | source |
|---|---|---|
| size | 256 colours of 15 bits (BGR555), 512 bytes | bsnes `ppu/io.cpp:64-70` |
| writes with the display on | land on the requested address only in the horizontal blank (H < 88 or H ≥ 1096) or on line 0 or the vertical blank; otherwise on the PPU's internal address | bsnes `ppu/io.cpp:64-69` |
| background colours | mode 1: BG1/BG2 palettes 0-7 of 16 (CGRAM 0-127), BG3 palettes of 4 | bsnes `ppu/io.cpp:669-685` (modes) |

## 5. Background modes and maps

| fact | value | source |
|---|---|---|
| mode 1 | BG1 and BG2 4 bpp (16 colours), BG3 2 bpp, BG4 off; $2105 bit 3 raises BG3's high priority above all | bsnes `ppu/io.cpp:669-685` |
| mode 0 | four layers of 2 bpp | bsnes `ppu/io.cpp:657-667` |
| mode 2 / 3 / 7 | per-tile offset; BG1 8 bpp; affine | bsnes `ppu/io.cpp:687-` |
| tile size | 8 x 8 or 16 x 16 per layer ($2105 bits 4-7) | bsnes `ppu/io.cpp:252-261` |
| the map | $2107-$210A: base = bits 2-7 × $400 words, size bits 0-1 (32 x 32, 64 x 32, 32 x 64, 64 x 64 entries of one word each; the sizes from the register's documented meaning, **not read in bsnes here**) | bsnes `ppu/io.cpp:279-283` |
| priority order, mode 1 (BG3 high off) | BG1 6/9, BG2 5/8, BG3 1/3, objects 2/4/7/10 | bsnes `ppu/io.cpp:680-683` |

## 6. DMA and HDMA

### 6.1 General DMA

| fact | value | source |
|---|---|---|
| start | writing $420B (MDMAEN) sets the channels' enables and makes the DMA pending; it begins at the next CPU cycle's edge | bsnes `cpu/io.cpp:228-231`, `cpu/timing.cpp:200-240` |
| cost of a start | align to the 8-clock DMA divider (0-7 clocks), **8** clocks, then per enabled channel **8** clocks, then **8 a byte**; afterwards the CPU realigns to its cycle (up to one cycle) | bsnes `cpu/timing.cpp:224-231`, `cpu/dma.cpp:16-22,110-124` |
| order | channels 0 to 7 in one start | bsnes `cpu/dma.cpp:20` |
| bytes a line | 8 a byte plus DRAM refresh's 40 a line: **8.25 clocks a byte, 165 bytes a line** | measured, `costs.py` (an 8 KB ROM → VRAM DMA); agrees with 8 × 1,364 / 1,324 = 8.24 |
| a start beyond its bytes, the CPU's register writes included | full set-up (mode, source, bank, size, VRAM address, start): **420**; size and start only: **189** | measured, `costtest.s` (ANALYSIS-STAGE0.md 3) |
| a run of k halves (64 bytes), one channel pair chained with the VRAM word from a list | **218 + 528 k** | measured, `costtest.s` (ANALYSIS-STAGE0.md 3.10) |
| the cart's chain, three pairs a start (channels 0/1, 2/3, 4/6), its S-CPU instructions beyond the DMA | a line fitted to four lists of 2, 3, 6 and 7 starts: **~1,978 clocks a list** (ChainRun, ChainGo set-up) **+ ~429 a start**, residuals -40 to +46 | measured: `cputrace` of the port's cart, no-input run, frames 2,755-2,775 (snes-4c-alloc a5fd4484); four points only (section 8) |
| SprShow's own S-CPU instructions a shown table, outside the chain (budget latch, choice, OAM and high-table starts, palette starts, the proof) | **3,992-4,072 clocks** beyond the DMAs | measured, as the row above |
| transfer modes | 0: 1 register; 1: 2 registers (p, p+1); 2: 1 register twice; 3: p,p,p+1,p+1; 4: p..p+3; 5: as 1; 6: as 2; 7: as 3 | bsnes `cpu/dma.cpp:89-95` |
| B-bus targets | $2100-$21FF; WRAM ↔ WRAM through $2180 is invalid | bsnes `cpu/dma.cpp:85-98` |
| A-bus sources not allowed | $2100-$21FF, $4000-$41FF, $4200-$421F, $4300-$437F in banks $00-$3F/$80-$BF (read as 0) | bsnes `cpu/dma.cpp:55-62` |
| alignment of the source | none: any byte address; the address is 16 bits, so a run past $FFFF wraps within its bank | bsnes `cpu/cpu.hpp:220`, `cpu/dma.cpp:118-119` |
| writes to VRAM through DMA outside the vertical blank | dropped like the CPU's | bsnes `ppu/io.cpp:39-40` |

### 6.2 HDMA

| fact | value | source |
|---|---|---|
| setup | once a frame on line 0 at H ≈ 12-20: per enabled channel the table's first entry is read | bsnes `cpu/timing.cpp:142-145,62-69`, `cpu/dma.cpp:144-173` |
| per line | on lines 0 to vdisp - 1 at H 1104: **8** clocks, then per active channel its unit (1, 2, 2, 4, 4, 4, 2, 4 bytes by mode, 8 each) and **8** for the next table byte's read every line (more for a new entry, 16 more indirect) | bsnes `cpu/timing.cpp:154-158,71-77`, `cpu/dma.cpp:35-41,154-192` |
| measured per line, display on | 1 channel 35, 2 channels 49, 4 channels 86, 8 channels 150 clocks | measured, `costtest.s` (ANALYSIS-STAGE0.md 3) |
| in the vertical blank | no per-line transfers (lines ≥ vdisp); only line 0's setup | bsnes `cpu/timing.cpp:155` |
| **HDMA and DMA on one channel** | an HDMA-enabled channel's general DMA is stopped mid-transfer by its HDMA setup or transfer | bsnes `cpu/dma.cpp:148,177` |
| HDMA during a DMA | HDMA runs at its point and the DMA resumes after | bsnes `cpu/timing.cpp:209-222` |
| the cart's channels | 5: BG1 scroll (raster.s); 7: OBSEL at the band line (scpu.s SprHdma); HDMAEN $80, $A0 or $E0 | the cart's source |
| **so a DMA running past line 261** | its VRAM writes from line 0 are dropped, and any HDMA channel it shares is stopped by line 0's setup | bsnes, the rows above; this is why every vertical-blank upload must end before line 0 |

## 7. What the port's designs use from this

- The vertical blank's room: **50,404 clocks** from the handler's first instruction (section 1), less the cart's
  fixed work before the uploads (the cart's own, measured per design, not a fact here).
- An upload's cost: the DMA rows of 6.1 with the cart's measured overheads, never the bare 8 a byte.
- OBSEL's reach: four bases and base + 1..4 (3.1); a switch by HDMA mid-frame with the line-boundary caveat of 3.2.
- The line limits: 32 objects and 34 slivers (3.3).

## 8. Not yet measured or checked

- Every bsnes fact above against fullsnes and the SNESdev wiki (none cross-checked yet).
- 3.2's mid-line OBSEL switch on hardware.
- The auto-joypad read's exact length (1).
- The three-pair chain's per-start cost was taken from four vertical blanks of one run; a wider sample (the test set's
  traces) would bound it.

---

# Part 2: the CPUs and memory (the game-side half)

Same sources and marks as part 1. Added for this half:
- **fullsnes**: Martin Korth, problemkaputt.de/fullsnes.htm, read 2026-11-30 ("SNES Cart SA-1" and its subsections,
  "SNES Memory Map", "SNES I/O Map"). Its "SNES Timings" section could not be read (the page is cut short by the
  fetch tool) and its SA-1 timing section is empty ("XXX pg 62..66 timings").
- **wiki**: the SNESdev wiki, snes.nesdev.org/wiki: "Timing" (edited 2026-05-14), "MMIO registers", "DMA registers".
- bsnes paths are under `bsnes/sfc/` as in part 1; the 65816 core is `bsnes/processor/wdc65816/`.

Units: master clocks (MC) as in part 1; an **SA-1 cycle is 2 MC** (one `step()`), 682 a line.

## 9. Clocks and access speeds

### 9.1 The S-CPU

| access | MC | source |
|---|---|---|
| ROM, banks $80-$FF with MEMSEL ($420D) bit 0 set | 6 | bsnes `cpu/memory.cpp:11-16`, `cpu/io.cpp:237-238`; wiki "Timing", "MMIO registers" (MEMSEL) |
| ROM otherwise; banks $40-$7D (includes BW-RAM $40-$4F) | 8 | bsnes `cpu/memory.cpp:17-22` |
| $0000-$1FFF (WRAM mirror) and $6000-$7FFF (BW-RAM window) in banks $00-$3F/$80-$BF | 8 | bsnes `cpu/memory.cpp:23-27` |
| $2000-$3FFF (PPU, APU ports $2140-$2143, MSU-1 $2000-$2007, SA-1 I/O $2200-$23FF, **I-RAM $3000-$37FF**) and $4200-$5FFF | 6 | bsnes `cpu/memory.cpp:28-32`; fullsnes "SNES Memory Map" (2100h-21FFh, 4200h-5FFFh 3.58MHz); wiki "most MMIO registers" |
| $4000-$41FF (manual joypad) | 12 | bsnes `cpu/memory.cpp:33-37`; fullsnes Memory Map: 4000h-41FFh 1.78MHz (the wiki names only $4016/$4017) |
| internal (idle) cycle | 6 | bsnes `cpu/memory.cpp:1-4`; wiki "Timing" |
| DRAM refresh | 40 MC a line, the CPU stalled | part 1, section 1 |

**Conflict with the cart's settings, for Jeff:** fullsnes, SA-1 memory: the SNES CPU accesses cart memory at
2.68 MHz "(or 3.5MHz, but that mode may not be used in combination with the SA-1)". The cart sets MEMSEL = 1
(`native/scpu.s:271-272`, "the vertical blank's code runs from $C0"). bsnes models no such limit, so every
measurement so far ran the vertical blank's ROM code at 6 MC. On hardware this may fail or need 8 MC; not checked.
Any vertical-blank budget that relies on FastROM is at risk until it is.

### 9.2 The SA-1

| access by the SA-1 CPU | SA-1 cycles (MC) | extra while the S-CPU uses the same memory | source |
|---|---|---|---|
| I/O $2200-$23FF | 1 (2) | none | bsnes `coprocessor/sa1/memory.cpp:25-27` |
| ROM ($00-$3F/$80-$BF:$8000-$FFFF, $C0-$FF) | 1 (2) | +1 while the S-CPU's last bus address (its MAR) is in ROM | `memory.cpp:31-37`, `rom.cpp:1-7` |
| I-RAM ($00-$3F/$80-$BF:$0000-$07FF and $3000-$37FF) | 1 (2) | +2 while the S-CPU's MAR is in I-RAM ($3000-$37FF) and it is not in refresh | `memory.cpp:52-59`, `iram.cpp:1-6` |
| BW-RAM (the $6000-$7FFF window, $40-$5F, bitmap $60-$6F) | 2 (4) | +2 while the S-CPU's MAR is in BW-RAM ($6000-$7FFF or $40-$4F) | `memory.cpp:39-50`, `bwram.cpp:1-7` |
| internal (idle) cycle | 1 (2) | none | `memory.cpp:1-3` |
| a jump, call or return (JMP/JML/JSR/JSL/RTS/RTL/RTI, interrupts) landing in ROM | +1 | +1 more while the S-CPU is in ROM | `memory.cpp:5-14`; the 65816 core calls `idleJump()` in `instructions-pc.cpp` |
| a branch taken (or BRL) landing on an **odd** ROM address | +1 | +1 more while the S-CPU is in ROM | `memory.cpp:16-19` |

- **Clock:** 10.74 MHz: fullsnes ("65C816 CPU at 10.74MHz"); bsnes `sa1.cpp:88-89` advances the SA-1 2 MC a
  `step()`.
- **The S-CPU's MAR** is the address of its latest bus access; idle cycles and WAI leave it where it was
  (`cpu/memory.cpp:15-36`; `instructions-other.cpp:74-80`). A general DMA or HDMA sets it to each byte's A-bus source
  (`cpu/dma.cpp:100,155-169`).
- **What that means for the cart (inferred from the rows above, not measured):** the S-CPU's main loop runs from
  WRAM ($00:0200, `native/cart.cfg:10,15`) and waits in WAI there, so outside the vertical blank the SA-1 runs at the
  full rate. While the S-CPU runs its vertical-blank code from $C0 ROM, or DMAs from ROM, every SA-1 opcode and ROM
  data byte costs 2 cycles, not 1; while it DMAs from BW-RAM, every SA-1 BW-RAM byte costs 4, not 2. The vertical
  blank is ~14% of the frame (37 of 262 lines).
- **Measured, BW-RAM against I-RAM** (ANALYSIS-HOTLOOPS.md, "The measured base"): one data byte a pass from BW-RAM
  costs the SA-1 20.0 MC a loop pass against 18.0 from I-RAM: the +1 cycle (+2 MC) of the table, outside the
  vertical blank.
- **Measured, a line is 682 SA-1 cycles** (1,364 / 2; ANALYSIS-HOTLOOPS.md).
- fullsnes's own rates agree in kind: SA-1 DMA "ROM --> I-RAM 10.74MHz", "ROM --> BW-RAM 5.37MHz". It gives no
  per-region CPU cycle counts and nothing on who waits in a conflict; those rows rest on bsnes alone.

### 9.3 The 65816's addressing modes: cycles and which instructions have them

Cycles counted from bsnes's 65816 core (`processor/wdc65816/instructions-read.cpp`, `-write.cpp`, `-modify.cpp`,
`-pc.cpp`; `memory.cpp:20-30` for the conditional idles). Each is a bus access or an idle, so on the SA-1 the
count is in SA-1 cycles **before** the region costs of 9.2 (a BW-RAM byte +1 each, a jump into ROM +1). With
M = 1, X = 1 (8-bit A and index, as the game runs) and D's low byte 0 (D = 0 throughout):

| mode | example | read | write | read-modify-write | 16-bit (M = 0) | source |
|---|---|---|---|---|---|---|
| immediate | `lda #$12` | 2 | - | - | +1 | `instructions-read.cpp:1-10` |
| direct page | `lda $12` | 3 | 3 | 5 | +1 (RMW +2) | read `:61-74`, write `-write.cpp:44-55`, RMW `-modify.cpp:53-71` |
| direct page,X / ,Y | `lda $12,x` | 4 | 4 | 6 | +1 (RMW +2) | read `:76-91`, write `-write.cpp:57-70`, RMW `-modify.cpp:73-93` |
| absolute | `lda $1234` | 4 | 4 | 6 | +1 (RMW +2) | read `:12-25`, write `-write.cpp:1-12`, RMW `-modify.cpp:11-29` |
| absolute,X / ,Y | `lda $1234,x` | 4 (+1 crossing a page) | 5 | 7 | +1 (RMW +2) | read `:27-42` (`idle4`: always +1 when X = 0), write `-write.cpp:14-27`, RMW `-modify.cpp:31-51` |
| absolute long | `lda $401234` | 5 | 5 | - | +1 | `:44-59` (I = 0), `-write.cpp:29-42` |
| absolute long,X | `lda $401234,x` | 5 | 5 | - | +1 | as above (I = X: no page penalty) |
| (dp) | `lda ($12)` | 5 | 5 | - | +1 | `:93-110`, `-write.cpp:72-87` |
| (dp,X) | `lda ($12,x)` | 6 | 6 | - | +1 | `:112-131`, `-write.cpp:89-106` |
| (dp),Y | `lda ($12),y` | 5 (+1 crossing a page) | 6 | - | +1 | `:133-152`, `-write.cpp:108-125` |
| [dp] | `lda [$12]` | 6 | 6 | - | +1 | `:154-173`, `-write.cpp:127-144` |
| [dp],Y | `lda [$12],y` | 6 | 6 | - | +1 | as above (I = Y: no page penalty) |
| sr,S | `lda 3,s` | 4 | 4 | - | +1 | `:175-188`, `-write.cpp:146-157` |
| (sr,S),Y | `lda (3,s),y` | 7 | 7 | - | +1 | `:190-`, `-write.cpp:159-176` |
| accumulator | `asl` | 2 | - | - | same | `-modify.cpp:1-9` |
| JMP abs / JML long | | 3 / 4 | | | | `instructions-pc.cpp:23-36` (+ the SA-1's +1 into ROM) |
| JSR abs / JSL long | | 6 / 8 | | | | `instructions-pc.cpp:67-90` (+1 into ROM) |
| RTS / RTL | | 6 / 6 | | | | `instructions-pc.cpp:121-142` (+1 into ROM) |
| branch not taken / taken | | 2 / 3 | | | | `instructions-pc.cpp:1-12` (+1 on an odd ROM address) |

D's low byte not 0 adds 1 to every direct-page mode (`memory.cpp:20-22`).

**Which instructions have which modes** (bsnes `processor/wdc65816/disassembler.cpp:179-441`, the opcode table):

| instructions | modes |
|---|---|
| LDA STA ADC SBC AND ORA EOR CMP | all of: dp, dp,X, abs, abs,X, abs,Y, **long, long,X**, (dp), (dp,X), (dp),Y, **[dp], [dp],Y**, sr,S, (sr,S),Y; immediate (not STA) |
| LDX | imm, dp, **dp,Y**, abs, **abs,Y** |
| LDY | imm, dp, dp,X, abs, abs,X |
| STX | dp, **dp,Y**, abs (no abs,Y) |
| STY | dp, dp,X, abs (no abs,X) |
| STZ | dp, dp,X, abs, abs,X |
| INC DEC ASL LSR ROL ROR | A, dp, dp,X, abs, abs,X |
| BIT | imm, dp, dp,X, abs, abs,X |
| TSB TRB | dp, abs |
| CPX CPY | imm, dp, abs |
| JMP | abs, (abs), (abs,X), [abs]; JML long; JSR abs, (abs,X); JSL long |

So: **no long form and no Y-indexed long form** exists for LDX LDY STX STY STZ INC DEC ASL LSR ROL ROR BIT TSB TRB
CPX CPY; **no long,Y** exists for any instruction (only [dp],Y); no abs,Y for read-modify-write. An array outside
the data bank can be reached only through A (long or long,X, or [dp]/[dp],Y), and modified only by load, operate,
store. Measured on the cart's native code: 118 of the 314 accesses to the ten hot arrays use forms with no long
equivalent (ANALYSIS-HOTLOOPS.md, "Correction").

## 10. The memory map from each CPU, and what a data bank and direct page reach

### 10.1 The map

| region | S-CPU sees it at | SA-1 sees it at | source |
|---|---|---|---|
| WRAM 128 KB | $7E-$7F; $0000-$1FFF of banks $00-$3F/$80-$BF | **not at all** | bsnes `cpu/memory.cpp`, `sa1/memory.cpp` (no WRAM decode); fullsnes SA-1 memory map |
| I-RAM 2 KB | $00-$3F/$80-$BF:$3000-$37FF | $00-$3F/$80-$BF:**$0000-$07FF** and $3000-$37FF | `sa1/memory.cpp` (mask $40F800), fullsnes |
| BW-RAM (the cart's 256 KB) | $40-$4F; an 8 KB block at $6000-$7FFF of $00-$3F/$80-$BF (block by BMAPS $2224) | $40-$5F (linear); $60-$6F (bitmap: 2 or 4 bits a byte, `$223F` bit 7); an 8 KB block at $6000-$7FFF (BMAP $2225: block, or a bitmap block with bit 7) | `bwram.cpp:28,39,47-62`, `sa1/memory.cpp`; fullsnes |
| ROM | $00-$3F/$80-$BF:$8000-$FFFF and $C0-$FF, by the Super MMC ($2220-$2223) | the same | `rom.cpp:17-19`; cart: `native/scpu.s:156-162` (power-on banks) |
| SA-1 I/O | write $2200-$22FF, read $2300-$230E | $2200-$23FF | `sa1/io.cpp` |
| PPU, DMA, APU ports, MSU-1 | $2000-$21FF, $4200-$43FF | **not at all** | `sa1/memory.cpp` (no decode); SOUND.md 3 ("Only the S-CPU reaches the SPC700's ports and the MSU-1's registers") |

### 10.2 What the game's registers reach

The 65816 forms a data address as: absolute modes in the data bank (DB); direct page and stack modes in bank $00
(`processor/wdc65816/memory.cpp:60-80`, `readBank`/`readDirect`); long modes anywhere.

| CPU | DB / D | absolute and indexed reach | direct page reaches | long needed for |
|---|---|---|---|---|
| SA-1 as the game runs (DB = $40, D = 0) | $40 / $0000 | BW-RAM $40:0000-$FFFF (the first 64 KB) | **I-RAM $0000-$00FF** (the game's zero page is I-RAM on the SA-1) | the rest of I-RAM ($00:0100-$07FF), ROM, the other BW-RAM banks, SA-1 I/O |
| SA-1 with DB = $00 | $00 / $0000 | I-RAM $0000-$07FF and $3000-$37FF, SA-1 I/O $2200-$23FF, the BW-RAM window $6000-$7FFF, ROM $8000-$FFFF | as above | BW-RAM outside the window |
| S-CPU (its code, DB = $00) | $00 / $0000 | WRAM $0000-$1FFF, PPU/APU/MSU-1/SA-1 I/O, I-RAM $3000-$37FF, the BW-RAM window, ROM $8000-$FFFF | WRAM $0000-$00FF | BW-RAM $40-$4F, WRAM above $1FFF |

- **I-RAM is not reachable from data bank $40** (no I-RAM decode in bank $40: `sa1/memory.cpp`); measured that way in
  the cart (ANALYSIS-HOTLOOPS.md, "Correction" 1). From DB = $40 an I-RAM array costs a long access (5 cycles): the
  same as an absolute BW-RAM access (4 + 1).
- I-RAM's free bytes: **$045E-$07FF (930 bytes)**, measured: never non-zero in 120 dumps over two runs
  (ANALYSIS-HOTLOOPS.md). The sprite session's I-RAM plans compete for them.
- Write protection: BW-RAM writes need SBWE $2226 / CBWE $2227 bit 7 or lie outside BWPA $2228's protected area;
  I-RAM writes need SIWP $2229 / CIWP $222A's bit for the 256-byte block. The cart opens all of both
  (`native/scpu.s:89-91,165-168`, `native/sa1.s:36-38`). Source: fullsnes ("SNES Cart SA-1" I/O map).

## 11. The SA-1's facilities

### 11.1 Arithmetic ($2250-$2254, results $2306-$230B)

| fact | value | source |
|---|---|---|
| MCNT $2250 | bit 0: 0 multiply, 1 divide; bit 1: cumulative sum (setting it clears the sum) | bsnes `sa1/io.cpp:404-411`; fullsnes "SA-1 Arithmetic Maths" |
| operands | MA $2251-$2252 (multiplicand / dividend), MB $2253-$2254; writing $2254 starts it | `io.cpp:413-433` |
| multiply | signed 16 x signed 16 -> 32 bits in $2306-$2309; MA kept, MB cleared | `io.cpp:437-441`; fullsnes |
| divide | signed 16 / unsigned 16: quotient $2306-$2307 (signed, rounded toward minus infinity), remainder $2308-$2309 (unsigned); MA and MB cleared; divide by 0 gives 0 | `io.cpp:442-457`; fullsnes (divide by 0 "result=0000h and remainder=0000h", with a note that other sources differ) |
| cumulative sum | MR += signed MA x signed MB, 40 bits in $2306-$230A; overflow $230B bit 7 | `io.cpp:459-464`, `:60-67`; fullsnes |
| time | fullsnes: "5 cycles (in 10.74MHz units) for both Multiply and Divide", 6 for the sum. bsnes: the result is there at once | fullsnes; `io.cpp:433-465`. **Code must allow 5/6 SA-1 cycles after the $2254 write** before reading (hardware); bsnes will not catch a read too early |
| who has it | the SA-1 only (I/O at $2250+ is SA-1-side) | fullsnes I/O map |

Not used by the cart today: MultiplyBySineWord multiplies in software (ANALYSIS-HOTLOOPS.md row 9).

### 11.2 SA-1 DMA ($2230-$2239)

| fact | value | source |
|---|---|---|
| registers | DCNT $2230 (bit 7 enable, 6 priority, 5 character conversion, 4 conversion type, 2 destination 0 I-RAM / 1 BW-RAM, 1-0 source 0 ROM / 1 BW-RAM / 2 I-RAM); SDA $2232-$2234; DDA $2235-$2237; DTC $2238-$2239 | `sa1/io.cpp:348-366,507-523`; fullsnes |
| start | normal DMA starts on the DDA write that completes the address: $2236 for I-RAM, $2237 for BW-RAM | `io.cpp:512-523` |
| per byte, SA-1 cycles | ROM -> I-RAM 1-3; ROM -> BW-RAM 2-4; BW-RAM <-> I-RAM 2-4 (the extra when the S-CPU is on the same memory) | bsnes `sa1/dma.cpp:2-38`; fullsnes: ROM -> I-RAM 10.74 MHz, the others 5.37 MHz |
| source and destination | not the same device; DTC 1-65,535 | fullsnes |
| end | sets the DMA interrupt flag (CFR $2301 bit 5), raising the SA-1's IRQ if CIE $220A bit 5 | `dma.cpp`, `io.cpp:270-296` |
| the SA-1 CPU during it | **inferred**: bsnes runs the DMA's steps on the SA-1's clock, so the SA-1 CPU does not run during a normal DMA; fullsnes does not say | `dma.cpp:2-38` |

### 11.3 Character conversion

| fact | value | source |
|---|---|---|
| type 1 | a bitmap in BW-RAM (2, 4 or 8 bits a pixel, CDMA $2231 bits 0-1; width bits 2-4) converted to SNES tiles **while the S-CPU's own DMA reads it**: the S-CPU DMAs from the BW-RAM address, the SA-1 fills an I-RAM buffer of 2 tiles (32/64/128 bytes) and the S-CPU's reads are served from it | `sa1/dma.cpp:49-108` (`dmaCC1`, `dmaCC1Read`), `bwram.cpp` (`readCPU` with `dma`); fullsnes |
| type 2 | the SA-1 writes one row of 8 pixels to BRF $2240-$2247 or $2248-$224F; writing $2247 / $224F converts it into I-RAM; the SNES DMAs from I-RAM | `dma.cpp:110-`, `io.cpp:372-394`; fullsnes |
| while type 1 runs | "BW-RAM cannot be used during character conversion DMA"; the S-CPU may access I-RAM but not BW-RAM | fullsnes |
| speed | **not given** by fullsnes or bsnes (bsnes charges no cycles); type 1 runs at the S-CPU's DMA rate (8 MC a byte) by construction | **inferred** |
| end | type 1 sets SFR $2300 bit 5 (S-CPU IRQ if SIE $2201 bit 5) | `io.cpp:7-17,143-163` |

### 11.4 BW-RAM bitmap mode

- $60-$6F on the SA-1 maps BW-RAM as packed pixels: each byte there is one 2- or 4-bit pixel (BBF $223F bit 7:
  0 = 4 bits, 1 = 2 bits), the low bits of the packed byte the leftmost pixel. Bsnes `sa1/memory.cpp`,
  `bwram.cpp` (`readBitmap`); fullsnes ("600000h.Bit0-1 or Bit0-3 mirrors to 400000h...").
- The S-CPU sees only the packed bytes. Access cost as BW-RAM (2 cycles), no conflict check (`bwram.cpp:1-7`).

### 11.5 Vectors, interrupts and messages

| fact | value | source |
|---|---|---|
| the SA-1's vectors (set by the S-CPU) | reset CRV $2203-$2204, NMI CNV $2205-$2206, IRQ CIV $2207-$2208 (bank $00) | `sa1/io.cpp:176-185`; cart `native/scpu.s:145-153` |
| S-CPU vectors the SA-1 may substitute | NMI SNV $220C-$220D, IRQ SIV $220E-$220F, used when SCNT $2209 bits 4 / 6 are set | `io.cpp:252-303` |
| S-CPU -> SA-1 (CCNT $2200) | bit 7 IRQ to the SA-1, 6 wait (RDYB), 5 reset (RESB), 4 NMI to the SA-1, 0-3 a 4-bit message (read by the SA-1 in CFR $2301 bits 0-3) | `io.cpp:109-141,33-43`; cart: `$2200` bit 7 is the SA-1's frame interrupt (`native/scpu.s:380`) |
| SA-1 -> S-CPU (SCNT $2209) | bit 7 IRQ to the S-CPU, 6 IRQ vector switch, 4 NMI vector switch, 0-3 a 4-bit message (S-CPU reads SFR $2300 bits 0-3) | `io.cpp:252-269,7-17` |
| enables / clears | S-CPU SIE $2201 / SIC $2202 (bit 7 SA-1 IRQ, bit 5 character conversion); SA-1 CIE $220A / CIC $220B (7 S-CPU IRQ, 6 timer, 5 DMA, 4 NMI) | `io.cpp:143-175,270-297` |
| H/V timer | TMC $2210 (bit 7 H/V vs linear, 1 V, 0 H), CTR $2211 resets, HCNT $2212-$2213, VCNT $2214-$2215; read HCR/VCR $2302-$2305; one count per dot (4 MC) | `io.cpp:306-326,44-57`; fullsnes ("four 21MHz master cycles per dot") |
| the cart | timer off (TMC 0, `native/sa1.s:39`) | |
| fullsnes's doubt | "When interrupts are disabled (in CIE/SIE), then it sounds as if the interrupt flags still do get set?" | fullsnes |

Bigger data between the CPUs goes through shared memory (I-RAM or BW-RAM), not the 4-bit messages. The native
cart's sound mailbox is in BW-RAM at $40:0700 (`native/snd.s:17`, `native/sndscpu.s:5`). The default in
`sound/scpu/mailbox.inc` ($00:3700, I-RAM) is used only by the test carts.

### 11.6 Variable-length bit reads

VBD $2258 (bit 7 auto-increment, bits 0-3 the length, 0 = 16), VDA $2259-$225B (a ROM, BW-RAM or I-RAM address;
$225B resets the bit position); VDP $230C-$230D read 16 bits from the current bit position, the $230D read advancing it
in auto mode. bsnes `io.cpp:469-486,70-90`, `memory.cpp` (`readVBR`, no cycle cost). Not used by the cart.

## 12. The S-CPU's interfaces to the SPC700 and the MSU-1 (measured)

| fact | value | source |
|---|---|---|
| APU ports $2140-$2143 (mirrored to $217F) | 6 MC an access (S-CPU only) | bsnes `cpu/memory.cpp:28-32`; wiki "MMIO registers" (no speed given); fullsnes Memory Map 3.58 MHz |
| MSU-1 $2000-$2007 | 6 MC an access (S-CPU only; the SA-1 core has none) | bsnes `cpu/memory.cpp:28-32`, `coprocessor/msu1/msu1.cpp:115,145`; FEASIBILITY.md (sd2snes) |
| boot upload of the driver (36,714 bytes through the IPL/loader) | **1.212 s, 72.8 frames** (32.8 us a byte with the IPL before) | measured, SOUND.md 8 |
| an idle driver's answer to an item | ~100 us | measured, SOUND.md 11 |
| one in-game voice stream handshake | ~340 us; a 16 kHz voice needs 150 bytes, 50 handshakes, a frame | measured, SOUND.md 3 and 11 |
| SPC700 time a tick | median 438 us, 99% 2,625 us, max 8,969 us | measured, SOUND.md 8 |
| a music start's first tick | 19.6-25.2 ms (eight of the thirteen pieces) | measured, SOUND.md 7 |
| SoundService, S-CPU time a frame (queued, never blocking) | median 5 lines, at most 21; 57 lines (3.6 ms) on a music start's frames; at most 214 lines on a voice's start | measured, SOUND.md 11 |
| its caps | an item waits at most 3 ms (SPC_QUICK), a frame's waits stop at 8 ms (SPC_FRAME) | SOUND.md 11 |
| MSU-1 data port reads | 6 MC a byte (the port register's speed); the MSU-1's own seek time is not modelled by bsnes | bsnes as above; **not measured** |

## 13. Cross-checks of part 1 against the wiki and fullsnes

- 1,364 MC a line, 262 lines, 37 vertical-blank lines with overscan off, line 240 short on non-interlaced odd fields:
  agrees with wiki "Timing" ("1364 master clocks"; short line "NTSC, interlace off, field=1, V=240": 1360).
- The auto-joypad read: wiki "MMIO registers" (HVBJOY): "begins between H=32.5 and H=95.5 of the first vblank
  scanline, and ends 4224 master cycles later". This confirms part 1's inferred ~4,224 MC.
- DMA 8 MC a byte: wiki "Timing" ("DMA taking 8 clocks per byte"); DMA cannot read $2100-$21FF, $4000-$41FF,
  $4200-$421F, $4300-$437F as A-bus source (wiki "DMA registers"; bsnes `cpu/dma.cpp:55-62`).
- The DMA/HDMA overheads per start, channel and line: neither the wiki nor the readable part of fullsnes gives
  numbers; part 1's bsnes figures and the cart's measurements stand alone.
- Wiki "DMA registers": some console revisions "crash when a DMA completes just as an HDMA begins". Not modelled
  by bsnes; the cart's chained vertical-blank DMA ends before line 0's HDMA setup by design (part 1, 6.2).

## 14. Not yet measured or checked (this half)

- FastROM with the SA-1 on hardware (9.1): fullsnes says it "may not be used". **Needs Jeff's call or a hardware
  test.**
- The conflict costs of 9.2 in the vertical blank: inferred from bsnes; not measured on the cart.
- The arithmetic unit's 5/6 cycles: fullsnes only.
- Character conversion's speed (11.3): no source gives one.
- MSU-1 seek and data-port timing on hardware.
