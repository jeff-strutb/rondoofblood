# The unit harness (conversion stage 2)

`docs/rondo/native/PLAN.md` decision 3 and section 6: the certified C of `src/rondo` is the reference, run one routine at
a time. The same staged state is given to the record's routine and to its native form, and the results are compared.
Nothing is played. Only verifier sessions build and run it.

**Needs clang** (`RECORD_CC`, default `clang`): `build.py` refuses anything else. No translation unit includes both the record's headers and `native/rondo/src`'s; the two sides meet only through plain C functions over value arrays (`unit_math.c` and `unit_math_native.c`).

**Written, not built or run.** Every number below is worked out from the code and the case files, not observed. The first
build may fail on something this session could not see; a compile error there is the writer's to fix, not a result.

## What is linked

| Side | Files | How |
|---|---|---|
| The record | every `.c` under `src/rondo/<area>/` (300), **unedited** | **clang** (`RECORD_CC`, default `clang`; the build refuses gcc), `-std=c11 -O2 -w` as `ccheck.py` runs it; gcc rejects `access.h:33`. `machine.c`, `unit_math.c`, `unit_proof.c` and `traps.gen.c`, which include the record's headers, use it too |
| The machine | `machine.c` + `routines.gen.c`, `residency.gen.c`, `fieldmap.gen.c` + `traps.gen.c` | below |
| The native game | `native/rondo/src/data/*.c`, `math/math.c`, `system/state.c` (never `main.c`) | `npce_shim.c` answers the three `npce_asset_*` calls from the disc |
| The harness | `unit_math.c` (record side), `unit_math_native.c` (native side: the two state headers cannot share a file), `unit_proof.c`, `run.c` | |

The record is linked against the machine's interface exactly as `tools/rondo/ccheck.py` leaves it undefined: `machine.h`
(`cpu`, `rd8`, `wr8`, `st0`-`st2`, `tma`, `tam`, `tai`, `cli`, `csl`, `csh`, `code8`, `enters`, `wait_interrupt`,
`call_return_point`, `call_original`, `call_orig`, `call_orig_framed`, `resident_at`, `routine_at`) and the System Card
calls the headers declare (`vec_*` and the rest of `syscard.h`). `machine.c` includes the record's own `machine.h`, so a
signature that did not match would not compile. The card's own `call_original_at` is defined too.

### The machine (`machine.c`)

- **Memory** is plain, by bank: work RAM (F8 to FB, one 8 KB array), the Super System Card RAM (68 to 7F), the CD unit's
  RAM (80 to 87), the I/O page (FF). `rd8`/`wr8` go through the eight mapper registers (`tam`/`tma`). Default mapping:
  FF, F8, 69, 6A, 6B, 6C, 6D, 00; a case may change it (`map`). Any other bank (the card's ROM, a HuCard) is not held: a
  read or write there is a reach.
- **Registers**: `cpu` (A, X, Y, S, P) zero at the start of a case, S at $FF. `cli` clears I; `csl`/`csh` do nothing (the
  clock speed is not readable); no interrupt is ever delivered (`call_return_point` does nothing).
- **Reaches (trapped, never answered).** Each ends the case with `<routine> reaches outside: <the reach>`:
  every I/O page port but the PSG's ten registers (VDC, colour encoder, PSG past `$0809`, timer, pads, interrupt control,
  CD unit: "hardware port FF:180C read (the CD unit)"); `st0`/`st1`/`st2`; `call_original`, `call_orig`,
  `call_orig_framed`, `call_original_at`; every System Card entry (`vec_*`, `ex_*` and the rest: `traps.gen.c`, one
  function for each the linked record calls and the machine does not define, written from the prototype in the record's
  headers by `gen_traps.py`: no hand stub, and a symbol with no prototype fails the build); `wait_interrupt`;
  `enters`; `routine_at` where no routine with C is resident; a bank not held. `CALL(` is a macro some record files define
  for themselves (`jsr_push`, a C call, `jsr_pop`); where it calls original code it does so through `call_orig` and
  friends, which trap, and where it calls C it is a C call.
