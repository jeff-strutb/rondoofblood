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
