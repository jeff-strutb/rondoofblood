# Rondo of Blood on NativePCE: conversion plan

Written 2026-11-30 from reading the source; nothing of it has been built or run. Engine: NativePCE API 1.2
(`nativepce` at `bac5b66`, which declares itself ready for a first conversion in its `docs/readiness.md`). Record:
`src/rondo` and `asm/rondo` at `062e2384`, M1 and M2 100% (README). The models are Aladdin's plan
(`aladdinsvhc/docs/aladdin/native/PLAN.md`, "Aladdin" below) and its lessons (`aladdinsvhc/docs/aladdin/ASM console decom
strategy.md` section 12).

**How this meets the direction, in one line:** the game is converted on the `native` branch of this repository, in a new
tree `native/rondo` of ordinary typed C that calls `npce_*` from `update`, `draw` and its music code, with no register
file, address, System Card entry, disc, drive or imitated hardware between them; `src/rondo` and `asm/rondo` are never
edited and stay the certified reference.

## Decisions

Settled by Jeff, 2026-11-30 ("All as recommended"):

| # | Question | Settled |
|---|---|---|
| 1 | Where the conversion lives | Branch `native` of rondoofblood; the game in `native/rondo/`, its checks in `native/checks/` |
| 2 | Is the enhanced game the native game? | Yes, as SRFX and Aladdin: no original mode, and no option, flag or check-only path that runs the game the original's way. The game's own logic is still the game's: a wrong value, a misplaced object or a missing sound is a bug. Which enhanced features it gets is designed and shown to Jeff before it is built (stage 8) |
| 3 | What the conversion is checked against | **Revised again by Jeff, 2026-12-02: no harness.** "I want you implementing the actual native port only. Nothing else." No unit harness is built, run or extended, and no harness cases are written; stage done is the clean check, the builds, and the game run and looked at or played by keys; faults are traced from the record and dumps of the running game. What follows is the earlier ruling, superseded. **Revised by Jeff, 2026-11-30 ("Yes, drop it"): no emulator.** The certified C of `src/rondo` is the reference, run routine by routine in a harness (`native/checks/unit/`): the same state given to the record's routine and to its native form, the results compared field by field through `state_fields.csv` (section 6). What the harness cannot run (hardware touches, waits, card calls, drive time: the parts the native game changes by design) is checked by reading against the record and by playing the native game. Comparisons find bugs; they are never a target. (First settled the same day as a Beetle PCE recorder; that work, on branch `claude/brave-elgamal-79788e`, was never merged) |
| 4 | Waits, and cleaning | Each wait is an explicit state (Aladdin decision 1). Each area is converted and cleaned in one pass: no register-style C ever runs in the native game, and no stage's done allows it (Aladdin decision 2) |
| 5 | The System Card's font (`ex_getfnt`) | The asset extractor reads the user's own System Card 3.0 (J) image once and packages only the glyphs the game's text uses, for `npce_font`. Nothing ships; the engine never reads a card |
| 6 | Saves | Native named saves through `npce_save_*`, holding what the original's backup memory files held. No compatibility with the 2 KB backup memory format (NativePCE decision C) |
| 7 | Routines the overlays repeat | Merged into one native function where the record proves them the same in behaviour; otherwise each stays its own |
| 8 | What "native" means | **Jeff, 2026-12-09:** a native C game's design, not the original's design in C; correct first by the recorded runs, then native, then enhanced (section 8, "Native design" and "Order of work") |

## How the conversion is shared between sessions

Aladdin's rules, for this tree, and the standing orders of 2026-11-26:

- **The bar** is section 8. No `cpu.`, `abi_`, flag helpers, `rd8`/`wr8`/`RD8`/`WR8`, `jsr_push`, `CALL(`, `call_orig`,
  `goto` over translated assembly, carried registers, MPR banks or console addresses in the game's C, under any name.
- **The source.** Read `src/rondo` and `asm/rondo` where the C is unclear; write what it means in `native/rondo/src`. Never
  copy register-style code across to tidy later: a file is saved clean or not at all. Each function keeps its `@routine`
  tag (every original it stands for, when copies are merged) and its `WHAT IT DOES`.
- **The frame.** Each `update` is one video frame of the original. A wait returns from `update`; the routine resumes from
  its saved state on the frame its wait runs out.
- **The state.** Shared variables live in `src/system/state.h` as fields of `g`, under the area that mostly writes them,
  each with its original address in a comment. Search for the address before adding a field; edit with a small exact
  match. Variables one file uses stay `static` there.
