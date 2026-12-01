# What Beetle PCE gives through libretro (stage 2, first fact)

Read from the core's own source, `references/beetle-pce` at `974fe085` (read only). Nothing here has been run: a line
that says what the core does is from the source, and the first runs (README.md) are what confirms it. Paths are under
that directory; `m/` is `mednafen/`.

## 1. The disc and the BIOS

| Item | Finding | Source |
|---|---|---|
| Content | the core takes a path (`need_fullpath = true`), so the recorder passes the `.cue`; the core reads the bins itself | `libretro.cpp:1827`, `retro_load_game` `libretro.cpp:1371` onward |
| Where the BIOS is looked for | the frontend's **system directory** (`RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY`, read in `retro_init`), as `<system dir>/<file>` | `libretro.cpp:889`, `m/settings.cpp:131-134`, `m/pce/pce.cpp:448-450` |
| The file name | option `pce_cdbios` "System Card 3" gives **`syscard3.pce`** (also the default); other values give `syscard1.pce`, `syscard2.pce`, `gexpress.pce`, `syscard3u.pce`, `syscard2u.pce` | `libretro.cpp:1047-1062`, `m/settings.cpp:40` |
| If it is missing | the core prints "Firmware not found", loads nothing, `retro_load_game` fails | `m/pce/pce.cpp:451-455` |
| No checksum of the BIOS | none is read, so the Super CD-ROM System (Japan) v3.0 image works under that name | `m/pce/pce.cpp:448-459` |
| What the recorder does | makes `OUT/system/`, links `syscard3.pce` to the user's J card there, and answers the system and save directory with it. The card is never copied | `recorder.c` |
| The card kind | the core always maps the System Card 3's extra RAM, with or without the Arcade Card; the recorder turns the Arcade Card **off** (the oracle turned it on for HuCards) so the machine is a Super CD-ROM2 as the game was made for | `m/pce/pce.cpp:459`, `m/pce/huc.cpp:329-343` |

## 2. What libretro exposes directly

