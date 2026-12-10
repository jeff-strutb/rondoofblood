# Rondo of Blood: how the decomp is verified, and how a port is

The decomp's standard ([DECOMP.md](DECOMP.md)): the assembly reassembles to the original data track byte for byte,
and the C does exactly what the assembly does. This page is how each half is shown, with the commands, what they
found, and what is still open. The second part is how any port (native, SNES, another) is checked against the
original with the same recorded runs.

Every check here is a script run on this machine's CPU. Nothing is checked by reading code one routine at a time.

Measured 2026-12-09. Query the tree; do not trust a number in this file.

## 1. The assembly

| Check | Command | Result |
|---|---|---|
| Byte exact | `asmbuild.py`, then `image.py --user build/rondo/asm/image.bin` | 0 differing bytes on both data tracks |
| The compare catches a change | `image.py --plant 4100` | fails, as it must |
| The assembler encodes every form | `asmcontrol.py` | every HuC6280 instruction form exact |
| All the code is found | `codemap.py --todo`, `unplaced.py`, `unreached.py` | every routine the map finds from the disc is filed; every call or jump target it cannot place is covered or not code; every loaded routine it does not reach is accounted for |

## 2. The C, routine by routine

`tools/rondo/equiv.py` builds every routine's C into one checker, with the assembly run beside it in an interpreter
over the same planned memory (the System Card's ROM, the overlays each routine is loaded with). Each routine runs from
the same starting state on both sides; memory, every hardware write, the bank registers, the stack and the end
registers are compared. `build/rondo/equiv/report.tsv` has one line a routine.

| States | Command | EQUIVALENT | REGISTERS | GIVEN | DIFFERENT | Untested |
|---|---|---|---|---|---|---|
| 48 made-up states each | `equiv.py` | 3,896 | 3,447 | 93 | **0** | 125 |
| plus 200 fuzzed each | `EQUIV_FUZZ=200 equiv.py` | 3,815 | 3,529 | | **0** | |
| the states the game entered them with (the recorded runs) | `runs.py decomp` | | | | | |

- **EQUIVALENT**: every state the same.
- **REGISTERS**: memory and hardware the same, the end registers or flags not: settled by section 3.
- **GIVEN**: the same when a register has one value on entry; `given.py` shows every caller gives it.
- **Untested**: the assembly itself does not finish in the checker. On made-up states, 76 leave their code and 49 do
  not end. On real states, about 20 CD and ADPCM routines wait on a drive the checker has no model of, and two Scene02
  routines leave their code (the first two runs, richter and maria of 2026-12-09, gave 1,353 and 1,662 EQUIVALENT, 562 and
  984 REGISTERS and no DIFFERENT; they were replaced by the live run on 2026-12-10, on which `runs.py decomp` is yet to run).

A real state is the whole machine as the game had it when the routine began: registers, bank registers and every RAM
bank, from a replay of a recorded run (section 4). A routine is tried on the first states it was entered with in the
run.

## 3. The end registers

About 3,400 routines' C leaves a register or flag unlike the assembly. That is right when nothing reads it. Two tests
settle it in bulk:

- **Whole frames** (`equiv.py --mixed-frames`): every frame of a recorded run that ran the routine is replayed in
  assembly twice from the frame's start, once as it is and once with the routine's C in place of its assembly, to the
  frame's RTI. Equal memory, hardware writes and registers after the RTI mean nothing read the difference in that
  frame, whatever called it.
- **Callers** (`equiv.py --mixed`): each caller's assembly on its made-up states, with and without the routine's C. A
  difference the caller passes on is tried on the caller's callers, up to twelve levels.

`settled.py` combines both into `build/rondo/equiv/settled.tsv`:

| Standing | Routines |
|---|---|
| DIFFERENT | **0** |
| Settled in play and by every caller | 139 |
| Settled in play | 942 |
| Settled by callers (not run in either run) | 253 |
| Passed on past twelve callers | 1,265 |
| Not settled (no caller found, not reached, or never run) | 848 |

The open rows are code neither recorded run reached. A new run that reaches it settles it the same way (section 4).

### What the checker does to follow a real frame

- The frame starts just past FrameInterrupt's read of the video status (69:418B), so A holds the real status.
- A frame starts only where the logic runs: `zFrameBusy` ($2033) clear. An interrupt inside a frame still running
  (LateFrame's) is part of that frame.
- A wait for the next interrupt (a loop on itself, or a wait in the C) gets one, as the hardware gives it: the return
  and P pushed, I set, the game's handler at 69:4177 run with the status read giving VBlank.
- The joypad port reads the recording's pad for that frame, as Beetle PCE's port does with its multitap on (pad 1
  the recording's, pads 2 to 5 nothing pressed). The recording's invincibility clears `$33B0` at 69:41A1, as rondoplay
  does.
- Open calls are kept by where each return sits on the stack, not counted: code that drops a return (PLA PLA, then
  RTS to the caller's caller) and an RTS to an address the code pushed itself (a dispatch) are followed as the CPU
  follows them.
- A routine whose code returns only by RTI (the interrupt handlers) returns by RTI after its C.
- The swapped-in routine is the one whose own bytes are mapped there: an identical copy from another overlay is the
  same code.

## 4. The recorded runs

[tests/rondo/runs](../../tests/rondo/runs/README.md) holds playthroughs of the original game, recorded live in the patched
Beetle PCE core (`rondoplay play`): the pad and the invincibility switch for every video frame and the backup memory it started
with (`pads.rec`), and, written as it was played, its trace by logic frame, its terrain reads and its keyframes.

| Run | Video frames | Logic frames | Keyframes |
|---|---|---|---|
| richter | 167,867 | 159,703 | 227 |

```bash
python3 tools/rondo/runs.py check NAME        # the run whole, and its input for ports
python3 tools/rondo/runs.py decomp            # sections 2 and 3 on every run: its pads replayed from power-on
```

To add a run, play it (`build/rondo/play/rondoplay play tests/rondo/runs/NAME`; the same command picks up where it stopped),
then `runs.py check NAME` and `runs.py decomp NAME`, and describe it in the runs' README. The decomp replays the pads: the states
the original enters playing them, which over a run of several sittings need not stay the game that was played (the port's checks
use the run's own trace instead). Runs that reach what the others did not (the other routes, the secret stages, bosses beaten
another way, the menus and options, deaths and game overs) settle the open rows of section 3.

## 5. Checking a port

A port is checked against the original by playing the same runs and comparing the game state, frame by frame. The
comparison does not ask for the original's memory layout or timing: a native port keeps its own structures, an SNES
port another machine's memory, and every platform loads at its own speed.

### Logic frames

Runs are played and compared by **logic frame**: the frames in which the game's logic runs (FrameInterrupt with
`zFrameBusy` clear in the original, through FrameModeDispatch and the logic it calls). Loading, lag and a platform's
timing make no logic frames, so the same input meets the same moment of the game in every port. Logic frame 0 is the
first after power-on.

A logic frame's pad in `NAME/input` is the one its logic read: the recording's pad as FrameInterrupt's call of the
BIOS's pad read returns (69:4246). In the core a frame's interrupt can begin in one video frame of the recording and
reach the read in the next, so this is not always the pad of the frame the interrupt began in (until 2026-12-09 the
input took that one, and 1,525 of richter's logic frames and 4,798 of maria's had the pad a frame late). It is the byte that
read left in BiosPadState ($2228), not the core's buttons: the core (pce_up_down_allowed off, its default) clears opposite
directions held together on the way to the game, so Left and Right together read as neither (until 2026-12-09 the input took
the buttons, and 295 of richter's logic frames and 865 of maria's had a pad the game did not read).

### What a port provides

A test mode, built with `tests/rondo/runs/trace/rondo_trace.c` (plain C99, no other library):

1. Start as from power-on with `NAME/input`'s backup memory (empty for richter: a fresh one).
2. For logic frame `n`, give the game logic `rondo_input_pad(&in, n)` as the pad it reads (bit 0 I, 1 II, 2 Select,
   3 Run, 4 Up, 5 Right, 6 Down, 7 Left). Where bit 15 (`RONDO_NO_DAMAGE`) is set, clear the player's hit taken as
   that frame's logic begins (the original's `OBJ_HIT_TAKEN` for slot 0, `$33B0`), as the recording was played.
3. As logic frame `n`'s logic ends, fill the `RT_COUNT` values (`rondo_trace_fields.h`: `RT_OBJ_X + slot`, and so on)
   from the port's own state, by what each field means (`fields.csv`), and call `rondo_trace_frame`.
4. Run to the input's end; close the trace.

A port that keeps the original's work RAM bytes can fill every value from `RT_ORIGINAL_PLACES`. The SNES port can
trace from its debug build, or from an emulator script that reads its RAM at the end of each logic frame.

### Comparing

```bash
python3 tools/rondo/runs.py check richter                             # NAME/input, the pads a port feeds
python3 tools/rondo/runs.py compare richter PORT.trace --departures tests/rondo/runs/departures/PORT.csv
python3 tools/rondo/runs.py port richter                              # the native port: its test mode run and compared
```

`runcompare.py` takes the traces scene by scene (a scene: the frames in a row with the same game mode and stage), so a
scene of another length is reported and the next starts in step again. It prints the first logic frame that differs
with each field's two values, how many frames each field differs in, the scenes of another length, and SAME or
DIFFERENT (exit 0 or 1). Frames whose pads differ mean the port was not fed the run's input.

A port's **departures** (`tests/rondo/runs/departures/PORT.csv`) name the fields it does not keep as the original
does, on purpose, and over which logic frames, each with its reason; the native port's reasons are in
[native/DEPARTURES.md](native/DEPARTURES.md). Everything not listed must be the same.

**Terrain.** A port whose terrain is the stage's own, not the original's 64 by 64 map ring in video memory, reads other
terrain wherever the ring held a cell 512 pixels away. A run's `terrain.gz` holds every terrain read the original's logic made (the point, the ring place, the attribute). The native port's test mode reads it
(`RONDO_TRACE_TERRAIN`, the file uncompressed) and gives the original's attribute only at reads proven to be the ring's wrap,
logging each (`RONDO_TRACE_TERRAIN_LOG`); see [native/DEPARTURES.md](native/DEPARTURES.md), "The terrain ring".

### Segments (live runs)

A run recorded live (`rondoplay play tests/rondo/runs/NAME`, tests/rondo/runs/README.md) has keyframes: the original's memory at
each logic frame whose game mode, sub-mode or stage changed. The native port can start at one of them and play the run from there:

```bash
python3 tools/rondo/runs.py check NAME          # the run whole, and NAME/input
python3 tools/rondo/runs.py segments NAME       # the port from each stage keyframe to the next, each compared
```

`segments` prints one line a segment, SAME or its first difference, and the port's fault when it stopped; traces and logs are in
`build/rondo/runs/NAME/segments`. Underneath it is the test mode with `RONDO_TRACE_KEYS` (the run's `keys.gz`, uncompressed),
`RONDO_TRACE_START` (the keyframe's logic frame) and `RONDO_TRACE_END` (the logic frame to stop before).

The start (`system/dev_keyframe.c`) sets the game's state from the keyframe's memory, the inverse of the lockstep record's layout,
and the port's own state from the stage: its scenes, the section's terrain, the stream's section. Keyframes in the stage's modes
(5 to 8) only; a menu's or a cutscene's is not set up. Where the port holds a value otherwise than the original (an index for an
address, a 16-bit count in its own byte order), the start converts it: the stream's place and the copy lists' places through the
original's addresses the table generator keeps for the development build, and the object kinds listed in `port_values`, each as
a run met it. A kind not yet listed shows as a segment that differs at that object; add it there. Not restored: terrain cells a
script or list rewrote since the section began (the segment differs where the player stands on them).

### The fields

`tests/rondo/runs/fields.csv` lists them: the game mode and step, the stage, the character, the frame counter and the
random generator's state, score, health, hearts, stock and continues, the camera, the player's death, attack and
invincibility, the boss bar, each sound channel's command, and every one of the 88 object slots' kind, state, step,
position, velocity, facing, frame, health and hit status. 1,001 values a frame. A field added there is in every trace
recorded after (`runs.py header`, then rondoplay built again); a port adds it to its test mode.

## 6. Tools

| Tool | What it does |
|---|---|
| `tools/rondo/equiv.py` | each routine's C against its assembly; `--mixed` the caller test; `--mixed-frames DIR REC REPORT` the whole-frame test; `--entries` the routine list for rondoplay |
| `tools/rondo/settled.py` | the end-register standings from both tests |
| `tools/rondo/given.py` | whether every caller gives a GIVEN routine its register's value |
| `tools/rondo/play/rondoplay.c` | the original in Beetle PCE: `play` records, `replay` writes snapshots and frame starts, `trace` writes a run's input and trace |
| `tools/rondo/runs.py` | the recorded runs: `header`, `traces`, `decomp`, `compare` |
| `tools/rondo/runcompare.py` | a port's trace against the original's |
| `tests/rondo/runs/trace/` | the input and trace formats, and the C that reads and writes them, for ports |