- **PSG** writes (`$0800` to `$0809`) are plain memory and logged `(tick, register, value)`; `machine_tick` stamps them.
  `--psg-dir DIR` writes each case's log, if it has one, as `DIR/<unit>-<case>.psg`, the form `nativepce/tools/npce-check
  writes` reads (`music 60`, then `TICK REG VALUE` lines). No unit drives the sound driver yet (stage 4 does).
- **Overlays resident from the disc's bytes.** `resident kernel` loads track 02's sectors 43 to 4A at $4000 to $7FFF
  (banks 69, 6A; INVENTORY.md 1.1). `resident stage:NN` (NN in hex: `stage:04`) makes resident every sector that
  `docs/rondo/native/overlay_sectors.csv` files under a file whose name has `stageNN_` (the stage's object kinds, its
  calls and its enemies: `stage04_objects_a.c`, `enemies_stage04_temp.c`...), and `file:TEXT` those filed under a file
  with TEXT in its name (`file:richter`). `resident 0043-004A,0100` loads named sectors, and `resident 4D+12@75:8000` a
  block laid end to end from an address (the sound driver's: sectors 4D to 58 in banks 75 to 77). Specs are joined by
  commas: `resident kernel,stage:04`. **A token may be limited to banks**: `01B9-01C0@6D+6E`, `stage:04@70+71`, `file:richter@6D`
  place only the rows of those banks (a sector the tags give two banks goes into one only), so several overlays that
  share a sector's copies in other banks can be resident together without one overwriting another: the player overlay
  (sectors 01B9 to 01C0, banks 6D and 6E) and a stage's (70 and 71) are `resident kernel,01B9-01C0@6D+6E,stage:04@70+71`. **Where a sector runs** is read from the record's own tags, exactly:
  `@routine SSSS:OOO` with `@run BB:AAAA` puts the sector's first byte at AAAA less OOO in bank BB
  (`gen_residency.py` writes one row for each sector, bank and base into `residency.gen.c`; a sector that runs in two
  banks is placed in both; a sector whose tags disagree about a base is named in the table's comment). The banks are
  not mapped by the loader here: a case says which are at which address (`map 5 70 6 71`: banks 70 and 71 at $A000 and
  $C000, where the stage objects run). `resident_at` and `routine_at` answer from `routines.gen.c`: every `@routine`
  tag that has a `@run` and an `abi_` wrapper, the routine whose bank is mapped at that address and whose sector is
  resident. A sector with no tags, or boot code in work RAM, cannot be made resident (refused with a message).
- **A case starts clean**: work RAM and the I/O page zero, the loaded banks as their sectors left them, the mapping default.

## The native side and the field map

`gen_fieldmap.py` writes `fieldmap.gen.c` from `native/checks/state_fields.csv` (never by hand): for each of the 343 + 13
rows a function giving the element's place in `g`, its width, and its bank, address, size, count, stride and byte order
in the original. A width in `g` below the CSV's size, or above four bytes, is a compile error. A unit that sets
`compare_state` runs as: stage the record's memory; `g` zeroed and filled from that memory through the map; the record
runs; the native routine runs on `g`; `g` is mapped back; **the whole map is compared byte for byte, record against
native**, and every byte that differs is reported with its field (`random[2] (byte 0 of 1): staged 02, record 05,
native 06`). That is "every field either side writes": a field neither writes is equal because both started equal. Addresses
appear only in the CSV (and the record's own side, in the record's own names).

Units whose native routine is a pure function (the math) give it the same values as arguments instead and compare what
the routine is for (its product, velocity or angle, by name); `NextRandom` is the one math routine that uses `g`.

## A unit and its cases

A **unit** (`harness.h`, `Unit`) pairs one routine of the record with its native form: the inputs (named, each with its
range 0 to max), the results compared (named), and four functions: stage the record's side (by the record's own names,
`WR8(ZP->temp00, ...)`, `cpu.a`), run the record's routine (`abi_Name`: the routine as the assembly meets it), read its
results, run the native routine. A merged native function is a unit for each original it stands for: `AngleToPlayer` and
`AngleToPoint` both stand for `angle_between`, `AngleToPlayerOffset` for `angle_between_offset`. The unit's header
comment says what is not compared and why (registers other than the result, scratch bytes that are no field of `g`).

A **case file** (`cases/*.cases`, `#` comments):

```
unit NAME                         begin a unit: resets residency (kernel) and the mapping
resident SPEC                     kernel (default) | none | sector list "0043-004A,0100"
map MPR BANK [MPR BANK ...]       MPR in decimal 0-7, BANK in hex
curated name=HEX ... [expect=pass|differ|reach]     one named state; inputs not named are 0
edges                             every combination of each input's edge values, or if over 20,000, every pair of inputs
                                  at their edges with the rest 0
seed N COUNT                      COUNT cases of values drawn over each input's whole range (xorshift from N)
```

Edge values for an input of range 0 to max: 0, 1, 2, 3, `$7F`, `$80`, `$81`, `$FE`, `$FF`, `$100`, `$101`, `$7FFF`,
`$8000`, `$8001`, `$FFFE`, `$FFFF` (those within the range), max, max-1, max/2, max/2+1: 9 values for a byte, 16 for a
word. Every case is a staged state, never a play. `expect=` is for the proof; every other case must pass. A difference
is settled from evidence (the record is the reference, but a wrong record is a finding too); the case files are never
edited to make a run pass.

## Build and run (verifier)

```bash
cd <repository root>
python3 tools/rondo/disc.py                       # once: build/rondo/disc/track02.bin from references/
```

```bash
NPCE_ROOT=/home/strutb/projects/strutb/nativepce ~/.claude/bin/cpu-run -j 8 -m 4G -- python3 native/checks/unit/build.py
```

```bash
~/.claude/bin/cpu-run -j 1 -m 1G -- build/rondo/unit/unit_check native/checks/unit/cases/proof.cases
```

```bash
~/.claude/bin/cpu-run -j 1 -m 1G -- build/rondo/unit/unit_check native/checks/unit/cases/math.cases
```

`build.py` takes `--reuse` to skip record objects newer than their source. `unit_check [--disc DIR] [--psg-dir DIR]
[--max-reports N] [-v] [--list] CASES...`; exit 0 only if every case gave what it should, 1 if not, 2 for a fault in a
case file or the setup.

## The verifier's first runs, and what each must give

1. **Build.** `gen_routines: N tags, M in the table, ...` (N about 7,553 or more, the record's tag count, with merged copies
   counted each); `gen_residency: 410 sectors, <k> with no base` (the 8 above plus the work-RAM sectors);
   `gen_fieldmap: 356 fields`; `build: compiling 300 record files, 4 native files, 9 harness files`;
   `gen_traps: <n> traps written` (the System Card entries the record calls; the list is printed with the link line and
   written to `build/rondo/unit/undefined.txt`); then the link line. If `gen_traps` prints `UNDEFINED name`, the machine's
   interface lacks something that is not a function with a prototype: report it, do not stub it. **If the record cannot
   be linked without editing it, stop and say why to the master session.**
2. **Proof**, the harness's own planted-fault check (and stage residency):
   - `unit ProofMultiplyWrongNative: 4 cases, 2 pass, 2 differ, 0 reach outside, 0 unexpected`, with
     `as expected: differ [value=1234 word=100]: product: record 123400, native 0` and
     `as expected: differ [value=FFFF word=1FF]: product: record FEFE01, native FEFF01`
   - `unit ProofReachSystemCard: 1 cases, 0 pass, 0 differ, 1 reach outside, 0 unexpected`, with
     `as expected: reach []: CardIsVersionOne (0046:4C6) reaches outside: vec_ex_getver (declared in syscard.h): ...`
   - `unit ProofReachPort: 1 cases, 0 pass, 0 differ, 1 reach outside, 0 unexpected`, with
     `... KernelAdpcmStat (0046:511) reaches outside: hardware port FF:180C read (the CD unit)`
   - `unit ProofStageResident: 4 cases, 4 pass, 0 differ, 0 reach outside, 0 unexpected`: with `resident stage:04` and
     banks 70 and 71 mapped, four routines of `stage04_objects_a.c` and `_d.c` read the same four bytes from their run
     addresses as the disc has at the sector and offset their tags give
   - `unit ProofTwoOverlaysResident: 4 cases, 4 pass, 0 differ, 0 reach outside, 0 unexpected`: the player overlay
     (`01B9-01C0@6D+6E`) and stage 04's (`stage:04@70+71`) resident together; with banks 6D and 6E mapped two player
     routines read the disc's bytes, and with 70 and 71 mapped two stage routines do (neither overwrote the other)
   - `unit ProofServiceSound: 3 cases, 2 pass, 1 differ, 0 reach outside, 0 unexpected` (logged services, below)
   - `unit_check: 17 cases in 6 units: 12 pass, 3 differ, 2 reach outside; 0 unexpected`, exit 0.

   This is the proof that a wrong native routine is caught and a trapped reach is reported, not passed.
3. **Math**, stage 3's `math` compared in full: `unit_check: 128214 cases in 11 units: 128214 pass, 0 differ, 0 reach
   outside; 0 unexpected`, exit 0. Per unit (cases = edges + curated + 10,000 seeded):

   | Unit | Cases | | Unit | Cases |
   |---|---:|---|---|---:|
   | MultiplyBySineWord | 10259 | | AngleToPlayer | 12048 |
   | ScaleBySine | 10144 | | AngleToPoint | 12048 |
   | ScaleByCosine | 10144 | | AngleToPlayerOffset | 14608 |
   | SetVelocityFromAngle | 11152 | | TurnAngleToward | 10731 |
   | AngleOfFirstQuadrant | 10256 | | NextRandom | 16564 |
   | AngleFromDelta | 10260 | | **11 units** | **128214** |

   Ten native routines, eleven units (`angle_between` stands for two originals). A `differ` line names the unit, the
   inputs and each result or field: that is a finding to settle from the record's bytes, and it is reported with the
   numbers, never passed by changing a case.

## The stage 4 voice-event check (`unit_check --sound`)

Built only when `native/rondo/src/audio` is in the tree (n-sound's branch, commit c4ba25e8, merged); `build.py` then prints
"the sound check is built" and links `audio/*.c` (not `audio.c`, the game thread's) and `data/audio_tables.c`. Without it
`unit_check --sound` says it was built without. `--only TEXT` runs the scenarios whose name contains TEXT. `--psg-dir DIR` also writes each scenario's two recordings as `DIR/NNN-record.txt` (the record's PSG writes, `TICK REG VALUE`: `npce-check writes` turns them into voice events) and `DIR/NNN-native.txt` (the native driver's calls, `@TICK psg_...`), the form `npce-check compare` reads; the check's own pass is the end-of-tick state, which does not depend on the order of independent writes.

- **Record side** (`sound_record.c`): `SoundInit`, `SoundDriverCommand` (it routes `$FF`, `$FE`, `$FD`, `$FC` itself) and
  `SoundDriverTick`, through their `abi_` wrappers, with MPR4 to MPR6 = 75, 76, 77 holding sectors 4D to 58 (residency
  `kernel,4D+12@75:8000`), `zStage`, `zCharacter`, `zPaused` set from the scenario. Its PSG writes are read from the machine's
  log each tick and kept as the chip's registers (select, main balance, period lo/hi, control, balance, wave data with the
  pointer reset by control `$40`, noise on voices 4 and 5, LFO). Its three ADPCM card calls and the version check are
  answered here, from one flag both sides share: `ex_getver` is 3.00, `ad_stat` says playing while a play stands, `ad_stop`
  and `ad_play` are logged (`ad_play`: BX and AX in bytes, DH the rate; compared as codes, two a byte). They answer only
  while the sound check is active; in any other run they reach outside as before.
- **Native side** (`sound_native.c`): `music_tick`, with a stub of the engine that logs the driver's `npce_psg_*` and
  `npce_voice_*` calls as the same effective state, serves its messages (`MSG_INIT`, `MSG_ADPCM_MEMORY`, `MSG_COMMAND` with
  stage and character, `MSG_PAUSE` on a change) and answers `npce_voice_read` from the shared flag. A call it does not stub is
  an undefined symbol at the link.
- **Compared** after every tick (`sound.h`): per voice sounding (on and level above 0), level, balance, period, noise
  on and rate, the 32 wave steps; the chip's main balance; whether the modulation is on; and the tick's ADPCM events in order.
  The order of independent register writes inside a tick is not compared (the note's difference d).
- **Card entries answered, and what each is.** A status entry is an input the case declares, not something emulated: the
  **ADPCM status, `ad_stat`** (`vec_ad_stat`; its card routine's header, `syscard/src/adpcm.c:67`, `@card 00:F6DB ad_stat`:
  "Exit: X busy, A playing, N and Z from A. Y, C, V kept", exit shim `ad_stat_exit_shim`). The case declares `playing` per
  tick (`sound_ad_force`: 0 as the plays and stops leave it, 1 idle, 2 playing; the scenario may change it at a tick);
  the record gets it as `AdStat.playing` and the registers the exit shim sets, the native side as `npce_voice_read(0).playing`.
  `busy` is always 0 (the native engine has no such query; the record's use of it is its SoundMultiply argument).
  `cd_stat` is not on the driver's path (the driver never asks the drive) and stays trapped. Two more entries are answered
  because they are what the check compares, not status: `ad_stop` and `ad_play` (`@card 00:F6C1`, `00:F5C6`) are logged as
  ADPCM events (the native side's `npce_voice_stop` and `npce_voice_play`), and `ex_getver` (`@card 00:F02D`) says 3.00,
  the retail game's card. The exit shims of those three set only registers and flags. Every other card entry stays trapped.
- **Scenarios** (498, each run three ways: the status as the plays leave it, always idle, always playing: 1,494 cases,
  347,160 ticks), the note's eight groups: init idle (1); each music `$55` to `$61` alone, with `$FE` at tick 300, with
  `$FF` at 300, with `$FD` at 100 and `$FC` at 200 (52); `$60` holding an effect and a music, then `$FF` (1); each effect
  `$01` to `$54` for 400 ticks (84); music `$55` with effect `$01` and with pair effect `$3D` at tick 50 (2); effects in a row:
  `01 02 01 02`, every ordered pair of ten effects, every triple of `01 02 3D` (128); pause with music, with an effect, with
  both (3); three voices asked while the unit says busy, then idle (3); voices `$62` to `$71` on stages 00 and 0B, `$62` to `$81` on 0C and 10, both characters, the unit ending at tick
  40 (192), and four voices as every ordered pair, the second while the first plays and after it ended (32). The number
  of valid voice commands past `$71` is not stated in the note: if the record's table is shorter, the extra commands read
  past it on both sides and any difference there is the table's end, not the driver.
- **Expected** (the note): every scenario identical, with the four known differences reported if seen: (a) the stop's noise
  write with voice 0 selected (the chip ignores it, so it is absent here by construction: no difference should show), (b) not
  reached (no overlapping commands), (c) not reached, (d) not compared. Run:

```bash
~/.claude/bin/cpu-run -j 1 -m 1G -- build/rondo/unit/unit_check --sound --max-reports 40
```

  Expected last line `sound_check: 1494 cases: 1494 identical, 0 differ, 0 reach outside`. (Voice commands asked while the unit says playing wait for it and are retried each tick, on both sides: the three extra scenarios flip the answer at tick 30.) A `DIFFER [scenario]: tick T: voice V
  field: record X, native Y` line is a finding for n-sound with the scenario and tick; a `REACH` line is a record routine the
  harness could not run, with the reach. **Not run, and the record-side residency, the register decode, and the shared
  ADPCM flag are untested: expect the first run to need fixes here.**

## The stage 5 unit groups

`cases/system/`, `cases/video/`, `cases/player/` (Richter's pad routines against `player/player_input.c`; the adapter defines `pad_held` and `pad_pressed`, so `system/pad.c` is never linked), `cases/hud/` (`StageDemoPadStep`, against `hud/demo.c` only; the unit defines `pad_override`) and `cases/menu/` (the front end's object routines: `menu/object.c`, `scene_objects.c`, and `menu_unconverted.c`, whose stand-ins for `vram_*` and `glyph_object_step` mean the menu group is never linked with the real video area: only `video/raster_bands.c` is) hold a record-side file (`unit_system.c`, `unit_video.c`), a native-side file
(`unit_*_native.c`, native headers only), and a case file each, written by the stage 5 session. `build.py` builds a group
when both its files are in the tree and adds the native sources it tests (`system/mode_state.c`, `system/channels.c`;
`video/raster_bands.c`), defining `HAVE_SYSTEM` or `HAVE_VIDEO` for `run.c`, which then finds the units by name and lists
them with `--list`. Run `unit_check native/checks/unit/cases/system/system.cases native/checks/unit/cases/video/video.cases`;
every case must pass (what each compares is in the unit file's header; the routines the harness cannot run are in
`cases/system/NOT_RUN.md`). The counts are the first run's to report.

## The object units (`cases/object/`)

For the object kinds of a stage (PLAN stage 6: every converted routine of the stage in the harness). The group is wired
when `cases/object/unit_object.c` (record side, defines `object_units` and `object_unit_count`) and
`cases/object/unit_object_native.c` (native headers only) are in the tree. **The group's native sources are listed in
`cases/object/sources.txt`**, one path under `native/rondo/src` a line (`#` comments), so the writer adds a file to the
group without editing `build.py`; a `cases/object/object_stubs.c` (native side) answers what those sources ask of an
area the group does not link. The units follow the system and HUD groups': a unit stages the record's memory by the
record's names, runs the record's `abi_Name`, reads its results; the native side runs on `g`; `compare_state` compares
every field of the map.

**A case names its stage** with the `resident` line before its cases, and says where the banks are:

```
unit KindBounceOffWalls
resident kernel,stage:04          # the kernel, and every sector the csv files under a stage04_ file
map 5 70 6 71                     # banks 70 and 71 at $A000 and $C000, where the stage objects run
edges
seed 7 5000
```

A routine reaches a routine of its own overlay through `routine_at`/`resident_at`, which answer from the sectors made
resident; a routine of another stage's overlay is not there, so a call to it ends the case as "reaches outside". The
stage overlay's own bank (`$6B` at $8000) is made resident by the same `stage:NN` where the csv files code there; map it
with `map 4 6B`.

## Logged services

A routine of the game sometimes calls a service of the game's own that the harness cannot run and that is neither
hardware nor the card: a sound request (`SoundCommand` drives the sound driver, in banks and ports no case holds). The case
would end "reaches outside". Such a call is **logged instead, on both sides, and the two logs are compared in order**
beside the fields (a difference is `service call N: record sound(22, ...), native sound(23)` or "record made N calls,
native M"). The record's function is wrapped at link time (`-Wl,--wrap=SYMBOL`: its callers in other files reach a
wrapper that logs the arguments and returns zero of its result type, and runs nothing: what a caller reads of the result,
such as a struct's flags, is not modelled); the native function is answered by a stub that logs, unless a real native
source defines it, in which case that runs. A group's own no-op stub of the same function is set aside in favour of
the logging one (the build says so). A call made from the same file that defines the function is not wrapped, so a
case that reaches it that way still ends "reaches outside", named. Hardware, the card and original code stay trapped.

`services.csv` lists them (`id,record_symbol,record_log,native_symbol,native_log,what`; the log is up to four C
expressions over the parameters `p0`, `p1`... of the wrapper or the stub, separated by `;`). To add one, add a row (the
record's prototype is found in its headers, the native's in `native/rondo/src`'s, integer and bool parameters only) and
tell the verifier. Logged now:

| Service | Record routine | Native counterpart | What is logged |
|---|---|---|---|
| sound | `SoundCommand` (0043:393) | `sound_play(command)` | the command |
| sound | `SoundStopAll` (0043:33F) | `sound_stop_all()` | $FF |
| sound | (the record asks it as `SoundCommand($FE)`) | `sound_fade_music()` | $FE |
| sound | (the record asks them as `SoundCommand($FD / $FC)`) | `sound_balance(second_table)` | $FD or $FC |

| music_track | `CdPlayOnce` (0048:743) / `CdPlayRepeat` (0048:74D) | `music_track(entry, repeat)` | the entry and 0 or 1 |
| music_track_again | `CdPlayAgain` (0048:74B) | `music_track_again()` | |
| music_select | `CdSearchTrack` (0048:79E) | `music_track_select(entry)` | the entry |
| music_pause | `vec_cd_pause` (the card's cd_pause, asked as a music request) | `music_pause()` | |
| music_fade | `vec_cd_fade` (the card's cd_fade, asked as a music request) | `music_fade(kind)` | the kind |

The two `vec_cd_*` rows are card entries logged because the game's music requests are the thing the native side
replaces them with; every other card entry stays trapped.

**Not logged, on purpose: script starts and list-channel starts** (`StartListChannelKind1/2/3`,
`StartListChannel0Kind1/2`, `StartScriptSlot*`: the record's routines write the game's own memory and never reach
outside). Their native forms (`list_channel_start(channel, kind, list)`, `script_slot_start(slot, kind, script)`) are
real in `native/rondo/src/system/channels.c`: link that file into the group (`cases/<group>/sources.txt`: `system/channels.c`)
and a case compares what they write, field by field, which is stronger than a log; a group's own no-op stub of them is set
aside by the build. Not logged yet: the ADPCM calls (`AdpcmLoad`, `AdpcmPlayFromDisc`...).

Proof: `ProofServiceSound` in `cases/proof.cases`: the record's `SoundCommand` against the native `sound_play`, three cases
(two the same, one with a different command that must differ).

## The player units and the stage map

`cases/player/` units (Richter's routines: `player/*.c`) run with the player overlay resident, as above. The native
routines that read the stage's map (`stage_tile_read`, in the object area) read it through `data_bank(b)`, which the
harness answers over the machine's own memory (`native_data_bank.c`: native bank b is the machine's bank $68 + b, live), so
the map a case staged for the record, in the bank the stage's map lies in, is the map the native routine reads, copied
nowhere. `cases/player/sources.txt` (like `cases/object/sources.txt`) lists the native sources the group needs beyond
`player/player_input.c`, one path under `native/rondo/src` a line.

## One duplicated name in the record

`push_hit_exit_shim` is an external function in two record files with different signatures
(`object/richter_state.c:847`, `PushHit`; `object/calls_b37.c:46`, `bool`): different routines of different overlays that
one link cannot hold. `build.py` compiles `calls_b37.c` with `-Dpush_hit_exit_shim=push_hit_exit_shim_calls_b37`, so
`calls_b37.c`'s two callers (lines 681 and 711) reach its own, and `richter_state.c`'s keep the name. A case that runs a
routine of either file reaches that file's own shim. Any other duplicated global stops the build, naming it.

## Not done

- **A waiting routine from wait to wait** is not built: `wait_interrupt` ends the case as a reach. The way to do it is to run
  the record's routine on its own stack (`ucontext`), switch out at `wait_interrupt` and back in when the case lets
  the interrupt "arrive", comparing at each wait; the native side has no wait states to compare against until a converter
  writes them (stage 5), so it waits for one.
- **Which sectors a stage's overlay holds** is taken from the files the csv files them under (`stage:NN`): data sectors
  that carry no filed routine (a stage's tables) are not in the csv and are not made resident by it; a case that needs one
  names it by sector (`resident stage:04,07E0`).
- **Only the math has units.** Every converted routine gets its unit, with its adapter, as it lands; the adapters are
  small (the math's are 15 to 25 lines each) and are the converter's to write beside the routine.
- **Voice events**: logged and writable, not yet compared (stage 4: the record's driver and the native music code
  given the same commands).
- **Nothing has been built or run**: the compile of 300 record files against this machine, the trap list, and every
  count above are the verifier's first proof.