- **Cross-area calls.** A converted routine keeps its name with real parameters, declared in its area's header. A missing
  one is added under `/* wanted */` in the owner's header; the owner implements it. No silent stubs: a stand-in prints its
  name once to stderr, in its owner's file.
- **Roles.** Writers write and commit on their own branch, and message the verifier with the commit and the expected
  result. Only verifier sessions build, extract, record, compare and land onto `native`, through `cpu-run` (never around a
  landing script). One owner per unit of behaviour (an object kind, a stage's overlay), not per file.
- **Files.** Each session owns the directories in its brief. Commit with `git commit -- <paths>`. No pushes. No attribution
  of any kind.
- **Reporting.** Lead with what is not done, with counts.

## 1. What this plan cannot promise

1. **This is a rewrite of about 299,000 lines of C (322,726 with the headers), not an engine hookup**, 3.7 times
   Aladdin's. `tools/npce-find-hardware` over `src/rondo` (2026-11-30) finds 33,151 register-file lines and about 800
   hardware touches (270 raster, 153 video controller data, 145 mapper, 66 card calls, 44 calls into original code, 34 CD
   unit, the rest video registers and the PSG). Beside those: 30,992 lines reaching RAM by address, 4,411 pushed return
   addresses (`jsr_push`), 7,553 `@routine` tags, 460 `@unreachable`, 354 routines whose `WAITS:` header is not "no".
2. **The finder sees only part of it.** It does not count RAM reached by address, `jsr_push`, `CALL(` or overlay residency.
   A finder result of 0 is required, not sufficient (section 8).
3. **Overlays.** The loader reads different code into the same banks for each stage, and the record files C by disc place.
   How much merging copies removes (decision 7) is counted in stage 1, not before.
4. **Frames will not line up with the original.** It spends frames on drive time (reads, seeks, CD audio cues) and on
   waits for the ADPCM unit; the native game spends none (NativePCE decision B: no drive model), so it reaches screens
   sooner. Nothing compares the two by frame: the harness compares routine by routine.
5. **Sound is compared by voice events** (NativePCE decision G), never sample for sample: the record's driver run in the
   harness from the same commands as the native music code.
6. **The harness is new, and checks routines, not plays** (decision 3). The record's C has only ever been compiled, never
   linked or run (`tools/rondo/ccheck.py`: the machine's interface is left undefined). A fault that shows only over a whole
   play (an order of events, a timing between objects) is found by playing the native game, not by the harness.
7. **Inputs (2026-11-30):** the disc's Redump set and the System Card 3.0 (J) image are in `references/` (gitignored),
   checked by `docs/rondo/native/BUILD.md`.
8. **Linux first.** This machine draws through Mesa's Dozen (Vulkan over Direct3D 12), which NativePCE has run on (its
   README); a wrong picture here may be the driver's.

## 2. What is there

| Area | Lines | `.c` files | Holds |
|---|---:|---:|---|
| `object` | 202,615 | 202 | the object system, Richter, Maria, every enemy, boss and item, the stages' calling routines (`calls_b*`) |
| `system` | 56,423 | 66 | boot, kernel, interrupts, disc loads, stage flow, layers, maps, scroll, raster, video uploads |
| `menu` | 34,246 | 27 | title, attract, file select and menu, name entry, continue, the scene engine and scenes, ending |
| `include` | 23,723 | 0 | `machine.h`, `ram.h`, `access.h`, `routines.h`, `calls_b*.h` and the rest: names, never brought over |
| `audio` | 5,073 | 4 | the PSG sound driver (eight channels, banks of its own), ADPCM, the calls into the driver |
| `math` | 646 | 1 | multiply and divide |

System Card calls in the C (by name, comments included): `cd_read` 480, `cd_fade` 35, `cd_pause` 28, `ad_read` 13,
`ad_stat` 12, `cd_stat` 9, `ad_trans` 9, `ad_cplay` 10, `cd_play` 9, `ex_getfnt` 8 (5 files: `menu/glyph_reveal.c`,
`glyph_text.c`, `scene_text_c.c`, `object/stage05_objects_a.c`, `calls_b49.c`), `ad_play` 7, the `bm_*` saves 16, the rest
video set-up and the version check.

## 3. The converted game

### Layout

```
native/rondo/
  CMakeLists.txt            npce_game(rondo ...) as NativePCE's conversion guide and examples have it
  icon/icon.png
  assets/                   written by extract_assets.py, never committed
  src/system/main.c         npce_game: update at 60 a second, draw
  src/<area>/               by the record's areas: system, data, audio, object, menu, math
  tools/extract_assets.py   disc + card image -> assets/, each input checked by SHA-1
  tools/assets.csv          every load: name, disc sector, count, what reads it
native/checks/              the unit harness, state_fields.csv, the voice comparison: outside the game
docs/rondo/native/          this plan, BUILD.md, DEPARTURES.md, FINAL.md as they come
```

The build is `cmake` with `NPCE_ROOT` set to the nativepce checkout, into `build/rondo/native/linux` (Vulkan) and
`build/rondo/native/headless`. `CMakeLists.txt` takes every `.c` under `src/`, so later stages add files without editing
it. It links `npce_font`; `npce_songs` and `npce_canvas` only if stage 1 finds the game used the card's PSG player or
drawing (the guide's rule: a module is linked only by a game that used that code).

### How each Rondo-specific thing converts

| In the original | In the native game |
|---|---|
| **Kernel, vertical blank** (`system/interrupt.c`, `vectors.c`, the kernel's entry vectors) | the vertical blank's game work at the start of `update`; what it wrote to the video controller becomes the state `draw` reads |
| **Raster interrupt** (`system/raster.c`; 270 raster and 25 compare lines) | per-line arrays filled where the game fills its raster tables, sent in `draw` with `npce_lines`; the line is the compare less 64 (`api.md` 3.6) |
| **Waits** (354 routines by their `WAITS:` headers) | explicit states (decision 4): a routine on the chain keeps where it stopped and returns "waiting" up it |
| **Objects** (slot arrays, `OBJ->x_lo[slot]`) | typed `Object` records; each kind's code a function of its record |
| **Overlays** (banks mapped per stage, `overlay_vectors.c`, `calls_b*`, the copies files; 145 mapper lines) | each stage's code is ordinary functions, chosen through a stage's table of them; a bank switch is a pointer; proven copies merged (decision 7) |
| **Disc loads** (`cd_read` and relatives) | named assets, read through `data/` with `npce_asset_read` where the game loaded them; no sector numbers outside `tools/assets.csv` |
| **CD audio** (`cd_play`, `cd_pause`, `cd_fade`, `cd_stat`) | the 20 CD-DA tracks extracted to FLAC; `npce_track_play` and its pause, fade and position |
| **ADPCM** (`ad_read`, `ad_trans`, `ad_play`, `ad_cplay`, `ad_stat`, `ad_stop`) | samples extracted from their sectors, loaded with `npce_sample_load`, played with `npce_voice_play` at the original's rate; a wait on the unit becomes the play's length counted in updates (conversion guide section 6) |
| **The sound driver** (`audio/sound_driver.c`) | music code on the audio thread (`npce_music`, at the timer's rate, T-1), its register writes the voices' calls; the game's calls to it become `npce_music_send` messages (conversion guide section 4) |
| **Video controller and colour encoder writes** (153 data lines, MAWR, the copies) | `npce_tiles_write`, `npce_map_write_pce`, `npce_layer_set`, `npce_screen`, `npce_palette_write`; video memory read back is the game's own copy |
| **Sprite table** (SATB) | the game's list, `npce_sprites_set` in `draw` |
| **Font** (`ex_getfnt`) | `npce_font` with the glyphs the extractor took from the user's card image (decision 5) |
| **Backup memory** (`bm_*`) | `npce_save_*`, the files the original kept, by name (decision 6) |
| **Pad** (`ex_joysns`, the soft reset) | the `npce_input` given to `update`; the soft reset a game action |
| **Generated code** (the block-move stubs written into RAM) | the copies they made, as C |
| **Card version check, old-card program** (`ex_getver`, `system/old_card.c`) | gone: the native game is always the 3.0 path; listed with the reason |
| **Drive time** | none (NativePCE decision B) |

## 4. Stages

Each stage deletes from the new tree what it replaces in the same change. Every run goes through `cpu-run`.

**The clean check**, part of every stage's done from stage 3 on, over the files it wrote: `tools/npce-find-hardware`
reports nothing, and a search finds none of section 8's list.

| # | Stage | Done means | Checked by |
|---|---|---|---|
| 0 | **Set up**: `native/rondo` with `CMakeLists.txt`, the icon, an empty game; `extract_assets.py` and its first `assets.csv` | builds for Linux (Vulkan) and headless; a blank screen; the extractor refuses inputs whose SHA-1 is not the Redump set's and the card's | headless 120 updates, every pixel black; the window opens and is closed by `timeout`; the extractor run once the disc is here |
| 1 | **Inventory** | written, with each entry's source: every disc load to a named asset (`assets.csv`); the overlays, which stage maps which, and the copies with the merge list (decision 7); the 354 waiting routines and how deep; each `@unreachable` and its proof; which modules the game needs; the glyphs the text uses | the master reads it against the record |
| 2 | **Unit harness** (decision 3), in `native/checks/unit/` | `src/rondo`, unedited, linked against a machine of plain memory (every bank the routines reach, the overlays resident as the inventory says, from the disc's bytes), with every hardware, card and original-code reach trapped and reported; native routines linked from `native/rondo/src`; a case gives both the same state and compares the results through `state_fields.csv`; PSG writes logged as voice events | the harness's own planted-fault check: a deliberately wrong native routine is caught, and a trapped reach is reported, not passed; then stage 3's `math` compared in full |
| 3 | **Data and state**: `src/data`, `state.h`, `math` | every table the game reads is read through `data/`; `state.h` holds the shared fields with their addresses in comments; `native/checks/state_fields.csv` maps fields to addresses for the comparison | every extracted range against the disc's bytes; no disc place in game code outside `data/`; the clean check |
| 4 | **Sound**: the driver as music code, CD audio, ADPCM | the driver runs on the audio thread from messages; tracks and voices play through the engine; `audio/` clean | the record's driver and the native music code, given the same commands in the harness, give the same voice events (`tools/npce-check`); the clean check |
| 5 | **Boot to title** (the first end to end): kernel, interrupts, video, the loads, the opening scene, the title | the game runs from power-on through the opening (or Run) to the title with its music | the stage's routines in the harness; headless runs with shots and sound, looked at; the clean check |
| 6 | **Stage 1 playable**: Richter, the object system and stage 1's kinds, the HUD, stage 1's overlay | stage 1 played by keys from start through its boss to the next stage | every converted routine of the stage in the harness, each masked field with its reason; the play by keys; no stand-in message |
| 7 | **The rest**: every stage and boss, Maria, the menus, file select, name entry and saves, continue, scenes, the ending | every live routine converted or listed dead with its proof; every file clean | each converted routine in the harness as it lands; each stage played by keys; the clean check on each area as it lands |
| 8 | **The enhanced game** (decision 2) | each feature Jeff approves, designed and shown before it is built | Jeff's look in a window; the stage 7 comparisons still passing |
| 9 | **Packaging and the whole game** | `tools/npce-build linux native/rondo` gives the program and its package; section 8 over the whole tree | launched from the package, windowed and full screen |

Order: 0 and 1 first; then 2, 3 and 4 side by side (they share no files); 5; 6; then 7 split by unit of behaviour; 8 as
features are approved; 9.

**Time.** No estimate: nothing on this conversion is measured yet. Aladdin reached a game playable by keys about three
days after its plan, with its proof partial (its FINAL.md); Rondo is 3.7 times its size.

## 5. Sessions

- **Stages 0 and 1:** one writer (`n-setup`) and one verifier (`n-verify`). The writer writes the tree, the extractor and
  the inventory; the verifier builds, runs, and lands onto `native`.
- **Stages 2 to 4:** a writer each for the harness, data and state, and sound, the same verifier.
- **After stage 6 plays:** writers by unit of behaviour (object kinds by list, stages, menus and scenes), about three at a
  time, which is what the five-hour limit carries.
- **Engine gaps** go to a session in the nativepce repository and are fixed there for every game, under its
  `docs/contract.md`; the conversion waits on that piece meanwhile. NativePCE is never changed for one game.

## 6. Comparing against the record

Built in stage 2 (decision 3, revised): the record's C is the reference, run one routine at a time. A case is a state: the
memory the routine reads, staged by the case and never by playing (cases are curated edges and seeded values within each
field's range, as the decomp's coverage was). The harness runs the record's routine on its plain memory and the native
routine on `g`, mapped from the same memory through `state_fields.csv`, and compares every field either writes. A routine
that waits is compared from each wait to the next. A merged native function (decision 7) is compared against each original
it stands for, with that original's table or offset. A reach into hardware, the card or original code is trapped and
reported with the routine's name: that part is checked by reading against the record. Addresses live only in
`state_fields.csv`. A difference is settled from evidence, as the conversion's or the record's harness. Only verifiers run
the harness.

## 7. Runs

Every run goes through `~/.claude/bin/cpu-run` with the cores and memory it needs; builds and runs by verifiers only.

## 8. Done means

All of these, for `native/rondo`:

1. `tools/npce-find-hardware` reports nothing.
2. No `cpu.`, `abi_`, flag helpers, `rd8`/`wr8`/`RD8`/`WR8`, `jsr_push`, `CALL(`, `call_orig`, register-named carried
   values, `goto` over translated assembly, MPR banks, sector numbers or console addresses in the game's C, under any name.
3. Every function has real parameters and returns and structured control flow; every wait is a state.
4. No platform code; it builds through `npce_game()` and `tools/npce-build`.
5. Every live routine of the record has a converted form, merged by proof or its own, or is listed dead with its proof.
6. Each stage's check has passed; every live routine the harness can run has passed it, and every one it cannot is listed
   with what reaches outside it; the final report lists the bugs the comparisons and plays found and how each was settled.
7. Both recorded runs (tests/rondo/runs: richter, maria) play through the port the same as the original in every traced field,
   end to end (`runs.py compare`, docs/rondo/VERIFY.md section 5).
8. The game is designed as a native C game, not the original's design written in C (below, "Native design").

### Native design (Jeff, 2026-12-09)

Items 1 to 4 ban the machine: registers, addresses, banks. They do not ban the original's *design*, and the port kept it:
fixed object slots by number, values kept wherever the original had a free byte, quirks of its registers copied exactly
(`object/stage4_s4_chain.c` has all three). That is the decomp in other words, not a native game. Each of these holds for the
game's C. `native/checks/design.sh` reports the sites a search can find (rules 1 and 4, and rule 3's named helpers); the
rest of rules 2 and 3 is checked by reading each area as it is done. On 2026-12-09 it finds 334: 272 slots by number, 1
quirk helper, 61 comments with 6502 instructions.

1. **Objects by role, not by slot number.** No object slot written as a number in game logic (`g.objects[0x4C]`,
   `#define SLOT_... 0x..`). An object that others use is held by a named reference taken when it is started, or found by
   what it is. The object table may stay as the order objects run in: that order is the game's. The player is named, not
   slot 0.
2. **Every field holds its own value.** No value kept in a field meant for another (a Y place in a speed, a count in an
   angle). Each kind's own state is a typed struct of named fields (`Object.own`), each meaning one thing.
3. **No machine quirk unnamed.** A behaviour that comes from the original's machine, not its design (a register left set
   that the next loop starts from, a write of part of a value, a slot reached because an index ran past its table) is
   either:
   - kept as a named game rule, with what it does to play written beside it (`objects_loop_left_at`, which runs objects
     twice in a frame, becomes a named rule of the chain bridge, not a register), or
   - dropped, only when it is proven to change nothing (not merely unseen in the runs).
4. **Numbers say what they are.** A constant is named by its meaning (the door's world X, not `SCROLL_DOOR_X 0x06B0u`
   with no unit); hex only for bit patterns, tile and kind codes and the like. Comments say what the game does: no 6502
   instructions (`LDA`, `STA`, `CLX`) or RAM layout in comments. The `@routine` tag stays as the link to the record.

### Order of work

1. **Correct.** Find and fix by the recorded runs until item 7 holds: the first differing logic frame is traced to its routine,
   fixed by translating the record faithfully (never tuned until the trace agrees), and both runs replayed from the start
   after every fix. A subsystem the port rebuilt rather than translated is made to behave as the record does, except terrain:
   **Jeff, 2026-12-09:** the port keeps true terrain (the stage's world cells, not the original's 64 by 64 map ring, so that
   enhancements such as a wider screen can come). Where the ring answered otherwise, the read is proven a wrap and the test
   mode gives the original's value there so the runs compare past it (DEPARTURES.md, "The terrain ring").
2. **Native.** Then the design rules, area by area. Each change keeps both runs the same as the original in every traced
   field; a change that does not altered the game and is undone or fixed.
3. **Enhance.** Only on the verified, native game (decision 2: designed and shown to Jeff first).

## 9. What gets deleted

Never brought over: `machine.h`, `ram.h`, `access.h`, `routines.h`, the `calls_b*.h` and every other header of
`src/rondo/include`, every `abi_` wrapper, the interrupt vectors and handlers as such, the kernel's entry vectors, the
loader, the card's interface. Kept: `src/rondo`, `asm/rondo`, `config/rondo`, `tools/rondo`, as the record.

## 10. What is not known

- How many live routines the harness can run whole, and how many reach hardware, the card or original code (stage 2's
  first count).
- How much the overlays repeat, and so how much merging removes (stage 1).
- Whether the game used the card's PSG player or drawing routines, and so needs `npce_songs` or `npce_canvas` (stage 1).
- Where the original dropped frames (slowdown): the native game will not drop them, and with no emulator nothing measures
  where the original did.
- Which of NativePCE's OPEN or UNSOURCED hardware rules (`nativepce/docs/open.md`) the game depends on.
- Whether the API covers the game: the first real game on it (NativePCE `readiness.md`).