- **Memory:** `retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)` is `BaseRAM`; its size says 24,576 (`sizeof(BaseRAM) - 8192`),
  but a PC Engine uses the first 8,192 (the SuperGrafx's 32 KB is the only user of the rest). `RETRO_MEMORY_SAVE_RAM` is
  the 2 KB backup memory. `libretro.cpp:2062-2099`; `BaseRAM` `m/pce/pce.cpp:57`, mapped at `$F8` `:341`. **Nothing
  else:** no `SET_MEMORY_MAPS` (it is not in `libretro.cpp`), so no descriptor for the CD unit's RAM, the Super System
  Card's RAM, video memory or any register.
- **Input:** per-button `input_state` (`libretro.cpp:1517-1521`, 1549-1565); the order of the pad byte used here is the
  core's own `map[]`.
- **Picture:** the callback, 32 bits a pixel when built with `NEED_BPP=32` (BUILD.md): as the oracle takes it.
- **Savestate:** `retro_serialize` / `retro_serialize_size` (`libretro.cpp:1992-2046`). This is how most of the state
  is reached **without changing the core** (section 3). `retro_serialize_size` adds `0x280000` only when the frontend
  answers `GET_AUDIO_VIDEO_ENABLE` with the run-ahead bit; the recorder does not, and gives 64 KB of room beyond the
  size, because the core's resize path logs through a callback it does not test (`libretro.cpp:2034`).

## 3. What the savestate holds (so reachable with no patch)

The layout is the core's own (`m/state.cpp:110-214` writes a chunk and its entries, `:370-393` the header): 32 bytes of
header (`MDFNSVST`; at offset 20 the total length), then chunks of `name[32]`, `size u32`, and entries `namelen u8`,
`name`, `size u32`, `data`; all little-endian on this machine. `recorder.c` parses it and names an entry
`CHUNK/entry`. Every entry the recorder keeps, by chunk (`--list` prints all, with size, from the first frame):

| Chunk | Holds | Source |
|---|---|---|
| `MAIN` | `BaseRAM` (work RAM, the `$F8` bank), `PCE_TimestampBase` (the core's master clock, from power-on, at the frame's end) | `m/pce/pce.cpp:637-654` |
| `CPU` | `PC`, `A`, `X`, `Y`, `S`, `P`, `MPR` (8 bytes), the timer, the IRQ mask | `m/pce/huc6280.cpp:730-767` |
| `HuC` | `CDRAM` (64 KB, banks `$80`-`$87`), `SysCardRAM` (192 KB, `$68`-`$7F`) | `m/pce/huc.cpp:456-457`; mapped `:234-242`, `:335-343` |
| `VCE` | `VCECR`, `ctaddress`, `color_table` (512 colours, 1,024 bytes), the line and blank counters | `m/pce/vce.cpp:940-963` |
| `VDC` | `select`, `MAWR`, `MARR`, `CR`, `RCR`, `BXR`, `BYR`, `MWR`, `HSR`, `HDR`, `VSR`, `VDR`, `VCR`, `DCR`, `SOUR`, `DESR`, `LENR`, `SATB`, `status`, `SAT` (the core's copy of the sprite table), `VRAM` (64 KB), the DMA and scan state | `m/hw_video/huc6270/vdc.cpp:1528-1630` |
| `PSG`, `SCH0`-`SCH5` | `select`, global balance, LFO; per channel `frequency`, `control`, `balance`, `waveform` (32), `waveform_index`, `dda`, noise | `m/hw_sound/pce_psg/pce_psg.cpp:755-797` |
| `APCM` | the ADPCM unit's 64 KB RAM and its address, length, rate, play state | `m/pce/pcecd.cpp:1105-1140` |

The recorder keeps the work RAM from libretro's own memory API and compares it with `MAIN/BaseRAM` every frame (it stops
if they differ). Savestating does not run the emulation: `StateAction` on save only copies out
(`m/pce/pce.cpp:637-654`, `m/pce/vce.cpp:940-1020`, `pce_psg.cpp:755-797`; the Update calls are in `Emulate`, `:568`).
**A frame's state is the state at the end of its `retro_run`**, which stops at the end of the frame (`pce.cpp:540-630`).

## 4. What is **not** reachable without a patch

| Needed | Why not | Patch |
|---|---|---|
| **PSG writes, each with its time** | the writes happen inside the core: `IOWrite` `m/pce/pce.cpp:183-184` calls `psg->Write(HuCPU.Timestamp() / 3, ...)`; the savestate only has the registers after the last one. The core's symbols are hidden (`link.T`: only `retro_*` exported), so a frontend cannot call or hook them | `core-hook.patch`, kind 1 |
| **System Card entries called, with arguments** | the card's code is ordinary 6280 code in bank 0; a call is only a `JSR $E0xx` seen by the CPU loop (`m/pce/huc6280.cpp:628`, the opcode fetch). No debugger hook is built in (`pce.cpp:53` says the timestamp base is "only used with the debugger"; there is no debugger in this build) | `core-hook.patch`, kind 2 |
| Video controller and colour encoder writes with their time (for raster effects between the frames' ends) | same as the PSG: `pce.cpp:174-182` | `core-hook.patch`, kinds 3 and 4 (optional; `--no-video-writes`) |

Single-stepping with libretro cannot replace the patch: `retro_run` runs a whole frame.

## 5. The patch (`core-hook.patch`)

It changes `m/pce/pce.cpp` and `m/pce/huc6280.cpp` only. It adds a log (262,144 records of 40 bytes, kept in a static
array) and three exported functions, `retro_recorder_enable(mask)`, `retro_recorder_drain(buf, max)`,
`retro_recorder_dropped()`. All three records and the log write only read the core's state: with the mask 0 (the
default) the cost is one test of a global in `IOWrite` and one in the CPU's opcode loop, and **no emulation result
changes**. The record layout is in `pce.cpp` after the patch and in README.md. It was made as a diff of two copies of
those two files and checked to apply (`patch --dry-run -p1`) to the pristine sources of `974fe085`; it has **not been
compiled**. Aladdin's patched-core precedent is `aladdinsvhc/tools/aladdin/snesbox`.

Without it the recorder still records everything but PSG writes, video writes and card calls (`--no-hook`).

## 6. Not known until the first run

- That the core runs this disc to its title headless: the stage's first fact, README.md runs 1 and 2.
- That the core's frame is exactly 357,630 master-clock cycles (262 lines of 1,365) and so that `rel / 1365` is a
  scanline: from the source the line is 455 cycles of 3 master cycles; unverified.
- That `P` and `A` read in the hook are the real flags: the core may keep some flag bits lazily
  (`m/pce/huc6280.cpp`'s flag macros). The recorder reports `P` as the core holds it; the comparison does not depend on it.
